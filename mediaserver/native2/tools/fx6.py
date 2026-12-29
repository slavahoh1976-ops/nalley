# Новые эффекты «Медиасервера 2» (только МС2, программа 1.0.x не меняется): Notch с привязкой к контрасту и 3D.
# Тела шейдеров — GLSL ES 3.0 в тех же правилах, что эффекты 1.0.x (HEAD: tx, lum, h1, nz, fbm, curl, MK, MKD, SDF, nmix…;
# в main уже есть u, px, asp, d, r, c). gen.py-способом: glslang → SPIR-V → SPIRV-Cross → HLSL.
# Запуск: python3 fx6.py <fxsrc.json из dump.py> — дописывает в core/fxgen.hpp и src/fxmeta.hpp (старые y6_ заменяет).

def P(i, l, mn, mx, st, df, t='n'): return dict(id=i, l=l, mn=mn, mx=mx, st=st, df=df, t=t)
def SEL(i, l, opts, df): return dict(id=i, l=l, t='s', opts=opts, sdef=df)
BKG = lambda df='k': SEL('bk', 'Фон', [('o', 'Оригинал'), ('t', 'Прозрачный'), ('k', 'Чёрный')], df)  # убрать исходное видео — оставить только эффект
def COL(i, l, df): return dict(id=i, l=l, t='c', sdef=df)
SRC = lambda df='c', th=30: [SEL('src', 'Источник', [('l', 'Яркость картинки'), ('a', 'Альфа (прозрачность)'), ('c', 'Контраст (края и детали)')], df), P('th', 'Порог', 0, 95, 1, th, 'p')]
BLEND = lambda df='a': [SEL('m', 'Наложение', [('a', 'Сложение (свет)'), ('o', 'Поверх'), ('e', 'Только эффект')], df)]
ENG = lambda gw=100, tl=0: [dict(id='gw', l='Свечение (bloom)', mn=0, mx=300, st=1, df=gw, t='p', eng=True), dict(id='tl', l='Шлейф', mn=0, mx=95, st=1, df=tl, t='p', eng=True),
                            dict(id='kc', l='Контраст привязки', mn=0, mx=400, st=1, df=100, t='p', eng=True)]

# ── общий кусок для 3D-рельефа: камера наклонена (P[2] — наклон, P[3] — вращение °/с), высота — яркость картинки ──
CAM = r'''
  float tl=P[2]*.01745,az=t*P[3]*.01745+sin(t*.31)*.12*step(.01,abs(P[3]));float ca=cos(tl),sa=sin(tl),cz=cos(az),sz=sin(az);float DST=2.2;
  vec3 ro=vec3(0.,-DST*sa,DST*ca),up=vec3(0.,ca,sa),fw=vec3(0.,sa,-ca),rt=vec3(1.,0.,0.);
  ro=vec3(ro.x*cz-ro.y*sz,ro.x*sz+ro.y*cz,ro.z);up=vec3(up.x*cz-up.y*sz,up.x*sz+up.y*cz,up.z);fw=vec3(fw.x*cz-fw.y*sz,fw.x*sz+fw.y*cz,fw.z);rt=vec3(cz,sz,0.);
  vec2 sxy=(u-.5)*vec2(asp,1.);vec3 rd=normalize(fw*DST+rt*sxy.x+up*sxy.y);
'''

FX = [
# ───────────── Notch: держатся за контрастные места ─────────────
dict(k='y6_laserscan', n='Лазерный скан', en='Laser Scan', notch=True, diff=False,
 par=[P('an', 'Угол', 0, 360, 1, 90, 'd'), P('sp', 'Скорость', 0, 300, 1, 60, 'p'), P('dc', 'Послесвечение', 0, 100, 1, 55, 'p'), P('w', 'Толщина луча, px', 1, 40, .5, 4)]
     + SRC('c', 30) + [COL('c1', 'Цвет', '#ff2a55')] + BLEND('a') + ENG(140, 20),
 pre=[('Сверху вниз', 'an=270'), ('Зелёный лазер', 'c1=#3dff7a;sp=90'), ('Долгий след', 'dc=95;sp=40')],
 gl=r'''vec2 AS=vec2(asp,1.);float an=P[0]*.01745;vec2 dr=vec2(cos(an),sin(an));float pp=dot((u-.5)*AS,dr);float span=.5*(abs(dr.x)*asp+abs(dr.y))+.03;
  float cyc=t*P[1]/100.*.22;float x=(fract(cyc)*2.-1.)*span*1.1;float beh=x-pp;if(beh<0.)beh+=span*2.2;
  float bw=max(P[3],.5)/R.y;float beam=exp(-beh*beh/(bw*bw))+exp(-beh*beh/(bw*bw*36.))*.25;
  float em=MKD(u,P[4],P[5]/100.,1.5);float dec=P[2]/100.*1.6+.02;float trail=exp(-beh/(dec*.35))*(1.-smoothstep(span*1.6,span*2.2,beh));
  float fl=.85+.15*sin(t*60.+pp*300.);
  vec3 col=C0.rgb*beam*(.45+4.*em)*fl+mix(C0.rgb,vec3(1),.3)*em*(trail*2.2+beam*2.);float al=clamp(beam*(.35+em)+em*trail*1.5,0.,1.);
  o=nmix(c,col,al,P[6]);'''),

dict(k='y6_edgepulse', n='Волны от контуров', en='Contour Pulse', notch=True, diff=False,
 par=[P('sp', 'Шаг волн, px', 6, 200, 1, 36), P('v', 'Скорость', -300, 300, 1, 60, 'p'), P('rg', 'Дальность, px', 10, 300, 1, 120), P('w', 'Толщина, px', .5, 20, .5, 2.5)]
     + SRC('c', 30) + [COL('c1', 'Цвет', '#29d8ff')] + BLEND('a') + ENG(120, 0),
 pre=[('Частые', 'sp=14;w=1.5'), ('Внутрь', 'v=-80')],
 gl=r'''float sd=SDF(u,P[4],P[5]/100.,P[2]);float dd=max(-sd,0.);float ph=dd/P[0]-t*P[1]/100.*1.4;float fx2=fract(ph);float dp=min(fx2,1.-fx2)*P[0];
  float ring=exp(-dp*dp/(P[3]*P[3]))*smoothstep(P[2],P[2]*.2,dd)*step(.5,dd);float core=exp(-sd*sd/(P[3]*P[3]*.6));
  float hu=.5+.5*sin(dd*.03-t*1.5);vec3 col=mix(C0.rgb,vec3(1),.25*hu)*(ring*1.4+core*1.6);
  o=nmix(c,col,clamp(ring+core,0.,1.),P[6]);'''),

dict(k='y6_electric', n='Электрические края', en='Electric Edges', notch=True, diff=False,
 par=[P('w', 'Ореол, px', .5, 12, .5, 2.5), P('jt', 'Дрожь', 0, 300, 1, 100, 'p'), P('fq', 'Частота разрядов', 0, 300, 1, 100, 'p'), P('br', 'Яркость', 0, 300, 1, 150, 'p')]
     + SRC('c', 30) + [COL('c1', 'Цвет', '#6fd0ff')] + BLEND('a') + ENG(170, 25),
 pre=[('Фиолетовый', 'c1=#b66bff'), ('Буря', 'jt=250;fq=250')],
 gl=r'''vec2 AS=vec2(asp,1.);float tt=floor(t*(4.+P[2]/100.*18.));vec2 q=u*AS;
  vec2 off=(vec2(fbm(q*9.+tt*3.17),fbm(q*9.+vec2(5.2,1.3)+tt*1.71))-.5)*P[1]/100.*.02;
  float e1=MK(u+off,P[4],P[5]/100.);float e2=MKD(u+off*1.7,P[4],P[5]/100.,P[0]*2.);
  float arc=smoothstep(.5,.66,nz(q*6.+vec2(tt*.73,-tt*.41)));float fl=.6+.4*h1(vec2(tt,7.));
  /* разряды: ломаные нити от края наружу — изолиния шума рядом с краем */
  float nb=MKD(u,P[4],P[5]/100.,P[0]*9.);float fil=fbm(q*14.+vec2(tt*1.9,tt*.7));float bolt=exp(-abs(fil-.5)*60.)*nb*(1.-e2*.8)*smoothstep(.45,.6,nz(q*3.+tt*.37))*1.5;
  float spark=step(.988,h1(floor(u*R/3.)+tt))*e2;
  vec3 col=(vec3(1)*pow(e1,3.)*arc*1.4+C0.rgb*e2*(.2+1.5*arc)+mix(C0.rgb,vec3(1),.5)*bolt*1.8+vec3(1)*spark*2.)*fl*P[3]/100.;
  o=nmix(c,col,clamp(e2*(.15+.85*arc)+bolt+spark,0.,1.),P[6]);'''),

dict(k='y6_embers', n='Искры с краёв', en='Edge Embers', notch=True, diff=False,
 par=[P('n', 'Плотность', 4, 80, 1, 34), P('sz', 'Размер, px', 1, 14, .5, 2.5), P('sp', 'Скорость', 0, 300, 1, 70, 'p'), P('ht', 'Высота полёта', 5, 100, 1, 35, 'p')]
     + SRC('c', 25) + [COL('c1', 'Цвет', '#ffc45c'), COL('c2', 'Остывание', '#ff3a10')] + BLEND('a') + ENG(150, 55),
 pre=[('Голубые', 'c1=#bff4ff;c2=#2a7bff'), ('Снег вверх', 'c1=#ffffff;c2=#9ab0ff;sp=30')],
 gl=r'''vec2 AS=vec2(asp,1.);vec3 acc=vec3(0);float v=max(P[2]/100.*1.6,.01);
  for(int L=0;L<3;L++){float fl=float(L),sc=P[0]*(.75+fl*.5),ht=P[3]/100.*.7*(1.-fl*.15);vec2 q=u*AS*sc;q.y-=t*v;vec2 id0=floor(q);float Tp=ht*sc/v;
   for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){vec2 cid=id0+vec2(i,j);float h=h1(cid+fl*13.1),h2=h1(cid*1.37+fl*2.3),h3=h1(cid+7.7+fl);
    vec2 pq=cid+.15+.7*vec2(h2,h3);vec2 pos=vec2(pq.x,pq.y+t*v)/sc/AS;float life=fract(t/Tp+h);
    vec2 born=pos-vec2(0.,life*ht);float em=MK(born,P[4],P[5]/100.);if(em<.05)continue;pos.x+=sin(life*5.+h*30.)*.012*life;
    vec2 dv=(u-pos)*R;float dl=length(dv);float s=P[1]*(1.15-life*.7)*(.6+.8*h2);
    float g=exp(-dl*dl/(s*s))*2.+exp(-dl/(s*2.5))*.18;float fade=smoothstep(0.,.06,life)*(1.-life)*(1.-life);
    acc+=mix(C0.rgb,C1.rgb,smoothstep(.1,.8,life))*g*fade*em*(.7+.6*h3);}}
  o=nmix(c,acc,min(1.,lum(acc)),P[6]);'''),

dict(k='y6_crystal', n='Кристаллы', en='Crystallize', notch=True, diff=True,
 par=[P('sz', 'Грань, px', 6, 120, 1, 26), P('sh', 'Блеск', 0, 300, 1, 120, 'p'), P('rs', 'Движение света', 0, 300, 1, 50, 'p'), P('ed', 'Рёбра', 0, 100, 1, 60, 'p')]
     + SRC('l', 35) + [COL('c1', 'Рёбра', '#c8f2ff')] + BLEND('o') + ENG(60, 0),
 pre=[('Крупные', 'sz=60'), ('Лёд', 'c1=#8fe8ff;sh=200'), ('По контрасту', 'src=c;th=20')],
 gl=r'''vec2 g=u*R/P[0];vec2 gi=floor(g),gf=fract(g);float d1=9.,d2=9.;vec2 best=vec2(0),bc=vec2(0);
  for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){vec2 cc=gi+vec2(i,j);vec2 pt=vec2(h1(cc),h1(cc+5.3))*.8+.1;float dl=length(vec2(i,j)+pt-gf);
   if(dl<d1){d2=d1;d1=dl;best=cc;bc=pt;}else if(dl<d2)d2=dl;}
  vec2 cuv=(best+bc)*P[0]/R;float act=MKD(cuv,P[4],P[5]/100.,P[0]*.7);
  vec3 nrm=normalize(vec3((h1(best)-.5)*1.7,(h1(best+3.1)-.5)*1.7,1.));float la=t*P[2]/100.*1.5;vec3 Ld=normalize(vec3(cos(la),sin(la),1.1));
  float df=max(dot(nrm,Ld),0.);float spc=pow(max(dot(reflect(-Ld,nrm),vec3(0,0,1)),0.),28.)*P[1]/100.;
  float edg=1.-smoothstep(0.,.07,d2-d1);vec3 base=tx(cuv).rgb;
  vec3 col=base*(.4+.85*df)+vec3(spc)*1.2+C0.rgb*edg*P[3]/100.*(.5+df);
  o=nmix(c,col,act,P[6]);'''),

dict(k='y6_ink', n='Чернильный дым', en='Ink Smoke', notch=True, diff=False,
 par=[P('sp', 'Разлёт, px', 2, 160, 1, 40), P('fl', 'Течение', 0, 300, 1, 60, 'p'), P('dn', 'Плотность', 0, 300, 1, 110, 'p'), P('ds', 'Завихрения', 1, 12, .5, 4)]
     + SRC('c', 30) + [COL('c1', 'Цвет 1', '#8a5cff'), COL('c2', 'Цвет 2', '#20e0ff')] + BLEND('a') + ENG(80, 40),
 pre=[('Огненный', 'c1=#ff5a1f;c2=#ffd34d'), ('Белый дым', 'c1=#ffffff;c2=#9fb6d8;dn=70')],
 gl=r'''vec2 AS=vec2(asp,1.);float s=0.,tt=t*P[1]/100.*.35;float rr=P[0]/R.y;
  float jt0=h1(u*R+fract(t*3.7)*91.);for(int k=0;k<8;k++){float fk=(float(k)+jt0)/8.;vec2 w=vec2(fbm(u*AS*P[3]+vec2(tt,float(k)*.7)),fbm(u*AS*P[3]+vec2(3.1,-tt+float(k)*.4)))-.5;
   vec2 q=u-vec2(0.,fk*rr*2.2)+w*fk*rr*5./AS;s+=MKD(q,P[4],P[5]/100.,2.+fk*P[0]*.35)*(1.-fk*.75);}
  float sm2=fbm(u*AS*P[3]*1.7+vec2(tt*.6,-tt*1.6));float dn=clamp(s/4.*P[2]/100.*(.45+.9*sm2),0.,1.);float m2=fbm(u*AS*3.+vec2(0.,-tt*2.));vec3 col=mix(C0.rgb,C1.rgb,m2)*dn*1.25;
  o=nmix(c,col,dn,P[6]);'''),

dict(k='y6_chroma', n='Хроматический контур', en='Chroma Edges', notch=True, diff=False,
 par=[P('dd', 'Разнос, px', 0, 40, .5, 6), P('rs', 'Вращение', 0, 300, 1, 60, 'p'), P('w', 'Толщина, px', .5, 12, .5, 2), P('br', 'Яркость', 0, 300, 1, 140, 'p')]
     + SRC('c', 30) + BLEND('a') + ENG(130, 15),
 pre=[('Широкий', 'dd=18'), ('Без вращения', 'rs=0')],
 gl=r'''float an=t*P[1]/100.*1.5;vec2 dv=vec2(cos(an),sin(an))*P[0]/R;
  float er=MKD(u+dv,P[4],P[5]/100.,P[2]),eg=MKD(u+vec2(-dv.y,dv.x)*.6,P[4],P[5]/100.,P[2]),eb=MKD(u-dv,P[4],P[5]/100.,P[2]);
  vec3 col=vec3(er,eg,eb)*P[3]/100.;o=nmix(c,col,max(er,max(eg,eb)),P[6]);'''),

dict(k='y6_dots', n='Кинетические точки', en='Kinetic Dots', notch=True, diff=True,
 par=[P('sz', 'Сетка, px', 4, 80, 1, 18), P('mx', 'Размер точки', 10, 150, 1, 95, 'p'), P('wv', 'Волна', 0, 300, 1, 60, 'p'), P('lt', 'Объём', 0, 100, 1, 70, 'p')]
     + SRC('l', 5) + BLEND('e') + ENG(40, 0),
 pre=[('Крупные', 'sz=40'), ('По контрасту', 'src=c;th=15')],
 gl=r'''vec2 AS=vec2(asp,1.);vec2 g=u*R/P[0];vec2 gi=floor(g),gf=fract(g)-.5;vec2 cuv=(gi+.5)*P[0]/R;
  float em=MK(cuv,P[4],P[5]/100.);float wv=.5+.5*sin(t*P[2]/100.*3.-length((cuv-.5)*AS)*14.);float rad=.5*P[1]/100.*em*(.5+.5*wv);
  float dl=length(gf);float ins=smoothstep(rad,rad-.06,dl);float zz=sqrt(max(0.,1.-dl*dl/max(rad*rad,1e-4)));vec3 nrm=normalize(vec3(gf/max(rad,1e-3),zz+.001));
  vec3 Ld=normalize(vec3(-.5,.6,.8));float sh=.3+.75*max(dot(nrm,Ld),0.);float spc=pow(max(dot(reflect(-Ld,nrm),vec3(0,0,1)),0.),30.);
  vec3 col=tx(cuv).rgb*mix(1.,sh,P[3]/100.)+vec3(spc)*.8*P[3]/100.;
  o=nmix(c,col,ins,P[6]);'''),

dict(k='y6_rays', n='Лучи света', en='God Rays', notch=True, diff=False,
 par=[P('x', 'Источник X', 0, 100, 1, 50, 'p'), P('y', 'Источник Y', 0, 100, 1, 65, 'p'), P('ln', 'Длина', 0, 100, 1, 60, 'p'), P('br', 'Яркость', 0, 300, 1, 130, 'p')]
     + SRC('l', 55) + [COL('c1', 'Оттенок', '#fff0cc')] + BLEND('a') + ENG(60, 0),
 pre=[('Снизу', 'y=10'), ('По контрасту', 'src=c;th=20;br=200')],
 gl=r'''vec2 ctr=vec2(P[0],P[1])/100.;ctr+=vec2(sin(t*.37),cos(t*.29))*.01;vec3 acc=vec3(0);float wsum=0.;float jt=h1(u*R+fract(t))*.9;
  for(int k=0;k<40;k++){float fk=(float(k)+jt)/40.;vec2 q=mix(u,ctr,fk*P[2]/100.*.95);float w=1.-fk*.7;acc+=MK(q,P[4],P[5]/100.)*tx(q).rgb*w;wsum+=w;}
  vec3 col=acc/wsum*C0.rgb*P[3]/100.*2.;o=nmix(c,col,min(1.,lum(col)),P[6]);'''),

dict(k='y6_strobe', n='Стробирующие контуры', en='Strobe Edges', notch=True, diff=False,
 par=[P('bs', 'Участок, px', 4, 300, 1, 60), P('rt', 'Частота', 0, 300, 1, 100, 'p'), P('dn', 'Доля вспышек', 0, 100, 1, 45, 'p'), P('w', 'Толщина, px', .5, 10, .5, 3)]
     + SRC('c', 30) + [COL('c1', 'Цвет 1', '#ffffff'), COL('c2', 'Цвет 2', '#ff2a6d')] + BLEND('a') + ENG(150, 10),
 pre=[('Мелко', 'bs=16'), ('Всё сразу', 'dn=100')],
 gl=r'''vec2 bi=floor(u*R/P[0]);float tt=floor(t*(2.+P[1]/100.*14.));float on=step(1.-P[2]/100.,h1(bi+tt*1.31));
  float em=MKD(u,P[4],P[5]/100.,P[3]);vec3 cl=mix(C0.rgb,C1.rgb,step(.5,h1(bi*2.1+tt)));float dec=1.-fract(t*(2.+P[1]/100.*14.))*.6;
  vec3 col=cl*em*on*2.2*dec;o=nmix(c,col,clamp(em*on*1.3,0.,1.),P[6]);'''),

# ───────────── 3D ─────────────
dict(k='y6_rutt', n='Линии Rutt-Etra 3D', en='Rutt-Etra 3D', notch=False, diff=False,
 par=[P('n', 'Линий', 20, 300, 1, 90), P('dp', 'Глубина', 0, 300, 1, 100, 'p'), P('tl', 'Наклон', 0, 75, 1, 45, 'd'), P('rs', 'Вращение, °/с', -90, 90, 1, 8),
      P('w', 'Толщина линии', 5, 90, 1, 30, 'p'), P('ic', 'Цвет из картинки', 0, 100, 1, 100, 'p'), BKG('k'), COL('c1', 'Цвет линий', '#5affd2')],
 pre=[('Вид сверху', 'tl=0;rs=0'), ('Неон', 'ic=0;c1=#ff2bd6')],
 gl=CAM + r'''float SM=.8/P[0];
  #define HS(q) (lum(tx(q+vec2(SM,SM)).rgb+tx(q-vec2(SM,SM)).rgb+tx(q+vec2(SM,-SM)).rgb+tx(q+vec2(-SM,SM)).rgb)*.25)
  float Hm=P[1]/100.*.22;float BK=P[6];vec3 bgc=BK<.5?c.rgb:vec3(0);float bga=BK<.5?c.a:BK<1.5?0.:1.;o=vec4(bgc,bga);
  if(rd.z<-1e-3){float tA=(Hm-ro.z)/rd.z,tB=(0.-ro.z)/rd.z;float pt=tA,hit=-1.;vec2 hu=vec2(0);
   for(int i=0;i<=100;i++){float tt=mix(tA,tB,float(i)/100.);vec3 p=ro+rd*tt;vec2 q=vec2(p.x/asp+.5,p.y+.5);
    float hh=(q.x<0.||q.y<0.||q.x>1.||q.y>1.)?-1.:HS(q)*Hm;if(p.z<=hh){hit=tt;break;}pt=tt;}
   if(hit>0.){float a0=pt,a1=hit;for(int b=0;b<6;b++){float m=(a0+a1)*.5;vec3 p=ro+rd*m;vec2 q=vec2(p.x/asp+.5,p.y+.5);if(p.z<=HS(q)*Hm)a1=m;else a0=m;}
    vec3 p=ro+rd*a1;vec2 q=vec2(p.x/asp+.5,p.y+.5);float gy=q.y*P[0];float fy=abs(fract(gy)-.5);float wl=.5*P[4]/100.;float ln=smoothstep(wl,wl*.35,fy);
    vec3 lc=mix(C0.rgb,tx(vec2(q.x,(floor(gy)+.5)/P[0])).rgb*1.35+.05,P[5]/100.);float fog=exp(-max(0.,a1-DST+.6)*.6);
    o=(BK>.5&&BK<1.5)?vec4(lc*fog,ln):vec4(mix(bgc,lc*fog,ln),max(bga,ln));}}'''),

dict(k='y6_voxel', n='Воксели 3D', en='Voxels 3D', notch=False, diff=False,
 par=[P('n', 'Блоков в ширину', 8, 160, 1, 48), P('dp', 'Высота', 0, 300, 1, 100, 'p'), P('tl', 'Наклон', 0, 75, 1, 50, 'd'), P('rs', 'Вращение, °/с', -90, 90, 1, 10),
      P('gp', 'Зазор', 0, 60, 1, 10, 'p'), P('sh', 'Тени граней', 0, 100, 1, 60, 'p'), BKG('k')],
 pre=[('Мелкие', 'n=110'), ('Город', 'dp=250;tl=60')],
 gl=CAM + r'''float Hm=P[1]/100.*.25;float NX=P[0],NY=max(1.,floor(P[0]/asp+.5));float BK=P[6];vec3 bgc=BK<.5?c.rgb:vec3(0);float bga=BK<.5?c.a:BK<1.5?0.:1.;o=vec4(bgc,bga);
  if(rd.z<-1e-3){float tA=(Hm-ro.z)/rd.z,tB=(0.-ro.z)/rd.z;float pt=tA,hit=-1.;
   for(int i=0;i<=160;i++){float tt=mix(tA,tB,float(i)/160.);vec3 p=ro+rd*tt;vec2 q=vec2(p.x/asp+.5,p.y+.5);vec2 cq=(floor(q*vec2(NX,NY))+.5)/vec2(NX,NY);
    float hh=(q.x<0.||q.y<0.||q.x>1.||q.y>1.)?-1.:(.02+lum(tx(cq).rgb))*Hm;if(p.z<=hh){hit=tt;break;}pt=tt;}
   if(hit>0.){float a0=pt,a1=hit;for(int b=0;b<7;b++){float m=(a0+a1)*.5;vec3 p=ro+rd*m;vec2 q=vec2(p.x/asp+.5,p.y+.5);vec2 cq=(floor(q*vec2(NX,NY))+.5)/vec2(NX,NY);
     if(p.z<=(.02+lum(tx(cq).rgb))*Hm)a1=m;else a0=m;}
    vec3 p=ro+rd*a1;vec2 q=vec2(p.x/asp+.5,p.y+.5);vec2 gq=q*vec2(NX,NY);vec2 cq=(floor(gq)+.5)/vec2(NX,NY);vec3 bc=tx(cq).rgb;float top=(.02+lum(bc))*Hm;
    vec2 fq=fract(gq);float side=step(.0025,top-p.z);vec2 eg=min(fq,1.-fq);float gp=P[4]/100.*.5;
    float sx=step(eg.x,eg.y);float sh=side>.5?(1.-P[5]/100.*(sx>.5?.55:.3)):1.;float grout=side>.5?1.:smoothstep(gp*.5,gp*.5+.04,min(eg.x,eg.y));
    float fog=exp(-max(0.,a1-DST+.6)*.5);o=vec4(bc*sh*(.35+.65*grout)*fog,1.);}}'''),

dict(k='y6_points', n='Облако точек 3D', en='Point Cloud 3D', notch=False, diff=False,
 par=[P('n', 'Точек в ширину', 20, 300, 1, 110), P('dp', 'Глубина', 0, 300, 1, 120, 'p'), P('tl', 'Наклон', 0, 75, 1, 50, 'd'), P('rs', 'Вращение, °/с', -90, 90, 1, 12),
      P('sz', 'Размер точки', 10, 100, 1, 45, 'p'), P('br', 'Яркость', 0, 300, 1, 130, 'p'), BKG('k')],
 pre=[('Густо', 'n=220;sz=60'), ('Плоско', 'dp=20;tl=20')],
 gl=CAM + r'''float SM=.8/P[0];
  #define HS(q) (lum(tx(q+vec2(SM,SM)).rgb+tx(q-vec2(SM,SM)).rgb+tx(q+vec2(SM,-SM)).rgb+tx(q+vec2(-SM,SM)).rgb)*.25)
  float Hm=P[1]/100.*.22;float NX=P[0],NY=max(1.,floor(P[0]/asp+.5));float BK=P[6];vec3 bgc=BK<.5?c.rgb:vec3(0);float bga=BK<.5?c.a:BK<1.5?0.:1.;o=vec4(bgc,bga);
  if(rd.z<-1e-3){float tA=(Hm-ro.z)/rd.z,tB=(0.-ro.z)/rd.z;float pt=tA,hit=-1.;
   for(int i=0;i<=100;i++){float tt=mix(tA,tB,float(i)/100.);vec3 p=ro+rd*tt;vec2 q=vec2(p.x/asp+.5,p.y+.5);
    float hh=(q.x<0.||q.y<0.||q.x>1.||q.y>1.)?-1.:HS(q)*Hm;if(p.z<=hh){hit=tt;break;}pt=tt;}
   if(hit>0.){float a0=pt,a1=hit;for(int b=0;b<6;b++){float m=(a0+a1)*.5;vec3 p=ro+rd*m;vec2 q=vec2(p.x/asp+.5,p.y+.5);if(p.z<=HS(q)*Hm)a1=m;else a0=m;}
    vec3 p=ro+rd*a1;vec2 q=vec2(p.x/asp+.5,p.y+.5);vec2 gq=q*vec2(NX,NY);vec2 cq=(floor(gq)+.5)/vec2(NX,NY);vec3 bc=tx(cq).rgb;
    float rr=.5*P[4]/100.*(.55+.45*lum(bc)+.0);float dl=length(fract(gq)-.5);float dot1=smoothstep(rr,rr*.45,dl);float fog=exp(-max(0.,a1-DST+.6)*.6);
    vec3 pc=(bc*1.2+.04)*P[5]/100.*fog;o=(BK>.5&&BK<1.5)?vec4(pc,dot1):vec4(bgc+pc*dot1,max(bga,dot1));}}'''),

dict(k='y6_flip', n='Переворот плиток 3D', en='Tile Flip 3D', notch=False, diff=False,
 par=[P('n', 'Плиток в ширину', 2, 60, 1, 12), P('sp', 'Скорость', 0, 300, 1, 50, 'p'), P('wv', 'Волна (иначе вразброс)', 0, 100, 1, 70, 'p'), P('pr', 'Перспектива', 0, 100, 1, 60, 'p'),
      SEL('ax', 'Ось', [('h', 'Вокруг вертикали'), ('v', 'Вокруг горизонтали')], 'h'), P('gp', 'Зазор', 0, 40, 1, 6, 'p'), BKG('k'), COL('c1', 'Обратная сторона', '#1b2440'), COL('c2', 'Кромка', '#6ab0ff')],
 pre=[('Вразброс', 'wv=0'), ('Крупно', 'n=5')],
 gl=r'''vec2 AS=vec2(asp,1.);float NX=P[0],NY=max(1.,floor(P[0]/asp+.5));vec2 g=u*vec2(NX,NY);vec2 gi=floor(g),f=fract(g)-.5;
  float dc=length((gi+.5)/vec2(NX,NY)-.5);float ph=t*P[1]/100.*.4-mix(h1(gi)*3.,dc*2.5,P[2]/100.);float an=2.*PI*smoothstep(.55,.95,fract(ph));
  float ca=cos(an),sa=sin(an);vec2 ff=P[4]>.5?f.yx:f;float k=P[3]/100.*1.2;float den=ca-ff.x*sa*k;float x0=ff.x/(abs(den)<1e-4?1e-4:den);float zz=x0*sa*k;float y0=ff.y*(1.+zz);
  float gp=P[5]/100.*.5;vec2 tf=P[4]>.5?vec2(y0,x0):vec2(x0,y0);o=P[6]<.5?c:P[6]<1.5?vec4(0):vec4(0,0,0,1);
  if(1.+zz>.05&&abs(x0)<.5-gp*.5&&abs(y0)<.5-gp*.5&&abs(ca)>.02){vec2 tf2=ca<0.?(P[4]>.5?vec2(tf.x,-tf.y):vec2(-tf.x,tf.y)):tf;vec3 im=tx((gi+.5+tf2)/vec2(NX,NY)).rgb;
   vec3 face=ca>0.?im:mix(C0.rgb,im*.35,.35);float sh=.45+.55*abs(ca);float ed=smoothstep(.5-gp*.5-.05,.5-gp*.5,max(abs(x0),abs(y0)));
   o=vec4(face*sh+C1.rgb*ed*.9*(1.-abs(ca)*.9),1.);}'''),

dict(k='y6_prism', n='Стеклянная призма 3D', en='Glass Prism 3D', notch=False, diff=False,
 par=[P('sz', 'Размер', 10, 100, 1, 75, 'p'), P('rs', 'Вращение, °/с', 0, 180, 1, 35), P('ior', 'Преломление', 0, 100, 1, 70, 'p'), P('ds', 'Радуга (дисперсия)', 0, 100, 1, 40, 'p'),
      SEL('sh', 'Форма', [('b', 'Куб'), ('o', 'Октаэдр'), ('h', 'Шестигранник'), ('s', 'Шар')], 'o'), P('fr', 'Блики', 0, 200, 1, 90, 'p'), BKG('o')],
 pre=[('Куб', 'sh=b'), ('Шар', 'sh=s;ds=70'), ('Только призма', 'bk=t')],
 gl=r'''float s0=P[0]/100.*.42;float a1=t*P[1]*.01745,a2=a1*.71+.5;float c1=cos(a1),s1=sin(a1),c2=cos(a2),s2=sin(a2);
  mat3 rm=mat3(c1,0.,-s1,0.,1.,0.,s1,0.,c1)*mat3(1.,0.,0.,0.,c2,s2,0.,-s2,c2);float SHP=P[4];
  #define SDB(p,b) (length(max(abs(p)-(b),0.))+min(max(max(abs(p).x-(b).x,abs(p).y-(b).y),abs(p).z-(b).z),0.))
  #define SHF(p) (SHP<.5?SDB(p,vec3(s0*.8))-s0*.06:SHP<1.5?(abs(p.x)+abs(p.y)+abs(p.z)-s0*1.45)*.57735:SHP<2.5?max(abs(p.z)-s0*.7,max(abs(p.x)*.866+abs(p.y)*.5,abs(p.y))-s0*.9):length(p)-s0*1.05)
  #define MAPP(p) SHF((rm*(p)))
  vec2 sxy=(u-.5)*vec2(asp,1.);vec3 ro=vec3(0.,0.,2.),rd=normalize(vec3(sxy,-2.));float tt=0.,hit=-1.;
  for(int i=0;i<72;i++){vec3 p=ro+rd*tt;float dm=MAPP(p);if(dm<.0008){hit=tt;break;}tt+=dm;if(tt>4.)break;}
  if(hit>0.){vec3 p=ro+rd*hit;vec2 ee=vec2(.0015,0.);vec3 nr=normalize(vec3(MAPP(p+ee.xyy)-MAPP(p-ee.xyy),MAPP(p+ee.yxy)-MAPP(p-ee.yxy),MAPP(p+ee.yyx)-MAPP(p-ee.yyx)));
   float io=P[2]/100.,ds=P[3]/100.;vec2 sh=-nr.xy*io*.16-(p.xy)*io*.25;
   vec3 col=vec3(tx(u+sh*(1.+ds*.6)).r,tx(u+sh).g,tx(u+sh*(1.-ds*.6)).b);float fre=pow(1.-max(dot(-rd,nr),0.),2.5);
   vec3 Ld=normalize(vec3(.5,.7,.8)),L2=normalize(vec3(-.7,-.2,.6));float spc=pow(max(dot(reflect(rd,nr),Ld),0.),60.)+pow(max(dot(reflect(rd,nr),L2),0.),30.)*.5;
   vec3 nr2=nr;float fac=abs(nr.x)+abs(nr.y)+abs(nr.z);vec3 tint=mix(vec3(.85,.95,1.),.5+.5*nr,.25);
   col=col*tint*(.9+.25*nr.z)+(vec3(.75,.85,1.)*fre*.9+vec3(spc)*1.6)*P[5]/100.;
   o=vec4(col,max(c.a,1.));}
  else if(P[6]<.5){vec3 p=ro+rd*2.;float sd2=MAPP(vec3(p.xy,0.));o=vec4(c.rgb*(1.-.35*exp(-max(sd2,0.)*14.)*step(0.,sd2)),c.a);}
  else o=P[6]<1.5?vec4(0):vec4(0,0,0,1);'''),

dict(k='y6_relief', n='Объёмный рельеф 3D', en='Relief Light 3D', notch=False, diff=False,
 par=[P('dp', 'Глубина', 0, 400, 1, 200, 'p'), P('an', 'Движение света, °/с', -180, 180, 1, 40), P('el', 'Высота света', 5, 85, 1, 35, 'd'), P('sp', 'Блеск', 0, 200, 1, 70, 'p'),
      P('sm', 'Сглаживание, px', 1, 12, .5, 2.5), P('ic', 'Цвет картинки', 0, 100, 1, 100, 'p'), COL('c1', 'Цвет света', '#ffffff')],
 pre=[('Металл', 'ic=20;sp=180'), ('Глубоко', 'dp=300')],
 gl=r'''vec2 e2=vec2(P[4],0.)/R,e3=vec2(0.,P[4])/R;float hl=lum(tx(u-e2).rgb),hr=lum(tx(u+e2).rgb),hd=lum(tx(u-e3).rgb),hu=lum(tx(u+e3).rgb);
  float k=P[0]/100.*6.;vec3 nr=normalize(vec3((hl-hr)*k,(hd-hu)*k,1.));float la=t*P[1]*.01745+.8,le=P[2]*.01745;vec3 Ld=normalize(vec3(cos(la)*cos(le),sin(la)*cos(le),sin(le)));
  float df=max(dot(nr,Ld),0.);float spc=pow(max(dot(reflect(-Ld,nr),vec3(0,0,1)),0.),24.)*P[3]/100.;
  vec3 base=mix(vec3(.55),c.rgb,P[5]/100.);o=vec4(base*(.2+1.05*df)*C0.rgb+C0.rgb*spc,c.a);'''),
]

if __name__ == '__main__':
    import json, os, re, subprocess, sys, tempfile
    here = os.path.dirname(os.path.abspath(__file__))
    d = json.load(open(sys.argv[1])); HEAD = d['HEAD']
    DECL_ES = "uniform sampler2D T;uniform sampler2D H;uniform sampler2DArray HA;uniform vec2 R;uniform float t,B,Bi,ri,KC;uniform float P[8];uniform vec4 C0,C1;in vec2 uv;out vec4 o;"
    DECL = ("layout(binding=0) uniform sampler2D T;layout(binding=1) uniform sampler2D H;layout(binding=2) uniform sampler2DArray HA;"
            "layout(std140,binding=0) uniform UB{vec2 R;float t,B,Bi,ri,KC;float P[8];vec4 C0,C1;};"
            "layout(location=0) in vec2 uv;layout(location=0) out vec4 o;")
    assert DECL_ES in HEAD
    H450 = HEAD.replace('#version 300 es', '#version 450\n#define texture(s, p) textureLod(s, p, 0.)\n').replace('precision highp float;precision highp sampler2DArray;', '').replace(DECL_ES, DECL)
    tmp = tempfile.mkdtemp(); out = []; bad = 0
    # Огонь и Дым (1.0.x) — шаг симуляции без «отпечатков»: сдвиг каждый кадр чуть случайный (дробная часть и поперёк),
    # иначе новая порция у края ложится ровно через одинаковый шаг и видны полосы, параллельные краям
    OVR = []
    for k in ('n_fire', 'n_smoke'):
        sim = d['fx'][k]['sim']; a = 'vec2 bu=u-vel*vec2(1./AS.x,1.);'; assert a in sim, k
        sim = sim.replace(a, 'vec2 jt=vec2(h1(vec2(fract(t*7.13)*91.,3.7)),h1(vec2(fract(t*5.31)*77.,9.1)))-.5;vec2 bu=u-vel*vec2(1./AS.x,1.)*(1.+jt.x*.9)+vec2(jt.y,jt.x)*px*1.5;')
        OVR.append(dict(k=k + '#sim', gl=sim))
    for f in FX + OVR:
        g = os.path.join(tmp, f['k'] + '.frag'); sp = g + '.spv'; open(g, 'w').write(H450 + f['gl'] + '\n}\n')
        r = subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.0', '-S', 'frag', '-o', sp, g], capture_output=True, text=True)
        if r.returncode: print('ОШИБКА', f['k'], (r.stdout + r.stderr)[-600:]); bad += 1; continue
        r = subprocess.run(['spirv-cross', sp, '--hlsl', '--shader-model', '50', '--entry', 'main'], capture_output=True, text=True)
        if r.returncode: print('ОШИБКА', f['k'], r.stderr[-600:]); bad += 1; continue
        out.append((f['k'], r.stdout))
    if bad: sys.exit(1)
    gp = os.path.join(here, '../../desktop/electron/native/core/fxgen.hpp'); s = open(gp, encoding='utf-8').read()
    s = re.sub(r'  \{"y6_[^"]+", "fx", R"FX\(.*?\)FX"\},\n', '', s, flags=re.S)
    ov = {o['k'] for o in OVR}
    for k, h in out:
        if k in ov:  # замена готового шейдера 1.0.x
            s, nrep = re.subn(r'(  \{"' + re.escape(k) + r'", "[a-z]+", R"FX\().*?(\)FX"\},\n)', lambda m_: m_.group(1) + h + m_.group(2), s, count=1, flags=re.S); assert nrep == 1, k
    mark = '};\ninline const char* const kMeta'; assert mark in s
    s = s.replace(mark, ''.join('  {"%s", "fx", R"FX(%s)FX"},\n' % (k, h) for k, h in out if k not in ov) + mark)
    open(gp, 'w', encoding='utf-8').write(s)
    C = lambda x: json.dumps(str(x), ensure_ascii=False)
    def N(v):
        x = float(v); t = repr(x) if x != int(x) else str(int(x)) + '.'; return t + 'f'
    T = {'p': 'p', 'd': 'd', 'n': 'n', 'c': 'c', 's': 's', 'b': 'b'}
    def par(q):
        t = q['t']
        if t == 's': return '{%s,%s,0.f,0.f,0.f,0.f,\'s\',%s,%s,false}' % (C(q['id']), C(q['l']), C(q['sdef']), C('\n'.join(a + '\t' + b for a, b in q['opts'])))
        if t == 'c': return '{%s,%s,0.f,0.f,0.f,0.f,\'c\',%s,"",false}' % (C(q['id']), C(q['l']), C(q['sdef']))
        return '{%s,%s,%s,%s,%s,%s,\'%s\',"","",%s}' % (C(q['id']), C(q['l']), N(q['mn']), N(q['mx']), N(q['st']), N(q['df']), T[t], 'true' if q.get('eng') else 'false')
    mp = os.path.join(here, '../src/fxmeta.hpp'); m = open(mp, encoding='utf-8').read()
    m = re.sub(r'static const PDef fxy6_\w+\[\] = \{.*?\};\n', '', m)
    m = re.sub(r',\n \{"y6_[^\n]*\}(?=[,}])', '', m)
    defs = ''.join('static const PDef fxy6_%s[] = {%s};\n' % (f['k'][3:], ','.join(par(q) for q in f['par'])) for f in FX)
    i = m.find('static const FxDef kFx[]'); m = m[:i] + defs + m[i:]
    rows = ''.join(',\n {%s,%s,%s,%s,"",%s,%s,false,%d,fxy6_%s,%s}' % (C(f['k']), C(f['k']), C(f['n']), C(f['en']), 'true' if f['notch'] else 'false', 'true' if f['diff'] else 'false',
                   len(f['par']), f['k'][3:], C('\n'.join(a + '\t' + b for a, b in f.get('pre', [])))) for f in FX)
    j = m.find('};\nconstexpr int kFxN'); m = m[:j] + rows + m[j:]
    n = len(re.findall(r'^ \{"[^"]+","[^"]+",', m[m.find('kFx[]'):m.find('constexpr int kFxN')], flags=re.M))
    m = re.sub(r'constexpr int kFxN = \d+;', 'constexpr int kFxN = %d;' % n, m)
    open(mp, 'w', encoding='utf-8').write(m)
    print('эффектов добавлено', len(out), '· всего в таблице', n)
