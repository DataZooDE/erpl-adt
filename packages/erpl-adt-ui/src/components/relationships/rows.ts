// The table of each lens: what its rows say and where they lead.
import { html } from 'lit';

import type { CatalogEdgeRef, DriverTreeField } from '../../models';
import type { DividedRow } from '../shared/divided-table';
import type { Neighbor } from '../shared/edges';
import { byType, codeOf, kindsText, matches, nameOf, related, type Related } from '../shared/related';
import '../shared/type-badge';


export interface Table {
  header: string[];
  columns: number[];
  rows: DividedRow[];
}

type Open = (id: string) => void;

// Styled inline: a cell is rendered inside the table, out of reach of this element's styles.
const cell = (value: unknown, unsure: boolean, mono = false) =>
  unsure
    ? html`<span class="muted ${mono ? 'mono' : ''}" style="font-style:italic">${value}</span>`
    : html`<span class=${mono ? 'mono' : ''}>${value}</span>`;

/** What a lens of related objects shows, and what a filter narrows it by. */
export interface Listed {
  rows: Related[];
  /** The last column of a row. */
  last(row: Related): string;
  lastHeader: string;
}

/** Used by and Depends on: one row per object, with every relation it has. */
export const listedEdges = (neighbors: Neighbor[]): Listed =>
  ({ rows: related(neighbors), last: kindsText, lastHeader: 'Relationship' });

/** Every object a chain reaches on its `side` end, once, at its nearest hop. */
function reached(chain: CatalogEdgeRef[], side: 'from' | 'to', hops: (depth: number) => string) {
  const nearest = new Map<string, number>();
  for (const edge of chain) {
    const id = side === 'from' ? edge.fromId : edge.toId;
    nearest.set(id, Math.min(nearest.get(id) ?? Infinity, edge.depth ?? 0));
  }
  return related(chain.map((edge) => ({ edge, side }))).map((row) => ({ row, hops: hops(nearest.get(row.id)!) }));
}

function listedFlow(found: { row: Related; hops: string }[]): Listed {
  const hops = new Map(found.map(({ row, hops }) => [row, hops]));
  return { rows: [...hops.keys()], last: (row) => hops.get(row)!, lastHeader: 'Hops' };
}

/** Upstream and Downstream: every object the data comes from, or flows into. */
export const listedUpstream = (chain: CatalogEdgeRef[]): Listed => listedFlow(reached(chain, 'from', String));
export const listedDownstream = (chain: CatalogEdgeRef[]): Listed => listedFlow(reached(chain, 'to', String));

/** Lineage: what feeds the entity and what it feeds. */
export const listedLineage = (up: CatalogEdgeRef[], down: CatalogEdgeRef[]): Listed =>
  listedFlow([...reached(up, 'from', (d) => `${d} up`), ...reached(down, 'to', (d) => `${d} down`)]);

/** The table of a list, by type and name, narrowed to what was typed into the filter. */
export function relatedTable(listed: Listed, subtypes: Map<string, string>, needle: string, open: Open): Table {
  const rows = needle ? listed.rows.filter((row) => matches(row, subtypes, needle)) : listed.rows;
  return {
    header: ['Name', 'Type', 'Description', listed.lastHeader],
    columns: [3, 1, 4, 2],
    rows: byType(rows, subtypes).map((row) => {
      const description = row.name === null ? 'Not in the catalog'
        : nameOf(row) === row.name ? (row.title ?? '') : row.name;
      return {
        id: `${row.side} ${row.id}`,
        cells: [
          cell(nameOf(row), row.unsure, row.name !== null),
          cell(html`<erpl-type-badge code=${codeOf(row, subtypes)}></erpl-type-badge>`, row.unsure),
          cell(description, row.unsure),
          cell(listed.last(row), row.unsure),
        ],
        ...(row.name === null ? {} : { onClick: () => open(row.id) }),
      };
    }),
  };
}

/** Drivers: the formulas of the calculated fields. */
export function driverTable(fields: DriverTreeField[]): Table {
  return {
    header: ['Field', 'Formula'],
    columns: [1, 3],
    rows: fields.map((field) => ({
      id: field.name,
      cells: [cell(field.name, false, true), cell(field.formula, false, true)],
    })),
  };
}
