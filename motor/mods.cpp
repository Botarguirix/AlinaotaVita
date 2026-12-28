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
static bool dentro, soloLectura;
struct Lista { Obj o; Obj* it; int32_t n; };
struct Fila { Obj* item; int i; };
static std::vector<Fila> filas(Obj* vista) { std::vector<Fila> v; auto* l = (Lista*)((T_Survivor_UISteamWorkshopView*)vista)->f4_usingItems; if (l) for (int i = 0; i < l->n; i++) v.push_back({ AD(l->it, Obj*)[i], i }); return v; }
static Obj* vistaDe(Obj* item) /* la abierta, no su plantilla */ { static Klass* K = clase("Survivor.UISteamWorkshopView"); for (Nat* n : tabla) if (n && !n->muerto && n->cls == 114) { Guion* g = (Guion*)n; if (g->k == K && g->m) for (auto& f : filas(g->m)) if (f.item == item) return g->m; } return 0; }
static Obj* casilla(Obj* item) { return ((T_Survivor_UIToggle*)((T_Survivor_UISteamWorkshopItem*)item)->f2_useToggle)->f0_toggle; }
static Obj* goDe(Obj* comp) { return m_Component_get_gameObject_99b1369f(comp); }
static void lee_logros(); static std::string logros; extern int idioma_sistema;
// Logros: boton propio en el menu principal que abre la lista con el aspecto del juego. Steam no deja sus nombres en los
// archivos: cada fila dice lo que hay que hacer (sacado de las condiciones del propio juego).
static const char* LOGROS[][3] = {
    { "FIRST_ARENA", "Conquista la Arena de los Esclavos", "Conquer the Slave Arena" }, { "SECOND_ARENA", "Conquista la Arena Subterránea", "Conquer the Underground Arena" }, { "THIRD_ARENA", "Conquista la Arena Real", "Conquer the Royal Arena" }, { "DEFEAT_FINALBOSS", "Vence al jefe final", "Defeat the final boss" },
    { "UNLOCK_ALLCARDS", "Desbloquea todas las cartas", "Unlock every card" }, { "ENCOUNT_ALLENEMIES", "Encuentra a todos los enemigos", "Meet every enemy" },
    { "CLASS_SLAVE", "Gana con la Esclava", "Win as the Slave" }, { "CLASS_WARRIOR", "Gana con la Guerrera", "Win as the Warrior" }, { "CLASS_MERCENARY", "Gana con la Mercenaria", "Win as the Mercenary" }, { "CLASS_BANDIT", "Gana con la Bandida", "Win as the Bandit" }, { "CLASS_HUNTER", "Gana con la Cazadora", "Win as the Hunter" }, { "CLASS_PYROMANCER", "Gana con la Piromante", "Win as the Pyromancer" }, { "CLASS_SAMURAI", "Gana con la Samurái", "Win as the Samurai" }, { "CLASS_NOTHING", "Gana con la Desposeída", "Win as the Nothing" },
    { "WIN_HARDCORE", "Gana en Modo Brutal", "Win in Brutal Mode" }, { "UNLOCK_ALLTRINKETSLOTS", "Consigue todos los huecos de abalorios", "Unlock every trinket slot" }, { "UNLOCK_ALLITEMSLOTS", "Consigue todos los huecos de objetos", "Unlock every item slot" },
    { "HAVEOVER_BLOOD", "Un enemigo con 30 de hemorragia", "An enemy with 30 hemorrhage" }, { "HAVEOVER_FOCUS", "Alcanza 100 de concentración", "Reach 100 focus" }, { "HAVEOVER_BLOCK", "Alcanza 200 de bloqueo", "Reach 200 block" }, { "HAVEOVER_BURNING", "Un enemigo con 200 de quemadura", "An enemy with 200 burning" }, { "HAVEOVER_TIRED", "25 cartas de fatiga en un combate", "25 fatigue cards in one fight" }, { "HAVEOVER_STRENGTH", "Alcanza 25 de fuerza", "Reach 25 strength" },
    { "FREEZE_SAMEENEMY", "Congela 3 veces al mismo enemigo", "Freeze the same enemy 3 times" }, { "STUN_SAMEENEMY", "Aturde 5 veces al mismo enemigo", "Stun the same enemy 5 times" }, { "MAKE_HUGEDAMAGE", "Haz 300 de daño de un golpe", "Deal 300 damage in one hit" }, { "KILLS_INROUND", "Vence a 6 enemigos en un turno", "Defeat 6 enemies in one turn" }, { "TRIPLE_KILL", "Vence a 3 enemigos de un ataque", "Defeat 3 enemies with one attack" }, { "MANY_COMBO", "Haz un combo de 12", "Make a 12 combo" },
    { "PLAYED_CARDCNT", "Juega 16 cartas en un turno", "Play 16 cards in one turn" }, { "PLAYED_ROCKCNT", "Usa 5 piedras en un combate", "Play 5 rocks in one fight" }, { "UPGRADE_WEAPON", "Mejora un arma 5 veces", "Upgrade a weapon 5 times" }, { "HAVEOVER_COINS", "Junta 2000 monedas", "Hold 2000 coins" }, { "HAVEOVER_STATUSCARDS", "Ten 5 tipos de cartas de estado", "Have 5 kinds of status cards" },
    { "WIN_CURSEWEAPON", "Gana con un arma maldita", "Win with a cursed weapon" }, { "WIN_NOTRINKETS", "Gana sin abalorios", "Win with no trinkets" }, { "WIN_SPEEDRUN", "Gana en menos de 40 minutos", "Win in under 40 minutes" }, { "DEFEAT_BOSSINROUND", "Vence a un jefe en 3 turnos", "Defeat a boss within 3 turns" }, { "DEFEAT_BOSSWITHOUTHURT", "Vence a un jefe sin recibir daño", "Defeat a boss without damage" }, { "TRHOW_DIAMOND", "Juega la carta del diamante", "Play the diamond card" }, { "LIFE_ONEHP", "Gana un combate con 1 de vida", "Win a fight with 1 HP" },
    { "ALINA", "Consigue todos los demás logros", "Earn every other achievement" } };
static const int NLOGROS = sizeof LOGROS / sizeof *LOGROS;
static bool verLogros, esLogro;
static bool enEspanol() { auto* m = (T_Survivor_MainController*)s_T_Survivor_MainController.f0_instance; Obj* l = m && m->f52_optionInfo ? ((T_Survivor_OptionInfo*)m->f52_optionInfo)->f0_localization : nullptr; return l && u8(l) == "esp"; }
void controles_abre(bool); static void abreControles(Obj*) { controles_abre(enEspanol()); }
static void abreLogros(Obj* ctrl) { verLogros = true; m_UIMainMenuController_OnSteamWorkshopClick_06aa2a88(ctrl); }
static Obj* boton(T_Survivor_UIMainMenuView* v, Obj* texto, Obj* accion)
{
    Obj* b = m_ObjectPool_GetPoolObject_20a5aefb(v->f1_btnObjPool); m_UIButton_SetText_99a3dc21(b, texto); m_UIButton_SetCallback_89354374(b, accion); return m_Component_get_gameObject_99b1369f(b);
}
NAT(Obj*, N_Survivor_UIMainMenuView__SetButton_2, Obj* v, Obj* texto, Obj* accion)
{
    auto* view = (T_Survivor_UIMainMenuView*)v; auto* d = (T_System_Delegate*)accion;
    if (d && d->f0_method_ptr == (intptr_t)&m_UIMainMenuController_OnCreditClick_aad247cc) boton(view, il_cad(enEspanol() ? "LOGROS" : "ACHIEVEMENTS"), il_newdel(&K_T_System_Action, d->f2_m_target, (intptr_t)&abreLogros, false)), boton(view, il_cad(enEspanol() ? "CONTROLES" : "CONTROLS"), il_newdel(&K_T_System_Action, d->f2_m_target, (intptr_t)&abreControles, false));
    return boton(view, texto, accion);
}
static void fila(Obj* v, const std::string& t, bool on, bool conCasilla)
{
    Obj* info = il_new(clase("Survivor.SteamWorkshopModSaveInfo")); m_UISteamWorkshopView_SetItem_37cdc217(v, info, il_cad(t), 0, on, 0, 0, 0); auto* it = (T_Survivor_UISteamWorkshopItem*)filas(v).back().item; m_GameObject_SetActive_a6a3f849(goDe(it->f0_icon), 0); m_GameObject_SetActive_a6a3f849(goDe(it->f2_useToggle), conCasilla);
    // en los logros la casilla va sola: su letrero dice "aplicar". Las filas se reutilizan, asi que se pone siempre
    if (Obj* txt = ((T_Survivor_UIToggle*)it->f2_useToggle)->f1_text) m_GameObject_SetActive_a6a3f849(goDe(txt), !esLogro);
}
NAT(void, N_Survivor_UISteamWorkshopController__UpdateModItems_1, Obj* c, Obj*)
{
    lee(); Obj* v = ((T_Survivor_UISteamWorkshopController*)c)->f3_view; dentro = true; m_UISteamWorkshopView_FreeUsingItems_e6801e24(v);
    bool es = enEspanol(); Obj* titulo = ((T_Survivor_UISteamWorkshopView*)v)->f1_title;
    if (verLogros) {
        verLogros = false; lee_logros(); int n = 0; for (auto& f : LOGROS) if (logros.find(std::string("\nACH_") + f[0] + "\n") != std::string::npos) n++;
        m_TMP_Text_set_text_5e5fc415(titulo, il_cad(((es ? "Logros " : "Achievements ") + std::to_string(n) + "/" + std::to_string(NLOGROS)).c_str()));
        esLogro = true; for (auto& f : LOGROS) fila(v, f[es ? 1 : 2], logros.find(std::string("\nACH_") + f[0] + "\n") != std::string::npos, true);
        soloLectura = true;
    } else {
        m_TMP_Text_set_text_5e5fc415(titulo, il_cad("Mods")); esLogro = false;
        for (int i = -1; i < (int)letrasM.size(); i++) { std::string t = i < 0 ? "Original" : letrasM[i]; std::replace(t.begin(), t.end(), '_', ' '); fila(v, t, i < 0 ? elegida.empty() : letrasM[i] == elegida, true); }
        soloLectura = false;
    }
    dentro = false;
}
NAT(void, N_Survivor_UISteamWorkshopItem__OnToggleClick_1, Obj* item, uint8_t)
{
    if (dentro) return; Obj* v = vistaDe(item); if (!v) return;
    if (soloLectura) { lee_logros(); auto fs = filas(v); dentro = true; for (auto& f : fs) if (f.item == item && f.i < NLOGROS) m_Toggle_set_isOn_4f4e5243(casilla(item), logros.find(std::string("\nACH_") + LOGROS[f.i][0] + "\n") != std::string::npos); dentro = false; return; } dentro = true; for (auto& f : filas(v)) { if (f.i > (int)letrasM.size()) continue; bool es = f.item == item; if (es) { std::string n = f.i > 0 && f.i <= (int)letrasM.size() ? letrasM[f.i - 1] : ""; if (n != elegida) { elegida = n; arch_guarda(ruta_guardado + "/mods.ini", "fuente=" + n + "\n"); if (hoja) tex_borra(hoja); registro("[mods] letra: %s\n", n.empty() ? "original" : n.c_str()); } } m_Toggle_set_isOn_4f4e5243(casilla(f.item), es); } dentro = false;
}
// Ajustes: el juego trae un modo de consola sin las opciones de PC, pero solo lo usa en su version de Xbox (que ademas cambia los iconos del mando).
// Se le dice que es esa version solo mientras prepara la pantalla de Ajustes; lo deshace mods_fin al leer la pantalla o al acabar el cuadro.
static int32_t version = -1; // El selector de fotogramas sobra: la consola va a 60
static void sin_fps() { static Klass* K = clase("Survivor.UIOptionView"); for (Nat* n : tabla) if (n && !n->muerto && n->cls == 114) { Guion* g = (Guion*)n; if (g->k != K || !g->m) continue; Obj* p = ((T_Survivor_UIOptionView*)g->m)->f38_panelFps; if (p) m_GameObject_SetActive_a6a3f849(il_es(p->k, clase("UnityEngine.GameObject")) ? p : goDe(p), 0); } }
// Botones en pantalla: siempre los de PlayStation. Con botones el juego los ensena solo; no hay que encender «ver atajos»,
// que al tocar la pantalla saca teclas de teclado.
static void iconos()
{
    static bool hecho; auto* m = (T_Survivor_MainController*)s_T_Survivor_MainController.f0_instance; if (hecho || !m || !m->f35_isInit || !m->f52_optionInfo || !m->f30_naviCtrl) return; hecho = true;
    auto* o = (T_Survivor_OptionInfo*)m->f52_optionInfo; o->f14_forceUseGamepadIcon = 2; m_NavigationController_UpdateForceUseGamepadIcon_39c67155(m->f30_naviCtrl, 2);
    // La Vita no tiene L2 ni R2: sus ayudas pasan a decir SELECT + L o R
    if (Obj* db = m->f26_psDB) { for (auto& q : { std::make_pair("leftTrigger", "leftShoulder"), std::make_pair("rightTrigger", "rightShoulder") }) { auto* d = (T_MWUtil_NavigationReplaceTextData*)m_NavigationReplaceTextDatabase_GetData_0693c75a(db, il_cad(q.first)); auto* h = (T_MWUtil_NavigationReplaceTextData*)m_NavigationReplaceTextDatabase_GetData_0693c75a(db, il_cad(q.second)); if (d && h && h->f1_value) d->f1_value = il_cad(("SELECT+" + u8(h->f1_value)).c_str()); } }
    // la version anterior encendio «ver atajos» una vez: se deshace
    std::string t; if (!arch_lee(ruta_guardado + "/iconos.ini", t) || t.compare(0, 10, "encendidos")) return; arch_guarda(ruta_guardado + "/iconos.ini", "corregido\n");
    o->f4_isShowHotkey = 0; m_NavigationController_UpdateHotkeyVisible_cb54c048(m->f30_naviCtrl, 0); m_SaveGameController_SaveOptionInfo_825cb4ba(m->f2_saveGameCtrl, m->f52_optionInfo);
}
// Al volver de la pantalla tactil a los botones, el juego solo repinta las ayudas de la pantalla que habia en ese momento:
// se repintan al cambiar de modo o de pantalla (y otra vez medio segundo despues, por si aun se estaba montando)
static void ayudas()
{
    auto* m = (T_Survivor_MainController*)s_T_Survivor_MainController.f0_instance; if (!m || !m->f30_naviCtrl) return;
    auto* nc = (T_MWUtil_NavigationController*)m->f30_naviCtrl; static Obj* antes; static int modo = -1, espera = -1;
    if (nc->f3_currentReceiver != antes || nc->f1_navigationMode != modo) { antes = nc->f3_currentReceiver; modo = nc->f1_navigationMode; espera = 30; }
    if (espera >= 0 && (espera == 30 || espera == 0) && antes) ((void(*)(Obj*))il_vt(antes)[5])(antes); // UpdateNavigationView
    if (espera >= 0) espera--;
}
void mods_fin() { iconos(); ayudas(); if (version >= 0) sin_fps(); if (version >= 0 && s_T_Survivor_MainController.f0_instance) ((T_Survivor_MainController*)s_T_Survivor_MainController.f0_instance)->f38_buildVersion = version; version = -1; }
NAT(uint8_t, N_MWUtil_SteamUtilsHelper__IsSteamRunningOnSteamDeck_0, Obj*) { auto* m = (T_Survivor_MainController*)s_T_Survivor_MainController.f0_instance; if (m && version < 0) { version = m->f38_buildVersion; m->f38_buildVersion = 6; } return 0; }
// Historial de partidas: el boton de abrir la carpeta no tiene a donde ir en la consola
NAT(uint8_t, N_Survivor_UIHistoryController__IsShowOpenFolderBtn_1, Obj*, Obj*) { return 0; }
// Menu principal: fuera los botones de Steam y Discord, que en la consola no llevan a ningun sitio
NAT(void, N_Survivor_UIMainMenuView__SetLanguageCallback_1, Obj* v, Obj* f) { auto* m = (T_Survivor_UIMainMenuView*)v; m_UIButton_SetCallback_89354374(m->f2_languageBtn, f); for (Obj* b : { m->f7_discordBtn, m->f8_steamBtn }) if (b) m_GameObject_SetActive_a6a3f849(m_Component_get_gameObject_99b1369f(b), 0); }
// Logros: sin Steam, se apuntan en guardado/logros.txt (los nombres de Steam no vienen en el juego)
void arch_borra(const std::string&); static bool logrosLeidos; static void lee_logros() { if (!logrosLeidos) { logrosLeidos = true; arch_lee(ruta_guardado + "/logros.txt", logros); logros = "\n" + logros; } }
NAT(uint8_t, N_MWUtil_SteamSocialHelper__IsAchievementAchieved_1, Obj*, Obj* id) { lee_logros(); return id && logros.find("\n" + u8(id) + "\n") != std::string::npos; }
NAT(uint8_t, N_MWUtil_SteamSocialHelper__CompleteAchievement_1, Obj*, Obj* id) { lee_logros(); if (!id) return 0; std::string n = u8(id); if (logros.find("\n" + n + "\n") == std::string::npos) { logros += n + "\n"; int q = 0; for (auto& f : LOGROS) if (logros.find(std::string("\nACH_") + f[0] + "\n") != std::string::npos) q++; if (q == NLOGROS - 1 && logros.find("\nACH_ALINA\n") == std::string::npos) logros += "ACH_ALINA\n"; arch_guarda(ruta_guardado + "/logros.txt", logros.substr(1)); registro("[logro] %s\n", n.c_str()); } return 1; }
NAT(void, N_MWUtil_SteamSocialHelper__ResetAchievements_0, Obj*) { logros = "\n"; logrosLeidos = true; arch_borra(ruta_guardado + "/logros.txt"); }
// Ajustes: solo la resolucion de la pantalla (el juego ofrecia 640 x 362, que aqui no sirve)
NAT(T_UnityEngine_Vector2Int, N_MWUtil_ResolutionHelper__GetAdjustResolutionForPixelPerfect_2, Obj*, int32_t w, int32_t h) { T_UnityEngine_Vector2Int r{}; int32_t v[2] = { w, h }; memcpy(&r, v, 8); return r; }

// Rugido del jefe: solo las particulas (el filtro de imagen PostProcessVolume no existe en este motor y su nulo cortaba la entrada)
static Obj* particulaRugido(Obj* o) { return o ? ((T_Survivor_RoarEffectController*)o)->f1_particle : nullptr; }
NAT(void, N_Survivor_RoarEffectController__Play_1, Obj* o) { if (Obj* p = particulaRugido(o)) m_ParticleSystem_Play_30ae3ff6(p); }
NAT(void, N_Survivor_RoarEffectController__Stop_1, Obj*) {}
