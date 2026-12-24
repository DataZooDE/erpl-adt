//! System tray: status line, open window, open catalog, Claude config, quit.

use tauri::image::Image;
use tauri::menu::{Menu, MenuBuilder, MenuItemBuilder};
use tauri::tray::{MouseButton, MouseButtonState, TrayIconBuilder, TrayIconEvent};
use tauri::{AppHandle, Emitter as _, Manager as _, Runtime};

use crate::{State, Status};

pub const TRAY_ID: &str = "erpl-adt-tray";

fn status_label(status: &Status) -> String {
    match status.state {
        State::Starting => "Starting…".to_owned(),
        State::Error => "Error".to_owned(),
        State::Stopped => "No catalog open".to_owned(),
        State::Running => {
            let mut parts = vec!["Running".to_owned()];
            parts.extend(status.sid.clone());
            if let Some(count) = status.object_count {
                let noun = if count == 1 { "object" } else { "objects" };
                parts.push(format!("{count} {noun}"));
            }
            parts.join(" · ")
        }
    }
}

fn icon(state: State) -> &'static [u8] {
    match state {
        State::Running => include_bytes!("../icons/tray-running.png"),
        State::Error => include_bytes!("../icons/tray-warning.png"),
        State::Starting | State::Stopped => include_bytes!("../icons/tray-stopped.png"),
    }
}

pub fn show_main_window<R: Runtime>(app: &AppHandle<R>) {
    if let Some(window) = app.get_webview_window("main") {
        let _ = window.show();
        let _ = window.unminimize();
        let _ = window.set_focus();
    }
}

fn menu(app: &AppHandle, status: &Status) -> tauri::Result<Menu<tauri::Wry>> {
    let line = MenuItemBuilder::with_id("status", status_label(status))
        .enabled(false)
        .build(app)?;
    let copy = MenuItemBuilder::with_id("copy_claude", "Copy Claude Desktop config")
        .enabled(status.catalog_path.is_some())
        .build(app)?;
    MenuBuilder::new(app)
        .item(&line)
        .separator()
        .text("open", "Open window")
        .text("open_catalog", "Open catalog…")
        .item(&copy)
        .separator()
        .text("quit", "Quit")
        .build()
}

/// The tray's "Open catalog…".
pub fn open_catalog<R: Runtime>(app: &AppHandle<R>) {
    show_main_window(app);
    if let Err(error) = app.emit(crate::OPEN_EVENT, ()) {
        crate::show_error(app, format!("cannot ask the window to open: {error}"));
    }
}

/// The tray's "Copy Claude Desktop config".
pub fn copy_claude<R: Runtime>(app: &AppHandle<R>) {
    if let Err(error) = crate::copy_claude_config(app) {
        crate::show_error(app, error);
    }
}

pub fn setup(app: &AppHandle) -> tauri::Result<()> {
    let status = Status::default();
    TrayIconBuilder::with_id(TRAY_ID)
        .icon(Image::from_bytes(icon(status.state))?)
        .tooltip("erpl-adt Catalog")
        .menu(&menu(app, &status)?)
        // Linux trays deliver no click events, only the menu.
        .show_menu_on_left_click(cfg!(target_os = "linux"))
        .on_tray_icon_event(|tray, event| {
            if let TrayIconEvent::Click {
                button: MouseButton::Left,
                button_state: MouseButtonState::Up,
                ..
            } = event
            {
                show_main_window(tray.app_handle());
            }
        })
        .on_menu_event(|app, event| match event.id().as_ref() {
            "open" => show_main_window(app),
            "open_catalog" => open_catalog(app),
            "copy_claude" => copy_claude(app),
            "quit" => app.exit(0),
            _ => {}
        })
        .build(app)?;
    Ok(())
}

pub fn refresh(app: &AppHandle, status: &Status) {
    let Some(tray) = app.tray_by_id(TRAY_ID) else {
        return;
    };
    if let Ok(menu) = menu(app, status) {
        let _ = tray.set_menu(Some(menu));
    }
    if let Ok(image) = Image::from_bytes(icon(status.state)) {
        let _ = tray.set_icon(Some(image));
    }
    let _ = tray.set_tooltip(Some(format!("erpl-adt Catalog: {}", status_label(status))));
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::Mode;

    #[test]
    fn the_status_line_names_state_system_and_size() {
        let mut status = Status {
            state: State::Running,
            sid: Some("A4H".into()),
            object_count: Some(50),
            ..Status::default()
        };
        assert_eq!(status_label(&status), "Running · A4H · 50 objects");
        status.sid = None;
        status.object_count = Some(1);
        assert_eq!(status_label(&status), "Running · 1 object");
        status.state = State::Starting;
        assert_eq!(status_label(&status), "Starting…");
        status.state = State::Error;
        assert_eq!(status_label(&status), "Error");
        status.state = State::Stopped;
        status.mode = Mode::Spawn;
        assert_eq!(status_label(&status), "No catalog open");
    }
}
