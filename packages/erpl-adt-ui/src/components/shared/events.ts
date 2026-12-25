// What a view tells whoever frames it, apart from where to go.
import type { CatalogEntity } from '../../models';

/** The entity page has its answer: the entity, or null when the catalog does not have the id. */
export const ENTITY_EVENT = 'erpl-entity';
export type EntityEvent = CustomEvent<{ id: string; entity: CatalogEntity | null }>;

/** What the view is about, for the browser tab. */
export const TITLE_EVENT = 'erpl-title';
export type TitleEvent = CustomEvent<{ title: string }>;

export function emit(from: EventTarget, name: string, detail: unknown): void {
  from.dispatchEvent(new CustomEvent(name, { detail, bubbles: true, composed: true }));
}
