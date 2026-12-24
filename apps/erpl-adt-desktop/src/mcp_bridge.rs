//! JSON-RPC to `/mcp`. The bearer token stays on this side of the IPC boundary.

use std::time::Duration;

use serde_json::{Value, json};
use ureq::Agent;
use ureq::http::Uri;

const CALL_TIMEOUT: Duration = Duration::from_secs(60);
/// A whole catalog takes the server far longer than one read.
const EXPORT_TIMEOUT: Duration = Duration::from_secs(300);
const HEALTH_TIMEOUT: Duration = Duration::from_secs(1);
const MAX_ANSWER_BYTES: u64 = 64 * 1024 * 1024;
/// The answer of an export holds its text twice.
const MAX_EXPORT_BYTES: u64 = 512 * 1024 * 1024;

/// Where the catalog server is, and the token it wants.
#[derive(Clone)]
pub struct Endpoint {
    pub base_url: String,
    pub token: Option<String>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Summary {
    pub object_count: u64,
    pub sid: Option<String>,
}

/// No proxy from the environment and no redirects: the bearer goes to the
/// server it was made for and nowhere else.
fn agent(timeout: Duration) -> Agent {
    Agent::config_builder()
        .proxy(None)
        .max_redirects(0)
        .max_redirects_will_error(false)
        .http_status_as_error(false)
        .timeout_global(Some(timeout))
        .build()
        .into()
}

/// One JSON-RPC call; the `result` object, or the error as text.
pub fn mcp_call(endpoint: &Endpoint, method: &str, params: Value) -> Result<Value, String> {
    let export = params["name"].as_str() == Some("catalog_export");
    let (timeout, most) = if export {
        (EXPORT_TIMEOUT, MAX_EXPORT_BYTES)
    } else {
        (CALL_TIMEOUT, MAX_ANSWER_BYTES)
    };
    let mut request = agent(timeout)
        .post(format!("{}/mcp", endpoint.base_url))
        .header("Content-Type", "application/json");
    if let Some(token) = &endpoint.token {
        request = request.header("Authorization", format!("Bearer {token}"));
    }
    let body = json!({"jsonrpc": "2.0", "id": 1, "method": method, "params": params});
    let mut response = request
        .send(body.to_string())
        .map_err(|e| format!("catalog server not reachable: {e}"))?;
    let status = response.status();
    let text = response
        .body_mut()
        .with_config()
        .limit(most)
        .read_to_string()
        .map_err(|e| format!("reading the answer failed: {e}"))?;
    // erpl-adt answers 401 and 404 with a JSON-RPC error body; say what it says.
    let mut answer: Value = serde_json::from_str(&text).unwrap_or(Value::Null);
    if let Some(error) = answer.get("error") {
        let message = error.get("message").and_then(Value::as_str);
        return Err(message.unwrap_or("unknown JSON-RPC error").to_owned());
    }
    match answer.get_mut("result") {
        Some(result) if status.is_success() => Ok(result.take()),
        _ => Err(format!(
            "unexpected answer from the catalog server (HTTP {status})"
        )),
    }
}

pub fn healthz(base_url: &str) -> bool {
    agent(HEALTH_TIMEOUT)
        .get(format!("{base_url}/healthz"))
        .call()
        .is_ok_and(|response| response.status().is_success())
}

/// A server somebody else runs. Plain HTTP only on loopback, so that the token
/// never crosses a network unencrypted.
pub fn attach_endpoint(url: &str, token: Option<&str>) -> Result<Endpoint, String> {
    let base_url = url.trim().trim_end_matches('/').to_owned();
    let uri: Uri = base_url
        .parse()
        .map_err(|_| "attach URL is not a URL".to_owned())?;
    let host = uri.host().ok_or("attach URL has no host")?;
    let loopback = matches!(host, "127.0.0.1" | "localhost" | "[::1]");
    match uri.scheme_str() {
        Some("https") => {}
        Some("http") if loopback => {}
        _ => return Err("attach URL must be https, or http on 127.0.0.1/localhost".to_owned()),
    }
    let token = token
        .map(str::trim)
        .filter(|t| !t.is_empty())
        .map(str::to_owned);
    Ok(Endpoint { base_url, token })
}

fn tool(endpoint: &Endpoint, name: &str, arguments: Value) -> Result<Value, String> {
    let params = json!({"name": name, "arguments": arguments});
    let mut result = mcp_call(endpoint, "tools/call", params)?;
    if result["isError"].as_bool() == Some(true) {
        let text = result["content"][0]["text"]
            .as_str()
            .unwrap_or("tool failed");
        return Err(text.to_owned());
    }
    Ok(result["structuredContent"].take())
}

/// What the tray shows: how many objects, of which system.
pub fn catalog_summary(endpoint: &Endpoint) -> Result<Summary, String> {
    let stats = tool(endpoint, "catalog_stats", json!({}))?;
    Ok(Summary {
        object_count: stats["entity_count"]
            .as_u64()
            .ok_or("catalog_stats has no entity_count")?,
        // erpl-adt does not report the system yet; shown once it does.
        sid: stats["system_sid"].as_str().map(str::to_owned),
    })
}

#[cfg(test)]
mod tests {
    use std::io::{BufRead, BufReader, Read, Write};
    use std::net::TcpListener;
    use std::thread::JoinHandle;

    use serde_json::json;

    use super::*;

    /// Answer one request with `response`; returns the request (head and body).
    fn stub(response: String) -> (String, JoinHandle<String>) {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let url = format!("http://{}", listener.local_addr().unwrap());
        listener.set_nonblocking(true).unwrap();
        let handle = std::thread::spawn(move || {
            let deadline = std::time::Instant::now() + std::time::Duration::from_secs(5);
            let stream = loop {
                match listener.accept() {
                    Ok((stream, _)) => break stream,
                    Err(_) if std::time::Instant::now() < deadline => {
                        std::thread::sleep(std::time::Duration::from_millis(5));
                    }
                    Err(e) => panic!("no request arrived: {e}"),
                }
            };
            stream.set_nonblocking(false).unwrap();
            let mut reader = BufReader::new(stream);
            let mut request = String::new();
            let mut length = 0;
            loop {
                let mut line = String::new();
                reader.read_line(&mut line).unwrap();
                request.push_str(&line);
                if let Some(v) = line.to_ascii_lowercase().strip_prefix("content-length:") {
                    length = v.trim().parse().unwrap();
                }
                if line == "\r\n" || line.is_empty() {
                    break;
                }
            }
            let mut body = vec![0; length];
            reader.read_exact(&mut body).unwrap();
            request.push_str(&String::from_utf8(body).unwrap());
            reader.get_mut().write_all(response.as_bytes()).unwrap();
            request
        });
        (url, handle)
    }

    fn http(status: &str, body: &str) -> String {
        format!(
            "HTTP/1.1 {status}\r\nContent-Type: application/json\r\nContent-Length: {}\r\nConnection: close\r\n\r\n{body}",
            body.len()
        )
    }

    fn endpoint(url: String) -> Endpoint {
        Endpoint {
            base_url: url,
            token: Some("s3cret".into()),
        }
    }

    #[test]
    fn mcp_call_sends_the_bearer_and_returns_the_result() {
        let (url, server) = stub(http(
            "200 OK",
            r#"{"jsonrpc":"2.0","id":1,"result":{"ok":true}}"#,
        ));
        let result = mcp_call(
            &endpoint(url),
            "tools/call",
            json!({"name": "catalog_stats"}),
        )
        .unwrap();
        assert_eq!(result, json!({"ok": true}));
        let request = server.join().unwrap();
        assert!(request.starts_with("POST /mcp HTTP/1.1"), "{request}");
        assert!(
            request
                .to_ascii_lowercase()
                .contains("authorization: bearer s3cret")
        );
        let body: Value = serde_json::from_str(request.split("\r\n\r\n").nth(1).unwrap()).unwrap();
        assert_eq!(body["jsonrpc"], "2.0");
        assert_eq!(body["method"], "tools/call");
        assert_eq!(body["params"]["name"], "catalog_stats");
    }

    #[test]
    fn mcp_call_reports_json_rpc_and_http_errors_without_the_token() {
        for (status, body, needle) in [
            (
                "200 OK",
                r#"{"jsonrpc":"2.0","id":1,"error":{"code":-32602,"message":"bad id"}}"#,
                "bad id",
            ),
            (
                "401 Unauthorized",
                r#"{"jsonrpc":"2.0","id":null,"error":{"code":-32600,"message":"Unauthorized: missing or invalid bearer token"}}"#,
                "Unauthorized",
            ),
            ("502 Bad Gateway", "nope", "502"),
        ] {
            let (url, server) = stub(http(status, body));
            let error = mcp_call(&endpoint(url), "tools/list", json!({})).unwrap_err();
            server.join().unwrap();
            assert!(error.contains(needle), "{error}");
            assert!(!error.contains("s3cret"), "{error}");
        }
    }

    #[test]
    fn mcp_call_does_not_follow_a_redirect_with_the_bearer() {
        let response = "HTTP/1.1 307 Temporary Redirect\r\nLocation: http://127.0.0.1:1/mcp\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
        let (url, server) = stub(response.into());
        let error = mcp_call(&endpoint(url), "tools/list", json!({})).unwrap_err();
        server.join().unwrap();
        assert!(error.contains("307"), "{error}");
    }

    #[test]
    fn attach_needs_https_unless_the_server_is_on_loopback() {
        for ok in [
            "http://127.0.0.1:8383",
            "http://localhost:8383/",
            "http://[::1]:8383",
            "https://catalog.example.org",
        ] {
            let endpoint = attach_endpoint(ok, Some("t")).unwrap();
            assert!(!endpoint.base_url.ends_with('/'));
        }
        for bad in [
            "http://catalog.example.org",
            "http://127.0.0.1.example.org",
            "http://localhost@catalog.example.org",
            "ftp://127.0.0.1",
            "not a url",
        ] {
            assert!(attach_endpoint(bad, Some("t")).is_err(), "{bad}");
        }
        assert_eq!(
            attach_endpoint("https://h", Some("  ")).unwrap().token,
            None
        );
    }

    #[test]
    fn summary_reads_the_structured_content() {
        for (content, sid) in [
            (r#"{"entity_count":50}"#, None),
            (
                r#"{"entity_count":50,"system_sid":"A4H"}"#,
                Some("A4H".to_owned()),
            ),
        ] {
            let body =
                format!(r#"{{"jsonrpc":"2.0","id":1,"result":{{"structuredContent":{content}}}}}"#);
            let (url, server) = stub(http("200 OK", &body));
            let summary = catalog_summary(&endpoint(url)).unwrap();
            assert!(server.join().unwrap().contains("catalog_stats"));
            assert_eq!(
                summary,
                Summary {
                    object_count: 50,
                    sid
                }
            );
        }
    }
}
