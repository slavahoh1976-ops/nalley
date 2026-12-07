// NAlley — фоновый поток для записи DXV High Quality: принимает от ffmpeg кадры RGBA по TCP
// (только 127.0.0.1), кодирует их (dxvhq.js) и складывает пакеты в промежуточный файл.
'use strict';
const { parentPort, workerData } = require('worker_threads');
const net = require('net');
const fs = require('fs');
const { encodeFrame } = require('./dxvhq.js');

const { w, h, alpha, packets } = workerData;
const FB = w * h * 4;
const fd = fs.openSync(packets, 'w');
const offs = [], sizes = [];
let pos = 0, cur = Buffer.alloc(FB), fill = 0, served = false;

const server = net.createServer((sock) => {
  if (served) { sock.destroy(); return; }
  served = true;
  sock.on('data', (chunk) => {
    let p = 0;
    while (p < chunk.length) {
      const n = Math.min(FB - fill, chunk.length - p);
      chunk.copy(cur, fill, p, p + n); fill += n; p += n;
      if (fill === FB) {
        const pkt = encodeFrame(cur, w, h, alpha);
        fs.writeSync(fd, pkt, 0, pkt.length, pos);
        offs.push(pos); sizes.push(pkt.length); pos += pkt.length; fill = 0;
      }
    }
  });
  const end = () => { fs.closeSync(fd); server.close(); parentPort.postMessage({ type: 'done', offs, sizes }); };
  sock.on('end', end);
  sock.on('error', (e) => { try { fs.closeSync(fd); } catch { /* */ } parentPort.postMessage({ type: 'error', message: e.message }); });
});
server.listen(0, '127.0.0.1', () => parentPort.postMessage({ type: 'listening', port: server.address().port }));
