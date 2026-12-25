// The scope of a sync run as the server writes it (`infoarea:A,infoarea:B`), in words.
const KINDS: Record<string, [string, string]> = {
  infoarea: ['InfoArea', 'InfoAreas'],
  package: ['Package', 'Packages'],
};

export function scopeLabel(scope: string | null | undefined): string {
  if (!scope) return '';
  const groups = new Map<string, string[]>();
  for (const part of scope.split(',')) {
    const [kind, name] = part.split(/:(.*)/s);
    if (!name || !KINDS[kind!]) return scope;
    groups.set(kind!, [...(groups.get(kind!) ?? []), name]);
  }
  return [...groups]
    .map(([kind, names]) => `${KINDS[kind]![names.length > 1 ? 1 : 0]} ${names.join(', ')}`)
    .join(' · ');
}
