"use strict";
// Медиасервер — сеть: OSC (приём и отправка, как у Resolume), DMX по Art-Net и sACN (E1.31), Art-Net таймкод.
// Art-Net слушается одним сокетом на порту 6454: и таймкод (OpTimeCode), и DMX (OpDmx).
const dgram = require("dgram");
const os = require("os");

// ── OSC 1.0
function oscStr(b, p) { let e = p; while (e < b.length && b[e] !== 0) e++; const s = b.toString("utf8", p, e); return [s, (e + 4) & ~3]; }
function oscParse(b, out = [], depth = 0) {
  if (b.length < 4 || depth > 8) return out;
  if (b.toString("latin1", 0, 8) === "#bundle\0") {
    let p = 16;
    while (p + 4 <= b.length) { const n = b.readInt32BE(p); p += 4; if (n <= 0 || p + n > b.length) break; oscParse(b.subarray(p, p + n), out, depth + 1); p += n; }
    return out;
  }
  let [addr, p] = oscStr(b, 0);
  if (!addr.startsWith("/")) return out;
  const args = [];
  if (p < b.length && b[p] === 44) {
    let tags; [tags, p] = oscStr(b, p);
    for (const t of tags.slice(1)) {
      if (t === "i") { if (p + 4 > b.length) break; args.push(b.readInt32BE(p)); p += 4; }
      else if (t === "f") { if (p + 4 > b.length) break; args.push(b.readFloatBE(p)); p += 4; }
      else if (t === "d") { if (p + 8 > b.length) break; args.push(b.readDoubleBE(p)); p += 8; }
      else if (t === "h") { if (p + 8 > b.length) break; args.push(Number(b.readBigInt64BE(p))); p += 8; }
      else if (t === "s" || t === "S") { let s; [s, p] = oscStr(b, p); args.push(s); }
      else if (t === "b") { if (p + 4 > b.length) break; const n = b.readInt32BE(p); p += 4 + ((n + 3) & ~3); args.push(null); }
      else if (t === "T") args.push(true);
      else if (t === "F") args.push(false);
      else if (t === "N" || t === "I") args.push(null);
      else break;  // неизвестный тип — дальше не читаем
    }
  }
  out.push({ addr, args });
  return out;
}
function pad4(b) { const n = (4 - (b.length % 4)) % 4 || 0; return n ? Buffer.concat([b, Buffer.alloc(n)]) : b; }
function oscS(s) { return pad4(Buffer.concat([Buffer.from(String(s), "utf8"), Buffer.alloc(1)])); }
function oscBuild(addr, args = []) {
  let tags = ",";
  const parts = [];
  for (const a of args) {
    if (a === true) tags += "T";
    else if (a === false) tags += "F";
    else if (typeof a === "string") { tags += "s"; parts.push(oscS(a)); }
    else if (a && typeof a === "object" && a.t === "f") { tags += "f"; const x = Buffer.alloc(4); x.writeFloatBE(+a.v); parts.push(x); }
    else if (Number.isInteger(a)) { tags += "i"; const x = Buffer.alloc(4); x.writeInt32BE(a); parts.push(x); }
    else { tags += "f"; const x = Buffer.alloc(4); x.writeFloatBE(+a || 0); parts.push(x); }
  }
  return Buffer.concat([oscS(addr), oscS(tags), ...parts]);
}

// ── DMX
function artDmx(m) {  // Art-Net OpDmx → {u: адрес порта (Net·SubUni), data}
  if (m.length < 18 || m.toString("latin1", 0, 8) !== "Art-Net\0" || m.readUInt16LE(8) !== 0x5000) return null;
  const u = (m[15] << 8) | m[14], n = Math.min(512, m.readUInt16BE(16), m.length - 18);
  return { u, data: m.subarray(18, 18 + n) };
}
function sacnDmx(m) {  // E1.31 → {u, data}; только пакеты данных (стартовый код 0)
  if (m.length < 126 || m.readUInt16BE(0) !== 0x0010 || m.toString("latin1", 4, 13) !== "ASC-E1.17") return null;
  if (m.readUInt32BE(18) !== 0x00000004 || m[117] !== 0x02 || m[125] !== 0) return null;  // VECTOR_ROOT_E131_DATA, DMP set property
  const u = m.readUInt16BE(113), n = Math.min(512, m.readUInt16BE(123) - 1, m.length - 126);
  return { u, data: m.subarray(126, 126 + Math.max(0, n)) };
}
// ArtPollReply: «Медиасервер» отвечает на опрос Art-Net (ArtPoll) — его находят пульты, узлы и «Генератор таймкода» (кнопка «Найти в сети»)
function artPollReply(ip, ver) {
  const b = Buffer.alloc(239), q = String(ip).split(".").map((x) => x & 255);
  b.write("Art-Net\0", 0, "latin1"); b.writeUInt16LE(0x2100, 8);
  q.forEach((v, i) => { b[10 + i] = v; b[207 + i] = v; });   // IP и BindIp
  b.writeUInt16LE(6454, 14);
  const [vh, vl] = String(ver || "1.0").split(".").map((x) => x | 0); b[16] = vh & 255; b[17] = vl & 255;
  const host = String(os.hostname() || "").replace(/[^\x20-\x7e]/g, "").slice(0, 30);
  b.write("VL Mediaserver", 26, 17, "latin1");                                     // ShortName (18)
  b.write(("VIDEO LAND Mediaserver" + (host ? " - " + host : "")).slice(0, 63), 44, 63, "latin1");   // LongName (64)
  b.write("#0001 [0000] OK", 108, 63, "latin1");                                    // NodeReport
  b[173] = 1; b[174] = 0x80; b[182] = 0x80;   // один порт: принимает из сети Art-Net
  b[200] = 0x02;                              // Style: StMedia — медиасервер
  b[211] = 1;
  return b;
}
const sacnGroup = (u) => `239.255.${(u >> 8) & 255}.${u & 255}`;

class NetIO {
  constructor(emit) {
    this.emit = emit;  // (канал, данные) → в окно программы
    this.osc = { sock: null, port: 0, out: null, outHost: "", outPort: 0, rx: 0, tx: 0, err: "" };
    // Art-Net: карта (ip, "" — все), порт, фильтр отправителя; счётчики — для индикатора в «Настройках → Таймкод»
    this.art = { sock: null, tc: false, dmx: false, rx: 0, err: "", ip: "", port: 6454, from: "", bound: "", pk: 0, tcN: 0, skipped: 0, lastFrom: "", lastTc: "", lastT: 0 };
    this.sacn = { sock: null, unis: [], rx: 0, err: "" };
    this.dmxLast = new Map();  // "proto:u" → {buf, t}
  }
  ips() {
    const r = [];
    const bc = (ip, mask) => { try { const a = ip.split(".").map(Number), m = mask.split(".").map(Number); return a.map((x, i) => (x | (~m[i] & 255)) & 255).join("."); } catch (e) { return ""; } };
    for (const [name, list] of Object.entries(os.networkInterfaces())) for (const a of list || []) if ((a.family === "IPv4" || a.family === 4) && !a.internal) r.push({ name, ip: a.address, bcast: bc(a.address, a.netmask || "255.255.255.0") });
    return r;
  }
  info() {
    return { ips: this.ips(), osc: { in: !!this.osc.sock, port: this.osc.port, out: !!this.osc.out, host: this.osc.outHost, outPort: this.osc.outPort, rx: this.osc.rx, tx: this.osc.tx, err: this.osc.err },
      artnet: { on: !!this.art.sock, tc: this.art.tc, dmx: this.art.dmx, rx: this.art.rx, err: this.art.err, bound: this.art.bound, ip: this.art.ip, port: this.art.port, from: this.art.from,
        pk: this.art.pk, tcN: this.art.tcN, skipped: this.art.skipped, lastFrom: this.art.lastFrom, lastTc: this.art.lastTc, lastAgo: this.art.lastT ? (Date.now() - this.art.lastT) / 1000 : -1 }, sacn: { on: !!this.sacn.sock, unis: this.sacn.unis, rx: this.sacn.rx, err: this.sacn.err } };
  }
  // OSC: {inOn, inPort, outOn, outHost, outPort}
  oscConfig(c) {
    return new Promise((res) => {
      const o = this.osc;
      if (o.out) { try { o.out.close(); } catch (e) { /* */ } o.out = null; }
      if (c.outOn && c.outHost && c.outPort > 0) { o.out = dgram.createSocket("udp4"); o.out.on("error", () => {}); o.outHost = String(c.outHost); o.outPort = c.outPort | 0; }
      const want = c.inOn ? (c.inPort | 0) : 0;
      if (o.sock && o.port === want) return res(this.info().osc);
      if (o.sock) { try { o.sock.close(); } catch (e) { /* */ } o.sock = null; o.port = 0; }
      o.err = "";
      if (!want) return res(this.info().osc);
      const sk = dgram.createSocket({ type: "udp4", reuseAddr: true });
      sk.on("message", (m, ri) => {
        let msgs; try { msgs = oscParse(m); } catch (e) { return; }
        o.rx += msgs.length;
        if (msgs.length) this.emit("ms-osc", { from: ri.address, msgs: msgs.slice(0, 64) });
      });
      sk.on("error", (err) => { o.err = String(err.code || err.message); try { sk.close(); } catch (e) { /* */ } if (o.sock === sk) { o.sock = null; o.port = 0; } res(this.info().osc); });
      sk.bind(want, () => { o.sock = sk; o.port = want; res(this.info().osc); });
    });
  }
  oscSend(addr, args) {
    const o = this.osc;
    if (!o.out || typeof addr !== "string" || !addr.startsWith("/")) return false;
    try { o.out.send(oscBuild(addr, args || []), o.outPort, o.outHost); o.tx++; return true; } catch (e) { return false; }
  }
  // DMX и таймкод: {artnet: bool, tc: bool, sacn: [вселенные]}
  dmxConfig(c) {
    const a = this.art;
    a.tc = !!c.tc; a.dmx = !!c.artnet;
    const ip = String(c.tcIp || "").trim(), port = (c.tcPort | 0) > 0 && (c.tcPort | 0) < 65536 ? c.tcPort | 0 : 6454; a.from = String(c.tcFrom || "").trim();
    if (a.sock && (ip !== a.ip || port !== a.port)) this._artClose();  // другая карта или порт — открыть заново
    a.ip = ip; a.port = port;
    const p1 = (a.tc || a.dmx) ? this._artOpen() : this._artClose();
    const p2 = this._sacn(Array.isArray(c.sacn) ? c.sacn.map((u) => u | 0).filter((u) => u >= 1 && u <= 63999) : []);
    return Promise.all([p1, p2]).then(() => this.info());
  }
  // ответ на ArtPoll: тому, кто спросил (порт 6454), и широковещательно в его подсеть —
  // если генератор на этом же компьютере, Windows отдаёт прямой пакет только одной из программ на порту 6454
  _pollReply(sk, from) {
    try {
      const L = this.ips(), loop = /^127\./.test(from), own = L.find((x) => x.ip === from);
      const same = L.find((x) => x.ip.split(".").slice(0, 3).join(".") === String(from).split(".").slice(0, 3).join("."));
      const me = loop ? "127.0.0.1" : (own || same || L.find((x) => x.ip === this.art.ip) || L[0] || { ip: "127.0.0.1" }).ip;
      const pk = artPollReply(me, this.version);
      sk.send(pk, 6454, from, () => {});
      const bc = loop ? null : (own || same || {}).bcast;
      if (bc) sk.send(pk, 6454, bc, () => {});
      this.art.polls = (this.art.polls || 0) + 1;
    } catch (e) { /* ответ не критичен */ }
  }
  _artClose() { const a = this.art; if (a.sock) { try { a.sock.close(); } catch (e) { /* */ } a.sock = null; } return Promise.resolve(); }
  _artOpen() {
    const a = this.art;
    if (a.sock) return Promise.resolve();
    return new Promise((res) => {
      const sk = dgram.createSocket({ type: "udp4", reuseAddr: true });
      sk.on("message", (m, ri) => {
        if (m.length < 12 || m.toString("latin1", 0, 7) !== "Art-Net") return;
        a.pk++;
        const op = m.readUInt16LE(8);
        if (op === 0x2000 && ri) { this._pollReply(sk, ri.address); return; }
        if (op === 0x9700 && a.from && ri && ri.address !== a.from) { a.skipped++; return; }
        if (op === 0x9700 && a.tc && m.length >= 19) { a.tcN++; a.lastFrom = ri ? ri.address : ""; a.lastT = Date.now(); const p2 = (x) => String(x).padStart(2, "0"); a.lastTc = p2(m[17]) + ":" + p2(m[16]) + ":" + p2(m[15]) + ":" + p2(m[14]);
          this.emit("ms-artc-tc", { f: m[14], s: m[15], m: m[16], h: m[17], ty: m[18] & 3 }); }
        else if (op === 0x5000 && a.dmx) { const d = artDmx(m); if (d) { a.rx++; this._dmx("artnet", d.u, d.data); } }
      });
      sk.on("error", (err) => { const c = String(err.code || err.message);
        a.err = c === "EADDRINUSE" || c === "EACCES" ? "порт " + a.port + " занят другой программой (закройте её или выберите карту)" : c === "EADDRNOTAVAIL" ? "адреса " + a.ip + " нет на этом компьютере" : c;
        try { sk.close(); } catch (e) { /* */ } if (a.sock === sk) a.sock = null; a.bound = ""; res(); });
      sk.bind(a.port, a.ip || undefined, () => { a.sock = sk; a.err = ""; a.bound = (a.ip || "все карты") + ":" + a.port; a.pk = a.tcN = a.skipped = 0; try { sk.setRecvBufferSize(1 << 20); } catch (e) { /* */ } try { sk.setBroadcast(true); } catch (e) { /* */ } res(); });
    });
  }
  _sacn(unis) {
    const s = this.sacn;
    const join = (sk, list) => { for (const u of list) for (const ifc of this.ips()) { try { sk.addMembership(sacnGroup(u), ifc.ip); } catch (e) { /* уже */ } } };
    if (!unis.length) { if (s.sock) { try { s.sock.close(); } catch (e) { /* */ } s.sock = null; } s.unis = []; return Promise.resolve(); }
    if (s.sock) {
      for (const u of s.unis) if (!unis.includes(u)) for (const ifc of this.ips()) { try { s.sock.dropMembership(sacnGroup(u), ifc.ip); } catch (e) { /* */ } }
      join(s.sock, unis.filter((u) => !s.unis.includes(u)));
      s.unis = unis;
      return Promise.resolve();
    }
    return new Promise((res) => {
      const sk = dgram.createSocket({ type: "udp4", reuseAddr: true });
      sk.on("message", (m) => { const d = sacnDmx(m); if (d && s.unis.includes(d.u)) { s.rx++; this._dmx("sacn", d.u, d.data); } });
      sk.on("error", (err) => { s.err = String(err.code || err.message); try { sk.close(); } catch (e) { /* */ } if (s.sock === sk) s.sock = null; res(); });
      sk.bind(5568, () => { s.sock = sk; s.unis = unis; s.err = ""; join(sk, unis); res(); });
    });
  }
  // кадр вселенной — в программу, только если изменился, и не чаще 40 раз в секунду (последний кадр не теряется)
  _dmx(proto, u, data) {
    const k = proto + ":" + u, now = Date.now(), L = this.dmxLast.get(k) || { buf: Buffer.alloc(0), t: 0, timer: null, pend: null };
    this.dmxLast.set(k, L);
    if (L.buf.length === data.length && L.buf.equals(data)) return;
    L.pend = Buffer.from(data);
    const go = () => { L.timer = null; if (!L.pend) return; L.buf = L.pend; L.pend = null; L.t = Date.now(); this.emit("ms-dmx", { proto, u, data: new Uint8Array(L.buf) }); };
    if (now - L.t >= 25) go(); else if (!L.timer) L.timer = setTimeout(go, 25 - (now - L.t));
  }
  close() { this.oscConfig({}); this._artClose(); this._sacn([]); }
}

module.exports = { NetIO, oscParse, oscBuild, artDmx, sacnDmx };
