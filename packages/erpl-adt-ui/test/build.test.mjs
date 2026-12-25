// @vitest-environment node
import { mkdtempSync, mkdirSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterEach, describe, expect, it } from 'vitest';

import { assertSelfContained, build } from '../build.mjs';

const roots = [];

/** A throw-away package root holding only the given files. */
function root(files) {
  const dir = mkdtempSync(join(tmpdir(), 'erpl-ui-build-'));
  roots.push(dir);
  for (const [name, text] of Object.entries(files)) {
    mkdirSync(join(dir, name, '..'), { recursive: true });
    writeFileSync(join(dir, name), text);
  }
  return dir;
}

afterEach(() => {
  for (const dir of roots.splice(0)) rmSync(dir, { recursive: true, force: true });
});

describe('build.mjs', () => {
  it('rejects a bundle that names an external URL', async () => {
    const dir = root({
      'src/web-entry.ts': "fetch('https://example.invalid/x.js');\n",
    });
    await expect(build({ root: dir })).rejects.toThrow(/external URL/);
  });

  it('rejects <link> and <script src> in a single-file app, and remote ones anywhere', () => {
    expect(() => assertSelfContained('a.html', '<link rel="x" href="/a.css">', { singleFile: true }))
      .toThrow(/<link/);
    expect(() => assertSelfContained('a.html', '<script src="/a.js"></script>', { singleFile: true }))
      .toThrow(/<script src/);
    expect(() => assertSelfContained('i.html', '<link rel="x" href="//cdn/a.css">'))
      .toThrow(/<link/);
    expect(() => assertSelfContained('i.html', '<script src="a.js"></script>'))
      .toThrow(/<script src/);
    expect(() => assertSelfContained('i.html', '<script type="module" src="/a.js"></script>'))
      .not.toThrow();
  });

  it('gives the web page a policy that lets it load only its own files', async () => {
    const dir = root({ 'src/web-entry.ts': 'console.log(1);\n' });
    await build({ root: dir });
    const html = readFileSync(join(dir, 'dist/web/index.html'), 'utf8');
    const policy = /http-equiv="Content-Security-Policy" content="([^"]*)"/.exec(html)?.[1];
    expect(policy).toContain("default-src 'self'");
    expect(policy).toContain("script-src 'self'");
    expect(policy).toContain("object-src 'none'");
    expect(policy).not.toContain('unsafe-eval');
  });

  it('lets an XML namespace through, which names but fetches nothing', () => {
    expect(() => assertSelfContained('f.svg', '<svg xmlns="http://www.w3.org/2000/svg"/>'))
      .not.toThrow();
  });

  it('writes each MCP app as one self-contained HTML file, and removes stale ones', async () => {
    const dir = root({
      'src/theme/tokens.css': ':root{--ink:#091D2E}\n',
      'src/mcp-apps/demo-app.ts': "document.body.textContent = '</script>';\n",
      'dist/mcp-apps/gone.html': '<!doctype html>\n',
    });
    await build({ root: dir });
    expect(readdirSync(join(dir, 'dist/mcp-apps')).sort()).toEqual(['demo.html']);
    const html = readFileSync(join(dir, 'dist/mcp-apps/demo.html'), 'utf8');
    expect(html).toContain('--ink:#091D2E');
    expect(html.match(/<\/script>/g)).toHaveLength(1);
  });

  it('is deterministic and builds a root without entries', async () => {
    const dir = root({ 'src/web-entry.ts': 'console.log(1);\n' });
    const read = () => readFileSync(join(dir, 'dist/web/erpl-adt-ui.js'), 'utf8');
    await build({ root: dir });
    const first = read();
    await build({ root: dir });
    expect(read()).toBe(first);
    await expect(build({ root: root({ 'src/index.ts': 'export {};\n' }) })).resolves.toEqual([]);
  });
});
