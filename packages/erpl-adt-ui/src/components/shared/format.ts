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
  uses_iobj: 'uses',
  hcpr_input: 'input',
  noncumulative_flow: 'non-cumulative flow',
  trfn_lookup: 'lookup',
};

/** The words for an edge kind. */
export function kindLabel(kind: string): string {
  return KIND_LABELS[kind] ?? kind.replace(/[_-]+/g, ' ');
}
