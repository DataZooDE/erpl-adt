// Stands in for the component kit while ui/vendor is not built.
if (!customElements.get('erpl-app-shell')) {
  const { core, event } = window.__TAURI__;
  const line = document.getElementById('status');
  document.querySelector('erpl-app-shell').remove();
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
