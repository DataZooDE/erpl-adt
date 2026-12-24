// Builds the kit into three targets, each only if its entry exists:
//   src/web-entry.ts          -> dist/web/{index.html,erpl-adt-ui.js,erpl-adt-ui.css,favicon.svg}
//   src/desktop-entry.ts      -> dist/desktop/{erpl-adt-ui.js,erpl-adt-ui.css}
//   src/mcp-apps/<n>-app.ts   -> dist/mcp-apps/<n>.html (single file, CSS and JS inline)
// The outputs are committed, so they must be deterministic (no timestamps, no source maps) and
// must not fetch anything from elsewhere: the build fails otherwise.
import { existsSync, mkdirSync, readdirSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import * as esbuild from 'esbuild';

const PACKAGE_ROOT = dirname(fileURLToPath(import.meta.url));

// XML namespaces are identifiers, not addresses.
const NAMESPACES = new Set([
  'http://www.w3.org/2000/svg',
  'http://www.w3.org/1999/xlink',
  'http://www.w3.org/1999/xhtml',
  'http://www.w3.org/1998/Math/MathML',
]);

const FAVICON = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16">
<rect width="16" height="16" rx="4" fill="#0B5D56"/>
<path d="M4 5h8M4 8h8M4 11h5" stroke="#FFFFFF" stroke-width="1.5" stroke-linecap="round"/>
</svg>
`;

// The web UI loads its own files and talks to its own origin, as the desktop app's CSP says.
// style-src-attr: some templates size their cells inline.
const CSP = "default-src 'self'; img-src 'self' data:; style-src 'self'; style-src-attr 'unsafe-inline'; " +
  "script-src 'self'; connect-src 'self'; object-src 'none'; base-uri 'none'; form-action 'none'";

const WEB_INDEX = `<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta http-equiv="Content-Security-Policy" content="${CSP}">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>erpl-adt catalog</title>
<link rel="icon" href="/favicon.svg" type="image/svg+xml">
<link rel="stylesheet" href="/erpl-adt-ui.css">
</head>
<body>
<erpl-app-shell></erpl-app-shell>
<script type="module" src="/erpl-adt-ui.js"></script>
</body>
</html>
`;

const appHtml = (name, css, js) => `<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>erpl-adt ${name}</title>
<style>
${css}</style>
</head>
<body>
<div id="app"></div>
<script>${js.replace(/<\/script/gi, '<\\/script')}</script>
</body>
</html>
`;

/**
 * Throws if an output would load something it does not carry itself. A single-file output may
 * reference nothing; other HTML may only reference files of its own server by absolute path.
 */
export function assertSelfContained(name, text, { singleFile = false } = {}) {
  for (const [url] of text.matchAll(/\bhttps?:\/\/[^\s"'`<>()\\]+/g)) {
    if (!NAMESPACES.has(url)) throw new Error(`${name}: external URL ${url}`);
  }
  if (!name.endsWith('.html')) return;
  const local = (tag, attribute) => {
    const value = new RegExp(`\\s${attribute}\\s*=\\s*["']([^"']*)["']`, 'i').exec(tag)?.[1];
    return !singleFile && value !== undefined && /^\/(?!\/)/.test(value);
  };
  for (const [tag] of text.matchAll(/<link\b[^>]*>/gi)) {
    if (!local(tag, 'href')) throw new Error(`${name}: <link is not allowed here: ${tag}`);
  }
  for (const [tag] of text.matchAll(/<script\b[^>]*\ssrc\s*=[^>]*>/gi)) {
    if (!local(tag, 'src')) throw new Error(`${name}: <script src is not allowed here: ${tag}`);
  }
}

async function bundle(root, entry, format) {
  const result = await esbuild.build({
    absWorkingDir: root,
    entryPoints: [entry],
    bundle: true,
    platform: 'browser',
    format,
    target: 'es2022',
    minify: true,
    legalComments: 'none',
    charset: 'utf8',
    write: false,
    outfile: 'out.js',
    logLevel: 'silent',
  });
  return result.outputFiles[0].text;
}

/** Builds every target of the package at `root` and returns the files written. */
export async function build({ root = PACKAGE_ROOT } = {}) {
  const at = (...parts) => join(root, ...parts);
  const css = ['tokens.css', 'base.css']
    .map((file) => at('src', 'theme', file))
    .filter((file) => existsSync(file))
    .map((file) => readFileSync(file, 'utf8'))
    .join('');
  const outputs = new Map();

  if (existsSync(at('src/web-entry.ts'))) {
    outputs.set('dist/web/index.html', WEB_INDEX);
    outputs.set('dist/web/erpl-adt-ui.js', await bundle(root, 'src/web-entry.ts', 'esm'));
    outputs.set('dist/web/erpl-adt-ui.css', css);
    outputs.set('dist/web/favicon.svg', FAVICON);
  }
  if (existsSync(at('src/desktop-entry.ts'))) {
    outputs.set('dist/desktop/erpl-adt-ui.js', await bundle(root, 'src/desktop-entry.ts', 'esm'));
    outputs.set('dist/desktop/erpl-adt-ui.css', css);
  }
  const apps = existsSync(at('src/mcp-apps')) ? readdirSync(at('src/mcp-apps')).sort() : [];
  for (const file of apps) {
    const name = /^(.+)-app\.ts$/.exec(file)?.[1];
    if (!name) continue;
    const js = await bundle(root, `src/mcp-apps/${file}`, 'iife');
    outputs.set(`dist/mcp-apps/${name}.html`, appHtml(name, css, js));
  }

  // Check everything before touching dist, so a rejected build leaves the last good one.
  for (const [file, text] of outputs) {
    assertSelfContained(file, text, { singleFile: file.startsWith('dist/mcp-apps/') });
  }
  // Every target from empty: a file left from an earlier build would still be embedded.
  for (const dir of ['dist/web', 'dist/desktop', 'dist/mcp-apps']) rmSync(at(dir), { recursive: true, force: true });
  for (const [file, text] of outputs) {
    mkdirSync(dirname(at(file)), { recursive: true });
    writeFileSync(at(file), text, 'utf8');
  }
  return [...outputs.keys()];
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  for (const file of await build()) {
    console.log(`${file}: ${(readFileSync(join(PACKAGE_ROOT, file)).length / 1024).toFixed(1)} KiB`);
  }
}
