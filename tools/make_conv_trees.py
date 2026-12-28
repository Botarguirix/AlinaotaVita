# Formas de los objetos de Unity 2021.3.3 (de la tabla que trae UnityPy) para el conversor de la Vita: motor/conv_arboles.h
import os, sys
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); sys.path.insert(0, os.path.join(R, 'work/herramientas/py/Lib/site-packages'))
from UnityPy.helpers import Tpk
CRUDO = [1,4,224,212,222,198,199,225,95,21,221,82,120,96,20,223,320,23,33,241,243,245,61,58,49,147,78,5,141,50,30]
PLANO = [28,83,48,128,213,74,91,687078895,115]
cad = {}; N = []; C = []
def s(x): return cad.setdefault(x, len(cad))
def rec(n):
    N.append((s(n.m_Name), s(n.m_Type), 1 if (n.m_MetaFlag or 0) & 0x4000 else 0, len(n.m_Children)))
    for c in n.m_Children: rec(c)
for c in sorted(CRUDO + PLANO):
    C.append((c, len(N))); rec(Tpk.get_typetree_node(c, (2021, 3, 3, 1)))
with open(os.path.join(R, 'motor/conv_arboles.h'), 'w', newline='\n') as f:
    f.write('// Generado por tools/make_conv_trees.py: no editar\n')
    f.write('static const char* const ARB_CAD[] = { %s };\n' % ','.join('"%s"' % x for x in cad))
    f.write('static const struct { uint16_t nombre, tipo; uint8_t alinea; uint16_t hijos; } ARB[] = { %s };\n' % ','.join('{%d,%d,%d,%d}' % n for n in N))
    f.write('static const struct { int clase, raiz; } ARB_CLASE[] = { %s };\n' % ','.join('{%d,%d}' % c for c in C))
print(len(N), len(cad))
