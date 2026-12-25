import test from 'node:test';
import assert from 'node:assert/strict';
import net from 'node:net';
import { spawn } from 'node:child_process';
import { once } from 'node:events';

async function freePort() {
  const server = net.createServer();
  server.listen(0, '127.0.0.1');
  await once(server, 'listening');
  const port = server.address().port;
  await new Promise((resolve) => server.close(resolve));
  return port;
}

test('Studio mode bypasses web/private routes and starts with an offline bootstrap', async (t) => {
  const port = await freePort();
  const pipeName = `\\\\.\\pipe\\LightSyncStudio-test-${port}`;
  const child = spawn(process.execPath, ['src/server.js'], {
    cwd: process.cwd(),
    env: {
      ...process.env,
      NODE_ENV: 'test',
      LIGHTSYNC_MODE: 'studio',
      LIGHTSYNC_NAMED_PIPE_NAME: pipeName,
      HOST: '127.0.0.1',
      PORT: String(port),
      DATABASE_URL: '',
      NEON_AUTH_BASE_URL: '',
      NEON_AUTH_JWKS_URL: '',
      PUBLIC_BASE_URL: '',
    },
    stdio: ['pipe', 'ignore', 'ignore'],
  });
  child.stdin.end(JSON.stringify({ protocol: 1, pipe: pipeName, nonce: 'test-bootstrap-nonce' }));
  t.after(async () => {
    if (child.exitCode === null) {
      child.kill('SIGTERM');
      await once(child, 'exit');
    }
  });

  const base = `http://127.0.0.1:${port}`;
  const readyBy = Date.now() + 8000;
  while (Date.now() < readyBy) {
    if (child.exitCode !== null) throw new Error(`Studio server exited (${child.exitCode})`);
    try {
      const health = await fetch(`${base}/health`);
      if (health.ok) break;
    } catch {}
    await new Promise((resolve) => setTimeout(resolve, 100));
  }

  assert.equal((await fetch(`${base}/health`)).ok, true);
  assert.equal((await fetch(`${base}/host`)).status, 404);
  assert.equal((await fetch(`${base}/login`)).status, 404);
  assert.equal((await fetch(`${base}/api/rooms`, {
    method: 'POST',
    headers: { 'content-type': 'application/json' },
    body: JSON.stringify({ name: 'Private room' }),
  })).status, 404);
  assert.equal((await fetch(`${base}/api/account/shows`)).status, 404);
  assert.equal((await fetch(`${base}/assets/audience.js`)).status, 200);
  assert.equal((await fetch(`${base}/assets/operator.js`)).status, 404);
});
