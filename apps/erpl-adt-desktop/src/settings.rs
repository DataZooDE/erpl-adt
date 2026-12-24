//! Settings in the OS config directory, and the Claude Desktop snippet.

use std::io::Write as _;
use std::path::{Path, PathBuf};

use serde::{Deserialize, Serialize};
use serde_json::{Value, json};

/// A running server to use instead of starting one.
#[derive(Clone, PartialEq, Eq, Serialize, Deserialize)]
pub struct Attach {
    pub url: String,
    #[serde(default)]
    pub token: Option<String>,
}

#[derive(Clone, Default, PartialEq, Eq, Serialize, Deserialize)]
pub struct Settings {
    /// The catalog opened last.
    #[serde(default)]
    pub catalog_path: Option<PathBuf>,
    /// The `erpl-adt` to run, if not the one found by itself.
    #[serde(default)]
    pub binary_path: Option<PathBuf>,
    #[serde(default)]
    pub attach: Option<Attach>,
}

impl Settings {
    /// A missing file is the default; an unreadable one is an error, so that
    /// it is not overwritten by accident.
    pub fn load(file: &Path) -> Result<Self, String> {
        match std::fs::read(file) {
            Ok(bytes) => serde_json::from_slice(&bytes)
                .map_err(|e| format!("{} is not valid settings: {e}", file.display())),
            Err(e) if e.kind() == std::io::ErrorKind::NotFound => Ok(Self::default()),
            Err(e) => Err(format!("cannot read {}: {e}", file.display())),
        }
    }

    /// Written with owner-only access, because attach mode keeps a token here.
    pub fn save(&self, file: &Path) -> Result<(), String> {
        let fail = |e: std::io::Error| format!("cannot save {}: {e}", file.display());
        if let Some(dir) = file.parent() {
            std::fs::create_dir_all(dir).map_err(fail)?;
        }
        let temp = file.with_extension("tmp");
        let _ = std::fs::remove_file(&temp);
        let mut options = std::fs::OpenOptions::new();
        options.write(true).create_new(true);
        #[cfg(unix)]
        {
            use std::os::unix::fs::OpenOptionsExt as _;
            options.mode(0o600);
        }
        let mut out = options.open(&temp).map_err(fail)?;
        let text =
            serde_json::to_vec_pretty(self).map_err(|e| format!("cannot save settings: {e}"))?;
        out.write_all(&text).map_err(fail)?;
        drop(out);
        std::fs::rename(&temp, file).map_err(fail)
    }
}

/// The absolute path of an existing `*.duckdb` file.
pub fn catalog_file(path: &Path) -> Result<PathBuf, String> {
    let is_duckdb = path
        .extension()
        .is_some_and(|ext| ext.eq_ignore_ascii_case("duckdb"));
    if !is_duckdb || !path.is_file() {
        return Err(format!("{} is not a .duckdb catalog file", path.display()));
    }
    std::path::absolute(path).map_err(|e| format!("cannot resolve {}: {e}", path.display()))
}

/// The server's name in the config, `erpl-adt-<file name of the catalog>`, so
/// that the snippets of two catalogs can live next to each other.
fn server_name(db: &Path) -> String {
    let stem = db.file_stem().unwrap_or_default().to_string_lossy();
    let words = stem
        .split(|c: char| !(c.is_ascii_alphanumeric() || c == '_'))
        .filter(|word| !word.is_empty());
    std::iter::once("erpl-adt")
        .chain(words)
        .collect::<Vec<_>>()
        .join("-")
}

/// What goes into Claude Desktop's config to serve `db` over stdio MCP. Only the
/// catalog tools: none of the SAP tools, so nothing Claude can write to SAP with.
pub fn claude_config(binary: &Path, db: &Path) -> Value {
    let server = json!({
        "command": binary.to_string_lossy(),
        "args": ["mcp", "--catalog-db", db.to_string_lossy(), "--tools", "catalog"],
    });
    json!({"mcpServers": {server_name(db): server}})
}

#[cfg(test)]
mod tests {
    use serde_json::json;

    use super::*;

    #[test]
    fn settings_round_trip_privately_and_a_missing_file_is_empty() {
        let tmp = tempfile::tempdir().unwrap();
        let file = tmp.path().join("sub/settings.json");
        assert!(Settings::load(&file).unwrap() == Settings::default());
        let settings = Settings {
            catalog_path: Some("/data/c.duckdb".into()),
            binary_path: None,
            attach: Some(Attach {
                url: "https://h".into(),
                token: Some("t".into()),
            }),
        };
        settings.save(&file).unwrap();
        assert!(Settings::load(&file).unwrap() == settings);
        #[cfg(unix)]
        {
            use std::os::unix::fs::PermissionsExt as _;
            assert_eq!(
                std::fs::metadata(&file).unwrap().permissions().mode() & 0o777,
                0o600
            );
        }
        std::fs::write(&file, "{ broken").unwrap();
        assert!(Settings::load(&file).is_err());
    }

    #[test]
    fn a_catalog_is_an_existing_duckdb_file() {
        let tmp = tempfile::tempdir().unwrap();
        let db = tmp.path().join("c.DuckDB");
        std::fs::write(&db, "").unwrap();
        std::fs::write(tmp.path().join("c.txt"), "").unwrap();
        assert!(catalog_file(&db).unwrap().is_absolute());
        assert!(catalog_file(&tmp.path().join("c.txt")).is_err());
        assert!(catalog_file(&tmp.path().join("missing.duckdb")).is_err());
    }

    #[test]
    fn claude_config_starts_stdio_mcp_on_the_open_catalog_and_names_it() {
        assert_eq!(
            claude_config(
                Path::new("/opt/erpl-adt"),
                Path::new("/data/Sales Q4.duckdb")
            ),
            json!({"mcpServers": {"erpl-adt-Sales-Q4": {
                "command": "/opt/erpl-adt",
                "args": ["mcp", "--catalog-db", "/data/Sales Q4.duckdb", "--tools", "catalog"],
            }}})
        );
        // Nothing usable in the file name: still a server name.
        let config = claude_config(Path::new("e"), Path::new("/data/ .duckdb"));
        assert!(config["mcpServers"]["erpl-adt"].is_object(), "{config}");
    }
}
