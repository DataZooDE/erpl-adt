// Loads recorded cases: <name>.payload.json answers the transport, <name>.expected.json holds what
// SQL says the screen must show.
import { readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

import { ReplayTransport, type ReplayPayload } from '../../src/transport/replay';

const FIXTURES = join(dirname(fileURLToPath(import.meta.url)), '..', 'fixtures');

/** A JSON file below test/fixtures, e.g. `legacy/hcpr.json`. */
export function fixture<T = Record<string, unknown>>(path: string): T {
  return JSON.parse(readFileSync(join(FIXTURES, path), 'utf8')) as T;
}

/** A transport that answers what the named cases recorded. */
export function replay(...names: string[]): ReplayTransport {
  return new ReplayTransport(names.map((name) => fixture<ReplayPayload>(`${name}.payload.json`)));
}

/** The SQL answers of a case. */
// eslint-disable-next-line @typescript-eslint/no-explicit-any
export function expected(name: string): any {
  return fixture(`${name}.expected.json`);
}
