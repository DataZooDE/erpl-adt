// The full graph starts fitted to the width and can be zoomed; the small one says when it is cut.
import { describe, expect, it } from 'vitest';

import '../../../src/components/lineage';
import { ReplayTransport } from '../../../src/transport/replay';
import { deepQueryAll, mount, settle, visibleText } from '../../support/mount';

const SVG = '<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="400" viewBox="0 0 1000 400">'
  + '<rect data-node="x" x="900" y="10" width="80" height="40"/></svg>';

function transport(truncated = false) {
  const diagram = { renderer: 'anofox', svg: SVG, truncated,
    nodes: [{ id: 'x', technical_name: 'X', display_name: 'X', object_type: 'ADSO' }],
    edges: [{ from_id: 'x', to_id: 'x', kind: 'lineage' }] };
  return new ReplayTransport({ calls: [
    { tool: 'catalog_lineage_diagram', arguments: { id: 'x', variant: 'light' }, structuredContent: diagram },
  ] });
}

const open = async (props: Record<string, unknown> = {}, truncated = false) =>
  mount('erpl-lineage-graph', { entityId: 'x', ...props }, transport(truncated));

const svg = (el: Element) => deepQueryAll<SVGSVGElement>(el, 'svg')[0]!;
const button = (el: Element, name: string) =>
  deepQueryAll<HTMLButtonElement>(el, `button[aria-label="${name}"]`)[0]!;

describe('lineage graph zoom', () => {
  it('has zoom in, zoom out and fit, also on the keyboard', async () => {
    const el = await open();
    const width = () => Number.parseFloat(svg(el).style.width);
    // Nothing is laid out here, so fitting keeps the drawing's own size.
    expect(width()).toBe(1000);
    button(el, 'Zoom out').click();
    await settle(el);
    expect(width()).toBe(800);
    button(el, 'Zoom in').click();
    await settle(el);
    expect(width()).toBe(1000);
    const canvas = deepQueryAll<HTMLElement>(el, '.canvas')[0]!;
    for (const key of ['+', '-', '-']) canvas.dispatchEvent(new KeyboardEvent('keydown', { key, bubbles: true }));
    await settle(el);
    expect(width()).toBe(800);
    button(el, 'Fit to view').click();
    await settle(el);
    expect(width()).toBe(1000);
  });

  it('says on the small picture that it is cut, and links to the full graph', async () => {
    const el = await open({ thumbnail: true }, true);
    expect(visibleText(el)).toContain('Cut off: open the full graph');
    expect(deepQueryAll(el, 'button')).toEqual([]);
  });
});

describe('a graph in a frame the host limits', () => {
  it('keeps its canvas inside the frame, so that the current node can be seen', async () => {
    const el = await open();
    const canvas = () => deepQueryAll<HTMLElement>(el, '.canvas')[0]!;
    canvas().getBoundingClientRect = () => ({ top: 150, left: 0, right: 500, bottom: 790, width: 500, height: 640 }) as DOMRect;
    const resize = async (frame: string) => {
      (el as HTMLElement).style.setProperty('--erpl-frame-height', frame);
      button(el, 'Zoom out').click();
      await settle(el);
    };
    await resize('700px');
    expect(canvas().style.maxHeight).toBe('534px');
    // Never so small that nothing can be read.
    await resize('300px');
    expect(canvas().style.maxHeight).toBe('240px');
    await resize('');
    expect(canvas().style.maxHeight).toBe('');
  });
});
