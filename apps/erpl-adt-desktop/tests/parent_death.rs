//! The server must not outlive the app, not even one that is killed outright.
//! Linux only: elsewhere nothing but a clean exit stops the child.
#![cfg(target_os = "linux")]

use std::os::unix::fs::PermissionsExt as _;
use std::path::{Path, PathBuf};
use std::process::{Command, Stdio};
use std::time::{Duration, Instant};

use erpl_adt_desktop_lib::catalog_server::Supervisor;

const HELPER_DIR: &str = "ERPL_ADT_TEST_HELPER_DIR";

/// A "server" that only notes its pid; it never answers, so it stays "starting".
fn fake_server(dir: &Path) -> PathBuf {
    let file = dir.join("erpl-adt");
    std::fs::write(
        &file,
        format!(
            "#!/bin/sh\necho $$ > {}/pid\nexec sleep 60\n",
            dir.display()
        ),
    )
    .unwrap();
    std::fs::set_permissions(&file, std::fs::Permissions::from_mode(0o755)).unwrap();
    file
}

fn until(what: &str, mut done: impl FnMut() -> bool) {
    let began = Instant::now();
    while !done() {
        assert!(began.elapsed() < Duration::from_secs(10), "{what}");
        std::thread::sleep(Duration::from_millis(10));
    }
}

/// Gone, or dead and only waiting to be reaped.
fn is_dead(pid: &str) -> bool {
    std::fs::read_to_string(format!("/proc/{pid}/stat")).map_or(true, |stat| {
        stat.rsplit_once(')')
            .is_some_and(|(_, rest)| rest.trim_start().starts_with('Z'))
    })
}

/// Stands for the app: run by the test below in its own process.
#[test]
#[ignore = "helper process of a_killed_app_takes_its_server_with_it"]
fn helper_app_with_a_server() {
    let Some(dir) = std::env::var_os(HELPER_DIR).map(PathBuf::from) else {
        return;
    };
    let _ = Supervisor::default().start(
        &fake_server(&dir),
        Path::new("c.duckdb"),
        &dir.join("server.log"),
        Duration::from_secs(60),
    );
}

#[test]
fn a_killed_app_takes_its_server_with_it() {
    let tmp = tempfile::tempdir().unwrap();
    let mut app = Command::new(std::env::current_exe().unwrap())
        .args(["--exact", "helper_app_with_a_server", "--ignored"])
        .env(HELPER_DIR, tmp.path())
        .stdout(Stdio::null())
        .stderr(Stdio::null())
        .spawn()
        .unwrap();
    let pid_file = tmp.path().join("pid");
    until("the server never started", || {
        std::fs::read_to_string(&pid_file).is_ok_and(|s| s.ends_with('\n'))
    });
    let pid = std::fs::read_to_string(&pid_file)
        .unwrap()
        .trim()
        .to_owned();
    assert!(!is_dead(&pid));

    app.kill().unwrap(); // SIGKILL: no handler, no Drop
    app.wait().unwrap();

    let began = Instant::now();
    while !is_dead(&pid) && began.elapsed() < Duration::from_secs(5) {
        std::thread::sleep(Duration::from_millis(10));
    }
    let dead = is_dead(&pid);
    if !dead {
        let _ = Command::new("kill").args(["-9", &pid]).status();
    }
    assert!(dead, "the server {pid} survived its app");
}
