# Tablas del conversor de la Vita (motor/conv_tablas.h). Salen de las bibliotecas del PC, no del juego: el reparto de BC7 se
# averigua pasando bloques de prueba por texture2ddecoder, y la tabla de ajustes de sonido es la de la biblioteca fsb5 (MIT).
import os, sys
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); sys.path.insert(0, os.path.join(R, 'work/herramientas/py/Lib/site-packages'))
import texture2ddecoder as td
from fsb5.vorbis_headers import lookup
def bloque(campos):
    v = n = 0
    for val, bits in campos: v |= val << n; n += bits
    assert n <= 128
    return v.to_bytes(16, 'little')
def prueba(ns, p):
    if ns == 2: c = [(2, 2), (p, 6)] + [(x, 6) for x in (0, 63, 0, 0)] + [(x, 6) for x in (0, 0, 0, 63)] + [(0, 6)] * 4 + [(0, 2), ((1 << 46) - 1, 46)]
    else: c = [(4, 3), (p, 6)] + [(x, 5) for x in (0, 31, 0, 0, 0, 0)] + [(x, 5) for x in (0, 0, 0, 31, 0, 0)] + [(x, 5) for x in (0, 0, 0, 0, 0, 31)] + [((1 << 29) - 1, 29)]
    d = td.decode_bc7(bloque(c), 4, 4); reparto = 0; anclas = [0, 0, 0]
    for i in range(16):
        b, g, r = d[i * 4], d[i * 4 + 1], d[i * 4 + 2]; v = (r, g, b); s = v.index(max(v)); reparto |= s << (i * 2)
        if max(v) < 240: anclas[s] = i
    return reparto, anclas
with open(os.path.join(R, 'motor/conv_tablas.h'), 'w', newline='\n') as f:
    f.write('// Generado por tools/make_conv_tables.py: no editar\n')
    for ns in (2, 3):
        T = [prueba(ns, p) for p in range(64)]
        f.write(f'static const uint32_t BC7_P{ns}[64] = {{ {",".join(hex(t[0]) for t in T)} }};\n')
        for s in range(1, ns): f.write(f'static const uint8_t BC7_A{ns}_{s}[64] = {{ {",".join(str(t[1][s]) for t in T)} }};\n')
    f.write(f'static const struct {{ uint32_t crc; uint8_t q, ch; uint32_t hz; }} VORBIS_AJUSTES[] = {{ {",".join("{%du,%d,%d,%d}" % (k, *v) for k, v in sorted(lookup.items()))} }};\n')
print('motor/conv_tablas.h')
