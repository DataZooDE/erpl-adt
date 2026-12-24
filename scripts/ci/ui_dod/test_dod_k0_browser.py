"""L3 plumbing: devserve, the chromium driver and the scripted MCP app host work.

Run with `make ui-dod-browser` (needs `npm ci` in packages/erpl-adt-ui and /usr/bin/chromium).
"""
import json
import urllib.parse

import browser
import devserve

# A minimal MCP app: handshake, wait for the tool result, call a tool itself, print both.
PROBE_APP = """<!doctype html>
<meta charset="utf-8">
<div id="pushed">waiting</div><div id="called">waiting</div>
<script>
const send = (message) => parent.postMessage({ jsonrpc: "2.0", ...message }, "*");
addEventListener("message", (event) => {
  const msg = event.data;
  if (msg.id === 1) {
    send({ method: "ui/notifications/initialized", params: {} });
    send({ id: 2, method: "tools/call", params: { name: "catalog_stats", arguments: {} } });
  } else if (msg.id === 2) {
    called.textContent = "called " + msg.result.structuredContent.entity_count;
  } else if (msg.method === "ui/notifications/tool-result") {
    pushed.textContent = "pushed " + msg.params.structuredContent.entity_count;
  }
});
send({ id: 1, method: "ui/initialize", params: { protocolVersion: "2025-11-21" } });
</script>
"""


@browser.browser_test
def test_devserve_shows_the_stub_shell(mcp):
    with devserve.serving(mcp.base_url) as url:
        # A client-side route is answered with the app.
        lines = browser.text(browser.app_url(url, "/entity/anything"),
                             actions=[{"wait": "erpl-adt catalog"}])
    assert "erpl-adt catalog" in lines


@browser.browser_test
def test_the_app_host_pushes_and_answers_tool_calls(sql, mcp, tmp_path):
    (tmp_path / "probe.html").write_text(PROBE_APP, encoding="utf-8")
    want = sql("stats")[0]["entity_count"]
    query = urllib.parse.urlencode({"app": "probe", "tool": "catalog_stats",
                                    "args": json.dumps({})})
    with devserve.serving(mcp.base_url, apps_dir=tmp_path) as url:
        lines = browser.text(f"{url}/e2e/host.html?{query}",
                             actions=[{"wait": f"pushed {want}"}, {"wait": f"called {want}"}])
    assert f"pushed {want}" in lines and f"called {want}" in lines
