//! The desktop path against a real `erpl-adt` and a fixture catalog, compared with SQL.
//!
//! ERPL_ADT_BINARY=... ERPL_ADT_FIXTURE_DB=... cargo test -- --ignored

use std::path::PathBuf;
use std::process::Command;
use std::time::Duration;

use erpl_adt_desktop_lib::catalog_server::Supervisor;
use erpl_adt_desktop_lib::mcp_bridge::{Endpoint, catalog_summary, mcp_call};
use serde_json::json;

fn var(name: &str) -> PathBuf {
    std::env::var_os(name)
        .unwrap_or_else(|| panic!("set {name}"))
        .into()
}

#[test]
#[ignore = "needs ERPL_ADT_BINARY, ERPL_ADT_FIXTURE_DB and the duckdb CLI"]
fn fixture_round_trip() {
    let tmp = tempfile::tempdir().unwrap();
    let db = tmp.path().join("fixture.duckdb");
    std::fs::copy(var("ERPL_ADT_FIXTURE_DB"), &db).unwrap();
    let sql = Command::new("duckdb")
        .env_remove("AI_AGENT")
        .args(["-readonly", "-noheader", "-list"])
        .arg(&db)
        .args(["-c", "SELECT count(*), min(system_sid) FROM entities"])
        .output()
        .unwrap();
    let expected = String::from_utf8(sql.stdout).unwrap();
    let (count, sid) = expected
        .trim()
        .lines()
        .last()
        .unwrap()
        .split_once('|')
        .unwrap();

    let supervisor = Supervisor::default();
    let endpoint = supervisor
        .start(
            &var("ERPL_ADT_BINARY"),
            &db,
            &tmp.path().join("server.log"),
            Duration::from_secs(20),
        )
        .unwrap();
    let stats = mcp_call(
        &endpoint,
        "tools/call",
        json!({"name": "catalog_stats", "arguments": {}}),
    )
    .unwrap();
    assert_eq!(
        stats["structuredContent"]["entity_count"],
        count.parse::<u64>().unwrap()
    );
    let summary = catalog_summary(&endpoint).unwrap();
    assert_eq!(summary.object_count, count.parse::<u64>().unwrap());
    // The system id is only shown once the server reports it.
    assert!(
        summary
            .sid
            .as_deref()
            .is_none_or(|reported| reported == sid)
    );

    // The server really does require the token.
    let anonymous = Endpoint {
        base_url: endpoint.base_url.clone(),
        token: None,
    };
    assert!(
        mcp_call(&anonymous, "tools/list", json!({}))
            .unwrap_err()
            .contains("Unauthorized")
    );
    supervisor.stop();
    assert!(!supervisor.is_running());
}
