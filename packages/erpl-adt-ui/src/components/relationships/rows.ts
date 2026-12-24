// The table of each lens: what its rows say and where they lead.
import { html } from 'lit';

import type { CatalogEdgeRef, DriverTreeField } from '../../models';
import type { DividedRow } from '../shared/divided-table';
import { flowRank, type Neighbor, type Side } from '../shared/edges';
import { kindLabel } from '../shared/format';

export interface Table {
  header: string[];
  columns: number[];
  rows: DividedRow[];
}

type Open = (id: string) => void;

// Styled inline: a cell is rendered inside the table, out of reach of this element's styles.
const cell = (value: string, unsure: boolean, mono = false) =>
  unsure
    ? html`<span class="muted ${mono ? 'mono' : ''}" style="font-style:italic">${value}</span>`
    : html`<span class=${mono ? 'mono' : ''}>${value}</span>`;

function end(edge: CatalogEdgeRef, side: Side) {
  return side === 'from'
    ? { id: edge.fromId, name: edge.fromTechnicalName, type: edge.fromObjectType, label: edge.fromDisplayName }
    : { id: edge.toId, name: edge.toTechnicalName, type: edge.toObjectType, label: edge.toDisplayName };
}

/** An edge the server could not pin to one object in the catalog. */
const isUnsure = (edge: CatalogEdgeRef, side: Side) =>
  (edge.resolution !== '' && edge.resolution !== 'resolved') || end(edge, side).name === null;

/** A row about the `side` end of `edge`, with `last` as its own last column. */
function edgeRow(edge: CatalogEdgeRef, side: Side, unsure: boolean, last: string, open: Open): DividedRow {
  const other = end(edge, side);
  return {
    id: edge.id,
    cells: [
      cell(other.name ?? other.id, unsure, other.name !== null),
      cell(other.type ?? '', unsure),
      cell(other.name === null ? 'Not in the catalog' : (other.label ?? ''), unsure),
      cell(last, unsure),
    ],
    ...(other.name === null ? {} : { onClick: () => open(other.id) }),
  };
}

/** Used by and Depends on: one row per edge, the data flow first. */
export function edgeTable(neighbors: Neighbor[], open: Open): Table {
  return {
    header: ['Name', 'Type', 'Description', 'Relationship'],
    columns: [3, 1, 4, 2],
    rows: [...neighbors].sort((a, b) => flowRank(a.edge) - flowRank(b.edge)).map(({ edge, side }) => {
      const unsure = isUnsure(edge, side);
      const resolution = edge.resolution !== '' && edge.resolution !== 'resolved' ? ` · ${edge.resolution}` : '';
      return edgeRow(edge, side, unsure, `${kindLabel(edge.kind)}${resolution}`, open);
    }),
  };
}

/** Every object a chain reaches on its `side` end, once, at its nearest hop. */
function flowRows(chain: CatalogEdgeRef[], side: Side, hops: (depth: number) => string, open: Open): DividedRow[] {
  const id = (edge: CatalogEdgeRef) => end(edge, side).id;
  const nearest = new Map<string, CatalogEdgeRef>();
  const sure = new Set<string>();
  for (const edge of chain) {
    const seen = nearest.get(id(edge));
    if (!seen || (edge.depth ?? 0) < (seen.depth ?? 0)) nearest.set(id(edge), edge);
    if (!isUnsure(edge, side)) sure.add(id(edge));
  }
  return [...nearest.values()]
    .sort((a, b) => (a.depth ?? 0) - (b.depth ?? 0))
    .map((edge) => ({
      ...edgeRow(edge, side, !sure.has(id(edge)), hops(edge.depth ?? 0), open),
      id: `${side} ${id(edge)}`,
    }));
}

const flowTable = (rows: DividedRow[]): Table => ({
  header: ['Name', 'Type', 'Description', 'Hops'],
  columns: [3, 1, 4, 2],
  rows,
});

/** Downstream: every object the data flows into. */
export function downstreamTable(chain: CatalogEdgeRef[], open: Open): Table {
  return flowTable(flowRows(chain, 'to', String, open));
}

/** Lineage: what feeds the entity, then what it feeds. */
export function lineageTable(up: CatalogEdgeRef[], down: CatalogEdgeRef[], open: Open): Table {
  return flowTable([
    ...flowRows(up, 'from', (depth) => `${depth} up`, open),
    ...flowRows(down, 'to', (depth) => `${depth} down`, open),
  ]);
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
