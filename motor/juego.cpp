// Ajustes propios de Alina: color y sombra de los bordes de cada arena (perfiles 22766, 22767 y 22768 del original).
#include "decl.h"
#include "unity.h"
struct PerfilP { bool hay; float intens, suave; Col color, filtro; }; extern PerfilP perfil;
static Guion* de(const char* n) { Klass* k = clase(n); for (Nat* x : tabla) if (x && !x->muerto && x->cls == 114 && ((Guion*)x)->k == k && ((Guion*)x)->go && ((Guion*)x)->m) return (Guion*)x; return 0; }
void juego_perfil()
{
    static int c, i = -1; if (c++ % 20) return; Guion* g = de("Survivor.StageController"); int q = g ? ((T_Survivor_StageController*)g->m)->f2_currentInfexOfStageObj : -1; if (q < 0) q = 0; if (q > 2) q = 2; if (q == i) return; i = q;
    static const Col b[3] = { { .294f, .223f, .19f, 1 }, { .294f, .188f, .265f, 1 }, { 0, .349f, .309f, 1 } }, t[3] = { { 1, .996f, .958f, 1 }, { 1, .957f, .959f, 1 }, { .957f, 1, .975f, 1 } }; perfil.hay = true; perfil.color = b[q]; perfil.filtro = t[q];
}
