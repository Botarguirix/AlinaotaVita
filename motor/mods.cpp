// Menu MODS: aprovecha la pantalla «Mods» del juego para elegir la letra. Cada fuente es un archivo de fuentes/*.let (ver tools/datos/fuentes.py).
#include "decl.h"
#include "unity.h"
#include <string.h>
#include <algorithm>
bool arch_lee(const std::string&, std::string&); bool arch_guarda(const std::string&, const std::string&); std::vector<std::string> arch_lista(const std::string&); void tex_borra(Textura*);
static std::vector<std::string> letrasM; static std::string elegida; static bool leido; static Textura* hoja;
static void lee()
{
    if (leido) return; leido = true; for (auto& f : arch_lista(ruta_datos + "/fuentes")) { std::string n = f.substr(f.find_last_of("/\\") + 1); if (n.size() > 4 && n.substr(n.size() - 4) == ".let") letrasM.push_back(n.substr(0, n.size() - 4)); }
    std::sort(letrasM.begin(), letrasM.end()); std::string t; if (arch_lee(ruta_guardado + "/mods.ini", t)) { size_t p = t.find("fuente="); if (p != std::string::npos) { size_t q = t.find_first_of("\r\n", p); elegida = t.substr(p + 7, q == std::string::npos ? q : q - p - 7); } }
    if (std::find(letrasM.begin(), letrasM.end(), elegida) == letrasM.end()) elegida.clear(); registro("[mods] %d fuentes, elegida: %s\n", (int)letrasM.size(), elegida.empty() ? "original" : elegida.c_str());
}
// Se llama al subir la imagen de letras: cambia los dibujos sin tocar medidas
void mods_letras(Textura* t, uint8_t* d, int w, int h)
{
    if (t->nom != "NotoSansCJKtc-Medium SDF Atlas") return; hoja = t; lee(); if (elegida.empty()) return; std::string b; if (!arch_lee(ruta_datos + "/fuentes/" + elegida + ".let", b) || b.size() < 8 || memcmp(&b[0], "ALET", 4)) { registro("[mods] no se puede leer %s\n", elegida.c_str()); return; }
    uint32_t n; memcpy(&n, &b[4], 4); size_t p = 8; for (uint32_t i = 0; i < n && p + 8 <= b.size(); i++) { uint16_t r[4]; memcpy(r, &b[p], 8); p += 8; if (r[0] + r[2] > w || r[1] + r[3] > h || p + (size_t)r[2] * r[3] > b.size()) { registro("[mods] letra %u fuera de sitio\n", i); return; } for (int y = 0; y < r[3]; y++) memcpy(d + (size_t)(r[1] + y) * w + r[0], &b[p + (size_t)y * r[2]], r[2]); p += (size_t)r[2] * r[3]; }
}
static bool dentro;
struct Lista { Obj o; Obj* it; int32_t n; };
struct Fila { Obj* item; int i; };
static std::vector<Fila> filas(Obj* vista) { std::vector<Fila> v; auto* l = (Lista*)((T_Survivor_UISteamWorkshopView*)vista)->f4_usingItems; if (l) for (int i = 0; i < l->n; i++) v.push_back({ AD(l->it, Obj*)[i], i }); return v; }
static Obj* vistaDe(Obj* item) /* la abierta, no su plantilla */ { static Klass* K = clase("Survivor.UISteamWorkshopView"); for (Nat* n : tabla) if (n && !n->muerto && n->cls == 114) { Guion* g = (Guion*)n; if (g->k == K && g->m) for (auto& f : filas(g->m)) if (f.item == item) return g->m; } return 0; }
static Obj* casilla(Obj* item) { return ((T_Survivor_UIToggle*)((T_Survivor_UISteamWorkshopItem*)item)->f2_useToggle)->f0_toggle; }
static Obj* goDe(Obj* comp) { return m_Component_get_gameObject_99b1369f(comp); }
static void lee_logros(); static std::string logros; extern int idioma_sistema;
// Los nombres de Steam no vienen en el juego: se escriben aqui a partir del identificador
static std::string nombreLogro(const std::string& id)
{
    static const char* T[][3] = { { "ALINA", "Todos los demás logros", "All other achievements" }, { "FIRST_ARENA", "Arena de los Esclavos conquistada", "Slave Arena conquered" }, { "SECOND_ARENA", "Arena Subterránea conquistada", "Underground Arena conquered" }, { "THIRD_ARENA", "Arena Real conquistada", "Royal Arena conquered" }, { "DEFEAT_FINALBOSS", "Jefe final vencido", "Final boss defeated" }, { "DEFEAT_BOSSINROUND", "Campeón vencido en pocas rondas", "Champion beaten quickly" }, { "DEFEAT_BOSSWITHOUTHURT", "Campeón vencido sin un rasguño", "Champion beaten unhurt" }, { "WIN_NOTRINKETS", "Victoria sin accesorios", "Win without trinkets" }, { "WIN_SPEEDRUN", "Victoria a toda velocidad", "Speedrun win" }, { "WIN_HARDCORE", "Victoria en Modo Brutal", "Hardcore win" }, { "WIN_CURSEWEAPON", "Victoria con un arma maldita", "Cursed weapon win" }, { "ENCOUNT_ALLENEMIES", "Todos los enemigos conocidos", "Every enemy met" }, { "FREEZE_SAMEENEMY", "Un enemigo congelado muchas veces", "Same enemy frozen often" }, { "STUN_SAMEENEMY", "Un enemigo aturdido muchas veces", "Same enemy stunned often" }, { "HAVEOVER_BLOCK", "Muralla de bloqueo", "A wall of block" }, { "HAVEOVER_BLOOD", "Mucha vida", "Lots of health" }, { "HAVEOVER_BURNING", "En llamas", "On fire" }, { "HAVEOVER_COINS", "Los bolsillos llenos", "Pockets full of coins" }, { "HAVEOVER_FOCUS", "Concentración total", "Total focus" }, { "HAVEOVER_STATUSCARDS", "Muchas cartas de estado", "Many status cards" }, { "HAVEOVER_STRENGTH", "Fuerza descomunal", "Huge strength" }, { "HAVEOVER_TIRED", "Agotamiento extremo", "Utterly exhausted" }, { "KILLS_INROUND", "Muchas bajas en una ronda", "Many kills in one round" }, { "TRIPLE_KILL", "Triple baja", "Triple kill" }, { "LIFE_ONEHP", "Con 1 punto de vida", "Down to 1 HP" }, { "MAKE_HUGEDAMAGE", "Un golpe descomunal", "A huge hit" }, { "MANY_COMBO", "Gran combo", "Big combo" }, { "PLAYED_CARDCNT", "Muchas cartas jugadas", "Many cards played" }, { "PLAYED_ROCKCNT", "Lluvia de rocas", "Many rocks thrown" }, { "TRHOW_DIAMOND", "Lanzar un diamante", "Throw a diamond" }, { "UNLOCK_ALLCARDS", "Todas las cartas", "All cards unlocked" }, { "UNLOCK_ALLITEMSLOTS", "Todos los huecos de objetos", "All item slots" }, { "UNLOCK_ALLTRINKETSLOTS", "Todos los huecos de accesorios", "All trinket slots" }, { "UPGRADE_WEAPON", "Arma mejorada", "Weapon upgraded" }, { "CLASS_BANDIT", "Victoria como Bandida", "Win as Bandit" }, { "CLASS_HUNTER", "Victoria como Cazadora", "Win as Hunter" }, { "CLASS_MERCENARY", "Victoria como Mercenaria", "Win as Mercenary" }, { "CLASS_NOTHING", "Victoria como sin clase", "Win as Nothing" }, { "CLASS_PYROMANCER", "Victoria como Piromante", "Win as Pyromancer" }, { "CLASS_SAMURAI", "Victoria como Samurái", "Win as Samurai" }, { "CLASS_SLAVE", "Victoria como Esclava", "Win as Slave" }, { "CLASS_WARRIOR", "Victoria como Guerrera", "Win as Warrior" } };
    bool es = idioma_sistema == 34; std::string n = id.compare(0, 4, "ACH_") ? id : id.substr(4); for (auto& f : T) if (n == f[0]) return f[es ? 1 : 2];
    for (size_t i = 0; i < n.size(); i++) if (n[i] == '_') n[i] = ' '; else if (i && n[i - 1] != ' ') n[i] = (char)tolower(n[i]); return n;
}
static void fila(Obj* v, const std::string& t, bool on, bool conCasilla)
{
    Obj* info = il_new(clase("Survivor.SteamWorkshopModSaveInfo")); m_UISteamWorkshopView_SetItem_37cdc217(v, info, il_cad(t), 0, on, 0, 0, 0); auto* it = (T_Survivor_UISteamWorkshopItem*)filas(v).back().item; m_GameObject_SetActive_a6a3f849(goDe(it->f0_icon), 0); m_GameObject_SetActive_a6a3f849(goDe(it->f2_useToggle), conCasilla);
}
NAT(void, N_Survivor_UISteamWorkshopController__UpdateModItems_1, Obj* c, Obj*)
{
    lee(); Obj* v = ((T_Survivor_UISteamWorkshopController*)c)->f3_view; dentro = true; m_UISteamWorkshopView_FreeUsingItems_e6801e24(v);
    for (int i = -1; i < (int)letrasM.size(); i++) { std::string t = i < 0 ? "Original" : letrasM[i]; std::replace(t.begin(), t.end(), '_', ' '); fila(v, t, i < 0 ? elegida.empty() : letrasM[i] == elegida, true); }
    lee_logros(); std::vector<std::string> l; for (size_t p = 1; p < logros.size(); ) { size_t q = logros.find('\n', p); if (q == std::string::npos) break; if (q > p) l.push_back(logros.substr(p, q - p)); p = q + 1; }
    fila(v, (idioma_sistema == 34 ? "— Logros conseguidos: " : "— Achievements unlocked: ") + std::to_string(l.size()) + " —", false, false); for (auto& id : l) fila(v, nombreLogro(id), false, false);
    dentro = false;
}
NAT(void, N_Survivor_UISteamWorkshopItem__OnToggleClick_1, Obj* item, uint8_t)
{
    if (dentro) return; Obj* v = vistaDe(item); if (!v) return; for (auto& f : filas(v)) if (f.item == item && f.i > (int)letrasM.size()) return; dentro = true; for (auto& f : filas(v)) { if (f.i > (int)letrasM.size()) continue; bool es = f.item == item; if (es) { std::string n = f.i > 0 && f.i <= (int)letrasM.size() ? letrasM[f.i - 1] : ""; if (n != elegida) { elegida = n; arch_guarda(ruta_guardado + "/mods.ini", "fuente=" + n + "\n"); if (hoja) tex_borra(hoja); registro("[mods] letra: %s\n", n.empty() ? "original" : n.c_str()); } } m_Toggle_set_isOn_4f4e5243(casilla(f.item), es); } dentro = false;
}
// Ajustes: el juego trae un modo de consola sin las opciones de PC, pero solo lo usa en su version de Xbox (que ademas cambia los iconos del mando).
// Se le dice que es esa version solo mientras prepara la pantalla de Ajustes; lo deshace mods_fin al leer la pantalla o al acabar el cuadro.
static int32_t version = -1; // El selector de fotogramas sobra: la consola va a 60
static void sin_fps() { static Klass* K = clase("Survivor.UIOptionView"); for (Nat* n : tabla) if (n && !n->muerto && n->cls == 114) { Guion* g = (Guion*)n; if (g->k != K || !g->m) continue; Obj* p = ((T_Survivor_UIOptionView*)g->m)->f38_panelFps; if (p) m_GameObject_SetActive_a6a3f849(il_es(p->k, clase("UnityEngine.GameObject")) ? p : goDe(p), 0); } }
// Botones en pantalla: siempre los de PlayStation. Se encienden la primera vez (tambien en partidas ya empezadas); despues manda Ajustes.
static void iconos()
{
    static bool hecho; auto* m = (T_Survivor_MainController*)s_T_Survivor_MainController.f0_instance; if (hecho || !m || !m->f35_isInit || !m->f52_optionInfo || !m->f30_naviCtrl) return; hecho = true;
    auto* o = (T_Survivor_OptionInfo*)m->f52_optionInfo; o->f14_forceUseGamepadIcon = 2; m_NavigationController_UpdateForceUseGamepadIcon_39c67155(m->f30_naviCtrl, 2);
    std::string t; if (arch_lee(ruta_guardado + "/iconos.ini", t)) return; arch_guarda(ruta_guardado + "/iconos.ini", "encendidos\n");
    o->f4_isShowHotkey = 1; m_NavigationController_UpdateHotkeyVisible_cb54c048(m->f30_naviCtrl, 1); m_SaveGameController_SaveOptionInfo_825cb4ba(m->f2_saveGameCtrl, m->f52_optionInfo); registro("[iconos] PlayStation, a la vista\n");
}
void mods_fin() { iconos(); if (version >= 0) sin_fps(); if (version >= 0 && s_T_Survivor_MainController.f0_instance) ((T_Survivor_MainController*)s_T_Survivor_MainController.f0_instance)->f38_buildVersion = version; version = -1; }
NAT(uint8_t, N_MWUtil_SteamUtilsHelper__IsSteamRunningOnSteamDeck_0, Obj*) { auto* m = (T_Survivor_MainController*)s_T_Survivor_MainController.f0_instance; if (m && version < 0) { version = m->f38_buildVersion; m->f38_buildVersion = 6; } return 0; }
// Menu principal: fuera los botones de Steam y Discord, que en la consola no llevan a ningun sitio
NAT(void, N_Survivor_UIMainMenuView__SetLanguageCallback_1, Obj* v, Obj* f) { auto* m = (T_Survivor_UIMainMenuView*)v; m_UIButton_SetCallback_89354374(m->f2_languageBtn, f); for (Obj* b : { m->f7_discordBtn, m->f8_steamBtn }) if (b) m_GameObject_SetActive_a6a3f849(m_Component_get_gameObject_99b1369f(b), 0); }
// Logros: sin Steam, se apuntan en guardado/logros.txt (los nombres de Steam no vienen en el juego)
void arch_borra(const std::string&); static bool logrosLeidos; static void lee_logros() { if (!logrosLeidos) { logrosLeidos = true; arch_lee(ruta_guardado + "/logros.txt", logros); logros = "\n" + logros; } }
NAT(uint8_t, N_MWUtil_SteamSocialHelper__IsAchievementAchieved_1, Obj*, Obj* id) { lee_logros(); return id && logros.find("\n" + u8(id) + "\n") != std::string::npos; }
NAT(uint8_t, N_MWUtil_SteamSocialHelper__CompleteAchievement_1, Obj*, Obj* id) { lee_logros(); if (!id) return 0; std::string n = u8(id); if (logros.find("\n" + n + "\n") == std::string::npos) { logros += n + "\n"; arch_guarda(ruta_guardado + "/logros.txt", logros.substr(1)); registro("[logro] %s\n", n.c_str()); } return 1; }
NAT(void, N_MWUtil_SteamSocialHelper__ResetAchievements_0, Obj*) { logros = "\n"; logrosLeidos = true; arch_borra(ruta_guardado + "/logros.txt"); }
// Ajustes: solo la resolucion de la pantalla (el juego ofrecia 640 x 362, que aqui no sirve)
NAT(T_UnityEngine_Vector2Int, N_MWUtil_ResolutionHelper__GetAdjustResolutionForPixelPerfect_2, Obj*, int32_t w, int32_t h) { T_UnityEngine_Vector2Int r{}; int32_t v[2] = { w, h }; memcpy(&r, v, 8); return r; }

// Rugido del jefe: solo las particulas (el filtro de imagen PostProcessVolume no existe en este motor y su nulo cortaba la entrada)
static Obj* particulaRugido(Obj* o) { return o ? ((T_Survivor_RoarEffectController*)o)->f1_particle : nullptr; }
NAT(void, N_Survivor_RoarEffectController__Play_1, Obj* o) { if (Obj* p = particulaRugido(o)) m_ParticleSystem_Play_30ae3ff6(p); }
NAT(void, N_Survivor_RoarEffectController__Stop_1, Obj*) {}
