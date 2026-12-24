// Сверка эталона (compref.js) с настоящим WebGL программы: шейдеры берутся из ffplayer.js и index.html как есть.
const { app, BrowserWindow } = require('electron');
const path = require('path'), fs = require('fs');
const R = require('./compref.js'), S = require('./compscen.js');
const D = require(process.env.MSDEC || path.join(__dirname, '..', 'build', 'Release', 'msdec.node'));
const { movIndex } = require(path.join(__dirname, '..', '..', 'vlp', 'engine', 'dxvpost.js'));
const ff = fs.readFileSync(path.join(__dirname, '..', '..', 'vlp', 'ffplayer.js'), 'utf8');
const html = fs.readFileSync(process.env.MSHTML || path.join(__dirname, '..', '..', 'web', 'index.html'), 'utf8');
const VS_TEX = eval(ff.match(/const VS = ('[^\n]*');/)[1]), FS_TEX = eval(ff.match(/const FS_TEX = ([\s\S]*?);\n\s*const TP/)[1]);
const g = html.slice(html.indexOf('const GPX='));
const GVS = g.match(/const VS=`([\s\S]*?)`;/)[1], GFS = g.match(/const FS=`([\s\S]*?)`;/)[1], GFO = g.match(/const FO=`([\s\S]*?)`;/)[1];
const PAGE = `<!doctype html><script>
const SH={VS_TEX:${JSON.stringify(VS_TEX)},FS_TEX:${JSON.stringify(FS_TEX)},GVS:${JSON.stringify(GVS)},GFS:${JSON.stringify(GFS)},GFO:${JSON.stringify(GFO)}};
const c=document.createElement('canvas'),gl=c.getContext('webgl2',{alpha:false,premultipliedAlpha:true,antialias:false,preserveDrawingBuffer:true});
const S3=gl.getExtension('WEBGL_compressed_texture_s3tc'),RG=gl.getExtension('EXT_texture_compression_rgtc');
function mk(v,f){const sh=(t,s)=>{const x=gl.createShader(t);gl.shaderSource(x,s);gl.compileShader(x);if(!gl.getShaderParameter(x,gl.COMPILE_STATUS))throw new Error(gl.getShaderInfoLog(x));return x};const p=gl.createProgram();gl.attachShader(p,sh(gl.VERTEX_SHADER,v));gl.attachShader(p,sh(gl.FRAGMENT_SHADER,f));gl.linkProgram(p);if(!gl.getProgramParameter(p,gl.LINK_STATUS))throw new Error(gl.getProgramInfoLog(p));return p}
const PT=mk(SH.VS_TEX,SH.FS_TEX),PL=mk(SH.GVS,SH.GFS),PO=mk(SH.GVS,SH.GFO);gl.bindVertexArray(gl.createVertexArray());
const qb=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,qb);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array([-1,-1,1,-1,-1,1,1,1]),gl.STATIC_DRAW);
const TP=()=>{for(const [k,v] of [[gl.TEXTURE_MIN_FILTER,gl.LINEAR],[gl.TEXTURE_MAG_FILTER,gl.LINEAR],[gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE],[gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE]])gl.texParameteri(gl.TEXTURE_2D,k,v)};
function rt(w,h,lin){const t=gl.createTexture();gl.bindTexture(gl.TEXTURE_2D,t);gl.texStorage2D(gl.TEXTURE_2D,1,gl.RGBA8,w,h);const f=lin?gl.LINEAR:gl.NEAREST;gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,f);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,f);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE);const fb=gl.createFramebuffer();gl.bindFramebuffer(gl.FRAMEBUFFER,fb);gl.framebufferTexture2D(gl.FRAMEBUFFER,gl.COLOR_ATTACHMENT0,gl.TEXTURE_2D,t,0);return{t,fb,w,h}}
function read(r){gl.bindFramebuffer(gl.FRAMEBUFFER,r.fb);const p=new Uint8Array(r.w*r.h*4);gl.readPixels(0,0,r.w,r.h,gl.RGBA,gl.UNSIGNED_BYTE,p);return p}
function ctex(fmt,w,h,d){const t=gl.createTexture();gl.bindTexture(gl.TEXTURE_2D,t);TP();gl.compressedTexImage2D(gl.TEXTURE_2D,0,fmt,w,h,0,d);return t}
// кадр → слой (как FFPlayer._drawTex с общим контекстом: fy=1)
function decode(f,vw,vh){const hq=f.fmt==='ycg6'||f.fmt==='yg10',fmt=f.fmt==='dxt1'?S3.COMPRESSED_RGB_S3TC_DXT1_EXT:S3.COMPRESSED_RGBA_S3TC_DXT5_EXT;
  const t0=ctex(hq?(f.fmt==='yg10'?RG.COMPRESSED_RED_GREEN_RGTC2_EXT:RG.COMPRESSED_RED_RGTC1_EXT):f.fmt==='bc4'?RG.COMPRESSED_RED_RGTC1_EXT:fmt,f.tw,f.th,f.data);
  const t1=hq?ctex(RG.COMPRESSED_RED_GREEN_RGTC2_EXT,f.cw,f.ch,f.chroma):f.alpha?ctex(RG.COMPRESSED_RED_RGTC1_EXT,f.tw,f.th,f.alpha):ctex(RG.COMPRESSED_RED_RGTC1_EXT,4,4,new Uint8Array(8));
  const r=rt(vw,vh,true);gl.bindFramebuffer(gl.FRAMEBUFFER,r.fb);gl.viewport(0,0,vw,vh);gl.useProgram(PT);const U=n=>gl.getUniformLocation(PT,n);
  gl.activeTexture(gl.TEXTURE4);gl.bindTexture(gl.TEXTURE_2D,t0);gl.activeTexture(gl.TEXTURE5);gl.bindTexture(gl.TEXTURE_2D,t1);gl.uniform1i(U('t0'),4);gl.uniform1i(U('t1'),5);gl.uniform1f(U('fy'),1);
  gl.uniform2f(U('sc'),vw/f.tw,vh/f.th);if(hq)gl.uniform2f(U('sc2'),f.tw/2/f.cw,f.th/2/f.ch);gl.uniform1f(U('mode'),f.fmt==='ycocg'?1:f.fmt==='ycocg+a'?2:f.fmt==='ycg6'?3:f.fmt==='yg10'?4:0);gl.uniform1f(U('pm'),f.premult?1:0);
  const loc=gl.getAttribLocation(PT,'p');gl.bindBuffer(gl.ARRAY_BUFFER,qb);gl.enableVertexAttribArray(loc);gl.vertexAttribPointer(loc,2,gl.FLOAT,false,0,0);gl.drawArrays(gl.TRIANGLE_STRIP,0,4);gl.disableVertexAttribArray(loc);return r}
const BMS={'source-over':0,multiply:1,screen:2,overlay:3,difference:4,lighter:5};
function scene(sc,L){const W=sc.W,H=sc.H;let A=rt(W,H),B=rt(W,H);gl.bindFramebuffer(gl.FRAMEBUFFER,A.fb);gl.viewport(0,0,W,H);gl.clearColor(0,0,0,1);gl.clear(gl.COLOR_BUFFER_BIT);const U=n=>gl.getUniformLocation(PL,n);
  for(const l of sc.layers){const lr=L[l.f];gl.bindFramebuffer(gl.FRAMEBUFFER,B.fb);gl.viewport(0,0,W,H);gl.useProgram(PL);gl.activeTexture(gl.TEXTURE0);gl.bindTexture(gl.TEXTURE_2D,A.t);gl.uniform1i(U('Bt'),0);gl.activeTexture(gl.TEXTURE1);gl.bindTexture(gl.TEXTURE_2D,lr.t);gl.uniform1i(U('Lt'),1);
    const i=l.inv;gl.uniform2f(U('R'),W,H);gl.uniformMatrix3fv(U('M'),false,[i[0],i[1],0,i[2],i[3],0,i[4],i[5],1]);gl.uniform4f(U('Q'),...l.q);gl.uniform1f(U('A'),Math.min(1,l.a));gl.uniform1i(U('BM'),BMS[l.bm]??0);gl.drawArrays(gl.TRIANGLES,0,3);const x=A;A=B;B=x}
  const O=rt(W,H);gl.bindFramebuffer(gl.FRAMEBUFFER,O.fb);gl.useProgram(PO);gl.activeTexture(gl.TEXTURE0);gl.bindTexture(gl.TEXTURE_2D,A.t);gl.uniform1i(gl.getUniformLocation(PO,'Bt'),0);gl.uniform1f(gl.getUniformLocation(PO,'D'),sc.dark);gl.drawArrays(gl.TRIANGLES,0,3);
  const p=read(O),q=new Uint8Array(p.length),rw=W*4;for(let y=0;y<H;y++)q.set(p.subarray((H-1-y)*rw,(H-y)*rw),y*rw);return q}
window.run=(F,SC)=>{const L={},dec={};for(const k in F){const f=F[k];for(const n of ['data','chroma','alpha'])if(f.t[n])f.t[n]=new Uint8Array(f.t[n]);L[k]=decode(f.t,f.vw,f.vh);dec[k]=Array.from(read(L[k]))}
  return{ok:!!(S3&&RG),dec,sc:SC.map(s=>Array.from(scene(s,L)))}};
</script>`;
setTimeout(() => { console.log('{"err":"время вышло"}'); app.exit(2); }, 100000);
app.whenReady().then(async () => {
  const F = S.frames(D, movIndex), SC = S.scenes(), rep = {};
  const tmp = path.join(app.getPath('temp'), 'webglref.html'); fs.writeFileSync(tmp, PAGE);
  const w = new BrowserWindow({ show: false, width: 64, height: 64 }); await w.loadFile(tmp);
  const plain = {}; for (const k in F) { const t = F[k].t; plain[k] = { vw: F[k].vw, vh: F[k].vh, t: Object.fromEntries(Object.entries(t).map(([a, v]) => [a, v instanceof Uint8Array ? Array.from(v) : v])) }; }
  let r; try { r = await w.webContents.executeJavaScript(`run(${JSON.stringify(plain)},${JSON.stringify(SC)})`); } catch (e) { rep.err = String(e); }
  if (r) {
    rep.ext = r.ok; rep.dec = {}; const ref = {};
    for (const k in F) { const L = R.decodeLayer(F[k].t, F[k].vw, F[k].vh); ref[k] = L; rep.dec[k] = R.diff(Uint8Array.from(r.dec[k]), L.px, 3); }
    rep.sc = {}; SC.forEach((s, i) => { const img = R.composite(s.W, s.H, s.layers.map((l) => Object.assign({}, l, { img: ref[l.f] })), s.dark); rep.sc[s.name] = R.diff(Uint8Array.from(r.sc[i]), img, 3); });
  }
  const txt = JSON.stringify(rep, null, 1); if (process.env.NWEBGL_REPORT) fs.writeFileSync(process.env.NWEBGL_REPORT, txt); console.log(txt); app.quit();
});
