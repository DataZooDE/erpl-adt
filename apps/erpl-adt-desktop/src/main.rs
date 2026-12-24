#![deny(unsafe_code)]
// Hide console window on Windows release builds.
#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

mod tray;

use std::path::{Path, PathBuf};
use std::sync::{Mutex, MutexGuard, PoisonError};
use std::time::Duration;

use erpl_adt_desktop_lib::catalog_server::{BinarySources, Supervisor, find_binary};
use erpl_adt_desktop_lib::mcp_bridge::{Endpoint, attach_endpoint, catalog_summary, mcp_call};
use erpl_adt_desktop_lib::settings::{Settings, catalog_file, claude_config};
use serde::Serialize;
use serde_json::Value;
use tauri::{AppHandle, Emitter as _, Manager as _, RunEvent, Runtime, WindowEvent};
use tauri_plugin_clipboard_manager::ClipboardExt as _;
use tauri_plugin_dialog::DialogExt as _;

/// Sent to the page whenever the status changes; the payload is a [`Status`].
const STATUS_EVENT: &str = "erpl-adt://status-changed";
/// Asks the page to show the Claude config, for copying by hand; the payload is a [`ByHand`].
const CONFIG_EVENT: &str = "erpl-adt://claude-config";
/// Asks the page to open another catalog: it may hold an unsaved edit to confirm first.
const OPEN_EVENT: &str = "erpl-adt://open-catalog";
const START_TIMEOUT: Duration = Duration::from_secs(30);

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq, Serialize)]
#[serde(rename_all = "lowercase")]
pub enum State {
    #[default]
    Stopped,
    Starting,
    Running,
    Error,
}

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq, Serialize)]
#[serde(rename_all = "lowercase")]
pub enum Mode {
    #[default]
    Spawn,
    Attach,
}

/// What the page may know. No URL, port or token.
#[derive(Debug, Clone, Default, Serialize)]
pub struct Status {
    pub state: State,
    pub mode: Mode,
    pub catalog_path: Option<String>,
    pub catalog_name: Option<String>,
    pub sid: Option<String>,
    pub object_count: Option<u64>,
    pub error: Option<String>,
}

#[derive(Default)]
struct Inner {
    settings: Settings,
    endpoint: Option<Endpoint>,
    status: Status,
}

/// Puts a text on the system clipboard. A function, so that tests stay away from the real one.
type ClipboardWriter = Box<dyn Fn(String) -> Result<(), String> + Send + Sync>;

/// Asks where to save a file of this name; nothing when the reader dismisses it.
type SaveDialog = Box<dyn Fn(&str) -> Option<PathBuf> + Send>;

struct Desktop {
    clipboard: ClipboardWriter,
    save_dialog: Mutex<Option<SaveDialog>>,
    supervisor: Supervisor,
    /// Held while the server is being started or replaced.
    lifecycle: Mutex<()>,
    inner: Mutex<Inner>,
    settings_file: PathBuf,
    log_file: PathBuf,
}

fn lock<T>(mutex: &Mutex<T>) -> MutexGuard<'_, T> {
    mutex.lock().unwrap_or_else(PoisonError::into_inner)
}

impl Desktop {
    fn status(&self) -> Status {
        lock(&self.inner).status.clone()
    }

    fn binary(&self) -> Result<PathBuf, String> {
        let configured = lock(&self.inner).settings.binary_path.clone();
        find_binary(&BinarySources::from_process(configured))
            .ok_or_else(|| "erpl-adt not found: install it on PATH or set ERPL_ADT_BIN".to_owned())
    }
}

fn publish(app: &AppHandle) {
    let status = app.state::<Desktop>().status();
    tray::refresh(app, &status);
    let _ = app.emit(STATUS_EVENT, status);
}

/// (Re)connect to what the settings name. The caller holds `lifecycle`.
fn connect(app: &AppHandle) {
    let desktop = app.state::<Desktop>();
    let settings = lock(&desktop.inner).settings.clone();
    let attach = settings.attach.as_ref();
    let catalog = settings
        .catalog_path
        .as_deref()
        .filter(|_| attach.is_none());
    let mut status = Status {
        mode: if attach.is_some() {
            Mode::Attach
        } else {
            Mode::Spawn
        },
        catalog_path: catalog.map(|p| p.to_string_lossy().into_owned()),
        catalog_name: catalog
            .and_then(Path::file_name)
            .map(|n| n.to_string_lossy().into_owned()),
        state: State::Starting,
        ..Status::default()
    };
    desktop.supervisor.stop();
    {
        let mut inner = lock(&desktop.inner);
        inner.endpoint = None;
        inner.status = status.clone();
    }
    publish(app);

    let endpoint = match (attach, catalog) {
        (Some(attach), _) => attach_endpoint(&attach.url, attach.token.as_deref()).map(Some),
        (None, Some(db)) => catalog_file(db).and_then(|db| {
            let binary = desktop.binary()?;
            desktop
                .supervisor
                .start(&binary, &db, &desktop.log_file, START_TIMEOUT)
                .map(Some)
        }),
        (None, None) => Ok(None),
    };
    // The summary doubles as the check that an attached server takes our token.
    let connected = endpoint.and_then(|endpoint| match endpoint {
        Some(endpoint) => catalog_summary(&endpoint).map(|summary| Some((endpoint, summary))),
        None => Ok(None),
    });
    let endpoint = match connected {
        Ok(Some((endpoint, summary))) => {
            status.state = State::Running;
            status.sid = summary.sid;
            status.object_count = Some(summary.object_count);
            Some(endpoint)
        }
        Ok(None) => {
            status.state = State::Stopped;
            None
        }
        Err(error) => {
            desktop.supervisor.stop();
            status.state = State::Error;
            status.error = Some(error);
            None
        }
    };
    {
        let mut inner = lock(&desktop.inner);
        inner.endpoint = endpoint;
        inner.status = status;
    }
    publish(app);
}

/// Remember `path` as the open catalog and serve it. Blocks until it answers.
fn open_catalog(app: &AppHandle, path: &Path) -> Result<Status, String> {
    let path = catalog_file(path)?;
    let desktop = app.state::<Desktop>();
    let _lifecycle = lock(&desktop.lifecycle);
    let saved = {
        let mut inner = lock(&desktop.inner);
        inner.settings.catalog_path = Some(path);
        inner.settings.attach = None;
        inner.settings.save(&desktop.settings_file)
    };
    connect(app);
    saved?;
    Ok(desktop.status())
}

/// Where the Claude config went.
enum Copied {
    Clipboard(String),
    /// The clipboard refused, with this; the window shows the config instead.
    Shown(String),
}

#[derive(Clone, Serialize)]
struct ByHand {
    config: String,
    error: String,
}

fn copy_claude_config<R: Runtime>(app: &AppHandle<R>) -> Result<Copied, String> {
    let desktop = app.state::<Desktop>();
    // One guard for both, released here: locking `inner` again while it is held never returns.
    let (catalog, mode) = {
        let inner = lock(&desktop.inner);
        (inner.settings.catalog_path.clone(), inner.status.mode)
    };
    let db = catalog
        .filter(|_| mode == Mode::Spawn)
        .ok_or("open a catalog file first")?;
    let config = claude_config(&desktop.binary()?, &db);
    let text = serde_json::to_string_pretty(&config).map_err(|e| e.to_string())?;
    let Err(error) = (desktop.clipboard)(text.clone()) else {
        return Ok(Copied::Clipboard(text));
    };
    tray::show_main_window(app);
    let by_hand = ByHand {
        config: text,
        error: error.clone(),
    };
    app.emit(CONFIG_EVENT, by_hand)
        .map_err(|e| format!("cannot write the clipboard ({error}) nor show the config: {e}"))?;
    Ok(Copied::Shown(error))
}

fn catalog_dialog(app: &AppHandle) -> tauri_plugin_dialog::FileDialogBuilder<tauri::Wry> {
    app.dialog()
        .file()
        .set_title("Open catalog")
        .add_filter("DuckDB catalog", &["duckdb"])
}

fn show_error<R: Runtime>(app: &AppHandle<R>, error: String) {
    app.dialog()
        .message(error)
        .title("erpl-adt Catalog")
        .show(|_| {});
}

async fn blocking<T: Send + 'static>(
    work: impl FnOnce() -> Result<T, String> + Send + 'static,
) -> Result<T, String> {
    tauri::async_runtime::spawn_blocking(work)
        .await
        .map_err(|e| format!("background task failed: {e}"))?
}

#[tauri::command]
fn get_status_cmd(desktop: tauri::State<'_, Desktop>) -> Status {
    desktop.status()
}

#[tauri::command]
async fn open_catalog_cmd(app: AppHandle, path: String) -> Result<Status, String> {
    blocking(move || open_catalog(&app, Path::new(&path))).await
}

/// The chosen path, or nothing when the dialog was dismissed.
#[tauri::command]
async fn pick_catalog_cmd(app: AppHandle) -> Result<Option<String>, String> {
    blocking(move || {
        Ok(catalog_dialog(&app)
            .blocking_pick_file()
            .and_then(|p| p.into_path().ok())
            .map(|p| p.to_string_lossy().into_owned()))
    })
    .await
}

#[tauri::command]
fn copy_claude_config_cmd<R: Runtime>(app: AppHandle<R>) -> Result<String, String> {
    match copy_claude_config(&app)? {
        Copied::Clipboard(text) => Ok(text),
        // An error, so that the page does not say "Copied".
        Copied::Shown(error) => Err(format!("cannot write the clipboard: {error}")),
    }
}

/// Writes an export where the reader chooses: the webview cancels downloads. The path written,
/// or nothing when the dialog was dismissed.
#[tauri::command]
async fn save_export_cmd<R: Runtime>(
    app: AppHandle<R>,
    name: String,
    text: String,
) -> Result<Option<String>, String> {
    blocking(move || {
        // The name comes from the server: only its last part is used.
        let name = Path::new(&name)
            .file_name()
            .map(|n| n.to_string_lossy().into_owned())
            .unwrap_or_else(|| "catalog".to_owned());
        let desktop = app.state::<Desktop>();
        let chosen = lock(&desktop.save_dialog)
            .as_ref()
            .and_then(|ask| ask(&name));
        let Some(path) = chosen else {
            return Ok(None);
        };
        std::fs::write(&path, text).map_err(|e| format!("cannot save {}: {e}", path.display()))?;
        Ok(Some(path.to_string_lossy().into_owned()))
    })
    .await
}

/// JSON-RPC to the catalog server. The token is added here.
#[tauri::command]
async fn mcp_call_cmd(
    desktop: tauri::State<'_, Desktop>,
    method: String,
    params: Option<Value>,
) -> Result<Value, String> {
    let endpoint = lock(&desktop.inner).endpoint.clone();
    let endpoint = endpoint.ok_or("no catalog is open")?;
    let params = params.unwrap_or_else(|| serde_json::json!({}));
    blocking(move || mcp_call(&endpoint, &method, params)).await
}

/// Notice a server that died by itself.
fn watch_server(app: AppHandle) {
    std::thread::spawn(move || {
        loop {
            std::thread::sleep(Duration::from_secs(2));
            let desktop = app.state::<Desktop>();
            let Ok(_lifecycle) = desktop.lifecycle.try_lock() else {
                continue;
            };
            let status = desktop.status();
            if status.state != State::Running
                || status.mode != Mode::Spawn
                || desktop.supervisor.is_running()
            {
                continue;
            }
            {
                let mut inner = lock(&desktop.inner);
                inner.endpoint = None;
                inner.status.state = State::Error;
                inner.status.error = Some("the catalog server stopped".to_owned());
            }
            publish(&app);
        }
    });
}

fn setup(app: &mut tauri::App) -> Result<(), Box<dyn std::error::Error>> {
    let settings_file = app.path().app_config_dir()?.join("settings.json");
    let log_file = app.path().app_log_dir()?.join("catalog-server.log");
    let settings = Settings::load(&settings_file).unwrap_or_else(|error| {
        let aside = settings_file.with_extension("json.invalid");
        eprintln!("erpl-adt-desktop: {error}; moved to {}", aside.display());
        let _ = std::fs::rename(&settings_file, aside);
        Settings::default()
    });
    let handle = app.handle().clone();
    let saving = app.handle().clone();
    app.manage(Desktop {
        save_dialog: Mutex::new(Some(Box::new(move |name| {
            saving
                .dialog()
                .file()
                .set_title("Save export")
                .set_file_name(name)
                .blocking_save_file()
                .and_then(|path| path.into_path().ok())
        }))),
        clipboard: Box::new(move |text| {
            handle
                .clipboard()
                .write_text(text)
                .map_err(|e| e.to_string())
        }),
        supervisor: Supervisor::default(),
        lifecycle: Mutex::new(()),
        inner: Mutex::new(Inner {
            settings,
            ..Inner::default()
        }),
        settings_file,
        log_file,
    });
    // Without a tray (no appindicator) the window must close the app.
    if let Err(error) = tray::setup(app.handle()) {
        eprintln!("erpl-adt-desktop: no tray: {error}");
    }
    let handle = app.handle().clone();
    std::thread::spawn(move || {
        let desktop = handle.state::<Desktop>();
        let _lifecycle = lock(&desktop.lifecycle);
        connect(&handle);
    });
    watch_server(app.handle().clone());
    // SIGINT/SIGTERM/SIGHUP end through the event loop, which stops the server.
    let handle = app.handle().clone();
    ctrlc::set_handler(move || handle.exit(0))?;
    Ok(())
}

fn main() {
    let app = tauri::Builder::default()
        .plugin(tauri_plugin_single_instance::init(|app, _args, _cwd| {
            tray::show_main_window(app);
        }))
        .plugin(tauri_plugin_clipboard_manager::init())
        .plugin(tauri_plugin_dialog::init())
        .setup(setup)
        .on_window_event(|window, event| {
            if let WindowEvent::CloseRequested { api, .. } = event
                && window.app_handle().tray_by_id(tray::TRAY_ID).is_some()
            {
                api.prevent_close();
                let _ = window.hide();
            }
        })
        .invoke_handler(tauri::generate_handler![
            get_status_cmd,
            open_catalog_cmd,
            pick_catalog_cmd,
            copy_claude_config_cmd,
            mcp_call_cmd,
            save_export_cmd,
        ])
        .build(tauri::generate_context!());
    match app {
        Ok(app) => app.run(|app, event| {
            if let RunEvent::Exit = event
                && let Some(desktop) = app.try_state::<Desktop>()
            {
                desktop.supervisor.shutdown();
            }
        }),
        Err(error) => {
            eprintln!("erpl-adt-desktop: failed to start: {error}");
            std::process::exit(1);
        }
    }
}

/// The real commands and the tray's action, on Tauri's mock runtime. Each runs on its own thread
/// against a deadline: a command that locks itself up fails instead of hanging the run.
#[cfg(test)]
mod tests {
    use std::sync::Arc;
    use std::sync::mpsc::{RecvTimeoutError, channel};

    use serde_json::json;
    use tauri::ipc::{CallbackFn, InvokeBody};
    use tauri::test::{INVOKE_KEY, MockRuntime, mock_builder, mock_context, noop_assets};
    use tauri::webview::InvokeRequest;

    use tauri::Listener as _;

    use super::*;

    const DEADLINE: Duration = Duration::from_secs(10);

    #[track_caller]
    fn in_time<T: Send + 'static>(work: impl FnOnce() -> T + Send + 'static) -> T {
        let (done, result) = channel();
        std::thread::spawn(move || done.send(work()));
        match result.recv_timeout(DEADLINE) {
            Ok(value) => value,
            Err(RecvTimeoutError::Timeout) => panic!("deadlock: no answer within {DEADLINE:?}"),
            Err(RecvTimeoutError::Disconnected) => panic!("the call panicked"),
        }
    }

    /// An app with a catalog open, whose clipboard is a list.
    fn app(dir: &Path) -> (tauri::App<MockRuntime>, Arc<Mutex<Vec<String>>>) {
        app_with(dir, None)
    }

    /// As [`app`]; with `broken`, writing to the clipboard fails with it.
    fn app_with(
        dir: &Path,
        broken: Option<&'static str>,
    ) -> (tauri::App<MockRuntime>, Arc<Mutex<Vec<String>>>) {
        let binary = dir.join("erpl-adt");
        std::fs::write(&binary, "").unwrap();
        let db = dir.join("sales.duckdb");
        std::fs::write(&db, "").unwrap();
        let app = mock_builder()
            .invoke_handler(tauri::generate_handler![
                get_status_cmd,
                copy_claude_config_cmd,
                save_export_cmd
            ])
            .build(mock_context(noop_assets()))
            .unwrap();
        let copied = Arc::new(Mutex::new(Vec::new()));
        let clipboard = copied.clone();
        app.manage(Desktop {
            clipboard: Box::new(move |text| {
                if let Some(error) = broken {
                    return Err(error.to_owned());
                }
                lock(&clipboard).push(text);
                Ok(())
            }),
            save_dialog: Mutex::new(None),
            supervisor: Supervisor::default(),
            lifecycle: Mutex::new(()),
            inner: Mutex::new(Inner {
                settings: Settings {
                    catalog_path: Some(db),
                    binary_path: Some(binary),
                    attach: None,
                },
                ..Inner::default()
            }),
            settings_file: dir.join("settings.json"),
            log_file: dir.join("server.log"),
        });
        (app, copied)
    }

    fn invoke(webview: &tauri::WebviewWindow<MockRuntime>, command: &str) -> Result<Value, Value> {
        invoke_with(webview, command, json!({}))
    }

    fn invoke_with(
        webview: &tauri::WebviewWindow<MockRuntime>,
        command: &str,
        arguments: Value,
    ) -> Result<Value, Value> {
        tauri::test::get_ipc_response(
            webview,
            InvokeRequest {
                cmd: command.into(),
                callback: CallbackFn(0),
                error: CallbackFn(1),
                url: if cfg!(any(windows, target_os = "android")) {
                    "http://tauri.localhost"
                } else {
                    "tauri://localhost"
                }
                .parse()
                .unwrap(),
                body: InvokeBody::Json(arguments),
                headers: Default::default(),
                invoke_key: INVOKE_KEY.to_string(),
            },
        )
        .map(|body| body.deserialize().unwrap())
    }

    fn window(app: &tauri::App<MockRuntime>) -> tauri::WebviewWindow<MockRuntime> {
        tauri::WebviewWindowBuilder::new(app, "main", Default::default())
            .build()
            .unwrap()
    }

    fn save(
        page: &tauri::WebviewWindow<MockRuntime>,
        name: &str,
        text: &str,
    ) -> Result<Value, Value> {
        invoke_with(page, "save_export_cmd", json!({"name": name, "text": text}))
    }

    #[test]
    fn an_export_is_written_where_the_dialog_says_and_only_then_reported() {
        let tmp = tempfile::tempdir().unwrap();
        let dir = tmp.path().to_path_buf();
        in_time(move || {
            let (app, _) = app(&dir);
            let asked = Arc::new(Mutex::new(Vec::new()));
            let (names, target) = (asked.clone(), dir.join("chosen.json"));
            lock(&app.state::<Desktop>().save_dialog).replace(Box::new(move |name| {
                lock(&names).push(name.to_owned());
                Some(target.clone())
            }));
            // A name from the server must not point the dialog elsewhere.
            let answer = save(&window(&app), "../../catalog.json", "{\"a\": 1}").unwrap();
            assert_eq!(answer, json!(dir.join("chosen.json")));
            assert_eq!(*lock(&asked), ["catalog.json"]);
            let written = std::fs::read_to_string(dir.join("chosen.json")).unwrap();
            assert_eq!(written, "{\"a\": 1}");
        });
    }

    #[test]
    fn a_dismissed_dialog_saves_nothing_and_a_failed_write_is_an_error() {
        let tmp = tempfile::tempdir().unwrap();
        let dir = tmp.path().to_path_buf();
        in_time(move || {
            let (app, _) = app(&dir);
            lock(&app.state::<Desktop>().save_dialog).replace(Box::new(|_| None));
            let page = window(&app);
            assert_eq!(save(&page, "c.json", "x").unwrap(), Value::Null);
            let nowhere = dir.join("no/such/dir/c.json");
            lock(&app.state::<Desktop>().save_dialog)
                .replace(Box::new(move |_| Some(nowhere.clone())));
            let error = save(&page, "c.json", "x").unwrap_err();
            assert!(error.as_str().unwrap().contains("cannot save"), "{error}");
        });
    }

    fn assert_is_the_config(text: &str, dir: &Path) {
        let config: Value = serde_json::from_str(text).unwrap();
        assert_eq!(
            config["mcpServers"]["erpl-adt-sales"],
            json!({
                "command": dir.join("erpl-adt"),
                "args": ["mcp", "--catalog-db", dir.join("sales.duckdb"), "--tools", "catalog"],
            }),
            "{config}"
        );
    }

    #[test]
    fn the_copy_command_answers_and_leaves_the_app_usable() {
        let tmp = tempfile::tempdir().unwrap();
        let dir = tmp.path().to_path_buf();
        let (copied, answer, status) = in_time(move || {
            let (app, copied) = app(&dir);
            let window = window(&app);
            let answer = invoke(&window, "copy_claude_config_cmd");
            let status = invoke(&window, "get_status_cmd");
            let copied = lock(&copied).clone();
            (copied, answer, status)
        });
        let answer = answer.unwrap();
        assert_eq!(copied, [answer.as_str().unwrap()]);
        assert_is_the_config(&copied[0], tmp.path());
        assert!(status.is_ok(), "{status:?}");
    }

    #[test]
    fn the_tray_item_copies_the_config() {
        let tmp = tempfile::tempdir().unwrap();
        let dir = tmp.path().to_path_buf();
        let copied = in_time(move || {
            let (app, copied) = app(&dir);
            tray::copy_claude(app.handle());
            let _ = app.state::<Desktop>().status();
            lock(&copied).clone()
        });
        assert_eq!(copied.len(), 1);
        assert_is_the_config(&copied[0], tmp.path());
    }

    #[test]
    fn the_tray_asks_the_page_to_open_a_catalog() {
        let tmp = tempfile::tempdir().unwrap();
        let dir = tmp.path().to_path_buf();
        let asked = in_time(move || {
            let (app, _) = app(&dir);
            let (sent, asked) = channel();
            app.listen_any("erpl-adt://open-catalog", move |_| {
                let _ = sent.send(());
            });
            // The page may hold an unsaved edit, so it opens and confirms.
            tray::open_catalog(app.handle());
            asked.recv_timeout(Duration::from_secs(2))
        });
        assert!(asked.is_ok());
    }

    #[test]
    fn without_a_clipboard_the_config_is_handed_to_the_page() {
        for tray_item in [false, true] {
            let tmp = tempfile::tempdir().unwrap();
            let dir = tmp.path().to_path_buf();
            let (answer, shown) = in_time(move || {
                let (app, _) = app_with(&dir, Some("no clipboard here"));
                let (sent, shown) = channel();
                app.listen_any("erpl-adt://claude-config", move |event| {
                    let _ = sent.send(event.payload().to_owned());
                });
                let answer = if tray_item {
                    // No dialog plugin here: an error box would panic.
                    tray::copy_claude(app.handle());
                    None
                } else {
                    Some(invoke(&window(&app), "copy_claude_config_cmd"))
                };
                (answer, shown.recv_timeout(Duration::from_secs(2)))
            });
            if let Some(answer) = answer {
                let error = answer.unwrap_err();
                assert!(
                    error.as_str().unwrap().contains("no clipboard here"),
                    "{error}"
                );
            }
            let payload: Value =
                serde_json::from_str(&shown.expect("nothing to copy by hand")).unwrap();
            assert_is_the_config(payload["config"].as_str().unwrap(), tmp.path());
            assert_eq!(payload["error"], "no clipboard here");
        }
    }
}
