# Lee los MonoBehaviour con la forma calculada por el traductor (generado/serie.txt) y exige consumir cada byte.
import sf,struct,clases,collections,sys,os,time
F={}; cur=None
for l in open(os.path.join(os.path.dirname(__file__),'..','..','generado','serie.txt'),encoding='utf8'):
    if l[0]!=' ': n,a,g=l.rstrip().split('|'); cur=F[n]=[]
    else: n,t=l.strip().split(' ',1); cur.append((n,t))
P={'Boolean':('B',1),'Byte':('B',1),'SByte':('b',1),'Char':('H',2),'Int16':('h',2),'UInt16':('H',2),'Int32':('i',4),'UInt32':('I',4),'Single':('f',4),'Int64':('q',8),'UInt64':('Q',8),'Double':('d',8)}
V={'Vector2':2,'Vector3':3,'Vector4':4,'Rect':4,'Quaternion':4,'Matrix4x4':16,'Color':4,'Color32':1,'LayerMask':1,'Vector2Int':2,'Vector3Int':3,'RectInt':4,'Bounds':6,'RectOffset':4,'Hash128':4}
VI={'Vector2Int','Vector3Int','RectInt','RectOffset','LayerMask','Color32'}
class Lector:
    def __init__(s,b,p,fin): s.b=b;s.p=p;s.fin=fin
    def g(s,f,n):
        if s.p+n>s.fin: raise EOFError(f'fin {s.p}>{s.fin}')
        v=struct.unpack_from('<'+f,s.b,s.p)[0]; s.p+=n; return v
    def al(s): s.p=(s.p+3)&~3
    def cuenta(s):
        n=s.g('i',4)
        if n<0 or n>(s.fin-s.p): raise EOFError(f'lista {n}')
        return n
    def t(s,t,prof=0):
        if t in P: v=s.g(*P[t]); s.al(); return v
        if t=='String': n=s.cuenta(); v=s.b[s.p:s.p+n].decode('utf8','replace'); s.p+=n; s.al(); return v
        if t=='PPtr': return (s.g('i',4),s.g('q',8))
        if t[0]=='[':
            e=t[1:]; n=s.cuenta()
            if e in P: r=[s.g(*P[e]) for _ in range(n)]; s.al(); return r
            return [s.t(e,prof) for _ in range(n)]
        if t[0]=='{':
            n=t[1:]
            if prof>9: return None
            return {k:s.t(x,prof+1) for k,x in F[n]}
        if t.startswith('UnityEngine.'):
            n=t[12:]
            if n in V: r=[s.g('i' if n in VI else 'f',4) for _ in range(V[n])]; return r
            if n=='AnimationCurve': k=s.cuenta(); r=[[s.g('f',4) for _ in range(4)]+[s.g('i',4)]+[s.g('f',4) for _ in range(2)] for _ in range(k)]; return (r,s.g('i',4),s.g('i',4),s.g('i',4))
            if n=='Gradient': r=[s.g('f',4) for _ in range(32)]; h=[s.g('H',2) for _ in range(16)]; m=s.g('i',4); k=[s.g('B',1),s.g('B',1)]; s.al(); return (r,h,m,k)
        raise KeyError(t)
def lee(b,p,s,n):
    r=Lector(b,p,p+s); go=r.t('PPtr'); en=r.g('B',1); r.al(); sc=r.t('PPtr'); nm=r.t('String'); d={k:(r.t(t)) for k,t in F[n]}; return r,go,en,nm,d
if __name__=='__main__':
    S=clases.scripts(); ok=0; mal=collections.defaultdict(list); sin=collections.Counter(); T=time.time()
    for fn in sf.FS[2:7]:
        v,uv,tt,b,O=sf.load(fn)
        for pid,p,s,cl,si in O:
            if cl!=114: continue
            sid=struct.unpack_from('<q',b,p+20)[0]; x=S.get(sid,('?','','?')); n=(x[1]+'.' if x[1] else '')+x[2]
            if n not in F: sin[n]+=1; continue
            try:
                r,*_=lee(b,p,s,n)
                if (r.p-p+3)//4*4==(s+3)//4*4: ok+=1
                else: mal[n].append(f'{fn}:{pid} leidos {r.p-p} de {s}')
            except Exception as e: mal[n].append(f'{fn}:{pid} {e!r}')
    print('exactos',ok,'mal',sum(map(len,mal.values())),'sin tabla',sum(sin.values()),f'{time.time()-T:.1f}s')
    for n,l in sorted(mal.items(),key=lambda x:-len(x[1]))[:25]: print(' ',n,len(l),l[0])
    print(sin.most_common(30))
