const authJwtPattern = /^[A-Za-z0-9_-]+\.[A-Za-z0-9_-]+\.[A-Za-z0-9_-]+$/;

export function getAuthTokenExpiry(token) {
  if (typeof token !== 'string' || token.length > 8192 || !authJwtPattern.test(token)) return null;

  try {
    const claims = JSON.parse(Buffer.from(token.split('.')[1], 'base64url').toString('utf8'));
    if (!Number.isSafeInteger(claims.exp)) return null;
    const expiresAt = claims.exp * 1000;
    return Number.isSafeInteger(expiresAt) && expiresAt > 0 ? expiresAt : null;
  } catch {
    return null;
  }
}

export function isAuthTokenUsable(token, now = Date.now()) {
  const expiresAt = getAuthTokenExpiry(token);
  return expiresAt !== null && expiresAt > now;
}
