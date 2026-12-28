"""docs/controls.png: mapa de controles de Alina of the Arena (español / inglés), dibujado a mano (sin arte del juego).

Uso:  python -I tools/make_controls.py
Los botones salen de plataforma/vita.cpp y del mapa de mando del propio juego.
"""
import os
from PIL import Image, ImageDraw, ImageFont

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'docs', 'controls.png')
TITLE, VERSION = 'Alina of the Arena PSVITA', 'en desarrollo / WIP'
SCREEN = ('ALINA', 'of the Arena', 'CONTROLES / CONTROLS')
W, H = 1800, 1120
BG, INK, SUB, LINE = (238, 242, 247), (24, 38, 58), (60, 72, 90), (70, 130, 170)
BODY, EDGE, DARK, SCR = (32, 42, 58), (90, 104, 124), (14, 20, 30), (36, 62, 92)
F = r'C:\Windows\Fonts\segoeui.ttf'; FB = r'C:\Windows\Fonts\segoeuib.ttf'; SYM = r'C:\Windows\Fonts\seguisym.ttf'


def font(size, bold=False):
    return ImageFont.truetype(FB if bold else F, size)


img = Image.new('RGB', (W, H), BG)
d = ImageDraw.Draw(img)
d.text((70, 55), TITLE, font=font(54, True), fill=INK)
d.text((70, 122), 'PS VITA  •  CONTROLES / CONTROLS', font=font(26), fill=SUB)
d.text((W - 70, 85), VERSION, font=font(28, True), fill=INK, anchor='rm')

# consola
d.rounded_rectangle((380, 275, 580, 320), radius=22, fill=EDGE)            # L
d.rounded_rectangle((1220, 275, 1420, 320), radius=22, fill=EDGE)          # R
d.rounded_rectangle((330, 300, 1470, 825), radius=190, fill=BODY, outline=EDGE, width=4)
d.rounded_rectangle((570, 345, 1230, 755), radius=22, fill=DARK, outline=EDGE, width=3)
d.rounded_rectangle((590, 365, 1210, 715), radius=12, fill=SCR)
d.text((900, 470), SCREEN[0], font=font(46, True), fill='white', anchor='mm')
d.text((900, 530), SCREEN[1], font=font(34), fill=(150, 200, 230), anchor='mm')
d.text((900, 605), SCREEN[2], font=font(19), fill=(210, 220, 230), anchor='mm')
d.text((900, 736), 'PS VITA', font=font(20), fill=(220, 225, 235), anchor='mm')
# cruceta, sticks, PS
d.rounded_rectangle((427, 395, 473, 525), radius=6, fill=DARK, outline=EDGE, width=2)
d.rounded_rectangle((385, 437, 515, 483), radius=6, fill=DARK, outline=EDGE, width=2)
for cx in (450, 1350):
    d.ellipse((cx - 46, 598, cx + 46, 690), fill=DARK, outline=EDGE, width=3)
    d.ellipse((cx - 30, 614, cx + 30, 674), fill=BODY, outline=EDGE, width=2)
d.ellipse((430, 735, 470, 775), outline=EDGE, width=2)
d.text((450, 755), 'PS', font=font(13), fill=(200, 205, 215), anchor='mm')
# botones de cara
FACE = {'tri': (1350, 402, (90, 200, 170), '△'), 'sq': (1285, 465, (220, 150, 210), '□'),
        'ci': (1415, 465, (235, 110, 110), '○'), 'x': (1350, 528, (130, 170, 245), '✕')}
for x, y, c, s in FACE.values():
    d.ellipse((x - 29, y - 29, x + 29, y + 29), fill=DARK, outline=EDGE, width=3)
    d.text((x, y + 1), s, font=ImageFont.truetype(SYM, 32), fill=c, anchor='mm')
for x, t in ((1305, 'SELECT'), (1390, 'START')):
    d.rounded_rectangle((x - 28, 735, x + 28, 749), radius=7, fill=EDGE)
    d.text((x, 770), t, font=font(14), fill=(200, 205, 215), anchor='mm')


def label(x, y, head, sub, anchor='l', sym=None):
    """Texto de una accion. sym = (simbolo, color) se dibuja con la fuente de simbolos delante del titulo."""
    fh = font(27, True)
    w = d.textlength(head, font=fh) + (40 if sym else 0)
    x0 = x if anchor == 'l' else x - w
    if sym:
        d.text((x0 + 14, y + 17), sym[0], font=ImageFont.truetype(SYM, 28), fill=sym[1], anchor='mm')
        x0 += 40
    d.text((x0, y), head, font=fh, fill=INK)
    if sub: d.text((x if anchor == 'l' else x - d.textlength(sub, font=font(23)), y + 38), sub, font=font(23), fill=SUB)


def line(*pts):
    d.line(pts, fill=LINE, width=3)


def col(k): return FACE[k][3], FACE[k][2]


# hombros
label(330, 213, 'L  ·  Panel superior izq. / Top-left panel', None); line((480, 255), (480, 290))
label(1470, 213, 'R  ·  Panel superior der. / Top-right panel', None, 'r'); line((1320, 255), (1320, 290))
# izquierda (el texto no pasa de x=300 para no tapar la consola)
label(55, 330, 'Cruceta / D-pad', 'Moverse / Navigate'); line((60, 430), (350, 440), (385, 460))
label(55, 560, 'Stick izq. / L-stick', 'Moverse / Navigate'); line((60, 640), (350, 640), (404, 660))
label(55, 860, 'Pantalla táctil / Touch screen', '1 dedo = ratón / 1 finger = mouse')
d.text((55, 936), '2 dedos = clic derecho / 2 fingers = right click  (sin probar / untested)', font=font(23), fill=SUB)
# derecha
label(1500, 330, 'Usar objeto', 'Use item / mejora', sym=col('tri')); line((1379, 395), (1460, 360), (1490, 360))
label(1500, 450, 'Cancelar', 'Cancel / Back', sym=col('ci')); line((1444, 470), (1490, 480))
label(1500, 570, 'Aceptar', 'Accept / Play card', sym=col('x')); line((1376, 545), (1460, 595), (1490, 595))
label(1500, 690, 'Stick der.', 'R-stick: paneles / panels'); line((1396, 650), (1460, 715), (1490, 715))
label(1120, 860, 'Ver carta / View card', None, 'r', sym=col('sq')); line((1256, 465), (1245, 465), (1245, 845), (1130, 845))
label(1745, 860, 'START  ·  Ver arena / View arena', None, 'r'); line((1390, 785), (1390, 845), (1500, 845))

d.rounded_rectangle((65, 1000, 1735, 1080), radius=22, fill=(214, 228, 240))
d.text((900, 1040), 'SELECT + L  ·  Equipo izquierdo / Left gear          SELECT + R  ·  Equipo derecho / Right gear', font=font(26, True), fill=INK, anchor='mm')
img.save(OUT, optimize=True)
print('->', os.path.normpath(OUT))


# --- Pantalla de controles que se abre desde el menu del juego (960x544, letra grande para 5"). Solo dibujo propio.
def pantalla(idioma, titulo, filas_a, filas_b, pie):
    import struct
    im = Image.new('RGB', (960, 544), (16, 13, 14)); g = ImageDraw.Draw(im)
    g.text((480, 40), titulo, font=font(34, True), fill=(240, 236, 228), anchor='mm')
    g.line((300, 68, 660, 68), fill=(110, 90, 84), width=2)
    COL = {'✕': (130, 170, 245), '○': (235, 110, 110), '□': (220, 150, 210), '△': (90, 200, 170)}
    for x0, filas in ((30, filas_a), (500, filas_b)):
        y = 100
        for boton, texto in filas:
            g.rounded_rectangle((x0, y - 21, x0 + 150, y + 21), radius=10, fill=(52, 44, 46), outline=(120, 100, 94), width=2)
            sim = boton in COL
            g.text((x0 + 75, y), boton, font=ImageFont.truetype(SYM, 28) if sim else font(19, True), fill=COL.get(boton, (245, 240, 232)), anchor='mm')
            g.text((x0 + 166, y), texto, font=font(22), fill=(228, 222, 212), anchor='lm')
            y += 52
    g.text((480, 514), pie, font=font(19), fill=(170, 160, 150), anchor='mm')
    arte = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'plataforma', 'arte')
    px = im.convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM).tobytes()      # el motor lee de abajo arriba
    open(os.path.join(arte, f'controles_{idioma}.tex'), 'wb').write(struct.pack('<4sIIII', b'ATEX', 960, 544, 32, len(px)) + px)
    im.save(os.path.join(arte, f'controles_{idioma}.png'), optimize=True)


pantalla('es', 'CONTROLES',
    [('CRUCETA', 'Moverse'), ('STICK IZQ.', 'Moverse y desplazar'), ('✕', 'Aceptar / jugar carta'), ('○', 'Cancelar / volver'),
     ('□', 'Ver carta y palabras'), ('△', 'Usar objeto / ver mejora'), ('START', 'Ver la arena')],
    [('L', 'Panel de arriba izquierdo'), ('R', 'Panel de arriba derecho'), ('SELECT + L', 'Equipo izquierdo'), ('SELECT + R', 'Equipo derecho'),
     ('STICK DER.', 'Equipo, objetos y panel'), ('1 DEDO', 'Tocar (como el ratón)'), ('2 DEDOS', 'Clic derecho')],
    'Pulsa cualquier botón o toca la pantalla para volver')
pantalla('en', 'CONTROLS',
    [('D-PAD', 'Navigate'), ('LEFT STICK', 'Navigate and scroll'), ('✕', 'Accept / play card'), ('○', 'Cancel / back'),
     ('□', 'View card keywords'), ('△', 'Use item / view upgrade'), ('START', 'View the arena')],
    [('L', 'Top-left panel'), ('R', 'Top-right panel'), ('SELECT + L', 'Left gear'), ('SELECT + R', 'Right gear'),
     ('RIGHT STICK', 'Gear, items and panel'), ('1 FINGER', 'Touch (like a mouse)'), ('2 FINGERS', 'Right click')],
    'Press any button or touch the screen to go back')
