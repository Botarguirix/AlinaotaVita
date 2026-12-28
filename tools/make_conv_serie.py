# Forma de las clases del juego (generado/serie.txt, del traductor) para el conversor: generado/conv_serie.h. Sale del codigo del juego.
import os
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
with open(os.path.join(R, 'generado/conv_serie.h'), 'w', newline='\n') as f:
    f.write('static const struct { const char *a, *b; } SERIE[] = {\n')
    for l in open(os.path.join(R, 'generado/serie.txt'), encoding='utf8'):
        if l[0] != ' ': f.write('{"%s",nullptr},\n' % l.rstrip().split('|')[0])
        else: n, t = l.strip().split(' ', 1); f.write('{"%s","%s"},\n' % (n, t))
    f.write('};\n')
