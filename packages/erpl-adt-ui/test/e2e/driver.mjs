// Browser driver of the DoD harness (scripts/ci/ui_dod/browser.py): one JSON
// request on stdin, one JSON answer on stdout. With --session, one request per
// line, all of them in one browser and one page; a request without a url goes on
// where the last one stopped.
import { createInterface } from "node:readline";
import { chromium } from "playwright-core";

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

// What shows where the keyboard is: the element that has the focus and its ring.
function focused() {
  let at = document.activeElement;
  while (at?.shadowRoot?.activeElement) at = at.shadowRoot.activeElement;
  if (!at || at === document.body) return null;
  const style = getComputedStyle(at);
  const ringed = [at, at.closest("label")].filter(Boolean).find((element) => {
    const s = getComputedStyle(element);
    return s.outlineStyle !== "none" && parseFloat(s.outlineWidth) >= 2;
  });
  const ring = ringed && getComputedStyle(ringed);
  // An inset ring in the colour of the element's own fill cannot be seen.
  const hidden = ring && parseFloat(ring.outlineOffset) < 0 && ring.outlineColor === ring.backgroundColor;
  const stroked = at instanceof SVGElement && parseFloat(style.strokeWidth) >= 4;
  const name = at.getAttribute("aria-label") || at.textContent.replace(/\s+/g, " ").trim()
    || at.getAttribute("name") || at.getAttribute("type") || "";
  return {
    what: `${at.localName} ${name}`.trim().slice(0, 60),
    keyboard: at.matches(":focus-visible"),
    ring: Boolean(stroked || (ringed && !hidden)),
  };
}

// Presses Tab until the focus comes round again, and says what each stop looked like.
async function tabThrough(page, limit) {
  const stops = [];
  for (let i = 0; i < limit; i++) {
    await page.keyboard.press("Tab");
    const stop = await page.evaluate(focused);
    if (!stop) break;
    stops.push(stop);
  }
  return stops;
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
        // The events of a command are status changes.
        for (const payload of events) {
          listeners.forEach(([name, listener]) => name === "erpl-adt://status-changed" && listener({ payload }));
        }
        return result;
      },
      async listen(name, listener) {
        const entry = [name, listener];
        listeners.push(entry);
        return () => listeners.splice(listeners.indexOf(entry), 1);
      },
    };
  });
  return calls;
}

const browser = await chromium.launch({
  executablePath: process.env.CHROMIUM_PATH || "/usr/bin/chromium",
});
let page;
let errors = [];
// What the page asked for, and what it asked its mock desktop host.
let requests = [];
let calls = [];

async function open(request) {
  const [width, height] = request.viewport;
  if (!page) {
    page = await browser.newPage({
      viewport: { width, height }, deviceScaleFactor: 1,
      timezoneId: request.timezone ?? "UTC",
    });
    page.on("pageerror", (error) => errors.push(String(error)));
    page.on("console", (message) => {
      if (message.type() === "error") errors.push(message.text());
    });
    page.on("request", (sent) => requests.push(sent.url()));
    if (request.tauri) calls = await mockTauri(page, request.tauri);
  }
  await page.setViewportSize({ width, height });
  await page.emulateMedia({ colorScheme: request.colorScheme ?? "light" });
  if (request.url) await page.goto(request.url, { waitUntil: "networkidle", timeout: TIMEOUT });
}

async function handle(request) {
  const [width, height] = request.viewport;
  await open(request);
  const ready = () => settle(page);
  await ready();
  let stops;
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
    else if (action.drag !== undefined) {
      // Real pointer events, from the middle of the element.
      const box = await page.locator(action.drag).first().boundingBox();
      const [x, y] = [box.x + box.width / 2, box.y + box.height / 2];
      await page.mouse.move(x, y);
      await page.mouse.down();
      await page.mouse.move(x + action.by[0], y + action.by[1], { steps: 8 });
      await page.mouse.up();
    }
    else if (action.dblclick !== undefined) await page.locator(action.dblclick).first().dblclick();
    else if (action.tap !== undefined) await page.locator(action.tap).first().click();
    else if (action.hover !== undefined) await page.locator(action.hover).first().hover();
    else if (action.focus !== undefined) await page.locator(action.focus).first().focus();
    else if (action.colorScheme !== undefined) await page.emulateMedia({ colorScheme: action.colorScheme });
    else if (action.tabThrough !== undefined) stops = await tabThrough(page, action.tabThrough);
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
        attributes.push(name === "rect"
          ? await element.evaluate((node) => node.getBoundingClientRect().toJSON())
          : name.startsWith("style:")
          ? await element.evaluate((node, property) => getComputedStyle(node)[property], name.slice(6))
          : await element.getAttribute(name));
      }
    }
  }
  const active = await page.evaluate(focused);
  const backgrounds = [];
  for (const frame of page.frames()) {
    const body = await frame.$("body");
    if (body) backgrounds.push(await body.evaluate((node) => getComputedStyle(node).backgroundColor));
  }
  const violations = await page.evaluate(() => window.__cspViolations ?? []);
  const seen = { errors, requests };
  errors = [];
  requests = [];
  return {
    texts: answer, attributes, url: page.url(), ...seen, calls, violations,
    focused: active, stops, backgrounds,
  };
}

try {
  if (process.argv.includes("--session")) {
    for await (const line of createInterface({ input: process.stdin })) {
      let answer;
      try {
        answer = await handle(JSON.parse(line));
      } catch (error) {
        answer = { failure: String(error?.message ?? error) };
      }
      process.stdout.write(`${JSON.stringify(answer)}\n`);
    }
  } else {
    const chunks = [];
    for await (const chunk of process.stdin) chunks.push(chunk);
    process.stdout.write(JSON.stringify(await handle(JSON.parse(Buffer.concat(chunks).toString()))));
  }
} finally {
  await browser.close();
}
