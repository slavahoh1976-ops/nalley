// Мост между программой (web/index.html) и системой: дисплеи, окна выхода, обновление.
"use strict";
const { ipcRenderer, webUtils } = require("electron");
const { pathToFileURL } = require("url");
window.PS_NATIVE = {
  platform: process.platform === "darwin" ? "mac" : "windows",
  displays: () => ipcRenderer.invoke("ms-displays-info"),
  prepOutput: (id) => ipcRenderer.invoke("ms-output-prep", String(id)),
  closeOutputs: () => ipcRenderer.send("ms-output-close-all"),
  onDisplayEvent: (fn) => { ipcRenderer.removeAllListeners("ms-display-event"); ipcRenderer.on("ms-display-event", (e, ev) => fn(ev || {})); },
  pathOf: (file) => { try { return webUtils.getPathForFile(file) || ""; } catch (e) { return ""; } },
  fileUrl: (p) => pathToFileURL(String(p)).href,
  artCfg: (c) => ipcRenderer.invoke("ms-artc-cfg", c), fwCheck: (p) => ipcRenderer.invoke("ms-fw-check", p), fwAllow: (p) => ipcRenderer.invoke("ms-fw-allow", p),
  artTC: (on, fn) => { ipcRenderer.removeAllListeners("ms-artc-tc"); if (on) ipcRenderer.on("ms-artc-tc", (e, t) => fn(t)); return ipcRenderer.invoke("ms-artc", !!on); },
  ffServer: () => ipcRenderer.invoke("ms-ff"),
  ffProbe: (p) => ipcRenderer.invoke("ms-ff-probe", String(p)),
  outEngine: (m) => ipcRenderer.invoke("ms-out-engine", String(m)),
  outStats: () => ipcRenderer.invoke("ms-out-stats"),
  oscCfg: (c) => ipcRenderer.invoke("ms-osc-cfg", c),
  oscSend: (addr, args) => ipcRenderer.send("ms-osc-send", String(addr), args || []),
  onOsc: (fn) => { ipcRenderer.removeAllListeners("ms-osc"); ipcRenderer.on("ms-osc", (e, v) => fn(v || {})); },
  dmxCfg: (c) => ipcRenderer.invoke("ms-dmx-cfg", c),
  onDmx: (fn) => { ipcRenderer.removeAllListeners("ms-dmx"); ipcRenderer.on("ms-dmx", (e, v) => fn(v || {})); },
  netInfo: () => ipcRenderer.invoke("ms-net-info"),
  eng: (cmd, arg) => ipcRenderer.invoke("ms-eng", String(cmd), arg == null ? null : arg),
  engSet: (m) => ipcRenderer.send("ms-eng-set", m),
  wave: (file) => ipcRenderer.invoke("ms-wave", file),
  diag: (d, vids) => ipcRenderer.invoke("ms-diag", d, vids),
  cams: () => ipcRenderer.invoke("ms-cams"),  // камеры DirectShow для движка
  audioWav: (file) => ipcRenderer.invoke("ms-audio-wav", file),  // звук клипа DXV/HAP → WAV  // диагностика файлом в «Загрузки»  // огибающая звука клипа (или null)
  engPix: (id, w, h, px) => ipcRenderer.send("ms-eng-pix", id, w, h, px),  // картинка генератора (RGBA без умножения на альфу)
  onEngErr: (fn) => { ipcRenderer.removeAllListeners("ms-eng-err"); ipcRenderer.on("ms-eng-err", (e, v) => fn(String(v || ""))); },
  onOutFallback: (fn) => { ipcRenderer.removeAllListeners("ms-out-fallback"); ipcRenderer.on("ms-out-fallback", (e, v) => fn(v || {})); },
  tcAvail: () => ipcRenderer.invoke("ms-tc-avail"),
  tcStart: (j) => ipcRenderer.invoke("ms-tc-start", j),
  tcCancel: (id) => ipcRenderer.invoke("ms-tc-cancel", String(id)),
  onTc: (fn) => { ipcRenderer.removeAllListeners("ms-tc-ev"); ipcRenderer.on("ms-tc-ev", (e, ev) => fn(ev || {})); },
  updateKind: () => ipcRenderer.invoke("ms-update-kind"),
  update: (u) => ipcRenderer.invoke("ms-update", { url: String(u.url), name: String(u.name), sha256: String(u.sha256 || "") }),
  onUpdateProgress: (fn) => { ipcRenderer.removeAllListeners("ms-update-progress"); ipcRenderer.on("ms-update-progress", (e, p) => fn(p)); }
};
