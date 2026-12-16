const { contextBridge, ipcRenderer } = require('electron');

let latestStartupChecks = {};

function addDesktopChrome() {
  if (!document.body || document.querySelector('#lightsync-desktop-chrome')) return;

  const chrome = document.createElement('header');
  chrome.id = 'lightsync-desktop-chrome';
  chrome.innerHTML = `
    <div class="lightsync-window-controls" aria-label="Window controls">
      <button type="button" data-action="close" aria-label="Close window" title="Close">
        <svg viewBox="0 0 24 24" aria-hidden="true"><path d="m18 6-12 12M6 6l12 12"/></svg>
      </button>
      <button type="button" data-action="minimize" aria-label="Minimize window" title="Minimize">
        <svg viewBox="0 0 24 24" aria-hidden="true"><path d="M5 12h14"/></svg>
      </button>
      <button type="button" data-action="toggle-maximize" aria-label="Maximize window" title="Maximize">
        <svg viewBox="0 0 24 24" aria-hidden="true"><rect x="5" y="5" width="14" height="14" rx="1"/></svg>
      </button>
    </div>
    <span class="lightsync-window-title">LightSync Studio</span>
    <span class="lightsync-drag-space" aria-hidden="true"></span>
  `;
  chrome.querySelectorAll('button[data-action]').forEach((button) => {
    button.addEventListener('click', () => {
      ipcRenderer.invoke('lightsync:window-control', button.dataset.action)
        .catch((error) => console.error('LightSync window control failed:', error));
    });
  });
  document.body.prepend(chrome);

  let checks = document.querySelector('#desktop-checks');
  if (!checks && document.querySelector('#login-account-check')) {
    checks = document.createElement('ul');
    checks.id = 'lightsync-desktop-checks';
    checks.setAttribute('aria-label', 'Startup checks');
    for (const [key, label] of [['files', 'App files'], ['updates', 'Updates'], ['account', 'LightSync account']]) {
      const item = document.createElement('li');
      item.dataset.check = key;
      item.dataset.state = 'pending';
      item.innerHTML = `<span class="lightsync-check-mark" aria-hidden="true"></span><span>${label}</span><span class="lightsync-check-state">Waiting</span>`;
      checks.append(item);
    }
    document.querySelector('#login-account-check').append(checks);
  }
  updateStartupChecks(latestStartupChecks);
}

function updateStartupChecks(checks) {
  latestStartupChecks = { ...latestStartupChecks, ...(checks || {}) };
  for (const [name, status] of Object.entries(checks || {})) {
    const item = document.querySelector(`[data-check="${name}"]`);
    if (!item || !['checking', 'complete', 'attention'].includes(status.state)) continue;
    item.dataset.state = status.state;
    const label = item.querySelector('.desktop-check-state, .lightsync-check-state');
    if (label) label.textContent = status.label;
  }
}

document.addEventListener('DOMContentLoaded', addDesktopChrome, { once: true });
ipcRenderer.on('lightsync:startup-status', (_event, checks) => updateStartupChecks(checks));

contextBridge.exposeInMainWorld('lightsyncDesktop', Object.freeze({
  getLocalCapability: () => ipcRenderer.invoke('lightsync:local-capability'),
  setLanSharing: (enabled) => ipcRenderer.invoke('lightsync:set-lan-sharing', enabled),
}));

contextBridge.exposeInMainWorld('lightsyncStartup', Object.freeze({
  onStatus: (callback) => {
    const listener = (_event, checks) => callback(checks);
    ipcRenderer.on('lightsync:startup-status', listener);
    return () => ipcRenderer.removeListener('lightsync:startup-status', listener);
  },
}));

contextBridge.exposeInMainWorld('lightsyncWindow', Object.freeze({
  control: (action) => ipcRenderer.invoke('lightsync:window-control', action),
}));
