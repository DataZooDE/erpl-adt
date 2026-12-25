// The whole of a large export, fetched page by page: the server then holds one page at a time, and
// no single request runs into the time limit.
import { isObject, string, type JsonObject } from '../../models/values';

export const PAGE_OBJECTS = 1000;

export interface Exported {
  text: string;
  filename: string | null;
  mimeType: string | null;
  /** Objects in `text`, when the server says. */
  count?: number;
}

/** The documents of the pages (catalog feed or OpenMetadata) as one: their lists are appended. */
class JsonPages {
  private head?: JsonObject;
  private readonly lists = new Map<string, string[]>();
  private readonly warnings = new Set<string>();

  add(text: string): void {
    const page: unknown = JSON.parse(text);
    if (!isObject(page)) throw new Error('the server sent no JSON document');
    this.head ??= page;
    for (const [key, value] of Object.entries(page)) {
      if (!Array.isArray(value)) {
        if (!this.head[key]) this.head[key] = value;
        continue;
      }
      if (!(key in this.head)) this.head[key] = [];
      if (key === 'warnings') {
        value.forEach((w) => this.warnings.add(String(w)));
        continue;
      }
      const list = this.lists.get(key) ?? [];
      this.lists.set(key, list);
      // As text: the objects of the pages before need not stay in memory.
      if (value.length) list.push(JSON.stringify(value).slice(1, -1));
    }
  }

  text(): string {
    // One page without tables says so; together they may have some.
    const warnings = [...this.warnings].filter(
      (w) => !(w.startsWith('tables is empty') && this.lists.get('tables')?.length),
    );
    const parts = Object.entries(this.head ?? {}).map(([key, value]) => {
      const body =
        key === 'warnings' ? JSON.stringify(warnings)
        : Array.isArray(value) ? `[${(this.lists.get(key) ?? []).join(',')}]`
        : JSON.stringify(value);
      return `${JSON.stringify(key)}:${body}`;
    });
    return `{${parts.join(',')}}`;
  }
}

/** Calls catalog_export until it has the whole scope. */
export async function exportPages(
  call: (args: JsonObject) => Promise<JsonObject>,
  args: JsonObject,
  paged: boolean,
  progress: (done: number, total: number) => void,
): Promise<Exported> {
  const json = args.format === 'json' || args.format === 'openmetadata';
  const documents = new JsonPages();
  const texts: string[] = [];
  let offset = 0;
  let count: number | undefined;
  let first: JsonObject | undefined;
  for (;;) {
    const result = await call({ ...args, ...(paged && { limit: PAGE_OBJECTS }), ...(offset && { offset }) });
    first ??= result;
    const got = typeof result.entity_count === 'number' ? result.entity_count : undefined;
    if (got !== undefined) count = (count ?? 0) + got;
    const next = result.truncated === true && paged ? result.next_offset : undefined;
    const more = typeof next === 'number' && next > offset;
    if (result.truncated === true && !more) {
      throw new Error(`the server sent only ${count} of ${result.total_entities} objects; narrow the scope`);
    }
    const text = String(result.text ?? '');
    // One page is what the server wrote; only several have to be put together.
    if (!more && !offset) texts.push(text);
    else if (json) documents.add(text);
    // Every CSV page starts with the header line.
    else texts.push(offset ? text.slice(text.indexOf('\n') + 1) : text);
    if (!more) break;
    offset = next;
    progress(count ?? offset, Number(result.total_entities));
  }
  return {
    text: json && offset ? documents.text() : texts.join(''),
    filename: string(first.filename),
    mimeType: string(first.mime_type),
    count,
  };
}

