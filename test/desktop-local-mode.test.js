import test from 'node:test';
import assert from 'node:assert/strict';
import { mkdtemp, rm } from 'node:fs/promises';
import os from 'node:os';
import path from 'node:path';
import crypto from 'node:crypto';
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

async function startServer(port, storePath, capability, shareAvailableHost = '') {
  const base = `http://127.0.0.1:${port}`;
  const child = spawn(process.execPath, ['src/server.js'], {
    env: {
      ...process.env,
      NODE_ENV: 'test',
      HOST: '0.0.0.0',
      PORT: String(port),
      DATABASE_URL: '',
      NEON_AUTH_BASE_URL: '',
      NEON_AUTH_JWKS_URL: '',
      PUBLIC_BASE_URL: '',
      LIGHTSYNC_DESKTOP_LOCAL_MODE: '1',
      LIGHTSYNC_DESKTOP_BOOTSTRAP_KEY: capability,
      LIGHTSYNC_DESKTOP_STORE_PATH: storePath,
      LIGHTSYNC_DESKTOP_SHARE_AVAILABLE_HOST: shareAvailableHost,
      LIGHTSYNC_DESKTOP_SHARE_HOST: '',
    },
    stdio: 'ignore',
  });
  const readyBy = Date.now() + 8000;
  while (Date.now() < readyBy) {
    if (child.exitCode !== null) throw new Error(`Local server exited (${child.exitCode})`);
    try {
      const response = await fetch(`${base}/health`);
      if (response.ok) return { base, child };
    } catch {}
    await new Promise((resolve) => setTimeout(resolve, 100));
  }
  throw new Error('Local server did not become ready');
}

async function stopServer(child) {
  if (child.exitCode !== null) return;
  child.kill('SIGTERM');
  await once(child, 'exit');
}

test('desktop local mode is capability-gated, stores setups on device, and leaves rooms ephemeral', async (t) => {
  const directory = await mkdtemp(path.join(os.tmpdir(), 'lightsync-desktop-local-'));
  const storePath = path.join(directory, 'saved-shows.json');
  const port = await freePort();
  let capability = crypto.randomBytes(32).toString('base64url');
  let server = await startServer(port, storePath, capability, '192.168.1.20');
  t.after(async () => {
    await stopServer(server.child);
    await rm(directory, { recursive: true, force: true });
  });

  const config = await (await fetch(`${server.base}/api/auth/config`)).json();
  assert.equal(config.enabled, false);
  assert.equal(config.desktopLocal, true);
  assert.equal(config.audienceOrigin, null);
  assert.equal(config.lanSharingAvailable, true);
  assert.equal(config.lanSharingEnabled, false);
  assert.equal((await fetch(server.base)).url, `${server.base}/host`);
  assert.equal((await fetch(`${server.base}/login`)).url, `${server.base}/host`);

  const headers = {
    origin: server.base,
    'content-type': 'application/json',
    'x-lightsync-desktop-key': capability,
  };
  const deniedCreate = await fetch(`${server.base}/api/rooms`, {
    method: 'POST',
    headers: { origin: server.base, 'content-type': 'application/json' },
    body: JSON.stringify({ name: 'No desktop capability' }),
  });
  assert.equal(deniedCreate.status, 401);
  assert.equal((await fetch(`${server.base}/api/account/shows`)).status, 401);

  const createdResponse = await fetch(`${server.base}/api/rooms`, {
    method: 'POST',
    headers,
    body: JSON.stringify({ name: 'Device-only setup' }),
  });
  assert.equal(createdResponse.status, 200);
  const created = await createdResponse.json();
  assert.equal(created.url, `${server.base}/join/${created.room.id}`);
  assert.equal((await fetch(`${server.base}/api/operator/state`)).status, 401);
  const libraryResponse = await fetch(`${server.base}/api/account/shows`, {
    headers: { 'x-lightsync-desktop-key': capability },
  });
  assert.equal(libraryResponse.status, 200);
  const library = await libraryResponse.json();
  assert.equal(library.persistence, 'device');
  assert.equal(library.shows.length, 1);
  assert.equal(library.shows[0].name, 'Device-only setup');

  await stopServer(server.child);
  capability = crypto.randomBytes(32).toString('base64url');
  server = await startServer(port, storePath, capability);
  const restartedLibrary = await (await fetch(`${server.base}/api/account/shows`, {
    headers: { 'x-lightsync-desktop-key': capability },
  })).json();
  assert.equal(restartedLibrary.shows[0].roomCode, created.room.id);
  assert.equal(restartedLibrary.shows[0].activeRoom, null);
  const reopenedResponse = await fetch(`${server.base}/api/account/shows/${restartedLibrary.shows[0].id}/continue`, {
    method: 'POST',
    headers: { origin: server.base, 'x-lightsync-desktop-key': capability },
  });
  assert.equal(reopenedResponse.status, 200);
  const reopened = await reopenedResponse.json();
  assert.equal(reopened.room.id, created.room.id);
  assert.equal(reopened.room.status, 'idle');
});
