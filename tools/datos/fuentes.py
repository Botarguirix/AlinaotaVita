# Prepara las fuentes del menu MODS: redibuja cada letra latina y rusa dentro del hueco que ya ocupa en la imagen de letras del juego.
# Las medidas siguen siendo las originales: ningun texto se mueve. Lo que la fuente no traiga (y el chino, japones y coreano) se queda como estaba.
# Entrada: ../_VitaComun/recursos/fuentes/*.ttf (o la carpeta que se diga). Salida: work/datos/fuentes/<Nombre>.let. Uso: fuentes.py [carpeta]
import sys,os,struct,glob,time,numpy as np
from concurrent.futures import ProcessPoolExecutor
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import letras
R=letras.R; PAD=letras.PAD; K=letras.K
QUIERE=list(range(33,0x180))+list(range(0x400,0x460))+list(map(ord,'“”„‘’–—…•€™'))
def huecos():
    pid,d=letras.activo(); G={g['m_Index']:g for g in d['m_GlyphTable']}; H={}
    for q in d['m_CharacterTable']:
        g=G.get(q['m_GlyphIndex']); r=g and g['m_GlyphRect']
        if r and r['m_Width']: m=list(g['m_Metrics'].values()); H[q['m_Unicode']]=(r['m_X'],r['m_Y'],r['m_Width'],r['m_Height'],m[1],m[2],m[3])
    b=open(os.path.join(R,'work/letras.bin'),'rb').read(); p,n=struct.unpack_from('<qI',b); o=12; T=struct.Struct('<I5f4ifi'); C=struct.Struct('<iIIf'); g={}
    for i in range(n): x=T.unpack_from(b,o+i*T.size); g[x[0]]=x
    o+=n*T.size
    for i in range(n):
        _,u,ix,_=C.unpack_from(b,o+i*C.size); x=g[ix]
        if x[8]: H[u]=(x[6],x[7],x[8],x[9],x[2],x[3],x[4])
    return {u:H[u] for u in QUIERE if u in H}
def distancia(a,W,H):
    e=np.zeros_like(a); e[1:]|=a[1:]!=a[:-1]; ey=np.argwhere(e); e2=np.zeros_like(a); e2[:,1:]|=a[:,1:]!=a[:,:-1]; ex=np.argwhere(e2)
    P=np.concatenate([ey+[0,.5],ex+[.5,0]]).astype(np.float32); Y=(np.arange(H)+.5)*K; X=(np.arange(W)+.5)*K; D=np.empty((H,W),np.float32)
    for j in range(H): D[j]=np.sqrt((((P[None,:,0]-Y[j])**2)+((P[None,:,1]-X[:,None])**2)).min(1))/K
    D=np.where(a[np.ix_(Y.astype(int),X.astype(int))],D,-D); return np.clip((.5+D/(2*(PAD+1)))*255+.5,0,255).astype(np.uint8)[::-1]
def una(t):
    from PIL import Image,ImageDraw,ImageFont
    ruta,H=t; f=ImageFont.truetype(ruta,400,layout_engine=ImageFont.Layout.BASIC); c=f.getbbox('H',anchor='ls'); esc=H[ord('H')][3]*K/(c[3]-c[1]); nada=bytes(f.getmask('\U0010FFFD')); out=b''; n=0; falta=''
    for u,(x,y,w,h,_,bx,by) in H.items():
        q=chr(u); m=f.getmask(q)
        if bytes(m)==nada or not m.getbbox(): falta+=q; continue
        l,a,r,b=f.getbbox(q,anchor='ls'); im=Image.new('L',(r-l+8,b-a+8)); ImageDraw.Draw(im).text((4-l,4-a),q,font=f,fill=255,anchor='ls'); z=im.getbbox(); im=im.crop(z); arr=(a-4+z[1])*esc; aba=(a-4+z[3])*esc # arriba y abajo respecto a la linea de escritura
        techo=int(np.floor(-by))*K; suelo=techo+h*K; an=min(max(1,round(im.width*esc)),w*K); arr=max(arr,techo); aba=min(aba,suelo)
        if aba-arr<K: falta+=q; continue
        im=im.resize((an,max(1,round(aba-arr))),Image.LANCZOS); W,Q=w+2*PAD,h+2*PAD; g=np.zeros((Q*K,W*K),bool); px=PAD*K+(w*K-an)//2; py=PAD*K+round(arr-techo); s=np.asarray(im)>127
        if not s.any(): falta+=q; continue
        g[py:py+s.shape[0],px:px+s.shape[1]]=s; out+=struct.pack('<4H',x-PAD,y-PAD,W,Q)+distancia(g,W,Q).tobytes(); n+=1
    nom=os.path.splitext(os.path.basename(ruta))[0]; open(os.path.join(R,'work/datos/fuentes',nom.replace(' ','_')+'.let'),'wb').write(struct.pack('<4sI',b'ALET',n)+out); return nom,n,len(out),falta
if __name__=='__main__':
    T=time.time(); d=sys.argv[1] if len(sys.argv)>1 else os.path.join(R,'../_VitaComun/recursos/fuentes'); os.makedirs(os.path.join(R,'work/datos/fuentes'),exist_ok=True); H=huecos(); print('huecos',len(H))
    with ProcessPoolExecutor(3) as ex:
        for nom,n,s,fa in ex.map(una,[(r,H) for r in sorted(glob.glob(os.path.join(d,'*.ttf')))]): print(f'{nom}: {n} letras, {s>>10} KiB, faltan {len(fa)}: {fa[:40]}',flush=True)
    print(f'{time.time()-T:.0f}s')
