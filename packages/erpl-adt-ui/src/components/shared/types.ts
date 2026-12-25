// The object types of the catalog in words: the short code a badge shows, what it stands for, and
// which technical names say nothing to a reader.
import type { CatalogTransport } from '../../transport/types';

/** Types whose subtypes are what a reader means: REP, RKF, CKF; CHA, KYF. */
export const SUBTYPED: ReadonlySet<string> = new Set(['ELEM', 'IOBJ']);

export interface Term {
  code: string;
  meaning: string;
}

/** The glossary of the start page, in reading order. */
export const GLOSSARY: Term[] = [
  { code: 'ADSO', meaning: 'DataStore object (advanced): a BW table that stores data.' },
  { code: 'HCPR', meaning: 'CompositeProvider: a view that unions or joins other providers.' },
  { code: 'MPRO', meaning: 'MultiProvider: the older form of a CompositeProvider.' },
  { code: 'CUBE', meaning: 'InfoCube: an older, star-schema data store.' },
  { code: 'IOBJ', meaning: 'InfoObject: a characteristic or key figure that fields are built from.' },
  { code: 'IOBJ CHA', meaning: 'Characteristic: what data is broken down by, e.g. customer.' },
  { code: 'IOBJ KYF', meaning: 'Key figure: what is measured, e.g. revenue.' },
  { code: 'ELEM', meaning: 'Query element: a query or one of its reusable parts.' },
  { code: 'REP', meaning: 'Query (report) on a provider.' },
  { code: 'RKF', meaning: 'Restricted key figure: a key figure limited to some values.' },
  { code: 'CKF', meaning: 'Calculated key figure: a key figure computed by a formula.' },
  { code: 'RSDS', meaning: 'DataSource: data as it arrives from a source system.' },
  { code: 'TRFN', meaning: 'Transformation: the field mapping and rules of a load.' },
  { code: 'DTPA', meaning: 'Data transfer process: the job that moves data from a source to a target.' },
];

/** `REP` for a query, `IOBJ KYF` for a key figure, else the object type itself. */
export function typeCode(objectType: string, subtype: string | null | undefined): string {
  if (objectType === 'ELEM' && subtype) return subtype;
  if (objectType === 'IOBJ' && subtype) return `IOBJ ${subtype}`;
  return objectType;
}

export const typeMeaning = (code: string): string => GLOSSARY.find((t) => t.code === code)?.meaning ?? '';

/** Generated ids (`DTP_00O2T…`, transformation ids): long, without words, with digits. */
export function isOpaqueName(name: string): boolean {
  const id = name.replace(/^(DTP|TR)_/, '');
  return id.length >= 24 && /^[0-9A-Z]+$/.test(id) && /\d/.test(id);
}

/** What to call an entity: its technical name, or its description where the name is a generated id. */
export function entityLabel(technicalName: string, displayName: string | null | undefined) {
  const described = !!displayName && displayName !== technicalName;
  return described && isOpaqueName(technicalName)
    ? { title: displayName, detail: technicalName, mono: false }
    : { title: technicalName, detail: described ? displayName : '', mono: true };
}

const PAGE = 500;
const cache = new WeakMap<CatalogTransport, Map<string, Promise<Map<string, string>>>>();

/**
 * id -> subtype of every entity of a type. Edges name the type of their ends only, so a list that
 * wants REP/RKF/CKF reads them here, once per catalog. Never rejects.
 */
export function subtypesOf(transport: CatalogTransport, objectType: string): Promise<Map<string, string>> {
  let known = cache.get(transport);
  if (!known) {
    cache.set(transport, (known = new Map()));
    const stop = transport.onInvalidate?.(() => (cache.delete(transport), stop?.()));
  }
  let found = known.get(objectType);
  if (!found) {
    found = (async () => {
      const subtypes = new Map<string, string>();
      let cursor: number | undefined;
      do {
        const page = await transport.search('', { objectType, maxResults: PAGE, cursor });
        for (const { entity } of page.hits) {
          if (entity.objectSubtype) subtypes.set(entity.id, entity.objectSubtype);
        }
        cursor = page.hasMore ? (page.nextCursor ?? undefined) : undefined;
      } while (cursor !== undefined);
      return subtypes;
    })().catch(() => {
      // Not an answer: the next list asks again.
      known.delete(objectType);
      return new Map<string, string>();
    });
    known.set(objectType, found);
  }
  return found;
}
