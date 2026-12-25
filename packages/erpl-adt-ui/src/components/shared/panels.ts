// Ties panel sizes to the element that lays the panels out: it draws again when a size changes,
// and when its own width or the window does, since that changes the room there is.
import type { ReactiveController, ReactiveControllerHost } from 'lit';

import type { PanelSize } from '../../shell/panel-size';

export class PanelsController implements ReactiveController {
  private stop: (() => void)[] = [];

  constructor(private readonly host: ReactiveControllerHost & Element, private readonly panels: PanelSize[]) {
    host.addController(this);
  }

  hostConnected(): void {
    const draw = () => this.host.requestUpdate();
    window.addEventListener('resize', draw);
    this.stop = [...this.panels.map((panel) => panel.subscribe(draw)), () => window.removeEventListener('resize', draw)];
    if (typeof ResizeObserver !== 'undefined') {
      const observer = new ResizeObserver(draw);
      observer.observe(this.host);
      this.stop.push(() => observer.disconnect());
    }
  }

  hostDisconnected(): void {
    for (const stop of this.stop) stop();
    this.stop = [];
  }
}
