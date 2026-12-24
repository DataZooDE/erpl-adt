import { ContextProvider } from '@lit/context';
import { describe, expect, it } from 'vitest';

import '../../src/index';
import { transportContext } from '../../src/components/shared';
import type { CatalogTransport } from '../../src/transport/types';
import { mount, settle, visibleText } from '../support/mount';

// The fixed contract of the kit: tag -> attribute of each property.
const contracts: Record<string, Record<string, string | false>> = {
  'erpl-app-shell': { transport: false },
  'erpl-sidebar': {},
  'erpl-discover': { selectedId: 'selected-id' },
  'erpl-entity-page': { entityId: 'entity-id' },
  'erpl-bw-section': { entity: false },
  'erpl-entity-rail': { entityId: 'entity-id' },
  'erpl-sync-status': {},
  'erpl-relationships': { entityId: 'entity-id', lens: 'lens' },
  'erpl-feed-export': {},
  'erpl-curate': { entityId: 'entity-id' },
};

describe('component contracts', () => {
  it('register every tag with its attributes', () => {
    for (const [tag, properties] of Object.entries(contracts)) {
      const element = customElements.get(tag) as unknown as { observedAttributes: string[] };
      expect(element, tag).toBeDefined();
      for (const attribute of Object.values(properties)) {
        if (attribute) expect(element.observedAttributes, tag).toContain(attribute);
      }
    }
  });

  it('take the transport from a provider above, or from the property', async () => {
    const own = {} as CatalogTransport;
    const standalone = await mount<HTMLElement & { transport?: unknown }>('erpl-entity-page', {}, own);
    expect(standalone.transport).toBe(own);

    const provided = {} as CatalogTransport;
    const host = document.createElement('div');
    document.body.replaceChildren(host);
    new ContextProvider(host, { context: transportContext, initialValue: provided });
    const child = document.createElement('erpl-curate') as HTMLElement & { transport?: unknown };
    host.append(child);
    await settle(host);
    expect(child.transport).toBe(provided);
  });

  it('show the stub shell with its name', async () => {
    const shell = await mount('erpl-app-shell');
    expect(visibleText(shell)).toContain('erpl-adt catalog');
  });
});
