'use strict';
const { contextBridge, ipcRenderer, webUtils } = require('electron');

const on = (ch) => (cb) => {
  const h = (_, d) => cb(d);
  ipcRenderer.on(ch, h);
  return () => ipcRenderer.removeListener(ch, h);
};

contextBridge.exposeInMainWorld('api', {
  init: () => ipcRenderer.invoke('app:init'),
  recheck: () => ipcRenderer.invoke('app:recheck'),
  setCfg: (p) => ipcRenderer.invoke('cfg:set', p),
  savePresets: (l) => ipcRenderer.invoke('presets:save', l),
  open: (kind) => ipcRenderer.invoke('dialog:open', kind),
  chooseFolder: (t) => ipcRenderer.invoke('dialog:folder', t),
  playlistSave: (pl) => ipcRenderer.invoke('pl:save', pl),
  playlistOpen: () => ipcRenderer.invoke('pl:open'),
  playlistRead: (f) => ipcRenderer.invoke('pl:read', f),
  expand: (paths) => ipcRenderer.invoke('fs:expand', paths),
  pathOf: (file) => (webUtils && webUtils.getPathForFile ? webUtils.getPathForFile(file) : file.path),
  probe: (p) => ipcRenderer.invoke('media:probe', p),
  wave: (p, dur) => ipcRenderer.invoke('media:wave', p, dur),
  waveStop: () => ipcRenderer.invoke('media:waveStop'),
  url: (p) => ipcRenderer.invoke('media:url', p),
  proxy: (p, mode, alpha) => ipcRenderer.invoke('media:proxy', p, mode, alpha),
  renderPreview: (spec) => ipcRenderer.invoke('preview:render', spec),
  startJob: (spec) => ipcRenderer.invoke('job:start', spec),
  cancelJob: (id) => ipcRenderer.invoke('job:cancel', id),
  showItem: (p) => ipcRenderer.invoke('shell:show', p),
  openPath: (p) => ipcRenderer.invoke('shell:open', p),
  displays: () => ipcRenderer.invoke('displays:list'),
  openOutput: (id, opts) => ipcRenderer.invoke('output:open', id, opts),
  closeOutput: () => ipcRenderer.invoke('output:close'),
  outputCmd: (c) => ipcRenderer.send('output:cmd', c),
  outputState: (s) => ipcRenderer.send('output:state', s),
  ndiStart: (cfg) => ipcRenderer.invoke('ndi:start', cfg),
  ndiStop: () => ipcRenderer.invoke('ndi:stop'),
  ndiAudio: (a) => ipcRenderer.send('ndi:audio', a),
  onNdiStatus: on('ndi:status'),
  updateKind: () => ipcRenderer.invoke('upd:kind'),
  latestRelease: () => ipcRenderer.invoke('upd:latest'),
  update: (u) => ipcRenderer.invoke('upd:run', { url: String(u.url), name: String(u.name), sha256: String(u.sha256 || '') }),
  onUpdateProgress: on('upd:progress'),
  openExternal: (url) => ipcRenderer.invoke('shell:external', url),
  onSelftest: on('selftest:run'),
  selftestReply: (r) => ipcRenderer.send('selftest:reply', r),
  frameServer: () => ipcRenderer.invoke('ffs:info'),
  toggleFullscreen: () => ipcRenderer.send('win:fullscreen'),
  onJobStarted: on('job:started'),
  onJobProgress: on('job:progress'),
  onJobDone: on('job:done'),
  onProxyProgress: on('proxy:progress'),
  onPreviewProgress: on('preview:progress'),
  onOutputCmd: on('output:cmd'),
  onOutputState: on('output:state'),
  onOutputClosed: on('output:closed'),
  onDisplaysChanged: on('displays:changed'),
});
