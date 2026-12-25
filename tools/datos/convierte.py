# Convierte imagenes y sonidos de la copia local a formato propio en work/datos/. Uso: convierte.py [img|son] [procesos]
#  .tex = 'ATEX', ancho, alto, formato(1 DXT1, 5 DXT5, 8 A8, 32 RGBA), tamaño, datos        .snd = 'ASND', frecuencia, canales, muestras, bloque, tamaño, IMA-ADPCM (bloques de WAV)
import sys,os,struct,subprocess,io,time,wave,numpy as np
from concurrent.futures import ProcessPoolExecutor
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import sf
SAL=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','work','datos')
def mod4(rgba,w,h):
    W,H=(w+3)&~3,(h+3)&~3
    if (W,H)==(w,h): return rgba,w,h
    a=np.frombuffer(rgba,np.uint8).reshape(h,w,4); return np.pad(a,((0,H-h),(0,W-w),(0,0)),mode='edge').tobytes(),W,H
def psnr(a,b):
    a=np.frombuffer(a,np.uint8).reshape(-1,4).astype(float); b=np.frombuffer(b,np.uint8).reshape(-1,4).astype(float); v=a[:,3:]/255*a[:,:3]-b[:,3:]/255*b[:,:3]; e=(np.square(v).mean()*3+np.square(a[:,3]-b[:,3]).mean())/4
    return 99 if e==0 else 10*np.log10(65025/e)
def imagen(x):
    fn,pid,t=x
    import texture2ddecoder as td,etcpak
    if t['ssz']: f=open(os.path.join(sf.D,t['path']),'rb'); f.seek(t['off']); d=f.read(t['ssz'])
    else: d=open(os.path.join(sf.D,fn),'rb').read()[t['at0']:t['at0']+t['inl']]
    w,h,f=t['w'],t['h'],t['f']; n=((w+3)//4)*((h+3)//4); q=99; bgra=lambda b: np.frombuffer(b,np.uint8).reshape(-1,4)[:,[2,1,0,3]].tobytes()
    if f==10: F,o=1,d[:n*8]
    elif f==12: F,o=5,d[:n*16]
    elif f==1: F,o=8,d[:w*h]
    else:
        if f==25: r=bgra(td.decode_bc7(d[:n*16],w,h))
        elif f==4: r=d[:w*h*4]
        elif f==5: r=np.frombuffer(d[:w*h*4],np.uint8).reshape(-1,4)[:,[1,2,3,0]].tobytes()
        elif f==3: r=np.insert(np.frombuffer(d[:w*h*3],np.uint8).reshape(-1,3),3,255,1).tobytes()
        elif f==14: r=bgra(d[:w*h*4])
        else: return (fn,pid,t['n'],f'formato {f} sin convertir',0,0)
        if w*h<=4096 or f!=25: F,o=32,r
        else:
            p,W,H=mod4(r,w,h); o=etcpak.compress_bc3(p,W,H); F=5; q=psnr(p,bgra(td.decode_bc3(o,W,H)))
    if len(o)<{1:n*8,5:n*16,8:w*h,32:w*h*4}[F]: return (fn,pid,t['n'],'datos cortos',0,0)
    open(os.path.join(SAL,'img',f"{fn.split('.')[0]}_{pid}.tex".replace('/','_')),'wb').write(struct.pack('<4sIIII',b'ATEX',w,h,F,len(o))+o); return (fn,pid,t['n'],'',len(o),q)
def sonido(x):
    fn,pid,a,src=x
    import fmod_toolkit
    f=open(os.path.join(sf.D,src),'rb'); f.seek(a['off']); d=f.read(a['sz']); w=wave.open(io.BytesIO(next(iter(fmod_toolkit.raw_to_wav(d,a['n'],a['ch'],a['fq']).values())))); ch,fq,nf,sw=w.getnchannels(),w.getframerate(),w.getnframes(),w.getsampwidth(); pcm=w.readframes(nf)
    if sw!=2: return (fn,pid,a['n'],f'{sw*8} bits',0,0)
    if abs(nf/fq-a['ln'])>0.05: return (fn,pid,a['n'],f'dura {nf/fq:.2f} y debe {a["ln"]:.2f}',0,0)
    p=subprocess.run(['ffmpeg','-v','error','-f','s16le','-ar',str(fq),'-ac',str(ch),'-i','-','-c:a','adpcm_ima_wav','-block_size','1024','-f','wav','-bitexact','-'],input=pcm,capture_output=True)
    if p.returncode: return (fn,pid,a['n'],p.stderr.decode()[:80],0,0)
    b=p.stdout; i=12; fm=da=None
    while i+8<=len(b):
        k,n=struct.unpack_from('<4sI',b,i)
        if k==b'fmt ': fm=struct.unpack_from('<HHIIHH',b,i+8)
        if k==b'data': da=b[i+8:i+8+n] if n<0xFFFFFF00 else b[i+8:]
        i+=8+n+(n&1)
    if not np.frombuffer(pcm,np.int16).any(): return (fn,pid,a['n'],'silencio total',0,0)
    open(os.path.join(SAL,'son',f"{fn.split('.')[0]}_{pid}.snd".replace('/','_')),'wb').write(struct.pack('<4sIIIII',b'ASND',fq,ch,nf,fm[4],len(da))+da); return (fn,pid,a['n'],'',len(da),nf/fq)
def lista(q):
    L=[]
    for fn in sf.FS:
        v,uv,tt,b,O=sf.load(fn)
        for pid,p,s,cl,si in O:
            if q=='img' and cl==28:
                t=sf.tex(b,p); r=sf.R(b,p)
                if t['w']==0: continue
                t['at0']=t['at']
                L.append((fn,pid,t))
            if q=='son' and cl==83:
                a=sf.aud(b,p); r=sf.R(b,p); r.st(); r.p+=20; r.u('B'); r.al(); r.u('i'); r.p+=3; r.al(); L.append((fn,pid,a,r.st()))
    return L
if __name__=='__main__':
    q=sys.argv[1]; T=time.time(); os.makedirs(os.path.join(SAL,q),exist_ok=True); L=lista(q)
    with ProcessPoolExecutor(int(sys.argv[2]) if len(sys.argv)>2 else 3) as ex: R=list(ex.map(imagen if q=='img' else sonido,L,chunksize=4))
    ok=[r for r in R if not r[3]]; print(q,'bien',len(ok),'de',len(L),f'{sum(r[4] for r in ok)/2**20:.1f} MiB {time.time()-T:.0f}s')
    for r in R:
        if r[3]: print('  FALLO',*r[:4])
    if q=='img': print('  peores (dB):',[(r[2],round(r[5],1)) for r in sorted(ok,key=lambda r:r[5])[:8]])
    else: print('  segundos',round(sum(r[5] for r in ok)))
