# Icono y LiveArea. Sin argumentos: con las imagenes de plataforma/arte -> plataforma/sce_sys. --propio: dibujo de reserva, sin nada del juego.
# --personal <carpeta con library_hero, logo...> [icono.png]: arte sacado de la copia del usuario -> work/sce_sys_personal.
import os,sys,math,random,glob
from PIL import Image,ImageDraw,ImageFont,ImageFilter,ImageOps,ImageChops
R=os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')); K=3
F=os.path.join(R,'../_VitaComun/recursos/fuentes/Quantico.ttf'); ROJO=(196,72,70); AZUL=(92,142,190); NOCHE=(22,14,18); ARENA=(196,150,96)
def guarda(im,d,n): # 8 bits con paleta completa: si no, la consola da el error 0x8010113D
    p=os.path.join(d,n); os.makedirs(os.path.dirname(p),exist_ok=True); q=im.convert('RGB').quantize(256,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.FLOYDSTEINBERG); a=q.getpalette()[:768]; q.putpalette(a+[0]*(768-len(a))); q.save(p,optimize=True); q=Image.open(p); assert q.mode=='P' and len(q.getpalette())==768; print(n,q.size,os.path.getsize(p))
def mezcla(a,b,t): return tuple(int(x+(y-x)*t) for x,y in zip(a,b))
def arena(w,h,sol=(.5,.34),r=.36): # anfiteatro al atardecer
    W,H=w*K,h*K; im=Image.new('RGB',(W,H)); d=ImageDraw.Draw(im); hz=int(H*.62)
    for y in range(H): d.line([(0,y),(W,y)],fill=mezcla((44,18,28),(206,106,62),min(1,y/hz)) if y<hz else mezcla(ARENA,(74,44,36),(y-hz)/(H-hz)))
    cx,cy,q=W*sol[0],H*sol[1],H*r; g=Image.new('L',(W,H)); ImageDraw.Draw(g).ellipse([cx-q*1.25,cy-q*1.25,cx+q*1.25,cy+q*1.25],fill=150); im.paste((255,196,120),mask=g.filter(ImageFilter.GaussianBlur(q*.22))); d=ImageDraw.Draw(im); d.ellipse([cx-q,cy-q,cx+q,cy+q],fill=(255,232,186))
    az=random.Random(7)
    for f in range(4): # gradas
        y0=hz-H*(.20-.05*f); c=mezcla((70,32,38),(36,20,28),f/3); P=[(x,y0-H*.10*((x/W-.5)*2)**2) for x in range(0,W+1,K*4)]; d.polygon(P+[(W,hz+K),(0,hz+K)],fill=c); s=max(2,int(H*.012))
        for x in range(0,W,int(s*2.6)):
            y=y0-H*.10*((x/W-.5)*2)**2; t=az.choice([mezcla(c,ROJO,.45),mezcla(c,AZUL,.4),mezcla(c,(230,190,150),.3)]); d.ellipse([x-s,y-s+az.random()*s,x+s,y+s*1.6],fill=t)
    for y in range(hz,H): d.line([(0,y),(W,y)],fill=mezcla(ARENA,(74,44,36),(y-hz)/(H-hz))) # tapa el sol
    d.rectangle([0,hz-H*.015,W,hz+H*.012],fill=(30,16,22)); return im
def espada(L,c): # apunta hacia arriba, centrada
    a=int(L*.36); im=Image.new('RGBA',(a,L)); d=ImageDraw.Draw(im); m=a/2; h=L*.055; b=NOCHE+(255,)
    def pol(P,col): d.polygon(P,fill=col+(255,))
    g=L*.018; pol([(m,0),(m+h+g,L*.10),(m+h+g,L*.70),(m-h-g,L*.70),(m-h-g,L*.10)],NOCHE); pol([(m,g*1.6),(m+h,L*.11),(m+h,L*.70),(m,L*.70)],(176,184,196)); pol([(m,g*1.6),(m-h,L*.11),(m-h,L*.70),(m,L*.70)],(236,240,246))
    d.rounded_rectangle([m-a*.46,L*.67,m+a*.46,L*.75],L*.03,fill=b); d.rounded_rectangle([m-a*.41,L*.685,m+a*.41,L*.735],L*.02,fill=c+(255,)); d.rectangle([m-h*.75,L*.74,m+h*.75,L*.93],fill=b); d.rectangle([m-h*.4,L*.75,m+h*.4,L*.92],fill=(112,74,52,255)); d.ellipse([m-h*1.1,L*.89,m+h*1.1,L*.89+h*2.2],fill=b); d.ellipse([m-h*.7,L*.89+h*.4,m+h*.7,L*.89+h*1.8],fill=c+(255,)); return im
def emblema(s): # escudo de seis lados partido en dos colores, con dos espadas cruzadas
    S=s*K; im=Image.new('RGBA',(S,S)); d=ImageDraw.Draw(im); hx=lambda r:[(S/2+r*math.sin(math.pi/3*i),S/2-r*math.cos(math.pi/3*i)) for i in range(6)]
    d.polygon(hx(S*.49),fill=NOCHE+(255,)); d.polygon(hx(S*.455),fill=(232,206,160,255)); q=Image.new('RGBA',(S,S)); e=ImageDraw.Draw(q); e.rectangle([0,0,S//2,S],fill=mezcla(ROJO,NOCHE,.25)+(255,)); e.rectangle([S//2,0,S,S],fill=mezcla(AZUL,NOCHE,.25)+(255,)); m=Image.new('L',(S,S)); ImageDraw.Draw(m).polygon(hx(S*.42),fill=255); im.paste(q,(0,0),m)
    for g,c in ((-38,AZUL),(38,ROJO)): z=espada(int(S*.86),c).rotate(g,expand=True,resample=Image.BICUBIC); im.alpha_composite(z,((S-z.width)//2,(S-z.height)//2))
    return im.resize((s,s),Image.LANCZOS)
def letrero(im,t,x,y,t1,ancla='mm',c=(250,238,216)): d=ImageDraw.Draw(im); d.text((x,y),t,font=ImageFont.truetype(F,t1),fill=c,anchor=ancla,stroke_width=max(2,t1//12),stroke_fill=NOCHE)
def propio():
    S=os.path.join(R,'plataforma/sce_sys'); ic=arena(128,128,(.5,.40),.40).resize((128,128),Image.LANCZOS); e=emblema(118); ic.paste(e,(5,5),e); guarda(ic,S,'icon0.png')
    p=arena(960,544,(.5,.36),.30).resize((960,544),Image.LANCZOS); e=emblema(250); p.paste(e,(355,70),e); letrero(p,'ALINA OF THE ARENA',480,400,58); letrero(p,'PS Vita · versión no oficial',480,456,24); guarda(p,S,'pic0.png')
    b=arena(840,500,(.17,.36),.22).resize((840,500),Image.LANCZOS); e=emblema(190); b.paste(e,(48,85),e); letrero(b,'ALINA OF THE ARENA',420,380,48); letrero(b,'versión no oficial para PS Vita',420,428,21); guarda(b,S,'livearea/contents/bg.png')
    g=arena(280,158,(.5,.40),.42).resize((280,158),Image.LANCZOS); e=emblema(108); g.paste(e,(86,6),e); guarda(g,S,'livearea/contents/startup.png')
def personal(o,ico=None):
    S=os.path.join(R,'work/sce_sys_personal'); f=lambda n:next(iter(glob.glob(os.path.join(o,'**',n+'.*'),recursive=True))); H=Image.open(f('library_hero')).convert('RGB'); L=Image.open(f('logo')).convert('RGBA'); L=L.crop(L.getbbox())
    def pon(im,w,x,y): l=L.resize((w,L.height*w//L.width),Image.LANCZOS); im.paste(l,(x-l.width//2,y-l.height//2),l)
    p=ImageOps.fit(H,(960,544),Image.LANCZOS); pon(p,460,480,400); guarda(p,S,'pic0.png'); b=ImageOps.fit(H,(840,500),Image.LANCZOS); pon(b,330,420,400); guarda(b,S,'livearea/contents/bg.png'); g=ImageOps.fit(H,(280,158),Image.LANCZOS); pon(g,170,140,70); guarda(g,S,'livearea/contents/startup.png')
    i=Image.open(ico).convert('RGBA') if ico else ImageOps.fit(H,(128,128)).convert('RGBA'); z=Image.new('RGBA',i.size,NOCHE+(255,)); z.alpha_composite(i); guarda(z.resize((128,128),Image.LANCZOS),S,'icon0.png')
def usuario(o): # imagenes que dio el usuario: fondo 960x544, icono redondo y hoja de tres logotipos (se usa el tercero)
    S=os.path.join(R,'plataforma/sce_sys'); H=Image.open(os.path.join(o,'fondo.png')).convert('RGB'); L=Image.open(os.path.join(o,'logos.png')).convert('RGBA'); L=L.crop((0,712,L.width,L.height)); L=L.crop(L.getchannel('A').point(lambda v:255 if v>40 else 0).getbbox())
    def pon(im,w,x,y,f,borde=0): # sombra detras para que se lea sobre cualquier fondo
        l=L.resize((w,L.height*w//L.width),Image.LANCZOS); m=Image.new('L',im.size); m.paste(l.getchannel('A'),(x-l.width//2,y-l.height//2)); m=m.filter(ImageFilter.MaxFilter(3)).filter(ImageFilter.GaussianBlur(f)).point(lambda v:min(255,int(v*1.7)))
        if borde: # la sombra se apaga antes del borde: sin ella, el boton queda igual que el fondo que tapa
            W,H2=im.size; r=Image.new('L',(W,H2)); r.putdata([int(255*min(1,max(0,min(a,b,W-1-a,H2-1-b)-2)/borde)) for b in range(H2) for a in range(W)]); m=ImageChops.multiply(m,r)
        im.paste((8,4,10),mask=m); im.paste(l,(x-l.width//2,y-l.height//2),l)
    p=ImageOps.fit(H,(960,544),Image.LANCZOS); pon(p,500,330,350,9); guarda(p,S,'pic0.png'); b=ImageOps.fit(H,(840,500),Image.LANCZOS,centering=(1,.5)); guarda(b,S,'livearea/contents/bg.png')
    g=b.crop((280,139,560,297)); pon(g,248,140,60,5,borde=30); # el boton es solo el logo: detras, el mismo trozo de fondo que tapa
    guarda(g,S,'livearea/contents/startup.png')
    i=Image.open(os.path.join(o,'icono.png')).convert('RGB'); c=i.convert('L').point(lambda v:255 if v<200 else 0).getbbox() # solo el circulo, llenando la burbuja y sin esquinas blancas
    i=i.crop(c).resize((132,132),Image.LANCZOS).crop((2,2,130,130)); m=Image.new('L',(512,512)); ImageDraw.Draw(m).ellipse([6,6,505,505],fill=255); z=Image.new('RGB',(128,128),NOCHE); z.paste(i,mask=m.resize((128,128),Image.LANCZOS)); guarda(z,S,'icon0.png')
if __name__=='__main__':
    if sys.argv[1:2]==['--propio']: propio()
    elif sys.argv[1:2]==['--personal']: personal(*sys.argv[2:4])
    else: usuario(os.path.join(R,'plataforma/arte'))
