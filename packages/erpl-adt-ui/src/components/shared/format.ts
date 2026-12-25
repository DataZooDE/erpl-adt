// The server writes its times as `YYYY-MM-DD HH:MM:SS` in UTC, without saying so.
const SERVER_TIME = /^(\d{4}-\d\d-\d\d)[ T](\d\d:\d\d(?::\d\d(?:\.\d+)?)?)Z?$/;

export function serverTime(text: string | null | undefined): Date | null {
  const parts = SERVER_TIME.exec(text ?? '');
  if (!parts) return null;
  const date = new Date(`${parts[1]}T${parts[2]!.slice(0, 8)}Z`);
  return Number.isNaN(date.getTime()) ? null : date;
}

const two = (n: number) => String(n).padStart(2, '0');

/** The short name of the reader's time zone at that moment: CET, CEST, UTC, GMT-5. */
function zoneName(date: Date): string {
  const parts = new Intl.DateTimeFormat('en-GB', { timeZoneName: 'short' }).formatToParts(date);
  return parts.find((part) => part.type === 'timeZoneName')?.value ?? '';
}

/** `09:10 CET`: a server time on the reader's clock. Other text stays as it is. */
export function localClock(text: string | null | undefined): string {
  const date = serverTime(text);
  return date ? `${two(date.getHours())}:${two(date.getMinutes())} ${zoneName(date)}` : (text ?? '');
}

/** `2026-12-24 09:10 CET`: the same with its date. */
export function localTime(text: string | null | undefined): string {
  const date = serverTime(text);
  if (!date) return text ?? '';
  const day = `${date.getFullYear()}-${two(date.getMonth() + 1)}-${two(date.getDate())}`;
  return `${day} ${localClock(text)}`;
}

/** `when` as seen from `now`, in local calendar days; the ISO date after a week or in the future. */
export function formatRelative(when: Date, now: Date): string {
  // Compare the dates as UTC so a DST change cannot shorten a day.
  const day = (d: Date) => Date.UTC(d.getFullYear(), d.getMonth(), d.getDate());
  const days = Math.round((day(now) - day(when)) / 86_400_000);
  if (days === 0) return 'today';
  if (days === 1) return 'yesterday';
  if (days > 1 && days <= 7) return `${days} days ago`;
  return new Date(day(when)).toISOString().slice(0, 10);
}

export interface RunCounts {
  changed?: number;
  added?: number;
  removed?: number;
  unchanged?: number;
}

/** The text a sync run is summed up with (same rule as queries/run_labels.sql). */
export function changeLabel(run: RunCounts): string {
  const parts = (['changed', 'added', 'removed', 'unchanged'] as const)
    .filter((key) => (run[key] ?? 0) > 0)
    .map((key) => `${run[key]} ${key}`);
  return parts.join(' · ') || 'No changes';
}

const KIND_LABELS: Record<string, string> = {
  uses: 'uses',
  uses_iobj: 'uses',
  unit_of: 'Unit',
  exception_ref: 'Exception aggregation reference',
  hcpr_input: 'Input',
  reference: 'Reference characteristic',
  noncumulative_flow: 'Non-cumulative flow',
  trfn_lookup: 'Lookup',
  lineage: 'Data flow',
  xref: 'Cross-reference',
  'elem-provider': 'Query provider',
  fk: 'Foreign key',
};

/** The words for an edge kind. */
export function kindLabel(kind: string): string {
  const words = kind.replace(/[_-]+/g, ' ');
  return KIND_LABELS[kind] ?? words.charAt(0).toUpperCase() + words.slice(1);
}
