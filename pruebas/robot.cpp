// Jugador automatico para las pruebas: pulsa botones al azar. Con "facil" deja a los enemigos con 1 de vida y cura a Alina, para recorrer la partida entera.
#include "decl.h"
#include "unity.h"
#include <string.h>
#include <string>
#include <stdlib.h>

bool robot_on;
static uint32_t s; static uint32_t al() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
void robot_semilla(int v) { robot_on = v != 0; s = v * 2654435761u + 77; }
static uint32_t bot; static int hasta, espera; int robot_facil = 1; static int combates; 
uint32_t robot(int cuadro)
{
    if (robot_facil && cuadro % 30 == 0) { static Klass *K = clase("Survivor.CharacterBase"), *KM = clase("Survivor.MainController"); for (Nat* n : tabla) if (n && !n->muerto && n->cls == 114) { Guion* g = (Guion*)n; /* FACIL=100: los interruptores de programador del propio juego (saltar combates y recompensas), para recorrer las arenas */ if (g->k == KM && g->m && robot_facil >= 100) { auto* mc = (T_Survivor_MainController*)g->m; mc->f42_isSkipFight = 1; mc->f43_isSkipReward = robot_facil == 100; /* 101: los campeones se pelean de verdad, con recompensas */ mc->f44_isSkipFightUntilBoss = robot_facil == 101; } if (g->k == KM && g->m && robot_facil >= 2 && robot_facil < 100) ((T_Survivor_MainController*)g->m)->f42_isSkipFight = (cuadro / 3000 + 1) % robot_facil != 0; if (!g->m || !g->go || !g->go->enJer || !il_es(g->k, K)) continue; auto* c = (T_Survivor_CharacterBase*)g->m; const char* e = etiq_nom(g->go->etiq); if (!strcmp(e, "Hero")) { if (robot_facil == 1 || robot_facil >= 100) c->f13__hp_k__BackingField = c->f14_hpMax; } else if (!strcmp(e, "Enemy") && c->f13__hp_k__BackingField > 1) c->f13__hp_k__BackingField = 1; } }
    if (cuadro % 300 == 0) { static Klass* KP = clase("Survivor.GamePlayController"); static int ant = -1; for (Nat* n : tabla) if (n && !n->muerto && n->cls == 114) { Guion* g = (Guion*)n; if (g->k != KP || !g->m) continue; auto* pc = (T_Survivor_GameProgressController*)((T_Survivor_GamePlayController*)g->m)->f16_gameProgressCtrl; if (!pc || !pc->f2_currentGameProgress) continue; int a = ((T_Survivor_GameProgress*)pc->f2_currentGameProgress)->f7_indexOfStage; if (a != ant) { ant = a; registro("[robot] arena %d en el cuadro %d\n", a, cuadro); } } }
    static bool diag = getenv("DIAG_NAV"); if (diag && cuadro % 30 == 0) { static Klass* KM = clase("Survivor.MainController"); static std::string ant; for (Nat* n : tabla) if (n && !n->muerto && n->cls == 114) { Guion* g = (Guion*)n; if (g->k != KM || !g->m) continue; auto* nc = (T_MWUtil_NavigationController*)((T_Survivor_MainController*)g->m)->f30_naviCtrl; if (!nc) continue; std::string t = nc->f3_currentReceiver ? nc->f3_currentReceiver->k->full : "nadie"; t += " modo " + std::to_string(nc->f1_navigationMode); if (t != ant) { ant = t; registro("[nav] %d %s\n", cuadro, t.c_str()); } } }
    if (cuadro < hasta) return bot; if (bot) { bot = 0; hasta = cuadro + 6 + al() % 14; return 0; }
    /* segun la pantalla: antes entraba en Ajustes y acababa abandonando la partida */
    static Klass* KM = clase("Survivor.MainController"); std::string t; for (Nat* n : tabla) if (n && !n->muerto && n->cls == 114) { Guion* g = (Guion*)n; if (g->k != KM || !g->m) continue; auto* nc = (T_MWUtil_NavigationController*)((T_Survivor_MainController*)g->m)->f30_naviCtrl; if (nc && nc->f3_currentReceiver) t = nc->f3_currentReceiver->k->full; break; }
    static std::string ant; static int veces; if (t != ant) { ant = t; veces = 0; } veces++; auto es = [&](const char* x) { return t.find(x) != std::string::npos; };
    uint32_t q = al() % 100, cruz = al() % 4; const uint32_t dir[4] = { B_DER, B_IZQ, B_ARR, B_ABA }; static bool deAjustes; static uint32_t ultimo; uint32_t bot0 = ultimo;
    if (es("UIOption")) { deAjustes = true; bot = q < 90 ? B_ESTE : B_ABA; }
    else if (es("UINotification")) bot = deAjustes ? B_ESTE : q < 60 ? B_SUR : q < 80 ? dir[cruz] : B_ESTE;
    else if (es("UIMainMenu")) { deAjustes = false; bot = q < 65 ? B_ARR : B_SUR; }
    else if (es("UIDeck") || es("UICreditN") || es("UIHistory") || es("UITotal") || es("UISteamWorkshop") || es("UIEnemy")) { deAjustes = false; bot = q < (veces > 30 ? 40 : 85) ? B_ESTE : q < 95 ? B_SUR : dir[cruz]; }
    else if (es("UIStore")) { deAjustes = false; bot = veces > 10 ? (bot0 == B_ESTE ? B_SUR : B_ESTE) /* el circulo marca la salida y la equis la confirma */ : q < 45 ? B_SUR : dir[cruz]; }
    else if (es("UILevelupCard")) { deAjustes = false; bot = q < 45 ? B_SUR : q < 65 ? dir[cruz] : B_ESTE; }
    else { deAjustes = false; bot = q < 45 ? B_SUR : q < 57 ? B_DER : q < 67 ? B_IZQ : q < 77 ? B_ARR : q < 87 ? B_ABA : q < 97 ? B_ESTE : q < 98 ? B_NORTE : al() % 2 ? B_LT : B_RT; }
    ultimo = bot; hasta = cuadro + 4; return bot;
}
