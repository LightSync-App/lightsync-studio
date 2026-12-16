import test from 'node:test';
import assert from 'node:assert/strict';
import { mkdtemp, readFile, rm, writeFile } from 'node:fs/promises';
import os from 'node:os';
import path from 'node:path';
import { createAccountStore } from '../src/account-store.js';

test('account sessions use opaque tokens and can be revoked', async () => {
  const store = createAccountStore({ databaseUrl: '' });
  await store.initialize();
  const token = await store.createSession({ sub: 'google-subject', email: 'host@example.test', name: 'Ada Lovelace', firstName: 'Ada' });
  assert.ok(token.length >= 40);
  assert.equal(token.includes('google-subject'), false);
  assert.deepEqual(await store.readSession(token), { sub: 'google-subject', email: 'host@example.test', name: 'Ada Lovelace', firstName: 'Ada' });
  await store.revokeSession(token);
  assert.equal(await store.readSession(token), null);
  await store.close();
});

test('saved show data is scoped to its account and deletable', async () => {
  const store = createAccountStore({ databaseUrl: '' });
  const id = await store.createShow('owner-a', 'Late night', { effect: 'ripple' }, '123456');
  assert.ok(id);
  assert.equal(await store.createShow('owner-b', 'Collision', { effect: 'solid' }, '123456'), null);
  assert.deepEqual(await store.listRoomCodes(), ['123456']);
  assert.equal((await store.listShows('owner-a'))[0].roomCode, '123456');
  assert.equal((await store.getShow('owner-b', id)), null);
  await store.updateShow('owner-a', id, 'Opening night', { effect: 'comet' });
  assert.deepEqual((await store.getShow('owner-a', id)).config, { effect: 'comet' });
  assert.equal((await store.getShow('owner-a', id)).roomCode, '123456');
  assert.equal(await store.getOrAssignRoomCode('owner-a', id, '654321'), '123456');
  assert.equal(await store.updateShowRoomCode('owner-b', id, '654321'), false);
  assert.equal(await store.updateShowRoomCode('owner-a', id, '654321'), true);
  assert.equal((await store.getShow('owner-a', id)).roomCode, '654321');
  assert.equal((await store.listShows('owner-b')).length, 0);
  assert.equal(await store.deleteShow('owner-b', id), false);
  assert.equal(await store.deleteShow('owner-a', id), true);
  assert.equal(await store.getShow('owner-a', id), null);
  assert.deepEqual(await store.listRoomCodes(), []);
  await store.close();
});

test('legacy saved shows keep the first room code assigned to them', async () => {
  const store = createAccountStore({ databaseUrl: '' });
  const id = await store.createShow('owner', 'Legacy show', { effect: 'solid' });
  assert.equal(await store.getOrAssignRoomCode('owner', id, '123456'), '123456');
  assert.equal(await store.getOrAssignRoomCode('owner', id, '654321'), '123456');
  assert.equal((await store.listShows('owner'))[0].roomCode, '123456');
  await store.close();
});

test('device saved shows survive store recreation and keep room setups private to their owner', async (t) => {
  const directory = await mkdtemp(path.join(os.tmpdir(), 'lightsync-device-store-'));
  t.after(() => rm(directory, { recursive: true, force: true }));
  const filePath = path.join(directory, 'saved-shows.json');
  const first = createAccountStore({ databaseUrl: '', filePath });
  await first.initialize();
  assert.equal(first.persistence, 'device');
  const id = await first.createShow('desktop-owner', 'Opening night', { effect: 'pulse', screenColor: '#ffffff' }, '123456');
  await first.close();

  const reopened = createAccountStore({ databaseUrl: '', filePath });
  await reopened.initialize();
  assert.equal((await reopened.listShows('desktop-owner')).length, 1);
  assert.equal(await reopened.getShow('another-owner', id), null);
  assert.deepEqual((await reopened.getShow('desktop-owner', id)).config, { effect: 'pulse', screenColor: '#ffffff' });
  assert.deepEqual(await reopened.listRoomCodes(), ['123456']);
  await reopened.updateShow('desktop-owner', id, 'Updated setup', { effect: 'beacon' });
  await reopened.close();

  const persisted = JSON.parse(await readFile(filePath, 'utf8'));
  assert.equal(persisted.version, 1);
  assert.equal(persisted.shows[0].name, 'Updated setup');
  assert.deepEqual(persisted.shows[0].config, { effect: 'beacon' });
});

test('device storage refuses corrupt saved-show files without replacing them', async (t) => {
  const directory = await mkdtemp(path.join(os.tmpdir(), 'lightsync-device-store-'));
  t.after(() => rm(directory, { recursive: true, force: true }));
  const filePath = path.join(directory, 'saved-shows.json');
  await writeFile(filePath, '{invalid', 'utf8');
  const store = createAccountStore({ databaseUrl: '', filePath });
  await assert.rejects(() => store.initialize(), /not valid JSON/);
  assert.equal(await readFile(filePath, 'utf8'), '{invalid');
});

test('device storage rejects a 1,001st show before writing and rolls back the new show', async (t) => {
  const directory = await mkdtemp(path.join(os.tmpdir(), 'lightsync-device-store-'));
  t.after(() => rm(directory, { recursive: true, force: true }));
  const filePath = path.join(directory, 'saved-shows.json');
  const shows = Array.from({ length: 1000 }, (_, index) => ({
    id: `00000000-0000-4000-8000-${index.toString(16).padStart(12, '0')}`,
    ownerSub: 'desktop-owner',
    name: `Show ${index}`,
    config: {},
    roomCode: String(index).padStart(6, '0'),
    createdAt: 1,
    updatedAt: 1,
  }));
  const contents = JSON.stringify({ version: 1, shows });
  await writeFile(filePath, contents, 'utf8');
  const store = createAccountStore({ databaseUrl: '', filePath });
  await store.initialize();

  await assert.rejects(() => store.createShow('desktop-owner', 'Too many', {}, '001000'), /1,000 show safety limit/);
  assert.equal((await store.listRoomCodes()).length, 1000);
  assert.equal((await store.listRoomCodes()).includes('001000'), false);
  assert.equal(await readFile(filePath, 'utf8'), contents);
  await assert.rejects(() => store.close(), /1,000 show safety limit/);
});

test('device storage rejects files over 10 MiB before writing and rolls back the oversized show', async (t) => {
  const directory = await mkdtemp(path.join(os.tmpdir(), 'lightsync-device-store-'));
  t.after(() => rm(directory, { recursive: true, force: true }));
  const filePath = path.join(directory, 'saved-shows.json');
  const store = createAccountStore({ databaseUrl: '', filePath });
  await store.initialize();
  await store.createShow('desktop-owner', 'Existing', {});
  const contents = await readFile(filePath, 'utf8');

  await assert.rejects(
    () => store.createShow('desktop-owner', 'Too large', { data: 'x'.repeat(10 * 1024 * 1024) }),
    /10 MiB safety limit/,
  );
  assert.equal((await store.listShows('desktop-owner')).length, 1);
  assert.equal(await readFile(filePath, 'utf8'), contents);
  await assert.rejects(() => store.close(), /10 MiB safety limit/);
});

test('verified Managed Auth accounts inherit shows from one matching legacy Google account', async () => {
  const store = createAccountStore({ databaseUrl: '' });
  const legacySession = await store.createSession({ sub: 'legacy-google', email: 'host@example.test', name: 'Ada Host' });
  const showId = await store.createShow('legacy-google', 'Opening night', { effect: 'ripple' });

  const account = await store.syncManagedAccount({
    sub: 'managed-user',
    email: 'HOST@example.test',
    name: 'Ada Host',
    emailVerified: true,
  });

  assert.equal(account.legacyShowsMigrated, true);
  assert.equal(account.legacyMigrationRequired, false);
  assert.equal(await store.readSession(legacySession), null);
  assert.equal((await store.getShow('legacy-google', showId)), null);
  assert.deepEqual((await store.getShow('managed-user', showId)).config, { effect: 'ripple' });
  await store.close();
});

test('ambiguous legacy email matches are not merged into a Managed Auth account', async () => {
  const store = createAccountStore({ databaseUrl: '' });
  await store.createSession({ sub: 'legacy-google-a', email: 'host@example.test', name: 'Host A' });
  await store.createSession({ sub: 'legacy-google-b', email: 'host@example.test', name: 'Host B' });
  const showA = await store.createShow('legacy-google-a', 'Show A', { effect: 'pulse' });
  const showB = await store.createShow('legacy-google-b', 'Show B', { effect: 'beacon' });

  const account = await store.syncManagedAccount({
    sub: 'managed-user',
    email: 'host@example.test',
    name: 'New Host',
    emailVerified: true,
  });

  assert.equal(account.legacyShowsMigrated, false);
  assert.equal(account.legacyMigrationRequired, true);
  assert.equal((await store.listShows('managed-user')).length, 0);
  assert.ok(await store.getShow('legacy-google-a', showA));
  assert.ok(await store.getShow('legacy-google-b', showB));
  await assert.rejects(() => store.syncManagedAccount({
    sub: 'unverified-user',
    email: 'host@example.test',
    emailVerified: false,
  }), /verified Managed Auth user/);
  await store.close();
});
