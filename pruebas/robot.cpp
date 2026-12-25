// Jugador automatico para las pruebas: pulsa botones al azar. Con "facil" deja a los enemigos con 1 de vida y cura a Alina, para recorrer la partida entera.
#include "decl.h"
#include "unity.h"
#include <string.h>

bool robot_on;
static uint32_t s; static uint32_t al() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
void robot_semilla(int v) { robot_on = v != 0; s = v * 2654435761u + 77; }
static uint32_t bot; static int hasta, espera; int robot_facil = 1; static int combates; 
uint32_t robot(int cuadro)
{
    if (robot_facil && cuadro % 30 == 0) { static Klass *K = clase("Survivor.CharacterBase"), *KM = clase("Survivor.MainController"); for (Nat* n : tabla) if (n && !n->muerto && n->cls == 114) { Guion* g = (Guion*)n; if (g->k == KM && g->m && robot_facil >= 2) ((T_Survivor_MainController*)g->m)->f42_isSkipFight = (cuadro / 3000 + 1) % robot_facil != 0; if (!g->m || !g->go || !g->go->enJer || !il_es(g->k, K)) continue; auto* c = (T_Survivor_CharacterBase*)g->m; const char* e = etiq_nom(g->go->etiq); if (!strcmp(e, "Hero")) { if (robot_facil == 1) c->f13__hp_k__BackingField = c->f14_hpMax; } else if (!strcmp(e, "Enemy") && c->f13__hp_k__BackingField > 1) c->f13__hp_k__BackingField = 1; } }
    if (cuadro < hasta) return bot; if (bot) { bot = 0; hasta = cuadro + 6 + al() % 14; return 0; }
    static uint32_t ult; uint32_t q = al() % 100; if (ult == B_ESTE && q < 55) q = 90; /* salir del todo de los menus dentro de menus */ bot = q < 42 ? B_SUR : q < 54 ? B_DER : q < 64 ? B_IZQ : q < 74 ? B_ARR : q < 83 ? B_ABA : q < 97 ? B_ESTE : q < 98 ? B_NORTE : q < 98 ? B_L : q < 99 ? B_R : al() % 2 ? B_LT : B_RT; ult = bot; hasta = cuadro + 4; return bot;
}
