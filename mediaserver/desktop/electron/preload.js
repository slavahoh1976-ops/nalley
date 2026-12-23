// Мост между программой (web/index.html) и системой: дисплеи, окна выхода, обновление.
"use strict";
const { ipcRenderer } = require("electron");
window.PS_NATIVE = {
  platform: process.platform === "darwin" ? "mac" : "windows",
  displays: () => ipcRenderer.invoke("ms-displays-info"),
  prepOutput: (id) => ipcRenderer.invoke("ms-output-prep", String(id)),
  closeOutputs: () => ipcRenderer.send("ms-output-close-all"),
  onDisplayEvent: (fn) => { ipcRenderer.removeAllListeners("ms-display-event"); ipcRenderer.on("ms-display-event", (e, ev) => fn(ev || {})); },
  updateKind: () => ipcRenderer.invoke("ms-update-kind"),
  update: (u) => ipcRenderer.invoke("ms-update", { url: String(u.url), name: String(u.name), sha256: String(u.sha256 || "") }),
  onUpdateProgress: (fn) => { ipcRenderer.removeAllListeners("ms-update-progress"); ipcRenderer.on("ms-update-progress", (e, p) => fn(p)); }
};
