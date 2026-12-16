function setChecks(checks) {
  for (const [name, status] of Object.entries(checks || {})) {
    const item = document.querySelector(`[data-check="${name}"]`);
    if (!item || !['checking', 'complete', 'attention'].includes(status.state)) continue;
    item.dataset.state = status.state;
    item.querySelector('.desktop-check-state').textContent = status.label;
  }
  const items = [...document.querySelectorAll('#desktop-checks [data-state]')];
  if (items.length && items.every((item) => ['complete', 'attention'].includes(item.dataset.state))) {
    document.querySelector('#login-account-check').setAttribute('aria-busy', 'false');
  }
}

window.lightsyncStartup.onStatus(setChecks);
