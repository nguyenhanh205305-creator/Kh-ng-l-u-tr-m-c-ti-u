const { contextBridge, ipcRenderer } = require('electron');

contextBridge.exposeInMainWorld('liveVocal', {
  nativeCommand: (command, payload) => ipcRenderer.invoke('native-command', command, payload),
  appSettings: (action, payload) => ipcRenderer.invoke('app-settings', action, payload),
  youtubeHome: () => ipcRenderer.invoke('youtube-home'),
  youtubeBack: () => ipcRenderer.invoke('youtube-back'),
  youtubeForward: () => ipcRenderer.invoke('youtube-forward'),
  youtubeReload: () => ipcRenderer.invoke('youtube-reload'),
  setYoutubeVisible: (visible) => ipcRenderer.invoke('youtube-visible', visible),
  onNativeStatus: (callback) => ipcRenderer.on('native-status', (_event, data) => callback(data)),
  onNativeEvent: (callback) => ipcRenderer.on('native-event', (_event, data) => callback(data))
});
