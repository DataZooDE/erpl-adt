// The page of the V4 browser DoD (scripts/ci/ui_dod/test_dod_v4.py): the BW section of the entity
// in `?id=`, on the real server, and the last place it asked to navigate to.
import '../../../src/components/bw';
import type { ErplBwSection } from '../../../src/components/bw';
import { HttpTransport } from '../../../src/transport/http';

const transport = new HttpTransport();
const section = document.createElement('erpl-bw-section') as ErplBwSection;
const navigated = document.createElement('p');
document.body.append(section, navigated);
document.addEventListener('erpl-navigate', (event) => {
  navigated.textContent = `navigated ${(event as CustomEvent).detail.route.id}`;
});

const id = new URLSearchParams(location.search).get('id')!;
section.transport = transport;
section.entity = await transport.getEntity(id);
