# Lista de clases de codigo que usan las escenas -> work/clases.txt
import sf,struct,collections,sys
def scripts():
    S={}
    v,uv,tt,b,O=sf.load('globalgamemanagers.assets')
    for pid,p,s,cl,si in O:
        if cl==115:
            r=sf.R(b,p); r.st(); r.p+=4+16; c=r.st(); ns=r.st(); S[pid]=(r.st(),ns,c)
    return S
if __name__=='__main__':
    S=scripts(); n=collections.Counter()
    for fn in sf.FS[2:7]:
        v,uv,tt,b,O=sf.load(fn)
        for pid,p,s,cl,si in O:
            if cl==114:
                fid,sid=struct.unpack_from('<iq',b,p+16); n[S.get(sid,('?','?',str(sid)))]+=1
    with open(sys.argv[1],'w') as f:
        for (a,ns,c),k in sorted(n.items()): f.write(f'{a.removesuffix(".dll")}|{ns+"." if ns else ""}{c}|{k}\n')
    print(len(n),sum(n.values())); print([x for x in n if 'Survivor' not in x[1]])
