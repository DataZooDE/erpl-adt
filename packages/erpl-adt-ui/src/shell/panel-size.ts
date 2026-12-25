// The size of a panel the reader can resize: its bounds, what is kept in localStorage and what the
// keys of its splitter do. The wanted size is kept; what shows is that, clamped to the room there
// is, so a window that grows again gives the panel its size back.

const PREFIX = 'erpl-adt-ui.';
const STEP = 10;
const BIG_STEP = 50;

export interface PanelSpec {
  /** The localStorage key after the prefix, e.g. `width.rail`. */
  name: string;
  /** Undefined: the panel sizes itself until the reader resizes it. */
  initial?: number;
  min: number;
  /** The room there is now. */
  max: () => number;
}

/** A whole size between the bounds; where there is less room than the minimum, the minimum. */
export function clampSize(size: number, min: number, max: number): number {
  return Math.round(Math.max(min, Math.min(size, max)));
}

/** localStorage may be blocked or full; resizing works without it. */
function stored<T>(run: (storage: Storage) => T, storage?: Storage): T | undefined {
  try {
    return run(storage ?? globalThis.localStorage);
  } catch {
    return undefined;
  }
}

/** The stored size; undefined when there is none or it is not a positive whole number. */
export function loadSize(name: string, storage?: Storage): number | undefined {
  const text = stored((s) => s.getItem(PREFIX + name), storage);
  return text && /^[1-9]\d{0,4}$/.test(text) ? Number(text) : undefined;
}

export interface KeyContext {
  shift: boolean;
  /** The arrow that makes the panel larger. */
  grows: 'ArrowLeft' | 'ArrowRight' | 'ArrowDown';
  size: number;
  min: number;
  max: number;
}

const OPPOSITE = { ArrowLeft: 'ArrowRight', ArrowRight: 'ArrowLeft', ArrowDown: 'ArrowUp' } as const;

/** The size a key asks for; undefined: not a key of a splitter. */
export function keySize(key: string, { shift, grows, size, min, max }: KeyContext): number | undefined {
  if (key === 'Home') return min;
  if (key === 'End') return clampSize(max, min, max);
  const step = shift ? BIG_STEP : STEP;
  if (key === grows) return clampSize(size + step, min, max);
  if (key === OPPOSITE[grows]) return clampSize(size - step, min, max);
  return undefined;
}

export class PanelSize {
  private wanted: number | undefined;
  collapsed: boolean;
  private readonly listeners = new Set<() => void>();

  constructor(private readonly spec: PanelSpec) {
    this.wanted = loadSize(spec.name);
    this.collapsed = stored((s) => s.getItem(`${PREFIX}collapsed.${spec.name}`)) === '1';
  }

  /** Calls `listener` after every change; returns the way to stop. */
  subscribe(listener: () => void): () => void {
    this.listeners.add(listener);
    return () => this.listeners.delete(listener);
  }

  private changed(): void {
    for (const listener of this.listeners) listener();
  }

  get min(): number {
    return this.spec.min;
  }

  get max(): number {
    return Math.max(this.spec.min, Math.round(this.spec.max()));
  }

  /** The size to show; undefined: the panel's own. */
  get size(): number | undefined {
    const wanted = this.wanted ?? this.spec.initial;
    return wanted === undefined ? undefined : clampSize(wanted, this.min, this.max);
  }

  /** `final` false: a step of a drag, which is not stored yet. */
  set(size: number, final = true): void {
    this.wanted = clampSize(size, this.min, this.max);
    if (final) stored((s) => s.setItem(PREFIX + this.spec.name, String(this.wanted)));
    this.changed();
  }

  reset(): void {
    this.wanted = undefined;
    stored((s) => s.removeItem(PREFIX + this.spec.name));
    this.collapse(false);
  }

  collapse(collapsed: boolean): void {
    this.collapsed = collapsed;
    const key = `${PREFIX}collapsed.${this.spec.name}`;
    stored((s) => (collapsed ? s.setItem(key, '1') : s.removeItem(key)));
    this.changed();
  }
}
