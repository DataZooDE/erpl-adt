// The formats and scopes of an export, and the `catalog build` call that reproduces one from SAP.
import { rows, string, type JsonObject } from '../../models/values';

export const FORMATS = [
  { key: 'json', title: 'JSON feed', badge: 'full feed', text: 'Entities, fields and edges as catalog.feed.v1.' },
  { key: 'csv', title: 'CSV', badge: 'table', text: 'One row per object, for a spreadsheet.' },
  { key: 'openmetadata', title: 'OpenMetadata', badge: 'tables', text: 'DDIC and CDS tables for an OpenMetadata ingest.' },
  { key: 'mermaid', title: 'Mermaid', badge: 'diagram', text: 'A flowchart of the entities and their edges, for docs.' },
] as const;

export type Format = (typeof FORMATS)[number]['key'];

/** A package or InfoArea of one SAP system, with what the catalog holds of it. */
export interface Scope {
  key: string;
  name: string;
  /** BW objects are scoped by InfoArea, everything else by package. */
  infoarea: boolean;
  /** Empty when the server does not name the system. */
  sid: string;
  domains: string[];
  count: number;
}

const order = (a: string, b: string) => (a < b ? -1 : a > b ? 1 : 0);

/** The scopes of catalog_search hits, in the order of their first domain, then name. */
export function scopesOf(hits: JsonObject[]): Scope[] {
  const scopes = new Map<string, Scope>();
  for (const hit of hits) {
    const name = string(hit.package_or_infoarea);
    if (!name) continue;
    const domain = string(hit.domain) ?? '';
    const infoarea = domain === 'BW';
    const sid = string(hit.system_sid) ?? '';
    const key = `${infoarea ? 'infoarea' : 'package'} ${sid} ${name}`;
    const scope = scopes.get(key) ?? { key, name, infoarea, sid, domains: [], count: 0 };
    if (!scope.domains.includes(domain)) scope.domains = [...scope.domains, domain].sort(order);
    scope.count += 1;
    scopes.set(key, scope);
  }
  return [...scopes.values()].sort(
    (a, b) => order(a.domains[0]!, b.domains[0]!) || order(a.name, b.name) || order(a.sid, b.sid),
  );
}

/** One page of catalog_search: its hits and where the next one starts. */
export function hitsPage(result: JsonObject): { hits: JsonObject[]; next: number | null } {
  const next = result.next_cursor;
  return { hits: rows(result.hits), next: result.has_more === true && typeof next === 'number' ? next : null };
}

// Package names such as $TMP would be expanded by the shell.
const word = (text: string) => (/^[\w./<>-]+$/.test(text) ? text : `'${text.replaceAll("'", "'\\''")}'`);

export function buildCommand(scope: Scope, sid: string, format: Format): string {
  const flag = scope.infoarea ? '--infoarea' : '--package';
  return `erpl-adt catalog build --sid ${word(sid || '<SID>')} ${flag} ${word(scope.name)} --format ${format}`;
}
