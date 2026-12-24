# Вынимает шейдеры эффектов из программы (index.html) — те же, что исполняет WebGL: HEAD, POSTB, тела эффектов и симуляций.
import asyncio, json, sys
from playwright.async_api import async_playwright
async def main(src, out):
    async with async_playwright() as p:
        b = await p.chromium.launch(args=['--no-sandbox']); pg = await b.new_page()
        await pg.goto('file://' + src); await pg.wait_for_timeout(1200)
        d = await pg.evaluate("""(()=>{const s=__ms.glSrc(),E=__ms.efx(),fx={};
          for(const [k,v] of Object.entries(E)){if(!v.gl)continue;fx[k]={gl:v.gl,sim:v.sim||'',st:v.st||'',cat:v.cat||'',diff:v.diff?1:0,
            par:v.par.map(q=>({k:q[0],ty:q[6]||'',eng:q[7]==='eng',opts:Array.isArray(q[4])?q[4].map(o=>o[0]):null,def:q[5]})),pre2:!!v.pre2}}
          return {HEAD:s.HEAD,VS:s.VS,POSTB:s.POSTB,fx,eng:__ms.engfxSrc(),gen:__ms.enggenSrc()}})()""")
        json.dump(d, open(out, 'w'), ensure_ascii=False, indent=0)
        print(len(d['fx']), 'эффектов')
        await b.close()
asyncio.run(main(sys.argv[1], sys.argv[2]))
