// What the app's page does beside the component kit: the config to copy by hand.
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
