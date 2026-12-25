# Dibuja con la fuente original del juego las letras que Unity crea sobre la marcha (tildes, kana, hangul, cirilico...) y las deja ya puestas.
# Salida: work/datos/img/sharedassets0_322.tex con las letras nuevas y work/letras.bin (tablas que empaqueta.py mete en la fuente). Uso: letras.py [prueba]
import sys,os,struct,json,io,time,math,numpy as np
from concurrent.futures import ProcessPoolExecutor
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import sf,clases,comprueba as c
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..'); FN='sharedassets0.assets'; TAM=42; PAD=9; K=8; F=None
def fuente():
    v,uv,tt,b,O=sf.load(FN)
    for pid,p,s,cl,si in O:
        if cl==128:
            i=b.find(b'OTTO',p,p+s)
            if i>0: return bytes(b[i:p+s])
def activo(quiere='NotoSans'):
    S=clases.scripts(); v,uv,tt,b,O=sf.load(FN); T=[]; A=None
    for pid,p,s,cl,si in O:
        if cl!=114: continue
        x=S.get(struct.unpack_from('<q',b,p+20)[0],('?','','?'))
        if x[2]=='TMP_FontAsset':
            r,go,en,nm,d=c.lee(b,p,s,'TMPro.TMP_FontAsset')
            if quiere in nm: A=(pid,d)
    return A
def textos(o):
    if isinstance(o,str): yield o
    elif isinstance(o,list):
        for q in o: yield from textos(q)
    elif isinstance(o,dict):
        for q in o.values(): yield from textos(q)
def pedidas():
    q=set(range(0xA1,0x180))|set(range(0x401,0x460))|set(range(0x3041,0x3097))|set(range(0x30A1,0x30FF))|set(map(ord,'\u00a0“”„‘’–—…«»•€™、。「」『』・ー〜！？（）：；，．％＋－×÷→←↑↓★☆○●◎△▲▽▼□■◆◇'))
    for d,_,fs in os.walk(os.path.join(R,'work/datos/Localization')):
        for f in fs:
            if not f.endswith('.json'): continue
            t=open(os.path.join(d,f),encoding='utf-8-sig').read()
            try: t=''.join(textos(json.loads(t)))
            except ValueError: pass
            q|=set(map(ord,t))
    S=clases.scripts()
    for fn in sf.FS[2:7]: # textos fijos de las escenas (creditos y demas)
        v,uv,tt,b,O=sf.load(fn)
        for pid,p,s,cl,si in O:
            if cl!=114: continue
            x=S.get(struct.unpack_from('<q',b,p+20)[0],('?','','?')); n=(x[1]+'.' if x[1] else '')+x[2]
            if n not in c.F: continue
            try: d=c.lee(b,p,s,n)[4]
            except Exception: continue
            q|=set(map(ord,''.join(textos(d))))
    return {u for u in q if u>32 and u not in (0xFFFD,0xFEFF,0x200B) and not 0xD800<=u<0xF900}
def abre(d):
    global F
    from PIL import ImageFont
    F=ImageFont.truetype(io.BytesIO(d),TAM*K,layout_engine=ImageFont.Layout.BASIC)
def dibuja(u):
    from PIL import Image,ImageDraw
    ch=chr(u); av=F.getlength(ch)/K; m=(PAD+1)*K; Z=2*TAM*K; g=Image.new('L',(2*Z,2*Z)); ImageDraw.Draw(g).text((Z//2,Z),ch,font=F,fill=255,anchor='ls'); q=g.getbbox()
    if not q: return u,None,(0,0,0,0,av)
    x0,y0,x1,y1=q[0]-Z//2,q[1]-Z,q[2]-Z//2,q[3]-Z; gx,gy,GX,GY=x0//K,y0//K,-(-x1//K),-(-y1//K); w,h=GX-gx,GY-gy; im=g.crop((gx*K+Z//2-m,gy*K+Z-m,GX*K+Z//2+m,GY*K+Z+m)) # caja alineada a la cuadricula, como Unity
    a=np.asarray(im)>127; e=np.zeros_like(a); e[1:]|=a[1:]!=a[:-1]; ey=np.argwhere(e); e2=np.zeros_like(a); e2[:,1:]|=a[:,1:]!=a[:,:-1]; ex=np.argwhere(e2)
    P=np.concatenate([ey+[0,.5],ex+[.5,0]]).astype(np.float32); W,H=w+2*PAD,h+2*PAD; Y=(np.arange(H)+1.5)*K; X=(np.arange(W)+1.5)*K; D=np.empty((H,W),np.float32)
    for j in range(H): D[j]=np.sqrt((((P[None,:,0]-Y[j])**2)+((P[None,:,1]-X[:,None])**2)).min(1))/K
    s=a[np.ix_(Y.astype(int),X.astype(int))]; D=np.where(s,D,-D); v=np.clip((.5+D/(2*(PAD+1)))*255+.5,0,255).astype(np.uint8)[::-1]
    return u,(W,H,v.tobytes()),((x1-x0)/K,(y1-y0)/K,x0/K,-y0/K,av)
def main():
    T=time.time(); pid,d=activo(); ya={q['m_Unicode'] for q in d['m_CharacterTable']}; W,Hh=d['m_AtlasWidth'],d['m_AtlasHeight']; ap=d['m_AtlasTextures'][0][1]; v,uv,tt,b,O=sf.load(FN); t=next(sf.tex(b,p) for q,p,s,cl,si in O if q==ap)
    if t['ssz']: f=open(os.path.join(sf.D,t['path']),'rb'); f.seek(t['off']); px=f.read(t['ssz'])
    else: px=bytes(b[t['at']:t['at']+t['inl']])
    A=np.frombuffer(px[:W*Hh],np.uint8).reshape(Hh,W).copy(); fd=fuente(); print('atlas',W,Hh,'fuente',len(fd),'letras ya puestas',len(ya))
    if len(sys.argv)>1: # compara con letras que el juego ya trae
        abre(fd); G={g['m_Index']:g for g in d['m_GlyphTable']}; E=[]
        for q in d['m_CharacterTable'][20:1480:60]:
            g=G[q['m_GlyphIndex']]; r=g['m_GlyphRect']; u,im,me=dibuja(q['m_Unicode'])
            if not im or not r['m_Width']: continue
            w,h,z=im; z=np.frombuffer(z,np.uint8).reshape(h,w); o=A[r['m_Y']-PAD:r['m_Y']-PAD+h,r['m_X']-PAD:r['m_X']-PAD+w]; M=g['m_Metrics']; dif=abs(z.astype(int)-o); E.append(dif.mean()); print(hex(u),'medidas',[round(x,2) for x in me],[round(x,2) for x in M.values()],'caja',(w-18,h-18),(r['m_Width'],r['m_Height']),f'dif media {dif.mean():.2f} max {dif.max()} sesgo {(z.astype(int)-o).mean():.2f}')
        print('media',sum(E)/len(E)); return
    from PIL import ImageFont
    pide=sorted(pedidas()-ya); FT=ImageFont.truetype(io.BytesIO(fd),20); nada=bytes(FT.getmask('\U0010FFFD')); pide=[u for u in pide if bytes(FT.getmask(chr(u)))!=nada or u==0x3000]
    with ProcessPoolExecutor(4,initializer=abre,initargs=(fd,)) as ex: L=list(ex.map(dibuja,pide,chunksize=16))
    lib=np.ones((Hh,W),bool)
    for q in d['m_UsedGlyphRects']: lib[max(0,q['m_Y']-1):q['m_Y']+q['m_Height']+1,max(0,q['m_X']-1):q['m_X']+q['m_Width']+1]=False
    L.sort(key=lambda x:-(x[1][1] if x[1] else 0)); gl=b''; ct=b''; n=0; ix=1<<20; x=y=0; alto=0; fuera=[]
    ii=np.zeros((Hh+1,W+1),np.int64); ii[1:,1:]=np.cumsum(np.cumsum(~lib,0),1)
    for u,im,me in L:
        rx=ry=rw=rh=0
        if im:
            w,h,z=im; ok=False
            while y+h<=Hh:
                if x+w>W: x=0; y+=alto; alto=0; continue
                if alto==0: alto=h
                if ii[y+h,x+w]-ii[y,x+w]-ii[y+h,x]+ii[y,x]==0: ok=True; break
                x+=8
            if not ok: fuera.append(u); continue
            A[y:y+h,x:x+w]=np.frombuffer(z,np.uint8).reshape(h,w); rx,ry,rw,rh=x+PAD,y+PAD,w-2*PAD,h-2*PAD; x+=w
        gl+=struct.pack('<I5f4ifi',ix+n,*me,rx,ry,rw,rh,1.,0); ct+=struct.pack('<iIIf',1,u,ix+n,1.); n+=1
    open(os.path.join(R,'work/letras.bin'),'wb').write(struct.pack('<qI',pid,n)+gl+ct); o=A.tobytes(); open(os.path.join(R,'work/datos/img',f'sharedassets0_{ap}.tex'),'wb').write(struct.pack('<4sIIII',b'ATEX',W,Hh,8,len(o))+o)
    print('letras nuevas',n,'sin sitio',len(fuera),f'ocupado hasta fila {y+alto} de {Hh}, {time.time()-T:.0f}s')
if __name__=='__main__': main()
