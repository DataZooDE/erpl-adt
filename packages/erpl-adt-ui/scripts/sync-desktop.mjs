// Copies the built desktop bundle to where the Tauri app serves it from.
import { copyFileSync, mkdirSync, readdirSync } from 'node:fs';

const from = new URL('../dist/desktop/', import.meta.url);
const to = new URL('../../../apps/erpl-adt-desktop/ui/vendor/', import.meta.url);
mkdirSync(to, { recursive: true });
for (const name of readdirSync(from)) {
  copyFileSync(new URL(name, from), new URL(name, to));
  console.log(`synced ${name}`);
}
