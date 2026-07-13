const { app, BrowserWindow, WebContentsView, ipcMain, session } = require('electron');
const path = require('path');
const fs = require('fs');
const { spawn } = require('child_process');
const readline = require('readline');

let mainWindow = null;
let youtubeView = null;
let youtubeAttached = false;
let nativeProcess = null;
let nativeReady = false;
let nextRequestId = 1;
const pending = new Map();
let savedAudioSettings = null;
const settingsFile = path.join(app.getPath('userData'), 'audio-settings.json');

function nativeExePath() {
  const exe = 'LiveVocalNative.exe';
  return app.isPackaged
    ? path.join(process.resourcesPath, 'native', exe)
    : path.join(__dirname, '..', 'native', 'build', 'LiveVocalNative_artefacts', 'Release', exe);
}

function loadAppSettings() {
  try {
    if (!fs.existsSync(settingsFile)) return null;
    const json = fs.readFileSync(settingsFile, 'utf8');
    return JSON.parse(json);
  } catch (error) {
    console.warn('Unable to read app settings:', error);
    return null;
  }
}

function saveAppSettings(settings) {
  try {
    fs.mkdirSync(path.dirname(settingsFile), { recursive: true });
    fs.writeFileSync(settingsFile, JSON.stringify(settings, null, 2), 'utf8');
    savedAudioSettings = settings;
    return true;
  } catch (error) {
    console.error('Unable to save app settings:', error);
    return false;
  }
}

function sendNative(command, payload = {}) {
  return new Promise((resolve, reject) => {
    if (!nativeProcess || !nativeReady) {
      reject(new Error('Native DSP engine is not running.'));
      return;
    }

    const id = nextRequestId++;
    pending.set(id, { resolve, reject });

    nativeProcess.stdin.write(JSON.stringify({ id, command, payload }) + '\n');

    setTimeout(() => {
      const item = pending.get(id);
      if (item) {
        pending.delete(id);
        item.reject(new Error(`Native command timed out: ${command}`));
      }
    }, 5000);
  });
}

function startNativeEngine() {
  const exe = nativeExePath();

  if (!fs.existsSync(exe)) {
    console.warn('Native engine not found:', exe);
    return;
  }

  nativeProcess = spawn(exe, [], {
    windowsHide: true,
    stdio: ['pipe', 'pipe', 'pipe']
  });

  const stdout = readline.createInterface({ input: nativeProcess.stdout });
  stdout.on('line', (line) => {
    try {
      const message = JSON.parse(line);

      if (message.event === 'ready') {
        nativeReady = true;
        mainWindow?.webContents.send('native-status', {
          running: true,
          message: 'DSP đang hoạt động ẩn bên trong'
        });
        if (savedAudioSettings) {
          sendNative('setAudioDevice', savedAudioSettings).catch((error) => {
            console.error('Unable to restore saved audio settings:', error);
          });
        }
        return;
      }

      if (message.event) {
        mainWindow?.webContents.send('native-event', message);
        return;
      }

      if (message.id && pending.has(message.id)) {
        const item = pending.get(message.id);
        pending.delete(message.id);
        message.ok ? item.resolve(message.data) : item.reject(new Error(message.error || 'Native error'));
      }
    } catch (error) {
      console.error('Invalid native response:', line, error);
    }
  });

  nativeProcess.stderr.on('data', (data) => {
    console.error('[Native]', data.toString());
  });

  nativeProcess.on('exit', (code) => {
    nativeReady = false;
    nativeProcess = null;
    mainWindow?.webContents.send('native-status', {
      running: false,
      message: `DSP engine stopped (${code ?? 'unknown'})`
    });
  });
}

function youtubeBounds() {
  if (!mainWindow) return { x: 248, y: 72, width: 900, height: 560 };
  const [width, height] = mainWindow.getContentSize();
  const left = 246;
  const right = 304;
  const top = 72;
  const bottom = 282;

  return {
    x: left,
    y: top,
    width: Math.max(420, width - left - right),
    height: Math.max(260, height - top - bottom)
  };
}

function createWindow() {
  mainWindow = new BrowserWindow({
    width: 1600,
    height: 900,
    minWidth: 1280,
    minHeight: 720,
    backgroundColor: '#080b12',
    title: 'LIVE VOCAL PRO',
    webPreferences: {
      preload: path.join(__dirname, 'preload.js'),
      contextIsolation: true,
      nodeIntegration: false,
      sandbox: true
    }
  });

  mainWindow.setMenuBarVisibility(false);
  mainWindow.loadFile(path.join(__dirname, '..', 'renderer', 'index.html'));

  youtubeView = new WebContentsView({
    webPreferences: {
      partition: 'persist:youtube',
      contextIsolation: true,
      nodeIntegration: false,
      sandbox: true
    }
  });

  mainWindow.contentView.addChildView(youtubeView);
  youtubeAttached = true;
  youtubeView.setBounds(youtubeBounds());

  youtubeView.webContents.setWindowOpenHandler(({ url }) => {
    if (url.startsWith('https://www.youtube.com/') || url.startsWith('https://accounts.google.com/')) {
      youtubeView.webContents.loadURL(url);
    }
    return { action: 'deny' };
  });

  youtubeView.webContents.on('will-navigate', (event, url) => {
    const allowed =
      url.startsWith('https://www.youtube.com/') ||
      url.startsWith('https://accounts.google.com/') ||
      url.startsWith('https://consent.youtube.com/');
    if (!allowed) event.preventDefault();
  });

  youtubeView.webContents.loadURL('https://www.youtube.com/');

  mainWindow.on('resize', () => {
    youtubeView?.setBounds(youtubeBounds());
  });

  mainWindow.on('closed', () => {
    youtubeView?.webContents.close();
    youtubeView = null;
    youtubeAttached = false;
    mainWindow = null;
  });
}

app.whenReady().then(() => {
  session.defaultSession.setPermissionRequestHandler((_webContents, permission, callback) => {
    callback(permission === 'media');
  });

  savedAudioSettings = loadAppSettings();
  createWindow();
  startNativeEngine();

  app.on('activate', () => {
    if (BrowserWindow.getAllWindows().length === 0) createWindow();
  });
});

app.on('before-quit', () => {
  try {
    nativeProcess?.stdin.write(JSON.stringify({ id: 0, command: 'shutdown', payload: {} }) + '\n');
  } catch {}
  nativeProcess?.kill();
});

app.on('window-all-closed', () => {
  if (process.platform !== 'darwin') app.quit();
});

ipcMain.handle('native-command', async (_event, command, payload) => {
  return sendNative(command, payload);
});

ipcMain.handle('app-settings', async (_event, action, payload) => {
  if (action === 'load') {
    return loadAppSettings();
  }

  if (action === 'save') {
    const success = saveAppSettings(payload || {});
    return { success };
  }

  return { success: false, error: 'Unknown app-settings action' };
});

ipcMain.handle('youtube-home', async () => {
  await youtubeView.webContents.loadURL('https://www.youtube.com/');
  return true;
});

ipcMain.handle('youtube-back', async () => {
  if (youtubeView.webContents.navigationHistory.canGoBack()) {
    youtubeView.webContents.navigationHistory.goBack();
  }
  return true;
});

ipcMain.handle('youtube-forward', async () => {
  if (youtubeView.webContents.navigationHistory.canGoForward()) {
    youtubeView.webContents.navigationHistory.goForward();
  }
  return true;
});

ipcMain.handle('youtube-reload', async () => {
  youtubeView?.webContents.reload();
  return true;
});

ipcMain.handle('youtube-visible', async (_event, visible) => {
  if (!youtubeView || !mainWindow) return false;
  if (visible) {
    if (!youtubeAttached) {
      mainWindow.contentView.addChildView(youtubeView);
      youtubeAttached = true;
    }
    youtubeView.setBounds(youtubeBounds());
  } else if (youtubeAttached) {
    try { mainWindow.contentView.removeChildView(youtubeView); } catch {}
    youtubeAttached = false;
  }
  return true;
});
