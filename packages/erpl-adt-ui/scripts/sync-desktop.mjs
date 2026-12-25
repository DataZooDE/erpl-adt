// Copies the built desktop bundle to where the Tauri app serves it from, and nothing besides.
import { copyFileSync, mkdirSync, readdirSync, rmSync } from 'node:fs';

const from = new URL('../dist/desktop/', import.meta.url);
const to = new URL('../../../apps/erpl-adt-desktop/ui/vendor/', import.meta.url);
// Read first: without a build there is nothing to replace the old files with.
const names = readdirSync(from);
rmSync(to, { recursive: true, force: true });
mkdirSync(to, { recursive: true });
for (const name of names) {
  copyFileSync(new URL(name, from), new URL(name, to));
  console.log(`synced ${name}`);
}
