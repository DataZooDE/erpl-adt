//! The `erpl-adt catalog webui` child process.

use std::ffi::OsString;
use std::fs::File;
use std::net::TcpListener;
use std::path::{Path, PathBuf};
use std::process::{Child, Command, Stdio};
use std::sync::{Mutex, MutexGuard, PoisonError};
use std::time::{Duration, Instant};

use crate::mcp_bridge::{Endpoint, healthz};

/// The token travels in this variable of the child's environment, never in argv.
pub const TOKEN_ENV: &str = "ERPL_ADT_DESKTOP_TOKEN";

/// erpl-adt takes a token from these before it looks at `--auth-token-env`.
const OVERRIDING_ENV: [&str; 4] = [
    "ERPL_ADT_AUTH_TOKEN",
    "SAP_AUTH_TOKEN",
    "ERPL_ADT_AUTH_TOKEN_ENV",
    "SAP_AUTH_TOKEN_ENV",
];

const BINARY_NAME: &str = if cfg!(windows) {
    "erpl-adt.exe"
} else {
    "erpl-adt"
};

/// What `catalog webui` prints when it cannot bind (src/mcp/catalog_server.cpp, ServeCatalog). A
/// contract: the server's text must not change without this.
const BIND_FAILURE: &str = "Cannot listen on";

/// Another process can take the port between choosing and binding it.
const START_ATTEMPTS: usize = 3;

/// The places the `erpl-adt` binary is looked for, in this order.
#[derive(Default)]
pub struct BinarySources {
    pub settings: Option<PathBuf>,
    pub env_bin: Option<PathBuf>,
    pub exe_dir: Option<PathBuf>,
    pub path_var: Option<OsString>,
}

impl BinarySources {
    /// The sources of this process; `settings` is the configured path.
    pub fn from_process(settings: Option<PathBuf>) -> Self {
        Self {
            settings,
            env_bin: std::env::var_os("ERPL_ADT_BIN").map(PathBuf::from),
            exe_dir: std::env::current_exe()
                .ok()
                .and_then(|exe| exe.parent().map(Path::to_path_buf)),
            path_var: std::env::var_os("PATH"),
        }
    }
}

pub fn find_binary(sources: &BinarySources) -> Option<PathBuf> {
    let on_path = sources.path_var.iter().flat_map(|path| {
        std::env::split_paths(path)
            .filter(|dir| dir.is_absolute())
            .map(|dir| dir.join(BINARY_NAME))
    });
    sources
        .settings
        .clone()
        .into_iter()
        .chain(sources.env_bin.clone())
        .chain(sources.exe_dir.iter().map(|dir| dir.join(BINARY_NAME)))
        .chain(on_path)
        .find(|candidate| candidate.is_file())
}

/// 32 random bytes, hex.
pub fn generate_token() -> Result<String, String> {
    let mut bytes = [0u8; 32];
    getrandom::fill(&mut bytes).map_err(|e| format!("no random numbers: {e}"))?;
    Ok(bytes.iter().map(|b| format!("{b:02x}")).collect())
}

fn free_port() -> Result<u16, String> {
    TcpListener::bind("127.0.0.1:0")
        .and_then(|listener| listener.local_addr())
        .map(|address| address.port())
        .map_err(|e| format!("no free loopback port: {e}"))
}

pub fn server_command(binary: &Path, db: &Path, port: u16, token: &str) -> Command {
    let mut command = Command::new(binary);
    command
        .args(["catalog", "webui"])
        .arg(db)
        .args(["--host", "127.0.0.1", "--port"])
        .arg(port.to_string())
        .args(["--auth-token-env", TOKEN_ENV]);
    for name in OVERRIDING_ENV {
        command.env_remove(name);
    }
    command.env(TOKEN_ENV, token);
    #[cfg(windows)]
    {
        use std::os::windows::process::CommandExt as _;
        command.creation_flags(0x0800_0000); // CREATE_NO_WINDOW
    }
    command
}

/// Ask the kernel to kill the child when its parent dies, so that a server does
/// not outlive an app that was killed outright.
#[cfg(target_os = "linux")]
#[allow(unsafe_code)]
fn die_with_parent(command: &mut Command) {
    use std::os::unix::process::CommandExt as _;
    let parent = std::process::id();
    // SAFETY: between fork and exec only prctl and getppid run; both are
    // async-signal-safe and neither allocates.
    unsafe {
        command.pre_exec(move || {
            if libc::prctl(libc::PR_SET_PDEATHSIG, libc::SIGKILL) != 0 {
                return Err(std::io::Error::last_os_error());
            }
            // The parent may have died before the request was in place.
            if libc::getppid() as u32 != parent {
                return Err(std::io::ErrorKind::Interrupted.into());
            }
            Ok(())
        });
    }
}

/// `PR_SET_PDEATHSIG` fires when the spawning *thread* ends, so every server is
/// started by one thread that lives as long as the process.
#[cfg(target_os = "linux")]
fn launch(command: Command) -> std::io::Result<Child> {
    use std::sync::OnceLock;
    use std::sync::mpsc::{Sender, channel};

    type Job = (Command, Sender<std::io::Result<Child>>);
    static LAUNCHER: OnceLock<Sender<Job>> = OnceLock::new();
    let gone = || std::io::Error::other("the launcher thread is gone");
    let jobs = LAUNCHER.get_or_init(|| {
        let (jobs, queue) = channel::<Job>();
        std::thread::spawn(move || {
            for (mut command, answer) in queue {
                die_with_parent(&mut command);
                let _ = answer.send(command.spawn());
            }
        });
        jobs
    });
    let (answer, child) = channel();
    jobs.send((command, answer)).map_err(|_| gone())?;
    child.recv().map_err(|_| gone())?
}

/// Elsewhere only a clean exit stops the server.
#[cfg(not(target_os = "linux"))]
fn launch(mut command: Command) -> std::io::Result<Child> {
    command.spawn()
}

#[derive(Default)]
struct Slot {
    child: Option<Child>,
    closed: bool,
    /// The discovery file of the child's catalog.
    discovery: Option<PathBuf>,
}

/// Owns at most one server process. It is killed by [`Supervisor::stop`], by
/// [`Supervisor::shutdown`] and on drop; on Linux also by the kernel when this
/// process dies without running any of those.
#[derive(Default)]
pub struct Supervisor {
    slot: Mutex<Slot>,
}

/// Where `catalog webui` says how to reach it: `<db>.server.json`, holding
/// `{pid, port, token, started_at}`. `erpl-adt mcp --catalog-db <db>` reads it.
///
/// Resolved as the server resolves it (`CatalogServerFilePath`, `weakly_canonical`): a linked
/// catalog has its file next to the target.
pub fn discovery_file(db: &Path) -> PathBuf {
    let resolved = db.canonicalize().unwrap_or_else(|_| {
        match (
            db.parent().and_then(|p| p.canonicalize().ok()),
            db.file_name(),
        ) {
            (Some(parent), Some(name)) => parent.join(name),
            _ => db.to_path_buf(),
        }
    });
    let mut name = resolved.into_os_string();
    name.push(".server.json");
    name.into()
}

/// The pid and port that a discovery file names.
fn announced(file: &Path) -> Option<(u32, u16)> {
    let value: serde_json::Value = serde_json::from_slice(&std::fs::read(file).ok()?).ok()?;
    let pid = u32::try_from(value["pid"].as_u64()?).ok()?;
    let port = u16::try_from(value["port"].as_u64()?).ok()?;
    Some((pid, port))
}

/// Running, not merely waiting to be reaped.
#[cfg(target_os = "linux")]
fn server_is_gone(pid: u32, _port: u16) -> bool {
    std::fs::read_to_string(format!("/proc/{pid}/stat")).map_or(true, |stat| {
        stat.rsplit_once(')')
            .is_some_and(|(_, rest)| rest.trim_start().starts_with('Z'))
    })
}

/// Without a portable look at the pid: nothing answers on its port.
#[cfg(not(target_os = "linux"))]
fn server_is_gone(_pid: u32, port: u16) -> bool {
    !healthz(&format!("http://127.0.0.1:{port}"))
}

/// Kill the child. It cannot remove its discovery file when killed, so that is
/// done for it, if the file is still its own.
fn kill(slot: &mut Slot) {
    let Some(mut child) = slot.child.take() else {
        return;
    };
    let pid = child.id();
    let _ = child.kill();
    let _ = child.wait();
    if let Some(file) = slot.discovery.take()
        && announced(&file).is_some_and(|(of, _)| of == pid)
    {
        let _ = std::fs::remove_file(file);
    }
}

fn log_tail(log: &Path) -> String {
    let text = std::fs::read(log).unwrap_or_default();
    let tail = &text[text.len().saturating_sub(2000)..];
    String::from_utf8_lossy(tail).trim().to_owned()
}

impl Supervisor {
    fn slot(&self) -> MutexGuard<'_, Slot> {
        self.slot.lock().unwrap_or_else(PoisonError::into_inner)
    }

    /// Stop what is running, start a server on `db` and wait until it answers.
    /// The server's output goes to `log`. Callers must not start concurrently.
    pub fn start(
        &self,
        binary: &Path,
        db: &Path,
        log: &Path,
        timeout: Duration,
    ) -> Result<Endpoint, String> {
        let deadline = Instant::now() + timeout;
        let mut error = String::new();
        for _ in 0..START_ATTEMPTS {
            let port = free_port()?;
            let token = generate_token()?;
            self.spawn(binary, db, port, &token, log)?;
            let base_url = format!("http://127.0.0.1:{port}");
            match self.wait_until_healthy(&base_url, deadline) {
                Ok(()) => {
                    return Ok(Endpoint {
                        base_url,
                        token: Some(token),
                    });
                }
                Err(Some(exit)) => {
                    error = format!("catalog server stopped ({exit}): {}", log_tail(log))
                }
                Err(None) => {
                    self.stop();
                    return Err(format!(
                        "catalog server did not answer in time: {}",
                        log_tail(log)
                    ));
                }
            }
            if !error.contains(BIND_FAILURE) {
                break;
            }
        }
        Err(error)
    }

    fn spawn(
        &self,
        binary: &Path,
        db: &Path,
        port: u16,
        token: &str,
        log: &Path,
    ) -> Result<(), String> {
        if let Some(dir) = log.parent() {
            std::fs::create_dir_all(dir)
                .map_err(|e| format!("cannot create {}: {e}", dir.display()))?;
        }
        let out = File::create(log).map_err(|e| format!("cannot write {}: {e}", log.display()))?;
        let err = out
            .try_clone()
            .map_err(|e| format!("cannot write the log: {e}"))?;
        let mut slot = self.slot();
        if slot.closed {
            return Err("shutting down".to_owned());
        }
        kill(&mut slot);
        // Left by a server that was killed along with an earlier app.
        let discovery = discovery_file(db);
        if announced(&discovery).is_some_and(|(pid, port)| server_is_gone(pid, port)) {
            let _ = std::fs::remove_file(&discovery);
        }
        let mut command = server_command(binary, db, port, token);
        command.stdin(Stdio::null()).stdout(out).stderr(err);
        let child = launch(command).map_err(|e| format!("cannot run {}: {e}", binary.display()))?;
        slot.child = Some(child);
        slot.discovery = Some(discovery);
        Ok(())
    }

    /// `Err(Some(_))`: the process is gone. `Err(None)`: it never answered.
    ///
    /// An answer on the port alone does not prove it is ours: somebody else may have taken the port,
    /// and would be sent the token. The server writes its discovery file, with its pid, before it
    /// answers; only that of the child counts.
    fn wait_until_healthy(&self, base_url: &str, deadline: Instant) -> Result<(), Option<String>> {
        loop {
            let healthy = healthz(base_url);
            {
                let mut slot = self.slot();
                let Slot {
                    child: Some(child),
                    discovery,
                    ..
                } = &mut *slot
                else {
                    return Err(Some("killed".to_owned()));
                };
                match child.try_wait() {
                    Ok(None) => {
                        let ours = discovery
                            .as_deref()
                            .and_then(announced)
                            .is_some_and(|(pid, _)| pid == child.id());
                        if healthy && ours {
                            return Ok(());
                        }
                    }
                    Ok(Some(status)) => return Err(Some(status.to_string())),
                    Err(e) => return Err(Some(e.to_string())),
                }
            }
            if Instant::now() >= deadline {
                return Err(None);
            }
            std::thread::sleep(Duration::from_millis(50));
        }
    }

    pub fn is_running(&self) -> bool {
        self.slot()
            .child
            .as_mut()
            .is_some_and(|child| matches!(child.try_wait(), Ok(None)))
    }

    pub fn stop(&self) {
        kill(&mut self.slot());
    }

    /// Stop for good: nothing can be started afterwards, not even by a start
    /// that is already under way.
    pub fn shutdown(&self) {
        let mut slot = self.slot();
        slot.closed = true;
        kill(&mut slot);
    }
}

impl Drop for Supervisor {
    fn drop(&mut self) {
        self.shutdown();
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn touch(dir: &Path, name: &str) -> PathBuf {
        std::fs::create_dir_all(dir).unwrap();
        let file = dir.join(name);
        std::fs::write(&file, "").unwrap();
        #[cfg(unix)]
        {
            use std::os::unix::fs::PermissionsExt as _;
            std::fs::set_permissions(&file, std::fs::Permissions::from_mode(0o755)).unwrap();
        }
        file
    }

    #[test]
    fn binary_discovery_order_is_settings_env_sibling_path() {
        let tmp = tempfile::tempdir().unwrap();
        let name = if cfg!(windows) {
            "erpl-adt.exe"
        } else {
            "erpl-adt"
        };
        let settings = touch(&tmp.path().join("s"), name);
        let env_bin = touch(&tmp.path().join("e"), name);
        let sibling = touch(&tmp.path().join("x"), name);
        let on_path = touch(&tmp.path().join("p"), name);
        let mut sources = BinarySources {
            settings: Some(settings.clone()),
            env_bin: Some(env_bin.clone()),
            exe_dir: Some(tmp.path().join("x")),
            path_var: Some(
                std::env::join_paths([tmp.path().join("none"), tmp.path().join("p")]).unwrap(),
            ),
        };
        assert_eq!(find_binary(&sources), Some(settings.clone()));
        std::fs::remove_file(&settings).unwrap(); // a stale setting falls through
        assert_eq!(find_binary(&sources), Some(env_bin));
        sources.env_bin = None;
        assert_eq!(find_binary(&sources), Some(sibling.clone()));
        std::fs::remove_file(&sibling).unwrap();
        assert_eq!(find_binary(&sources), Some(on_path));
        sources.path_var = None;
        assert_eq!(find_binary(&sources), None);
    }

    #[test]
    fn the_token_is_in_the_environment_and_not_in_argv() {
        let command = server_command(
            Path::new("/opt/erpl-adt"),
            Path::new("/data/c.duckdb"),
            4242,
            "s3cret",
        );
        let args: Vec<_> = command
            .get_args()
            .map(|a| a.to_string_lossy().into_owned())
            .collect();
        assert_eq!(
            args,
            [
                "catalog",
                "webui",
                "/data/c.duckdb",
                "--host",
                "127.0.0.1",
                "--port",
                "4242",
                "--auth-token-env",
                TOKEN_ENV
            ]
        );
        assert!(args.iter().all(|a| !a.contains("s3cret")));
        let envs: std::collections::HashMap<_, _> = command.get_envs().collect();
        assert_eq!(
            envs[TOKEN_ENV.as_ref() as &std::ffi::OsStr],
            Some("s3cret".as_ref())
        );
        // erpl-adt prefers these over --auth-token-env; they would replace our token.
        for name in ["ERPL_ADT_AUTH_TOKEN", "SAP_AUTH_TOKEN"] {
            assert_eq!(
                envs[name.as_ref() as &std::ffi::OsStr],
                None,
                "{name} must be removed"
            );
        }
    }

    #[test]
    fn tokens_are_32_random_bytes_in_hex() {
        let a = generate_token().unwrap();
        assert_eq!(a.len(), 64);
        assert!(a.chars().all(|c| c.is_ascii_hexdigit()));
        assert_ne!(a, generate_token().unwrap());
    }

    #[cfg(unix)]
    fn script(dir: &Path, body: &str) -> PathBuf {
        let file = touch(dir, "erpl-adt");
        std::fs::write(&file, format!("#!/bin/sh\n{body}\n")).unwrap();
        file
    }

    #[cfg(unix)]
    #[test]
    fn a_server_that_exits_reports_its_output() {
        let tmp = tempfile::tempdir().unwrap();
        let binary = script(tmp.path(), "echo 'Error: cannot open catalog' >&2; exit 3");
        let supervisor = Supervisor::default();
        let error = supervisor
            .start(
                &binary,
                Path::new("c.duckdb"),
                &tmp.path().join("server.log"),
                Duration::from_secs(5),
            )
            .err()
            .unwrap();
        assert!(error.contains("cannot open catalog"), "{error}");
        assert!(!supervisor.is_running());
    }

    #[cfg(unix)]
    #[test]
    fn shutdown_kills_a_starting_server_and_refuses_later_starts() {
        let tmp = tempfile::tempdir().unwrap();
        let pid_file = tmp.path().join("pid");
        let binary = script(
            tmp.path(),
            &format!("echo $$ > {}; exec sleep 60", pid_file.display()),
        );
        let log = tmp.path().join("server.log");
        let supervisor = std::sync::Arc::new(Supervisor::default());
        let starting = {
            let (supervisor, binary, log) = (supervisor.clone(), binary.clone(), log.clone());
            std::thread::spawn(move || {
                supervisor
                    .start(&binary, Path::new("c"), &log, Duration::from_secs(30))
                    .is_err()
            })
        };
        let began = std::time::Instant::now();
        while std::fs::read_to_string(&pid_file).map_or(true, |s| !s.ends_with('\n')) {
            assert!(
                began.elapsed() < Duration::from_secs(5),
                "server never started"
            );
            std::thread::sleep(Duration::from_millis(10));
        }
        let pid = std::fs::read_to_string(&pid_file)
            .unwrap()
            .trim()
            .to_owned();
        supervisor.shutdown();
        assert!(starting.join().unwrap());
        assert!(!Path::new(&format!("/proc/{pid}")).exists() || cfg!(not(target_os = "linux")));
        assert!(
            supervisor
                .start(&binary, Path::new("c"), &log, Duration::from_secs(1))
                .is_err()
        );
    }

    /// The server dies with the process, not with the thread that happened to
    /// start it: the app starts servers on short-lived threads.
    #[cfg(unix)]
    #[test]
    fn a_server_survives_the_thread_that_started_it() {
        let tmp = tempfile::tempdir().unwrap();
        let binary = script(tmp.path(), "exec sleep 60");
        let supervisor = std::sync::Arc::new(Supervisor::default());
        let spawner = supervisor.clone();
        let log = tmp.path().join("server.log");
        std::thread::spawn(move || spawner.spawn(&binary, Path::new("c"), 1, "t", &log))
            .join()
            .unwrap()
            .unwrap();
        std::thread::sleep(Duration::from_millis(200));
        assert!(supervisor.is_running());
        supervisor.shutdown();
        assert!(!supervisor.is_running());
    }

    /// A server that announces itself as `catalog webui` does: `<db>.server.json` with its pid.
    #[cfg(unix)]
    fn announcing(dir: &Path) -> PathBuf {
        script(
            dir,
            r#"printf '{"pid":%s,"port":1,"token":"t","started_at":"now"}\n' $$ > "$3.server.json"; exec sleep 60"#,
        )
    }

    #[cfg(unix)]
    fn announced(file: &Path) -> u64 {
        let began = Instant::now();
        loop {
            let text = std::fs::read_to_string(file).unwrap_or_default();
            if text.ends_with('\n') {
                return serde_json::from_str::<serde_json::Value>(&text).unwrap()["pid"]
                    .as_u64()
                    .unwrap();
            }
            assert!(
                began.elapsed() < Duration::from_secs(5),
                "no discovery file"
            );
            std::thread::sleep(Duration::from_millis(10));
        }
    }

    /// The server is killed with SIGKILL, so it cannot remove its file itself.
    #[cfg(unix)]
    #[test]
    fn stopping_removes_the_discovery_file_of_the_server() {
        let tmp = tempfile::tempdir().unwrap();
        let binary = announcing(tmp.path());
        let db = tmp.path().join("c.duckdb");
        let file = tmp.path().join("c.duckdb.server.json");
        let log = tmp.path().join("server.log");
        let supervisor = Supervisor::default();
        for by_hand_first in [false, true] {
            supervisor.spawn(&binary, &db, 1, "t", &log).unwrap();
            let pid = announced(&file);
            if by_hand_first {
                Command::new("kill")
                    .args(["-9", &pid.to_string()])
                    .status()
                    .unwrap();
            }
            supervisor.stop();
            assert!(!file.exists(), "killed by hand first: {by_hand_first}");
        }
    }

    /// Left behind by a killed app: gone before the next server starts. A live
    /// server's file is somebody else's and stays.
    #[cfg(target_os = "linux")]
    #[test]
    fn only_a_stale_discovery_file_is_removed() {
        let tmp = tempfile::tempdir().unwrap();
        let binary = script(tmp.path(), "exec sleep 60");
        let db = tmp.path().join("c.duckdb");
        let file = tmp.path().join("c.duckdb.server.json");
        let log = tmp.path().join("server.log");
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let live_port = listener.local_addr().unwrap().port();
        let mut gone = Command::new("true").spawn().unwrap();
        let dead_pid = gone.id();
        gone.wait().unwrap();
        for (pid, port, stays) in [
            (dead_pid, free_port().unwrap(), false),
            (std::process::id(), live_port, true),
        ] {
            let text = format!(r#"{{"pid":{pid},"port":{port},"token":"t","started_at":"now"}}"#);
            std::fs::write(&file, &text).unwrap();
            let supervisor = Supervisor::default();
            supervisor.spawn(&binary, &db, 1, "t", &log).unwrap();
            assert_eq!(file.exists(), stays, "after the start, pid {pid}");
            supervisor.stop();
            assert_eq!(file.exists(), stays, "after the stop, pid {pid}");
        }
    }

    /// A server that answers /healthz on the port it is given, and announces `pid` (a shell word).
    #[cfg(unix)]
    fn serving(pid: &str) -> String {
        format!(
            r#"port=$7; db=$3
exec python3 -c '
import http.server, os, sys
class H(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        self.send_response(200); self.end_headers()
    def log_message(self, *a): pass
server = http.server.HTTPServer(("127.0.0.1", int(sys.argv[1])), H)
pid = int(sys.argv[3]) or os.getpid()
open(sys.argv[2] + ".server.json", "w").write("{{\"pid\": %d, \"port\": %s, \"token\": \"t\"}}\n" % (pid, sys.argv[1]))
server.serve_forever()
' "$port" "$db" {pid}"#
        )
    }

    /// The words the server prints for a taken port are a contract between the two programs.
    #[test]
    fn the_server_still_says_what_a_lost_port_is_recognised_by() {
        let server = include_str!("../../../src/mcp/catalog_server.cpp");
        assert!(
            server.contains(&format!("\"{BIND_FAILURE} \"")),
            "{BIND_FAILURE}"
        );
    }

    #[cfg(unix)]
    #[test]
    fn a_lost_port_race_is_tried_again() {
        let tmp = tempfile::tempdir().unwrap();
        let once = tmp.path().join("once");
        let body = format!(
            "if [ ! -e {once} ]; then touch {once}\n\
             echo 'Error: Cannot listen on 127.0.0.1:'\"$7\"': the port is in use' >&2; exit 4; fi\n{}",
            serving("0"),
            once = once.display()
        );
        let binary = script(tmp.path(), &body);
        let supervisor = Supervisor::default();
        let db = tmp.path().join("c.duckdb");
        let log = tmp.path().join("server.log");
        let endpoint = supervisor.start(&binary, &db, &log, Duration::from_secs(10));
        assert!(endpoint.is_ok(), "{:?}", endpoint.err());
        assert!(once.exists());
    }

    /// Something else answering on the port must not be handed the token.
    #[cfg(unix)]
    #[test]
    fn an_answer_counts_only_from_the_process_that_was_started() {
        let tmp = tempfile::tempdir().unwrap();
        // Answers, but the discovery file names somebody else.
        let binary = script(tmp.path(), &serving("1"));
        let supervisor = Supervisor::default();
        let db = tmp.path().join("c.duckdb");
        let log = tmp.path().join("server.log");
        let error = supervisor
            .start(&binary, &db, &log, Duration::from_secs(2))
            .err()
            .expect("a foreign answer was accepted");
        assert!(error.contains("did not answer"), "{error}");
        assert!(!supervisor.is_running());
    }

    /// `catalog webui` writes its file next to what the catalog's name leads to.
    #[cfg(unix)]
    #[test]
    fn the_discovery_file_of_a_linked_catalog_is_next_to_the_target() {
        let tmp = tempfile::tempdir().unwrap();
        let data = tmp.path().canonicalize().unwrap().join("data");
        std::fs::create_dir(&data).unwrap();
        std::fs::write(data.join("c.duckdb"), "").unwrap();
        let link = tmp.path().join("link.duckdb");
        std::os::unix::fs::symlink(data.join("c.duckdb"), &link).unwrap();
        assert_eq!(discovery_file(&link), data.join("c.duckdb.server.json"));
        // Not there yet: resolved as far as it exists.
        let dir = tmp.path().join("linked-dir");
        std::os::unix::fs::symlink(&data, &dir).unwrap();
        assert_eq!(
            discovery_file(&dir.join("new.duckdb")),
            data.join("new.duckdb.server.json")
        );
    }
}
