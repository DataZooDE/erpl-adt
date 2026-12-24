//! The bundle's icon set: every listed file is there and is what its name says.

use std::path::Path;

#[test]
fn the_bundle_lists_a_complete_icon_set() {
    let root = Path::new(env!("CARGO_MANIFEST_DIR"));
    let conf: serde_json::Value =
        serde_json::from_slice(&std::fs::read(root.join("tauri.conf.json")).unwrap()).unwrap();
    let listed: Vec<&str> = conf["bundle"]["icon"]
        .as_array()
        .unwrap()
        .iter()
        .map(|v| v.as_str().unwrap())
        .collect();
    for (suffix, magic) in [
        (".png", &b"\x89PNG"[..]),
        (".ico", &b"\x00\x00\x01\x00"[..]),
        (".icns", &b"icns"[..]),
    ] {
        assert!(listed.iter().any(|f| f.ends_with(suffix)), "no {suffix}");
        for file in listed.iter().filter(|f| f.ends_with(suffix)) {
            let bytes = std::fs::read(root.join(file)).unwrap_or_else(|e| panic!("{file}: {e}"));
            assert!(bytes.starts_with(magic), "{file}");
        }
    }
}
