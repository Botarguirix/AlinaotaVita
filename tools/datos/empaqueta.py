# Reune escenas, objetos, animaciones y controladores en work/datos/juego.pak (formato propio, ver motor/pak.cpp).
import sys,os,struct,collections,zlib,time
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..'); sys.path[:0]=[os.path.join(R,'work/herramientas/py/Lib/site-packages'),os.path.dirname(os.path.abspath(__file__))]
import UnityPy; from UnityPy.helpers import Tpk
D=os.path.join(R,'work/juego/original/Alina of the Arena_Data'); NF=['globalgamemanagers','globalgamemanagers.assets','resources.assets','sharedassets0.assets','sharedassets1.assets','level0','level1','Resources/unity_builtin_extra']
T0=time.time(); env=UnityPy.load(*[D+'/'+f for f in NF]); F={k.split('/')[-1]:v for k,v in env.files.items()}; IX={n.split('/')[-1]:i for i,n in enumerate(NF)}
S={}; 
def cad(s): return S.setdefault(s,len(S))
P=struct.pack
def st(s): b=s.encode('utf8'); return P('<I',len(b))+b
def pp(p): return P('<iq',p['m_FileID'],p['m_PathID'])
CRUDO={1,4,224,212,222,198,199,225,95,21,221,82,120,96,20,223,320,23,33,241,243,245,61,58,49,147,78,5,141,50,114,30}
PLANO={28,83,48,128,213,74,91,687078895}
def nombre(e): return e.path.split('/')[-1]
def destino(fn,p):
    if p['m_FileID']==0: return fn,p['m_PathID']
    return nombre(F[fn].externals[p['m_FileID']-1]),p['m_PathID']
def rel(fn,d,pid):
    if d==fn: return dict(m_FileID=0,m_PathID=pid)
    for i,e in enumerate(F[fn].externals):
        if nombre(e)==d: return dict(m_FileID=i+1,m_PathID=pid)
    raise Exception(f'{fn} no ve {d}')
cacheT={}
def tree(fn,pid):
    k=(fn,pid)
    if k not in cacheT: cacheT[k]=F[fn].objects[pid].read_typetree()
    return cacheT[k]
# --- esquemas
PR={'bool':1,'UInt8':1,'SInt8':1,'char':1,'SInt16':2,'UInt16':2,'short':2,'unsigned short':2,'int':4,'unsigned int':4,'SInt32':4,'UInt32':4,'float':4,'SInt64':8,'UInt64':8,'long long':8,'unsigned long long':8,'double':8,'FileSize':8,'Type*':4}
def esquema(cid):
    out=[]
    def rec(n):
        i=len(out); out.append(None); ty=n.m_Type; al=1 if (n.m_MetaFlag or 0)&0x4000 else 0; k=0; sz=0
        if ty=='string': k=2; al=1
        elif ty=='TypelessData': k=4; al=1
        elif ty in PR: k=3; sz=PR[ty]
        else:
            if ty=='Array': k=1; rec(n.m_Children[1])
            else:
                for c in n.m_Children: rec(c)
        def fijo(m,p):
            t=m.m_Type
            if t in('string','TypelessData','Array'): return None
            if t in PR: p+=PR[t]
            else:
                for c in m.m_Children:
                    p=fijo(c,p)
                    if p is None: return None
            return (p+3)&~3 if (m.m_MetaFlag or 0)&0x4000 else p
        f=fijo(n,0); out[i]=P('<HBBHHi',cad(n.m_Name),k,sz,al,len(out),-1 if f is None else f)
    rec(Tpk.get_typetree_node(cid,(2021,3,3,1))); return out
# --- planos
def sprite(fn,pid):
    d=tree(fn,pid); rd=d['m_RD']; at=0; afn=fn
    if d['m_SpriteAtlas']['m_PathID']:
        afn,ap=destino(fn,d['m_SpriteAtlas']); A=tree(afn,ap)
        if '_m' not in A: A['_m']={repr(k):v for k,v in A['m_RenderDataMap']}
        q=A['_m'].get(repr(d['m_RenderDataKey'] if not isinstance(d['m_RenderDataKey'],list) else tuple(d['m_RenderDataKey']))) or A['_m'].get(repr(d['m_RenderDataKey']))
        if q is None: raise Exception('sin atlas')
        at=1
    else: q=rd
    tx=rel(fn,*destino(afn,q['texture'])) if q['texture']['m_PathID'] else dict(m_FileID=0,m_PathID=0); W=H=1
    if tx['m_PathID']: t=tree(*destino(fn,tx)); W,H=t['m_Width'],t['m_Height']
    vd=rd['m_VertexData']; n=vd['m_VertexCount']; ch=vd['m_Channels']; b=bytes(vd['m_DataSize']); str0=sum(c['dimension']&15 for c in ch if c['stream']==0)*4; o1=(n*str0+15)&~15
    u=q['uvTransform']; V=[]
    for i in range(n):
        x,y,z=struct.unpack_from('<3f',b,i*str0+ch[0]['offset'])
        uu,vv=(x*u['x']+u['y'])/W,(y*u['z']+u['w'])/H
        V.append((x,y,uu,vv))
    ib=bytes(rd['m_IndexBuffer']); r,o,bd,tr,to=d['m_Rect'],d['m_Offset'],d['m_Border'],q['textureRect'],q['textureRectOffset']; pv=d['m_Pivot']
    return st(d['m_Name'])+P('<4f2f4f2ff',r['x'],r['y'],r['width'],r['height'],o['x'],o['y'],bd['x'],bd['y'],bd['z'],bd['w'],pv['x'],pv['y'],d['m_PixelsToUnits'])+pp(tx)+P('<4f2fII',tr['x'],tr['y'],tr['width'],tr['height'],to['x'],to['y'],at|(q['settingsRaw']<<1),n)+b''.join(P('<4f',*v) for v in V)+P('<I',len(ib)//2)+ib
ATT=collections.Counter()
def clip(fn,pid):
    d=tree(fn,pid); m=d['m_MuscleClip']; c=m['m_Clip']['data']; bc=d['m_ClipBindingConstant']; dat=c['m_StreamedClip']['data']; ns=c['m_StreamedClip']['curveCount']; nd=c['m_DenseClip']['m_CurveCount']; k=c['m_ConstantClip']['data']; b=P(f'<{len(dat)}I',*dat); p=0; cur=collections.defaultdict(list)
    while p<len(b):
        t,n=struct.unpack_from('<fi',b,p); p+=8
        for _ in range(n):
            i,a0,a1,a2,a3=struct.unpack_from('<i4f',b,p); p+=20; cur[i].append((max(t,-1e9),a0,a1,a2,a3))
    assert nd==0
    for i,v in enumerate(k): cur[ns+i]=[(-1e9,0,0,0,v)]
    T=[]; ci=0
    for g in bc['genericBindings']:
        at,ty=g['attribute'],g['typeID']; ATT[(at,ty)]+=1; pt=bool(g['isPPtrCurve']); n=1 if pt or ty!=4 else {1:3,2:4,3:3,4:3}[at]; o=P('<IIiBB',g['path'],at,ty,1 if pt else 0,n)+pp(g['script'])
        for j in range(n):
            q=cur.get(ci+j,[]); o+=P('<I',len(q))
            for x in q:
                if pt: o+=P('<f',x[0])+pp(bc['pptrCurveMapping'][int(x[4])])
                else: o+=P('<5f',*x)
        ci+=n; T.append(o)
    assert ci==ns+len(k),(d['m_Name'],ci,ns,len(k))
    return st(d['m_Name'])+P('<fffBI',d['m_SampleRate'],m['m_StartTime'],m['m_StopTime'],1 if m['m_LoopTime'] else 0,len(T))+b''.join(T)+P('<I',len(d['m_Events']))+b''.join(P('<f',e['time'])+st(e['functionName'])+st(e['data'])+P('<fi',e['floatParameter'],e['intParameter'])+pp(e['objectReferenceParameter']) for e in d['m_Events'])
def control(fn,pid):
    d=tree(fn,pid); c=d['m_Controller']; tos=dict(d['m_TOS']); vals=c['m_Values']['data']['m_ValueArray']; df=c['m_DefaultValues']['data']; o=st(d['m_Name'])+P('<I',len(vals))
    for v in vals:
        t=v['m_Type']; i=v['m_Index']; x={1:lambda:df['m_FloatValues'][i],3:lambda:df['m_IntValues'][i],4:lambda:df['m_BoolValues'][i],9:lambda:df['m_BoolValues'][i]}[t](); o+=P('<IIf',v['m_ID'],t,float(x))
    def tr(L):
        r=P('<I',len(L))
        for t in L:
            t=t['data']; cs=[x['data'] for x in t['m_ConditionConstantArray']]; r+=P('<IfffBBBBI',t['m_DestinationState'],t['m_TransitionDuration'],t['m_TransitionOffset'],t['m_ExitTime'],t['m_HasExitTime'],t['m_HasFixedDuration'],t['m_CanTransitionToSelf'],t['m_InterruptionSource'],len(cs))+b''.join(P('<IIff',x['m_ConditionMode'],x['m_EventID'],x['m_EventThreshold'],x['m_ExitTime']) for x in cs)
        return r
    L=c['m_LayerArray']; o+=P('<I',len(L))+b''.join(P('<IfII',l['data']['m_StateMachineIndex'],l['data']['m_DefaultWeight'],l['data']['m_Binding'],l['data']['(int&)m_LayerBlendingMode']) for l in L)
    M=c['m_StateMachineArray']; o+=P('<I',len(M))
    for m in M:
        m=m['data']; SS=m['m_StateConstantArray']; o+=P('<II',m['m_DefaultState'],len(SS))
        for s in SS:
            s=s['data']; b=s['m_BlendTreeConstantArray']; ci=-1; bp=0; bh=[]
            if b:
                N=b[0]['data']['m_NodeArray']
                if N:
                    n0=N[0]['data']; ci=n0['m_ClipID']; ci=-1 if ci==0xFFFFFFFF else ci
                    if n0['m_ChildIndices']: assert n0['m_BlendType']==0; bp=n0['m_BlendEventID']; bh=[(th,N[q]['data']['m_ClipID']) for th,q in zip(n0['m_Blend1dData']['data']['m_ChildThresholdArray'],n0['m_ChildIndices'])]
            o+=P('<IIIfIBi',s['m_NameID'],s['m_FullPathID'],s['m_TagID'],s['m_Speed'],s['m_SpeedParamID'],s['m_WriteDefaultValues'],ci)+P('<II',bp,len(bh))+b''.join(P('<fi',*x) for x in bh)+tr(s['m_TransitionConstantArray'])
        o+=tr(m['m_AnyStateTransitionConstantArray'])
        for q in m.get('m_SelectorStateConstantArray',[]): SEL.append((d['m_Name'],q))
    return o+P('<I',len(d['m_AnimationClips']))+b''.join(pp(x) for x in d['m_AnimationClips'])
SEL=[]
def plano(fn,pid,c):
    if c==213: return sprite(fn,pid)
    if c==74: return clip(fn,pid)
    if c==91: return control(fn,pid)
    d=tree(fn,pid)
    if c==28: s=d['m_TextureSettings']; return st(d['m_Name'])+P('<iiiii',d['m_Width'],d['m_Height'],d['m_TextureFormat'],s['m_FilterMode'],s['m_WrapU'])
    if c==83: return st(d['m_Name'])+P('<fii',d['m_Length'],d['m_Frequency'],d['m_Channels'])
    if c==128: return st(d['m_Name'])
    if c==48:
        f=d['m_ParsedForm']; L=f['m_PropInfo']['m_Props']; return st(f['m_Name'])+P('<I',len(L))+b''.join(st(p['m_Name'])+P('<i4f',p['m_Type'],*[p[f'm_DefValue_{i}_'] if f'm_DefValue_{i}_' in p else p[f'm_DefValue[{i}]'] for i in range(4)])+st(p['m_DefTexture']['m_DefaultName']) for p in L)
    if c==687078895: return st(d['m_Name'])+P('<I',len(d['m_PackedSprites']))+b''.join(pp(x)+st(n) for x,n in zip(d['m_PackedSprites'],d['m_PackedSpriteNamesToIndex']))
def letras(fn,pid,b): # anade las letras de letras.py a las tablas de la fuente
    import comprueba as cp
    f=os.path.join(R,'work/letras.bin')
    if not os.path.exists(f): return b
    z=open(f,'rb').read(); q,n=struct.unpack_from('<qI',z)
    if fn!='sharedassets0.assets' or q!=pid: return b
    r=cp.Lector(b,0,len(b)); r.t('PPtr'); r.g('B',1); r.al(); r.t('PPtr'); r.t('String'); pos={}
    for k,t in cp.F['TMPro.TMP_FontAsset']:
        i=r.p; v=r.t(t)
        if k in ('m_GlyphTable','m_CharacterTable'): pos[k]=(i,r.p,len(v)); assert r.p-i-4==len(v)*(48 if k=='m_GlyphTable' else 16),(k,r.p-i,len(v))
    (g0,g1,gn),(c0,c1,cn)=pos['m_GlyphTable'],pos['m_CharacterTable']; assert g1<=c0; G=z[12:12+48*n]; C=z[12+48*n:]; assert len(C)==16*n
    print('letras anadidas',n); return b[:g0]+P('<I',gn+n)+b[g0+4:g1]+G+b[g1:c0]+P('<I',cn+n)+b[c0+4:c1]+C+b[c1:]
def main():
    B=bytearray(); E=[]; mal=collections.Counter(); ord={}
    for i,nf in enumerate(NF):
        fn=nf.split('/')[-1]; f=F[fn]; ex=[IX.get(nombre(e),-1) for e in f.externals]; L=[]
        for pid in sorted(f.objects):
            o=f.objects[pid]; c=int(o.type.value) if hasattr(o.type,'value') else int(o.class_id)
            if c==115: d=tree(fn,pid); ord[(d['m_Namespace']+'.' if d['m_Namespace'] else '')+d['m_ClassName']]=d['m_ExecutionOrder']; continue
            if c not in CRUDO and c not in PLANO: continue
            k=-1
            try:
                if c in PLANO: b=plano(fn,pid,c)
                else:
                    b=o.get_raw_data()
                    if c==114:
                        fi,sp=struct.unpack_from('<iq',b,16); d,sp=destino(fn,dict(m_FileID=fi,m_PathID=sp))
                        if sp==0 or d not in F or sp not in F[d].objects: continue
                        d=tree(d,sp); k=cad((d['m_Namespace']+'.' if d['m_Namespace'] else '')+d['m_ClassName'])
                        if d['m_ClassName']=='TMP_FontAsset': b=letras(fn,pid,bytes(b))
            except Exception as e: mal[(c,repr(e)[:90])]+=1; continue
            while len(B)&3: B.append(0)
            L.append(P('<iiIIi',pid,c,len(B),len(b),k)); B+=b
        E.append((cad(fn),ex,L))
    SC=[(c,esquema(c)) for c in sorted(CRUDO-{114})]; orden=[(cad(n),v) for n,v in ord.items() if v]
    h=P('<4sI',b'APK1',len(S))+b''.join(st(s) for s in S)
    h+=P('<I',len(SC))+b''.join(P('<iI',c,len(n))+b''.join(n) for c,n in SC)+P('<I',len(orden))+b''.join(P('<ii',*x) for x in orden)+P('<I',len(E))+b''.join(P('<II',n,len(ex))+P(f'<{len(ex)}i',*ex)+P('<I',len(L))+b''.join(L) for n,ex,L in E)+P('<I',len(B)); h+=bytes(-len(h)&15)
    open(os.path.join(R,'work/datos/juego.pak'),'wb').write(h+B); print('objetos',sum(len(L) for _,_,L in E),f'{len(h)/2**20:.2f}+{len(B)/2**20:.2f} MiB {time.time()-T0:.0f}s','mal',dict(mal)); print('atributos',ATT.most_common()); print('orden',{n:v for n,v in ord.items() if v}); print('selectores',[(n,[ (t['data']['m_Destination'],len(t['data']['m_ConditionConstantArray'])) for t in q['data']['m_TransitionConstantArray']]) for n,q in SEL][:12])
main()
for n in ['m_Color.a','m_Color.r','m_Color.g','m_Color.b','m_IsActive','m_Sprite','m_AnchoredPosition.x','m_AnchoredPosition.y','m_SizeDelta.x','InitialModule.startColor.maxColor.a','m_Enabled','m_LocalPosition.y']: print(n,zlib.crc32(n.encode()),end='; ')
