import { randomBytes } from 'node:crypto';
import { access, readFile, rename, rm, writeFile } from 'node:fs/promises';
import { readFileSync } from 'node:fs';
import { networkInterfaces } from 'node:os';
import path from 'node:path';
import { app, BrowserWindow, dialog, ipcMain, safeStorage, screen, shell } from 'electron';
import updaterModule from 'electron-updater';
import { fileURLToPath } from 'node:url';
import { getAuthTokenExpiry, isAuthTokenUsable } from './auth-session.js';

const { autoUpdater } = updaterModule;
const directory = path.dirname(fileURLToPath(import.meta.url));
const appName = 'LightSync Studio';
const authOrigin = 'https://lightsync-app.onrender.com';
const updateCheckTimeoutMs = 5000;
const accountCheckTimeoutMs = 5000;
const lanSharingArgument = '--lightsync-share-phones';
const desktopChromeCss = readFileSync(path.join(directory, 'chrome.css'), 'utf8');
let mainWindow = null;
let startupWindow = null;
let lightSyncServer = null;
let quitting = false;
let startupChecks = {};
let startupUpdateCheck = null;

app.setName(appName);
if (app.isPackaged) {
  autoUpdater.autoDownload = false;
  autoUpdater.autoInstallOnAppQuit = false;
  autoUpdater.allowPrerelease = true;
  autoUpdater.channel = 'dev';
}

const hasSingleInstanceLock = app.requestSingleInstanceLock();
if (!hasSingleInstanceLock) app.quit();

function isPrivateIPv4(address) {
  const octets = address.split('.').map(Number);
  return octets.length === 4 && octets.every((octet) => Number.isInteger(octet) && octet >= 0 && octet <= 255)
    && (octets[0] === 10
      || (octets[0] === 172 && octets[1] >= 16 && octets[1] <= 31)
      || (octets[0] === 192 && octets[1] === 168));
}

function findPrivateIPv4() {
  for (const addresses of Object.values(networkInterfaces())) {
    for (const address of addresses || []) {
      if (address.family === 'IPv4' && !address.internal && isPrivateIPv4(address.address)) return address.address;
    }
  }
  return null;
}

function installDesktopChrome(window) {
  window.webContents.on('did-finish-load', () => {
    void window.webContents.insertCSS(desktopChromeCss).catch((error) => {
      console.error('LightSync Studio could not apply its desktop window chrome:', error);
    });
    window.webContents.send('lightsync:startup-status', startupChecks);
  });
}

function isGoogleAuthUrl(target) {
  return target.protocol === 'https:' && target.hostname === 'accounts.google.com';
}

function createStartupWindow() {
  const { width: availableWidth, height: availableHeight } = screen.getPrimaryDisplay().workAreaSize;
  const width = Math.min(960, Math.max(680, availableWidth - 80));
  const height = Math.min(760, Math.max(560, availableHeight - 80));
  const window = new BrowserWindow({
    width,
    height,
    minWidth: Math.min(680, width),
    minHeight: Math.min(560, height),
    center: true,
    resizable: true,
    fullscreen: false,
    kiosk: false,
    frame: false,
    title: appName,
    autoHideMenuBar: true,
    backgroundColor: '#08080b',
    show: false,
    webPreferences: {
      preload: path.join(directory, 'preload.cjs'),
      contextIsolation: true,
      nodeIntegration: false,
      sandbox: true,
      webSecurity: true,
    },
  });
  window.setMenuBarVisibility(false);
  installDesktopChrome(window);
  window.webContents.setWindowOpenHandler(({ url }) => {
    try {
      const target = new URL(url);
      if (target.origin === authOrigin || isGoogleAuthUrl(target) || url === 'about:blank') return { action: 'allow' };
      if (['https:', 'http:'].includes(target.protocol)) void shell.openExternal(target.href);
    } catch {}
    return { action: 'deny' };
  });
  window.once('ready-to-show', () => window.show());
  window.once('closed', () => {
    if (startupWindow === window) startupWindow = null;
    if (!mainWindow && !quitting) app.quit();
  });
  return window;
}

function setStartupStatus(name, state, label) {
  startupChecks[name] = { state, label };
  startupWindow?.webContents.send('lightsync:startup-status', { [name]: startupChecks[name] });
}

function loadStartupPage(window) {
  return window.loadFile(path.join(directory, 'startup.html'));
}

ipcMain.handle('lightsync:window-control', (event, action) => {
  if (event.senderFrame !== event.sender.mainFrame) throw new Error('Window controls must come from the main frame');
  const window = BrowserWindow.fromWebContents(event.sender);
  if (!window || (window !== startupWindow && window !== mainWindow)) {
    throw new Error('Window controls are available only in LightSync Studio');
  }
  if (action === 'close') window.close();
  else if (action === 'minimize') window.minimize();
  else if (action === 'toggle-maximize') {
    if (window.isMaximized()) window.unmaximize();
    else window.maximize();
  } else {
    throw new Error('Unknown window control action');
  }
  return true;
});

function installCapabilityBridge(expectedOrigin, shareAvailable, sharingEnabled) {
  ipcMain.handle('lightsync:local-capability', (event) => {
    if (event.senderFrame !== event.sender.mainFrame) throw new Error('Capability requests must come from the main app page');
    let senderUrl;
    try {
      senderUrl = new URL(event.senderFrame.url);
    } catch {
      throw new Error('Capability request is not from LightSync Studio');
    }
    if (senderUrl.origin !== expectedOrigin || senderUrl.pathname !== '/host') {
      throw new Error('Local show management is available only in the desktop controller');
    }
    return process.env.LIGHTSYNC_DESKTOP_BOOTSTRAP_KEY;
  });
  ipcMain.handle('lightsync:set-lan-sharing', async (event, enabled) => {
    if (event.senderFrame !== event.sender.mainFrame) throw new Error('Sharing controls must come from the main app page');
    const window = BrowserWindow.fromWebContents(event.sender);
    if (window !== mainWindow) throw new Error('Sharing controls are available only in LightSync Studio');
    let senderUrl;
    try {
      senderUrl = new URL(event.senderFrame.url);
    } catch {
      throw new Error('Sharing controls must come from the LightSync Studio controller');
    }
    if (senderUrl.origin !== expectedOrigin || senderUrl.pathname !== '/host') {
      throw new Error('Sharing controls are available only in the desktop controller');
    }
    if (typeof enabled !== 'boolean') throw new Error('Choose whether to enable or disable Wi-Fi sharing');
    if (enabled === sharingEnabled) return false;
    if (enabled && !shareAvailable) throw new Error('No private Wi-Fi address is available right now');

    const choice = await dialog.showMessageBox(window, {
      type: 'warning',
      title: appName,
      message: enabled ? 'Restart LightSync Studio to enable Wi-Fi sharing?' : 'Restart LightSync Studio to turn off Wi-Fi sharing?',
      detail: 'Restarting closes any active room and disconnects its guests. Sharing is limited to this computer’s detected private Wi-Fi address, and a normal next launch returns to this-computer-only mode.',
      buttons: [enabled ? 'Restart and share' : 'Restart and turn off sharing', 'Cancel'],
      defaultId: 1,
      cancelId: 1,
    });
    if (choice.response !== 0) return false;

    const args = process.argv.slice(1).filter((argument) => argument !== lanSharingArgument);
    if (enabled) args.push(lanSharingArgument);
    app.relaunch({ args });
    app.quit();
    return true;
  });
}

async function fetchDesktopUpdateStatus() {
  if (!app.isPackaged) return { status: 'skipped' };
  let timeout;
  let result;
  try {
    result = await Promise.race([
      autoUpdater.checkForUpdates(),
      new Promise((resolve) => {
        timeout = setTimeout(() => resolve(null), updateCheckTimeoutMs);
      }),
    ]);
  } catch (error) {
    console.warn('LightSync Studio could not check for updates:', error);
    return { status: 'unavailable' };
  } finally {
    if (timeout) clearTimeout(timeout);
  }

  if (!result) {
    console.warn('LightSync Studio update check timed out');
    return { status: 'unavailable' };
  }
  return { status: result.isUpdateAvailable ? 'available' : 'current', result };
}

async function checkForDesktopUpdates(window, updateCheck) {
  if (!app.isPackaged || !updateCheck || updateCheck.status !== 'available' || window.isDestroyed()) return;
  const result = updateCheck.result;
  const downloadChoice = await dialog.showMessageBox(window, {
    type: 'info',
    title: appName,
    message: `Development update ${result.updateInfo.version} is available.`,
    detail: 'Download the latest build from the LightSync Studio PC development branch on GitHub?',
    buttons: ['Download update', 'Not now'],
    defaultId: 0,
    cancelId: 1,
  });
  if (downloadChoice.response !== 0 || window.isDestroyed()) return;

  try {
    await autoUpdater.downloadUpdate();
  } catch (error) {
    console.error('LightSync Studio could not download the update:', error);
    if (!window.isDestroyed()) {
      await dialog.showMessageBox(window, {
        type: 'warning',
        title: appName,
        message: 'The update could not be downloaded.',
        detail: 'LightSync Studio will keep running. Try again the next time you open it.',
        buttons: ['OK'],
      });
    }
    return;
  }

  if (window.isDestroyed()) return;
  const installChoice = await dialog.showMessageBox(window, {
    type: 'info',
    title: appName,
    message: 'The update is ready to install.',
    detail: 'Restarting will stop the current local show and install the update.',
    buttons: ['Restart and install', 'Later'],
    defaultId: 1,
    cancelId: 1,
  });
  if (installChoice.response !== 0) return;

  try {
    if (lightSyncServer?.closeLightSyncServer) {
      await lightSyncServer.closeLightSyncServer();
      lightSyncServer = null;
    }
  } catch (error) {
    console.error('LightSync Studio could not stop its local server for the update:', error);
    await dialog.showMessageBox(window, {
      type: 'error',
      title: appName,
      message: 'The update could not be installed safely.',
      detail: 'The local server could not be stopped. Close the app and try again later.',
      buttons: ['OK'],
    });
    return;
  }

  quitting = true;
  autoUpdater.quitAndInstall();
}

async function checkRequiredFiles() {
  const appRoot = app.getAppPath();
  const requiredFiles = [
    'electron/preload.cjs',
    'electron/chrome.css',
    'electron/startup.html',
    'src/server.js',
    'public/operator.html',
    'public/styles.css',
    'dist/lightsync-studio.ico',
  ];
  for (const file of requiredFiles) await access(path.join(appRoot, file));
}

function authCachePath() {
  return path.join(app.getPath('userData'), 'auth-session.bin');
}

async function deleteCachedAuthToken() {
  await rm(authCachePath(), { force: true });
}

async function readCachedAuthToken() {
  let encrypted;
  try {
    encrypted = await readFile(authCachePath());
  } catch (error) {
    if (error.code === 'ENOENT') return null;
    throw error;
  }
  if (!safeStorage.isEncryptionAvailable()) throw new Error('Windows secure storage is unavailable; LightSync cannot safely reuse a sign-in.');

  try {
    const stored = JSON.parse(safeStorage.decryptString(encrypted));
    const expiry = getAuthTokenExpiry(stored?.token);
    if (stored?.version !== 1 || expiry === null || stored.expiresAt !== expiry || expiry <= Date.now()) {
      await deleteCachedAuthToken();
      return null;
    }
    return stored.token;
  } catch (error) {
    console.warn('LightSync Studio discarded an unreadable cached sign-in:', error);
    await deleteCachedAuthToken();
    return null;
  }
}

async function writeCachedAuthToken(token) {
  if (!safeStorage.isEncryptionAvailable()) throw new Error('Windows secure storage is unavailable; LightSync cannot safely save a sign-in.');
  const expiresAt = getAuthTokenExpiry(token);
  if (expiresAt === null || expiresAt <= Date.now()) throw new Error('The LightSync sign-in token is invalid or expired.');

  const cachePath = authCachePath();
  const temporaryPath = `${cachePath}.${randomBytes(8).toString('hex')}.tmp`;
  const encrypted = safeStorage.encryptString(JSON.stringify({ version: 1, token, expiresAt }));
  try {
    await writeFile(temporaryPath, encrypted, { flag: 'wx', mode: 0o600 });
    await rename(temporaryPath, cachePath);
  } catch (error) {
    await rm(temporaryPath, { force: true });
    throw error;
  }
}

async function requestWithTimeout(url, options = {}) {
  const controller = new AbortController();
  const timeout = setTimeout(() => controller.abort(), accountCheckTimeoutMs);
  try {
    return await fetch(url, { ...options, signal: controller.signal });
  } finally {
    clearTimeout(timeout);
  }
}

async function verifyAuthTokenOnline(token) {
  if (!isAuthTokenUsable(token)) throw new Error('The LightSync sign-in token is invalid or expired.');
  const response = await requestWithTimeout(`${authOrigin}/api/auth/me`, {
    headers: { Authorization: `Bearer ${token}`, Accept: 'application/json' },
    cache: 'no-store',
  });
  if (response.status === 401 || response.status === 403) throw new Error('LightSync could not verify this sign-in. Please sign in again.');
  if (!response.ok) throw new Error(`LightSync account verification failed with HTTP ${response.status}.`);
  const account = await response.json();
  if (!account?.user) throw new Error('LightSync did not confirm a signed-in account.');
  return account.user;
}

async function verifyCachedAuthToken(token) {
  if (!isAuthTokenUsable(token)) {
    await deleteCachedAuthToken();
    return null;
  }
  let response;
  try {
    response = await requestWithTimeout(`${authOrigin}/api/auth/me`, {
      headers: { Authorization: `Bearer ${token}`, Accept: 'application/json' },
      cache: 'no-store',
    });
  } catch (error) {
    if (error instanceof TypeError || error.name === 'AbortError' || error.name === 'TimeoutError') {
      return { token, offline: true };
    }
    throw error;
  }
  if (response.status === 401 || response.status === 403) {
    await deleteCachedAuthToken();
    return null;
  }
  if (response.status >= 500) return { token, offline: true };
  if (!response.ok) throw new Error(`LightSync account verification failed with HTTP ${response.status}.`);
  const account = await response.json();
  if (!account?.user) {
    await deleteCachedAuthToken();
    return null;
  }
  return { token, offline: false };
}

async function captureHostedSignIn(window) {
  const token = await window.webContents.executeJavaScript(`(async () => {
    const response = await fetch('/api/auth/token', {
      method: 'GET',
      credentials: 'include',
      cache: 'no-store',
      headers: { Accept: 'application/json' },
    });
    if (!response.ok) throw new Error('Could not retrieve the LightSync sign-in token.');
    const payload = await response.json();
    if (typeof payload?.token !== 'string') throw new Error('LightSync returned an invalid sign-in token.');
    return payload.token;
  })()`, true);
  await verifyAuthTokenOnline(token);
  await writeCachedAuthToken(token);
  return { token, offline: false };
}

function loadHostedSignIn(window) {
  return new Promise((resolve, reject) => {
    let handlingCompletion = false;
    const cleanup = () => {
      window.webContents.removeListener('will-navigate', onNavigation);
      window.webContents.removeListener('will-redirect', onNavigation);
      window.removeListener('closed', onClosed);
    };
    const onClosed = () => {
      cleanup();
      resolve(null);
    };
    const onNavigation = (event, targetUrl) => {
      let target;
      try {
        target = new URL(targetUrl);
      } catch {
        event.preventDefault();
        return;
      }
      if (target.origin === authOrigin && target.pathname.replace(/\/$/, '') === '/host') {
        event.preventDefault();
        if (handlingCompletion) return;
        handlingCompletion = true;
        setStartupStatus('account', 'checking', 'Verifying sign-in');
        void captureHostedSignIn(window).then((session) => {
          cleanup();
          resolve(session);
        }, (error) => {
          cleanup();
          reject(error);
        });
        return;
      }
      if (target.origin === authOrigin || isGoogleAuthUrl(target) || target.href === 'about:blank') return;
      event.preventDefault();
      if (['https:', 'http:'].includes(target.protocol)) void shell.openExternal(target.href);
    };
    window.webContents.on('will-navigate', onNavigation);
    window.webContents.on('will-redirect', onNavigation);
    window.loadURL(`${authOrigin}/login`).catch((error) => {
      cleanup();
      reject(error);
    });
  });
}

async function authenticateWithHostedAccount(window) {
  while (!window.isDestroyed()) {
    try {
      return await loadHostedSignIn(window);
    } catch (error) {
      console.error('LightSync Studio could not complete account sign-in:', error);
      if (window.isDestroyed()) return null;
      const choice = await dialog.showMessageBox(window, {
        type: 'warning',
        title: appName,
        message: 'LightSync could not verify your account.',
        detail: `${error.message}\n\nAn internet connection is required to sign in or renew an expired session.`,
        buttons: ['Retry sign-in', 'Exit'],
        defaultId: 0,
        cancelId: 1,
      });
      if (choice.response !== 0) return null;
    }
  }
  return null;
}

function createMainWindow(serverOrigin) {
  const { width: availableWidth, height: availableHeight } = screen.getPrimaryDisplay().workAreaSize;
  const width = Math.max(720, Math.min(1440, availableWidth - 80));
  const height = Math.max(560, Math.min(960, availableHeight - 80));
  const window = new BrowserWindow({
    width,
    height,
    minWidth: Math.min(960, width),
    minHeight: Math.min(680, height),
    center: true,
    fullscreen: false,
    frame: false,
    title: appName,
    backgroundColor: '#090909',
    show: false,
    autoHideMenuBar: true,
    icon: path.join(directory, '..', 'dist', 'lightsync-studio.ico'),
    webPreferences: {
      preload: path.join(directory, 'preload.cjs'),
      contextIsolation: true,
      nodeIntegration: false,
      sandbox: true,
      webSecurity: true,
      devTools: !app.isPackaged,
    },
  });
  window.setMenuBarVisibility(false);
  installDesktopChrome(window);
  window.webContents.setWindowOpenHandler(({ url }) => {
    try {
      const target = new URL(url);
      if (target.origin === serverOrigin) void window.loadURL(target.href);
      else if (['https:', 'http:'].includes(target.protocol)) void shell.openExternal(target.href);
    } catch {}
    return { action: 'deny' };
  });
  window.webContents.on('will-navigate', (event, targetUrl) => {
    let target;
    try {
      target = new URL(targetUrl);
    } catch {
      event.preventDefault();
      return;
    }
    if (target.origin === serverOrigin) return;
    event.preventDefault();
    if (['https:', 'http:'].includes(target.protocol)) void shell.openExternal(target.href);
  });
  window.once('closed', () => {
    if (mainWindow === window) {
      mainWindow = null;
      app.quit();
    }
  });
  window.once('ready-to-show', () => {
    window.show();
    if (startupWindow && !startupWindow.isDestroyed()) startupWindow.close();
    startupWindow = null;
    if (app.isPackaged) {
      void checkForDesktopUpdates(window, startupUpdateCheck).catch((error) => {
        console.error('LightSync Studio update prompt failed:', error);
      });
    }
  });
  void window.loadURL(`${serverOrigin}/host`);
  return window;
}

app.whenReady().then(async () => {
  if (!hasSingleInstanceLock) return;
  const shareHost = findPrivateIPv4();
  const shareRequested = process.argv.includes(lanSharingArgument);
  const sharingEnabled = shareRequested && !!shareHost;
  startupWindow = createStartupWindow();

  setStartupStatus('files', 'checking', 'Checking');
  try {
    await checkRequiredFiles();
    setStartupStatus('files', 'complete', 'Ready');
  } catch (error) {
    console.error('LightSync Studio is missing a required application file:', error);
    await dialog.showMessageBox(startupWindow, {
      type: 'error',
      title: appName,
      message: 'LightSync Studio could not verify its application files.',
      detail: 'Repair or reinstall the app, then try again.',
      buttons: ['Exit'],
    });
    app.quit();
    return;
  }

  await loadStartupPage(startupWindow);

  setStartupStatus('updates', 'checking', app.isPackaged ? 'Checking' : 'Development build');
  const updatePromise = fetchDesktopUpdateStatus().then((check) => {
    startupUpdateCheck = check;
    const state = check.status === 'available' ? 'attention' : check.status === 'unavailable' ? 'attention' : 'complete';
    const label = check.status === 'available'
      ? 'Update available'
      : check.status === 'unavailable'
        ? 'Check unavailable'
        : check.status === 'skipped'
          ? 'Not packaged'
          : 'Up to date';
    setStartupStatus('updates', state, label);
    return check;
  });

  setStartupStatus('account', 'checking', 'Checking');
  let cachedToken;
  try {
    cachedToken = await readCachedAuthToken();
  } catch (error) {
    console.error('LightSync Studio could not access secure sign-in storage:', error);
    await dialog.showMessageBox(startupWindow, {
      type: 'error',
      title: appName,
      message: 'Secure sign-in storage is unavailable.',
      detail: error.message,
      buttons: ['Exit'],
    });
    app.quit();
    return;
  }

  let authSession = null;
  if (cachedToken) {
    try {
      authSession = await verifyCachedAuthToken(cachedToken);
    } catch (error) {
      console.error('LightSync Studio could not check the saved account session:', error);
      await dialog.showMessageBox(startupWindow, {
        type: 'error',
        title: appName,
        message: 'LightSync could not check the saved account session.',
        detail: error.message,
        buttons: ['Exit'],
      });
      app.quit();
      return;
    }
  }

  if (authSession) {
    setStartupStatus('account', 'complete', authSession.offline ? 'Valid offline session' : 'Verified');
  } else {
    setStartupStatus('account', 'attention', 'Sign-in required');
    authSession = await authenticateWithHostedAccount(startupWindow);
    if (!authSession) {
      app.quit();
      return;
    }
    setStartupStatus('account', 'complete', 'Verified');
  }

  await updatePromise;
  await loadStartupPage(startupWindow);
  if (shareRequested && !shareHost) {
    await dialog.showMessageBox(startupWindow, {
      type: 'warning',
      title: appName,
      message: 'Wi-Fi sharing is unavailable on this network.',
      detail: 'LightSync Studio will open in this-computer-only mode. You can enable Wi-Fi sharing when a private network address is available.',
      buttons: ['Continue'],
    });
  }

  const bootstrapKey = randomBytes(32).toString('base64url');
  process.env.NODE_ENV = 'production';
  process.env.HOST = sharingEnabled ? shareHost : '127.0.0.1';
  process.env.PORT = '30173';
  process.env.DATABASE_URL = '';
  process.env.NEON_AUTH_BASE_URL = '';
  process.env.NEON_AUTH_JWKS_URL = '';
  process.env.PUBLIC_BASE_URL = '';
  process.env.SESSION_SECRET = randomBytes(48).toString('base64url');
  process.env.LOG_LEVEL = 'warn';
  process.env.LIGHTSYNC_DESKTOP_LOCAL_MODE = '1';
  process.env.LIGHTSYNC_DESKTOP_BOOTSTRAP_KEY = bootstrapKey;
  process.env.LIGHTSYNC_DESKTOP_STORE_PATH = path.join(app.getPath('userData'), 'saved-shows.json');
  process.env.LIGHTSYNC_DESKTOP_SHARE_AVAILABLE_HOST = shareHost || '';
  delete process.env.LIGHTSYNC_DESKTOP_SHARE_HOST;
  if (sharingEnabled) process.env.LIGHTSYNC_DESKTOP_SHARE_HOST = shareHost;

  try {
    lightSyncServer = await import('../src/server.js');
    const port = process.env.LIGHTSYNC_SERVER_PORT;
    if (!port) throw new Error('The local LightSync server did not report its assigned port');
    const serverHost = sharingEnabled ? shareHost : '127.0.0.1';
    const serverOrigin = `http://${serverHost}:${port}`;
    installCapabilityBridge(serverOrigin, !!shareHost, sharingEnabled);
    mainWindow = createMainWindow(serverOrigin);
  } catch (error) {
    await dialog.showMessageBox({
      type: 'error',
      title: appName,
      message: 'LightSync Studio could not start its local server.',
      detail: error.message,
      buttons: ['Exit'],
    });
    app.quit();
  }
});

app.on('before-quit', (event) => {
  if (quitting || !lightSyncServer?.closeLightSyncServer) return;
  event.preventDefault();
  quitting = true;
  void lightSyncServer.closeLightSyncServer().finally(() => app.quit());
});
