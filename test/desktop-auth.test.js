import assert from 'node:assert/strict';
import test from 'node:test';
import { getAuthTokenExpiry, isAuthTokenUsable } from '../electron/auth-session.js';

function tokenWithExpiry(exp) {
  const encode = (value) => Buffer.from(JSON.stringify(value)).toString('base64url');
  return `${encode({ alg: 'none' })}.${encode({ exp })}.signature`;
}

test('desktop cached auth accepts only well-formed tokens with a future signed expiry', () => {
  const now = 1_800_000_000_000;
  const token = tokenWithExpiry(Math.floor(now / 1000) + 60);
  assert.equal(getAuthTokenExpiry(token), (Math.floor(now / 1000) + 60) * 1000);
  assert.equal(isAuthTokenUsable(token, now), true);
  assert.equal(isAuthTokenUsable(token, now + 60_000), false);
});

test('desktop cached auth rejects malformed, expired, and unbounded tokens', () => {
  assert.equal(getAuthTokenExpiry('not-a-token'), null);
  assert.equal(getAuthTokenExpiry(tokenWithExpiry('1800000060')), null);
  assert.equal(isAuthTokenUsable(tokenWithExpiry(1), 2_000), false);
  assert.equal(getAuthTokenExpiry(`${'a'.repeat(8193)}.x.y`), null);
});
