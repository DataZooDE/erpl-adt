// The formats and scopes of an export, and the `catalog build` call that reproduces one from SAP.
import { rows, string, type JsonObject } from '../../models/values';
import { order } from '../shared/order';

export const FORMATS = [
  { key: 'json', title: 'JSON feed', badge: 'full feed', text: 'Entities, fields and edges as catalog.feed.v1.' },
  { key: 'csv', title: 'CSV', badge: 'table', text: 'One row per object, for a spreadsheet.' },
  { key: 'openmetadata', title: 'OpenMetadata', badge: 'tables', text: 'DDIC and CDS tables for an OpenMetadata ingest.' },
  { key: 'mermaid', title: 'Mermaid', badge: 'diagram', text: 'A flowchart of the entities and their edges, for docs.' },
] as const;

export type Format = (typeof FORMATS)[number]['key'];

/** What an export can be limited to: a package or InfoArea, or nothing. */
export interface Scope {
  key: string;
  name: string;
  /** BW objects are scoped by InfoArea, everything else by package. */
  kind: 'infoarea' | 'package' | 'all';
  /** The system it is limited to; empty when it holds several, or the server names none. */
  sid: string;
  /** Every system its objects are from. */
  sids: string[];
  domains: string[];
  /** What an export of it holds. */
  count: number;
  /** How many of those are listed in it; the rest is what these need. */
  members: number;
}

const add = (list: string[], item: string) => (list.includes(item) ? list : [...list, item].sort(order));

/**
 * The scopes of catalog_search hits, in the order of their first domain, then name, and the whole
 * catalog after them. `bySystem`: the server can export one system's part of a name; without that
 * the same name of two systems is one scope. `totals`: catalog_stats' scope_totals, what an export of
 * a scope holds beyond the objects listed in it.
 */
export function scopesOf(hits: JsonObject[], bySystem: boolean, totals: JsonObject[] = []): Scope[] {
  const scopes = new Map<string, Scope>();
  const all: Scope = { key: 'all', name: 'Whole catalog', kind: 'all', sid: '', sids: [], domains: [], count: 0, members: 0 };
  // A hit stands for one object; a row of catalog_stats' scopes says for how many.
  const count = (scope: Scope, domain: string, sid: string, objects: number) => {
    scope.domains = add(scope.domains, domain);
    if (sid) scope.sids = add(scope.sids, sid);
    scope.sid = scope.sids.length === 1 ? scope.sids[0]! : '';
    scope.count += objects;
    scope.members += objects;
  };
  for (const hit of hits) {
    const domain = string(hit.domain) ?? '';
    const sid = string(hit.system_sid) ?? '';
    const objects = typeof hit.count === 'number' ? hit.count : 1;
    count(all, domain, sid, objects);
    const name = string(hit.package_or_infoarea);
    if (!name) continue;
    const kind = domain === 'BW' ? 'infoarea' : 'package';
    const key = `${kind} ${bySystem ? sid : ''} ${name}`;
    let scope = scopes.get(key);
    if (!scope) scopes.set(key, (scope = { key, name, kind, sid: '', sids: [], domains: [], count: 0, members: 0 }));
    count(scope, domain, sid, objects);
  }
  for (const total of totals) {
    const sid = bySystem ? (string(total.system_sid) ?? '') : '';
    const scope = scopes.get(`${string(total.kind)} ${sid} ${string(total.package_or_infoarea)}`);
    if (scope && typeof total.total === 'number' && typeof total.members === 'number') {
      scope.count += total.total - total.members;
    }
  }
  const named = [...scopes.values()].sort(
    (a, b) => order(a.domains[0]!, b.domains[0]!) || order(a.name, b.name) || order(a.sid, b.sid),
  );
  return all.count ? [...named, all] : named;
}

/** One page of catalog_search: its hits and where the next one starts. */
export function hitsPage(result: JsonObject): { hits: JsonObject[]; next: number | null } {
  const next = result.next_cursor;
  return { hits: rows(result.hits), next: result.has_more === true && typeof next === 'number' ? next : null };
}

// Package names such as $TMP would be expanded by the shell.
const word = (text: string) => (/^[\w./-]+$/.test(text) ? text : `'${text.replaceAll("'", "'\\''")}'`);

export function buildCommand(scope: Scope, sid: string, format: Format): string {
  const flag = scope.kind === 'infoarea' ? '--infoarea' : '--package';
  return `erpl-adt catalog build --sid ${word(sid || '<SID>')} ${flag} ${word(scope.name)} --format ${format}`;
}
