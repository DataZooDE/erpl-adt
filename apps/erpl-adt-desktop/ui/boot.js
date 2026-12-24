// What the app's page does beside the component kit: the config to copy by hand, and a stand-in
// while ui/vendor is not built.
const tauri = window.__TAURI__ ?? window.__ERPL_MOCK_TAURI__;
const panel = document.getElementById('config-panel');
const text = document.getElementById('config-text');
document.getElementById('config-close').addEventListener('click', () => panel.close());

// Sent by the app when it cannot write the clipboard.
await (tauri?.event?.listen ?? tauri?.listen)?.('erpl-adt://claude-config', ({ payload }) => {
  if (!payload?.config) return;
  document.getElementById('config-why').textContent =
    `The clipboard is not available (${payload.error}). Select the text and copy it yourself.`;
  text.value = payload.config;
  if (!panel.open) panel.showModal();
  text.select();
});

if (!customElements.get('erpl-desktop')) {
  const { core, event } = window.__TAURI__;
  const line = document.getElementById('status');
  document.querySelector('erpl-desktop').remove();
  document.getElementById('placeholder').hidden = false;

  const show = (s) => {
    const parts = [s.state, s.catalog_name, s.sid, s.object_count != null && `${s.object_count} objects`, s.error];
    line.textContent = parts.filter(Boolean).join(' · ');
  };
  const fail = (error) => (line.textContent = String(error));

  document.getElementById('open').addEventListener('click', async () => {
    try {
      const path = await core.invoke('pick_catalog_cmd');
      if (path) show(await core.invoke('open_catalog_cmd', { path }));
    } catch (error) {
      fail(error);
    }
  });
  await event.listen('erpl-adt://status-changed', (e) => show(e.payload));
  show(await core.invoke('get_status_cmd'));
}
