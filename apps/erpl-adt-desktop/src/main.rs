#![forbid(unsafe_code)]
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
use tauri::{AppHandle, Emitter as _, Manager as _, RunEvent, WindowEvent};
use tauri_plugin_clipboard_manager::ClipboardExt as _;
use tauri_plugin_dialog::{DialogExt as _, FilePath};
use tauri_plugin_opener::OpenerExt as _;

/// Sent to the page whenever the status changes; the payload is a [`Status`].
const STATUS_EVENT: &str = "erpl-adt://status-changed";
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

struct Desktop {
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

fn copy_claude_config(app: &AppHandle) -> Result<String, String> {
    let desktop = app.state::<Desktop>();
    let db = lock(&desktop.inner)
        .settings
        .catalog_path
        .clone()
        .filter(|_| desktop.status().mode == Mode::Spawn)
        .ok_or("open a catalog file first")?;
    let config = claude_config(&desktop.binary()?, &db);
    let text = serde_json::to_string_pretty(&config).map_err(|e| e.to_string())?;
    app.clipboard()
        .write_text(text.clone())
        .map_err(|e| format!("cannot write the clipboard: {e}"))?;
    Ok(text)
}

fn catalog_dialog(app: &AppHandle) -> tauri_plugin_dialog::FileDialogBuilder<tauri::Wry> {
    app.dialog()
        .file()
        .set_title("Open catalog")
        .add_filter("DuckDB catalog", &["duckdb"])
}

fn show_error(app: &AppHandle, error: String) {
    app.dialog()
        .message(error)
        .title("erpl-adt Catalog")
        .show(|_| {});
}

/// The tray's "Open catalog…".
fn pick_and_open(app: &AppHandle) {
    let handle = app.clone();
    catalog_dialog(app).pick_file(move |picked| {
        let Some(path) = picked.and_then(|p: FilePath| p.into_path().ok()) else {
            return;
        };
        tray::show_main_window(&handle);
        std::thread::spawn(move || {
            if let Err(error) = open_catalog(&handle, &path) {
                show_error(&handle, error);
            }
        });
    });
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

/// Only the open catalog and the server log can be revealed.
#[tauri::command]
fn reveal_path_cmd(
    app: AppHandle,
    desktop: tauri::State<'_, Desktop>,
    path: String,
) -> Result<(), String> {
    let path = PathBuf::from(path);
    let catalog = lock(&desktop.inner).settings.catalog_path.clone();
    if catalog.as_ref() != Some(&path) && path != desktop.log_file {
        return Err("this path cannot be revealed".to_owned());
    }
    app.opener()
        .reveal_item_in_dir(&path)
        .map_err(|e| e.to_string())
}

#[tauri::command]
fn copy_claude_config_cmd(app: AppHandle) -> Result<String, String> {
    copy_claude_config(&app)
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
    app.manage(Desktop {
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
        .plugin(tauri_plugin_opener::init())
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
            reveal_path_cmd,
            copy_claude_config_cmd,
            mcp_call_cmd,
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
