// The shell provides its transport to every component below it. An MCP app, which has no shell,
// sets the `transport` property of the component instead; both fill the same field:
//
//   @consume({ context: transportContext, subscribe: true })
//   @property({ attribute: false }) transport?: CatalogTransport;
import { createContext } from '@lit/context';

import type { CatalogTransport } from '../../transport/types';

export const transportContext = createContext<CatalogTransport | undefined>(Symbol.for('erpl-adt-transport'));
