import struct,sys,os,collections,json
D=os.environ.get("ALINA_DATA") or os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","..","work","juego","original","Alina of the Arena_Data")
CL={1:'GameObject',4:'Transform',21:'Material',23:'MeshRenderer',28:'Texture2D',43:'Mesh',48:'Shader',49:'TextAsset',74:'AnimationClip',83:'AudioClip',89:'Cubemap',91:'AnimatorController',95:'Animator',114:'MonoBehaviour',115:'MonoScript',128:'Font',198:'ParticleSystem',199:'ParticleSystemRenderer',212:'SpriteRenderer',213:'Sprite',222:'CanvasRenderer',223:'Canvas',224:'RectTransform',225:'CanvasGroup',320:'PlayableDirector',687078895:'SpriteAtlas',84:'RenderTexture',241:'AudioMixerController',243:'AudioMixerGroup',82:'AudioSource',20:'Camera',61:'BoxCollider2D',50:'Rigidbody2D',331:'SpriteMask',210:'SortingGroup',329:'VideoClip',328:'VideoPlayer',221:'AnimatorOverrideController',111:'Animation'}
class R:
    def __init__(s,b,p=0,e='<'): s.b=b;s.p=p;s.e=e
    def u(s,f):
        v=struct.unpack_from(s.e+f,s.b,s.p); s.p+=struct.calcsize(s.e+f); return v[0] if len(v)==1 else v
    def al(s): s.p=(s.p+3)&~3
    def st(s):
        n=s.u('I'); v=s.b[s.p:s.p+n]; s.p+=n; s.al(); return v.decode('utf8','replace')
def load(fn):
    b=open(os.path.join(D,fn),'rb').read(); r=R(b,0,'>')
    r.u('II'); ver=r.u('I'); r.u('I'); be=b[16]; r.p=20
    ms=r.u('I'); fs=r.u('q'); do=r.u('q'); r.u('q')
    r.e='>' if be else '<'
    e=r.p; 
    while b[e]: e+=1
    uv=b[r.p:e].decode(); r.p=e+1
    r.u('i'); tt=r.u('B'); n=r.u('i'); types=[]
    for i in range(n):
        c=r.u('i'); r.u('B'); si=r.u('h')
        if c==114: r.p+=16
        r.p+=16
        if tt:
            nn=r.u('i'); sl=r.u('i'); r.p+=nn*32+sl; k=r.u('i'); r.p+=4*k
        types.append((c,si))
    n=r.u('i'); O=[]
    for i in range(n):
        r.al(); pid=r.u('q'); st=r.u('q'); sz=r.u('I'); t=r.u('i')
        O.append((pid,do+st,sz,types[t][0],types[t][1]))
    return ver,uv,tt,b,O
def tex(b,p):
    r=R(b,p); n=r.st(); r.u('i'); r.u('BB'); r.al()
    w,h,cs,ms,f,mc=r.u('iiiiii'); r.u('BBBB'); r.al(); r.u('i'); ic,td=r.u('ii')
    fl=r.u('iiiiii'); r.u('i'); r.u('i'); pl=r.u('I'); r.p+=pl; r.al(); 
    dl=r.u('I'); at=r.p; r.p+=dl; r.al(); off=r.u('Q'); sz=r.u('I'); path=r.st()
    return dict(n=n,w=w,h=h,f=f,m=mc,sz=cs,off=off,ssz=sz,path=path,inl=dl,at=at)
def aud(b,p):
    r=R(b,p); n=r.st(); lt,ch,fq,bps=r.u('iiii'); ln=r.u('f'); tr=r.u('B'); r.al(); ss=r.u('i'); pre,bg,l3=r.u('BBB'); r.al(); src=r.st(); off,sz=r.u('QQ'); cf=r.u('i')
    return dict(n=n,lt=lt,ch=ch,fq=fq,ln=ln,off=off,sz=sz,cf=cf,pre=pre)
FS=['globalgamemanagers','globalgamemanagers.assets','resources.assets','sharedassets0.assets','sharedassets1.assets','level0','level1','Resources/unity_builtin_extra']
if __name__=='__main__':
    TX=[];AU=[]
    for fn in FS:
        v,uv,tt,b,O=load(fn); c=collections.Counter(); z=collections.Counter()
        for pid,p,s,cl,si in O:
            c[cl]+=1; z[cl]+=s
            try:
                if cl==28: TX.append((fn,tex(b,p)))
                if cl==83: AU.append((fn,aud(b,p)))
            except Exception as e: print('ERR',fn,cl,e)
        print('==',fn,'fmt',v,uv,'typetree',tt,'objs',len(O)); print('  ',', '.join(f'{CL.get(k,k)}:{n}({z[k]//1024}K)' for k,n in c.most_common(45)))
    print('TEX',len(TX)); g=collections.defaultdict(lambda:[0,0,0])
    for fn,t in TX: a=g[t['f']]; a[0]+=1;a[1]+=t['w']*t['h'];a[2]+=t['sz']
    for k,a in g.items(): print(' fmt',k,'n',a[0],'Mpx %.1f MiB RGBA %.1f stored %.1f'%(a[1]/1e6,a[1]*4/2**20,a[2]/2**20))
    for fn,t in sorted(TX,key=lambda x:-x[1]['w']*x[1]['h'])[:45]: print('  ',fn,t['n'],t['w'],t['h'],'fmt',t['f'],'mips',t['m'],t['sz'])
    print('AUD',len(AU),'dur total s',sum(a['ln'] for _,a in AU)); print(collections.Counter((a['lt'],a['cf'],a['ch'],a['fq']) for _,a in AU).most_common(20))
    for fn,a in sorted(AU,key=lambda x:-x[1]['ln'])[:30]: print('  ',a['n'],'%.1fs'%a['ln'],a['ch'],a['fq'],'load',a['lt'],'cf',a['cf'],a['sz'])
