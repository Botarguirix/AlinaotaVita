# Une work/datos en un solo archivo (work/datos.paq) que el juego desempaqueta en la Vita la primera vez. Lleva datos del juego: NO publicar.
import os, struct, zlib
r = 'work/datos'; L = sorted(os.path.join(d, f).replace('\\', '/')[len(r) + 1:] for d, _, F in os.walk(r) for f in F)
with open('work/datos.paq', 'wb') as o:
    o.write(b'APQ1' + struct.pack('<I', len(L)))
    for f in L:
        b = open(f'{r}/{f}', 'rb').read(); n = f.encode(); o.write(struct.pack('<III', len(n), len(b), zlib.adler32(b)) + n + b)
print(len(L), 'archivos', os.path.getsize('work/datos.paq'), 'bytes')
