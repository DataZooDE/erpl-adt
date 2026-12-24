// Browser driver of the DoD harness (scripts/ci/ui_dod/browser.py): one JSON
// request on stdin, one JSON answer on stdout.
import { chromium } from "playwright-core";

const chunks = [];
for await (const chunk of process.stdin) chunks.push(chunk);
const request = JSON.parse(Buffer.concat(chunks).toString());
const [width, height] = request.viewport;
const TIMEOUT = 45_000;

// The lines of text of an element's flat tree (shadow roots and slots). Block boxes end a line.
function collect(root) {
  const parts = [];
  const visit = (node) => {
    if (node.nodeType === Node.TEXT_NODE) {
      parts.push(node.textContent);
      return;
    }
    if (node.nodeType !== Node.ELEMENT_NODE || node.matches("script, style, template")) return;
    const style = getComputedStyle(node);
    if (style.display === "none" || style.visibility === "hidden") return;
    const block = !style.display.startsWith("inline") && style.display !== "contents";
    if (block) parts.push("\n");
    if (node.localName === "slot") {
      const assigned = node.assignedNodes({ flatten: true });
      (assigned.length ? assigned : node.childNodes).forEach(visit);
    } else if (node.localName === "input" || node.localName === "textarea" || node.localName === "select") {
      parts.push(node.value);
    } else {
      (node.shadowRoot ?? node).childNodes.forEach(visit);
    }
    if (block) parts.push("\n");
  };
  visit(root);
  return parts.join("").split("\n").map((line) => line.replace(/\s+/g, " "));
}

async function selected(page, selector) {
  const lines = [];
  for (const element of await page.locator(selector).elementHandles()) {
    lines.push(...(await element.evaluate(collect)));
  }
  return lines;
}

async function texts(page) {
  const all = [];
  for (const frame of page.frames()) {
    const body = await frame.$("body");
    if (body) all.push(...(await body.evaluate(collect)));
  }
  return all.map((t) => t.trim()).filter(Boolean);
}

async function waitFor(page, wanted) {
  const deadline = Date.now() + TIMEOUT;
  while (Date.now() < deadline) {
    if ((await texts(page)).some((t) => t.includes(wanted))) return;
    await page.waitForTimeout(200);
  }
  throw new Error(`"${wanted}" never showed; page says: ${JSON.stringify(await texts(page))}`);
}

// The first element that shows the text, in any frame; playwright's locators reach into shadow roots.
async function click(page, wanted, exact) {
  await waitFor(page, wanted);
  for (const frame of page.frames()) {
    const found = frame.getByText(wanted, { exact }).filter({ visible: true });
    if ((await found.count()) === 0) continue;
    await found.first().click();
    return;
  }
  throw new Error(`nothing to click shows "${wanted}"`);
}

// Until the text on the page stops changing.
async function settle(page) {
  const deadline = Date.now() + TIMEOUT;
  let last = "";
  let same = 0;
  while (Date.now() < deadline && same < 5) {
    await page.waitForTimeout(300);
    const now = JSON.stringify(await texts(page));
    same = now === last && now !== "[]" ? same + 1 : 0;
    last = now;
  }
}

// The desktop app's side of the page: a `__ERPL_MOCK_TAURI__` whose commands are answered here, in
// Node, so that the page itself never talks to a catalog server. `request.tauri` is
// {catalogs: {path: baseUrl}, open: path | null, pick: path | null}.
async function mockTauri(page, { catalogs, open = null, pick = null }) {
  const calls = [];
  let current = open;

  const rpc = async (method, params) => {
    const response = await fetch(`${catalogs[current]}/mcp`, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ jsonrpc: "2.0", id: 1, method, params }),
    });
    const answer = await response.json();
    if (answer.error) throw new Error(answer.error.message);
    return answer.result;
  };
  const status = async (state) => {
    const value = {
      state: state ?? (current ? "running" : "stopped"), mode: "spawn",
      catalog_path: current, catalog_name: current?.split("/").pop() ?? null,
      sid: null, object_count: null, error: null,
    };
    if (value.state === "running") {
      const stats = await rpc("tools/call", { name: "catalog_stats", arguments: {} });
      value.object_count = stats.structuredContent.entity_count;
    }
    return value;
  };

  await page.exposeFunction("__erplHost", async (command, args) => {
    calls.push(command);
    if (command === "mcp_call_cmd") return { result: await rpc(args.method, args.params) };
    if (command === "get_status_cmd") return { result: await status() };
    if (command === "pick_catalog_cmd") return { result: pick };
    if (command === "open_catalog_cmd") {
      current = args.path;
      const events = [await status("starting"), await status()];
      return { result: events[1], events };
    }
    if (command === "copy_claude_config_cmd") return { result: "{}" };
    throw new Error(`unknown command ${command}`);
  });
  await page.addInitScript(() => {
    const listeners = [];
    window.__cspViolations = [];
    document.addEventListener("securitypolicyviolation", (event) =>
      window.__cspViolations.push(`${event.violatedDirective} ${event.blockedURI}`));
    window.__ERPL_MOCK_TAURI__ = {
      async invoke(command, args) {
        const { result, events = [] } = await window.__erplHost(command, args ?? null);
        for (const payload of events) listeners.forEach((listener) => listener({ payload }));
        return result;
      },
      async listen(_name, listener) {
        listeners.push(listener);
        return () => listeners.splice(listeners.indexOf(listener), 1);
      },
    };
  });
  return calls;
}

const browser = await chromium.launch({
  executablePath: process.env.CHROMIUM_PATH || "/usr/bin/chromium",
});
try {
  const page = await browser.newPage({
    viewport: { width, height }, deviceScaleFactor: 1, colorScheme: request.colorScheme ?? "light",
  });
  const requests = [];
  page.on("request", (sent) => requests.push(sent.url()));
  const calls = request.tauri ? await mockTauri(page, request.tauri) : [];
  await page.goto(request.url, { waitUntil: "networkidle", timeout: TIMEOUT });
  const ready = () => settle(page);
  await ready();
  for (const action of request.actions) {
    if (action.wait !== undefined) await waitFor(page, action.wait);
    else if (action.click !== undefined) await click(page, action.click, action.exact ?? true);
    else if (action.type !== undefined) await page.keyboard.type(action.type, { delay: 20 });
    else if (action.route !== undefined) {
      // What the app's own links do; the desktop page has no address to type into.
      await page.evaluate((path) => {
        history.pushState(null, "", path);
        dispatchEvent(new PopStateEvent("popstate"));
      }, action.route);
    }
    else if (action.press !== undefined) await page.keyboard.press(action.press);
    else if (action.tap !== undefined) await page.locator(action.tap).first().click();
    else if (action.focus !== undefined) await page.locator(action.focus).first().focus();
    else if (action.colorScheme !== undefined) await page.emulateMedia({ colorScheme: action.colorScheme });
    else if (action.scroll !== undefined) {
      await page.mouse.move(width / 2, height / 2);
      await page.mouse.wheel(0, action.scroll);
    } else throw new Error(`unknown action ${JSON.stringify(action)}`);
    await ready();
  }
  if (request.screenshot) await page.screenshot({ path: request.screenshot });
  const answer = request.selector
    ? (await selected(page, request.selector)).map((t) => t.trim()).filter(Boolean)
    : await texts(page);
  const attributes = [];
  if (request.attribute) {
    const [selector, name] = request.attribute;
    for (const frame of page.frames()) {
      for (const element of await frame.locator(selector).elementHandles()) {
        attributes.push(await element.getAttribute(name));
      }
    }
  }
  const violations = await page.evaluate(() => window.__cspViolations ?? []);
  process.stdout.write(JSON.stringify(
    { texts: answer, attributes, url: page.url(), requests, calls, violations }));
} finally {
  await browser.close();
}
