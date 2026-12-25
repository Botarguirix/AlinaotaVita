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
NAT(void, N_Survivor_UISteamWorkshopController__UpdateModItems_1, Obj* c, Obj*)
{
    lee(); Obj* v = ((T_Survivor_UISteamWorkshopController*)c)->f3_view; dentro = true; m_UISteamWorkshopView_FreeUsingItems_e6801e24(v);
    for (int i = -1; i < (int)letrasM.size(); i++) { std::string t = i < 0 ? "Original" : letrasM[i]; std::replace(t.begin(), t.end(), '_', ' '); bool on = i < 0 ? elegida.empty() : letrasM[i] == elegida; Obj* info = il_new(clase("Survivor.SteamWorkshopModSaveInfo")); m_UISteamWorkshopView_SetItem_37cdc217(v, info, il_cad(t), 0, on, 0, 0, 0); Obj* it = filas(v).back().item; m_GameObject_SetActive_a6a3f849(m_Component_get_gameObject_99b1369f(((T_Survivor_UISteamWorkshopItem*)it)->f0_icon), 0); }
    dentro = false;
}
NAT(void, N_Survivor_UISteamWorkshopItem__OnToggleClick_1, Obj* item, uint8_t)
{
    if (dentro) return; Obj* v = vistaDe(item); if (!v) return; dentro = true; for (auto& f : filas(v)) { bool es = f.item == item; if (es) { std::string n = f.i > 0 && f.i <= (int)letrasM.size() ? letrasM[f.i - 1] : ""; if (n != elegida) { elegida = n; arch_guarda(ruta_guardado + "/mods.ini", "fuente=" + n + "\n"); if (hoja) tex_borra(hoja); registro("[mods] letra: %s\n", n.empty() ? "original" : n.c_str()); } } m_Toggle_set_isOn_4f4e5243(casilla(f.item), es); } dentro = false;
}
// Ajustes: el juego trae un modo de consola sin las opciones de PC, pero solo lo usa en su version de Xbox (que ademas cambia los iconos del mando).
// Se le dice que es esa version solo mientras prepara la pantalla de Ajustes; lo deshace mods_fin al leer la pantalla o al acabar el cuadro.
static int32_t version = -1; void mods_fin() { if (version >= 0 && s_T_Survivor_MainController.f0_instance) ((T_Survivor_MainController*)s_T_Survivor_MainController.f0_instance)->f38_buildVersion = version; version = -1; }
NAT(uint8_t, N_MWUtil_SteamUtilsHelper__IsSteamRunningOnSteamDeck_0, Obj*) { auto* m = (T_Survivor_MainController*)s_T_Survivor_MainController.f0_instance; if (m && version < 0) { version = m->f38_buildVersion; m->f38_buildVersion = 6; } return 0; }
// Menu principal: fuera los botones de Steam y Discord, que en la consola no llevan a ningun sitio
NAT(void, N_Survivor_UIMainMenuView__SetLanguageCallback_1, Obj* v, Obj* f) { auto* m = (T_Survivor_UIMainMenuView*)v; m_UIButton_SetCallback_89354374(m->f2_languageBtn, f); for (Obj* b : { m->f7_discordBtn, m->f8_steamBtn }) if (b) m_GameObject_SetActive_a6a3f849(m_Component_get_gameObject_99b1369f(b), 0); }
// Logros: sin Steam, se apuntan en guardado/logros.txt (los nombres de Steam no vienen en el juego)
void arch_borra(const std::string&); static std::string logros; static bool logrosLeidos; static void lee_logros() { if (!logrosLeidos) { logrosLeidos = true; arch_lee(ruta_guardado + "/logros.txt", logros); logros = "\n" + logros; } }
NAT(uint8_t, N_MWUtil_SteamSocialHelper__IsAchievementAchieved_1, Obj*, Obj* id) { lee_logros(); return id && logros.find("\n" + u8(id) + "\n") != std::string::npos; }
NAT(uint8_t, N_MWUtil_SteamSocialHelper__CompleteAchievement_1, Obj*, Obj* id) { lee_logros(); if (!id) return 0; std::string n = u8(id); if (logros.find("\n" + n + "\n") == std::string::npos) { logros += n + "\n"; arch_guarda(ruta_guardado + "/logros.txt", logros.substr(1)); registro("[logro] %s\n", n.c_str()); } return 1; }
NAT(void, N_MWUtil_SteamSocialHelper__ResetAchievements_0, Obj*) { logros = "\n"; logrosLeidos = true; arch_borra(ruta_guardado + "/logros.txt"); }
// Ajustes: solo la resolucion de la pantalla (el juego ofrecia 640 x 362, que aqui no sirve)
NAT(T_UnityEngine_Vector2Int, N_MWUtil_ResolutionHelper__GetAdjustResolutionForPixelPerfect_2, Obj*, int32_t w, int32_t h) { T_UnityEngine_Vector2Int r{}; int32_t v[2] = { w, h }; memcpy(&r, v, 8); return r; }
