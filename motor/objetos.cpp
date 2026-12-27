// Objetos, carga de escenas y prefabs, copias, mensajes, corrutinas y destruccion.
#include "decl.h"
#include "nombres_motor.h"
#include "unity.h"
#include <algorithm>
#include <stdio.h>
std::vector<Nat*> tabla(1); static std::vector<int> libres; Reloj reloj; int pantW = 960, pantH = 544;
std::vector<Camara*> camaras; std::vector<Lienzo*> lienzos; std::vector<Rend*> rends; std::vector<Animador*> animadores; std::vector<SisPart*> sistemas; std::vector<Director*> directores; std::vector<Fuente*> fuentes; std::vector<CajaCol*> cajas;
int nat_alta(Nat* n) { if (libres.empty()) { n->id = tabla.size(); tabla.push_back(n); } else { n->id = libres.back(); libres.pop_back(); tabla[n->id] = n; } return n->id; }
Klass* clase(const char* f) { static std::unordered_map<std::string, Klass*> m; if (m.empty()) for (int i = 0; i < il_nclases; i++) m[il_clases[i]->full] = il_clases[i]; auto i = m.find(f); return i == m.end() ? 0 : i->second; }
static Klass* claseN(int c)
{
    static std::unordered_map<int, Klass*> m; auto it = m.find(c); if (it != m.end()) return it->second; const char* l = "Object";
    switch (c) { case 1: l = "GameObject"; break; case 4: l = "Transform"; break; case 224: l = "RectTransform"; break; case 222: l = "CanvasRenderer"; break; case 223: l = "Canvas"; break; case 225: l = "CanvasGroup"; break; case 212: l = "SpriteRenderer"; break; case 198: l = "ParticleSystem"; break; case 199: l = "ParticleSystemRenderer"; break; case 95: l = "Animator"; break; case 82: l = "AudioSource"; break; case 83: l = "AudioClip"; break; case 81: l = "AudioListener"; break; case 20: l = "Camera"; break; case 21: l = "Material"; break; case 48: l = "Shader"; break; case 43: l = "Mesh"; break; case 28: l = "Texture2D"; break; case 84: l = "RenderTexture"; break; case 213: l = "Sprite"; break; case 74: l = "AnimationClip"; break; case 91: l = "RuntimeAnimatorController"; break; case 221: l = "AnimatorOverrideController"; break; case 49: l = "TextAsset"; break; case 128: l = "Font"; break; case 687078895: l = "U2D.SpriteAtlas"; break; case 320: l = "Playables.PlayableDirector"; break; case 241: l = "Audio.AudioMixer"; break; case 243: l = "Audio.AudioMixerGroup"; break; case 245: l = "Audio.AudioMixerSnapshot"; break; case 120: l = "LineRenderer"; break; case 96: l = "TrailRenderer"; break; case 23: l = "MeshRenderer"; break; case 33: l = "MeshFilter"; break; case 61: l = "BoxCollider2D"; break; case 58: l = "CircleCollider2D"; break; case 50: l = "Rigidbody2D"; break; case 108: l = "Light"; break; case 54: l = "Rigidbody"; break; }
    Klass* k = clase((std::string("UnityEngine.") + l).c_str()); if (!k) { registro("[motor] clase sin traducir %s\n", l); k = clase("UnityEngine.Object"); } return m[c] = k;
}
#define PTR(o) (((T_UnityEngine_Object*)(o))->f0_m_CachedPtr)
Obj* man(Nat* n) { if (!n || n->muerto) return 0; if (!n->m) { if (n->cls == 114) return 0; Obj* o = il_new(n->k = claseN(n->cls)); PTR(o) = (intptr_t)n; n->m = o; } return n->m; }
Nat* nat(Obj* o) { return o ? (Nat*)PTR(o) : 0; }
Nat* natNC(Obj* o) { NC(o); Nat* n = (Nat*)PTR(o); if (UNLIKELY(!n)) il_error(KNre, (std::string("The object of type '") + o->k->full + "' has been destroyed").c_str()); return n; }
// --- llamadas protegidas
static void avisa(const char* q) { std::string t = il_es(eh_ex->k, KArg->base->base) ? u8(((T_System_Exception*)eh_ex)->f2__message) : ""; registro("[excepcion] %s: %s en %s\n", eh_ex->k->full, t.c_str(), q); }
static const char* quien = "?";
#define PROT(L) Eh e; e.prev = eh_top; eh_top = &e; if (EHSET(e)) { eh_top = e.prev; avisa(quien); return false; } L; eh_top = e.prev; return true;
__attribute__((noinline)) bool Llama::f0(void* f, Obj* a) { quien = a ? a->k->full : "?"; PROT(((void (*)(Obj*))f)(a)) }
__attribute__((noinline)) bool Llama::f1(void* f, Obj* a, Obj* b) { quien = a ? a->k->full : "?"; PROT(((void (*)(Obj*, Obj*))f)(a, b)) }
__attribute__((noinline)) bool Llama::s0(void* f) { quien = "motor"; PROT(((void (*)())f)()) }
__attribute__((noinline)) bool Llama::fi(void* f, Obj* a, int i) { quien = a ? a->k->full : "?"; PROT(((void (*)(Obj*, int))f)(a, i)) }
static const char* NOMS[] = { "Awake", "Start", "Update", "LateUpdate", "FixedUpdate", "OnEnable", "OnDisable", "OnDestroy", "OnApplicationQuit", "OnApplicationPause", "OnApplicationFocus", "OnRectTransformDimensionsChange", "OnBeforeTransformParentChanged", "OnTransformParentChanged", "OnTransformChildrenChanged", "OnCanvasGroupChanged", "OnCanvasHierarchyChanged", "OnDidApplyAnimationProperties" };
static void* ifde(Klass* k, int id) { for (int i = 0; i < k->nift; i++) if (k->ift[i].id == id) return k->ift[i].fn; return 0; }
static Msj* mensajes(Klass* k) { static std::unordered_map<Klass*, Msj*> m; Msj*& r = m[k]; if (!r) { r = new Msj{}; r->k = k; r->orden = pak_orden(k->full); r->serie = ifde(k, IF_ISerializationCallbackReceiver_OnAfterDeserialize) != 0; for (int i = 0; i < k->nms; i++) for (int j = 0; j < M_N; j++) if (!strcmp(k->ms[i].n, NOMS[j])) { r->f[j] = k->ms[i].fn; r->np[j] = k->ms[i].np; } } return r; }
void msj(Guion* g, int q) { if (g->ms && g->ms->f[q] && g->m && !g->muerto && g->despierto) Llama::f0(g->ms->f[q], g->m); }
void msj_go(GO* g, int q) { if (!g->enJer) return; for (size_t i = 0; i < g->c.size(); i++) if (g->c[i]->cls == 114) msj((Guion*)g->c[i], q); }
void msj_arbol(GO* g, int q) { if (!g->enJer) return; msj_go(g, q); for (size_t i = 0; i < g->t->h.size(); i++) msj_arbol(g->t->h[i]->go, q); }
// --- lectura de campos
static int tamPrim(const char* t) { switch (t[0]) { case 'B': return 1; case 'S': return t[1] == 'B' ? 1 : t[1] == 'i' ? 4 : 0; case 'C': return 2; case 'I': case 'U': { const char* d = t + (t[0] == 'U' ? 4 : 3); return *d == '1' ? 2 : *d == '3' ? 4 : 8; } case 'D': return 8; } return 0; }
static int tamUn(const char* t) { t += 12; if (!strcmp(t, "Vector2") || !strcmp(t, "Vector2Int")) return 8; if (!strcmp(t, "Vector3") || !strcmp(t, "Vector3Int")) return 12; if (!strcmp(t, "Matrix4x4")) return 64; if (!strcmp(t, "Color32") || !strcmp(t, "LayerMask")) return 4; if (!strcmp(t, "Bounds")) return 24; return 16; }
struct LstE : Obj { Obj* it; int32_t n; int32_t ver; Obj* sync; };
static size_t tamEl(Klass* e) { return e->fl & KF_VT ? e->esize : sizeof(Obj*); }
static void leeCampos(Lec& l, Klass* k, char* o, int ar, int prof);
static void construye(Obj* o) { if (o->k->ctor0) Llama::f0(o->k->ctor0, o); }
static void despues(Obj* o) { if (void* f = ifde(o->k, IF_ISerializationCallbackReceiver_OnAfterDeserialize)) Llama::f0(f, o); }
static void leeTipo(Lec& l, const char* t, char* d, Klass* k, Klass* ek, int ar, int prof)
{
    switch (t[0]) {
    case 'P': if (t[1] == 'P') { int f = l.i4(); int64_t p; memcpy(&p, l.p, 8); l.p += 8; Nat* n = 0; if (p) { int a = f == 0 ? ar : f - 1 < (int)archs[ar].ext.size() ? archs[ar].ext[f - 1] : -1; if (a >= 0) n = obj_carga(a, p); } Obj* o = man(n); if (o && k && !il_es(o->k, k)) o = 0; *(Obj**)d = o; return; } break;
    case '[': { int n = l.i4(); Klass* e = ek; Klass* ka = k && k->fl & KF_ARR ? k : e ? e->arr : 0; const char* et = t + 1; if (!ka) { registro("[motor] lista sin clase %s\n", t); return; } size_t te = tamEl(e); Obj* a = il_newarr(ka, n); Obj* raiz = a; if (!(k->fl & KF_ARR)) { raiz = il_new(k); construye(raiz); ((LstE*)raiz)->it = a; ((LstE*)raiz)->n = n; } *(Obj**)d = raiz; char* p = AD(a, char); int tp = tamPrim(et); if (tp && et[0] != 'P' && strcmp(et, "String")) { for (int i = 0; i < n; i++, p += te, l.p += tp) memcpy(p, l.p, tp); l.al(); return; } for (int i = 0; i < n; i++) leeTipo(l, et, AD(a, char) + i * te, e, 0, ar, prof); return; }
    case '{': { if (prof > 9) return; if (k->fl & KF_VT) { leeCampos(l, k, d - sizeof(Obj), ar, prof + 1); return; } Obj* o = il_new(k); *(Obj**)d = o; construye(o); leeCampos(l, k, (char*)o, ar, prof + 1); despues(o); return; }
    case 'S': if (!strcmp(t, "String")) { int n = l.i4(); std::string s((const char*)l.p, n); l.p += n; l.al(); *(Obj**)d = il_cad(s); return; } break;
    case 'U': if (t[1] != 'n') break; if (!strcmp(t, "UnityEngine.AnimationCurve")) { Curva c; int n = l.i4(); for (int i = 0; i < n; i++) { Curva::K q; q.t = l.f(); q.v = l.f(); q.a = l.f(); q.b = l.f(); q.w = l.i4(); q.wa = l.f(); q.wb = l.f(); c.k.push_back(q); } c.pre = l.i4(); c.post = l.i4(); l.i4(); *(Obj**)d = curva_obj(c); return; }
        if (!strcmp(t, "UnityEngine.Gradient")) { Grad* g = new Grad; memcpy(g->c, l.p, 128); l.p += 128; memcpy(g->ct, l.p, 16); l.p += 16; memcpy(g->at, l.p, 16); l.p += 16; g->modo = l.i4(); g->nc = *l.p++; g->na = *l.p++; l.al(); Obj* o = il_new(clase("UnityEngine.Gradient")); ((T_UnityEngine_Gradient*)o)->f0_m_Ptr = (intptr_t)g; *(Obj**)d = o; return; }
        if (!strcmp(t, "UnityEngine.RectOffset")) { int* q = new int[4]; memcpy(q, l.p, 16); l.p += 16; Obj* o = il_new(clase("UnityEngine.RectOffset")); ((T_UnityEngine_RectOffset*)o)->f0_m_Ptr = (intptr_t)q; *(Obj**)d = o; return; }
        { int n = tamUn(t); memcpy(d, l.p, n); l.p += n; return; }
    }
    int n = tamPrim(t); if (!n) { registro("[motor] tipo %s\n", t); return; } memcpy(d, l.p, n); l.p += n; l.al();
}
static void leeCampos(Lec& l, Klass* k, char* o, int ar, int prof) { for (int i = 0; i < k->ncs; i++) { const CampoS& c = k->cs[i]; leeTipo(l, c.t, o + (k->fl & KF_VT ? sizeof(Obj) : 0) + c.off, c.k, c.ek, ar, prof); } }
// --- carga de objetos
static std::vector<Nat*> cola; static size_t colaP; static int escenaAct = 0; static bool vaciando;
static Nat* nuevo(int c) { switch (c) { case 1: return new GO; case 4: case 224: { auto* t = new Trans; t->rt = c == 224; return t; } case 222: return new RendUI; case 223: return new Lienzo; case 225: return new Grupo; case 212: return new SprR; case 198: return new SisPart; case 199: return new PartR; case 95: return new Animador; case 82: return new Fuente; case 20: return new Camara; case 120: return new LineaR; case 96: return new EstelaR; case 23: return new MallaR; case 33: return new MallaF; case 61: case 58: return new CajaCol; case 320: return new Director; case 81: case 50: { struct Otro : Comp { Nat* clona() override { return new Otro(*this); } }; return new Otro; }
    case 21: return new Material; case 48: return new Shader; case 43: return new Malla; case 28: case 84: return new Textura; case 213: return new Sprite; case 74: return new Clip; case 91: case 221: return new Contr; case 49: return new Texto; case 128: return new Letra; case 687078895: return new Atlas; case 83: return new ClipSon; } return new Nat; }
static Nat* conM(int c) { Nat* n = nuevo(c); n->cls = c; nat_alta(n); return n; }
static Guion* guionNuevo(Klass* k) { Guion* g = new Guion; g->cls = 114; g->k = k; g->ms = mensajes(k); nat_alta(g); Obj* o = il_new(k); g->m = o; PTR(o) = (intptr_t)g; construye(o); return g; }
int objN, copN; double copT; // diagnostico por cuadro: objetos leidos, copias y su tiempo
Nat* obj_carga(int a, int64_t pid)
{
    auto& v = archs[a].e; auto it = std::lower_bound(v.begin(), v.end(), pid, [](const Ent& e, int64_t p) { return e.pid < p; }); if (it == v.end() || it->pid != pid) return 0; Ent& e = *it; if (e.n && !e.n->muerto) return e.n; if (e.cls == 114) { const char* nm = pak_cad(e.k); if (!strcmp(nm, "UnityEngine.InputSystem.UI.InputSystemUIInputModule")) nm = "UnityEngine.EventSystems.StandaloneInputModule"; Klass* k = clase(nm); if (!k || !k->vt || k->fl & KF_ABS) return 0; e.n = guionNuevo(k); } else e.n = conM(e.cls); e.n->arch = a; e.n->pid = pid; cola.push_back(e.n); objN++; return e.n;
}
Nat* pptr(int a, V v) { if (!v) return 0; int f; int64_t p; memcpy(&f, v.p, 4); memcpy(&p, v.p + 4, 8); if (!p) return 0; if (f) { if (f - 1 >= (int)archs[a].ext.size()) return 0; a = archs[a].ext[f - 1]; } return a < 0 ? 0 : obj_carga(a, p); }
static Nat* ppL(Lec& l, int a) { int f = l.i4(); int64_t p; memcpy(&p, l.p, 8); l.p += 8; if (!p) return 0; if (f) { if (f - 1 >= (int)archs[a].ext.size()) return 0; a = archs[a].ext[f - 1]; } return a < 0 ? 0 : obj_carga(a, p); }
static std::vector<Contr::Tr> leeTr(Lec& l) { std::vector<Contr::Tr> v(l.i4()); for (auto& t : v) { t.d = l.i4(); t.dur = l.f(); t.des = l.f(); t.sal = l.f(); t.haySal = l.l<uint8_t>(); t.fija = l.l<uint8_t>(); t.yo = l.l<uint8_t>(); t.inter = l.l<uint8_t>(); t.c.resize(l.i4()); for (auto& c : t.c) { c.modo = l.i4(); c.ev = l.i4(); c.um = l.f(); c.sal = l.f(); } } return v; }
Curva lee_curva(V v) { Curva c; for (Lis k(v["m_Curve"]); k; k.sigue()) { Curva::K q; q.t = k.v["time"].f(); q.v = k.v["value"].f(); q.a = k.v["inSlope"].f(); q.b = k.v["outSlope"].f(); q.w = k.v["weightedMode"].i(); q.wa = k.v["inWeight"].f(); q.wb = k.v["outWeight"].f(); c.k.push_back(q); } c.pre = v["m_PreInfinity"].i(); c.post = v["m_PostInfinity"].i(); return c; }
Grad lee_grad(V v) { Grad g; const uint8_t* p = v.p; memcpy(g.c, p, 128); memcpy(g.ct, p + 128, 16); memcpy(g.at, p + 144, 16); int m; memcpy(&m, p + 160, 4); g.modo = m; g.nc = p[164]; g.na = p[165]; return g; }
DatPS* ps_lee(int, V); int mat_tipo(const std::string&); Malla* malla_lee(int, V, Malla*);
static void llena(Nat* n)
{
    int a = n->arch; auto& ve = archs[a].e; Ent& e = *std::lower_bound(ve.begin(), ve.end(), n->pid, [](const Ent& x, int p) { return x.pid < p; }); Lec l(pak_datos(e)); n->cargado = true;
    if (n->cls == 114) { Guion* g = (Guion*)n; int f = l.i4(); int64_t p; memcpy(&p, l.p, 8); l.p += 8; if (p) g->go = (GO*)obj_carga(a, p); (void)f; g->hab = *l.p; l.p += 4; l.p += 12; int q = l.i4(); g->nom.assign((const char*)l.p, q); l.p += q; l.al(); if (g->ms->k->ncs && strcmp(g->k->full, "UnityEngine.EventSystems.StandaloneInputModule")) { const uint8_t* fin = pak_datos(e) + e.len; leeCampos(l, g->k, (char*)g->m, a, 0); l.al(); if (l.p != fin && l.p != fin + 0) registro("[motor] %s leidos %d de %d\n", g->k->full, (int)(l.p - pak_datos(e)), (int)e.len); } if (g->ms->serie) despues(g->m); return; }
    if (n->cls == 213) { Sprite* s = (Sprite*)n; s->nom = l.s(); s->r = l.l<Rc>(); s->des = l.l<V2>(); s->borde = l.l<V4>(); s->piv = l.l<V2>(); s->ppu = l.f(); s->tex = (Textura*)ppL(l, a); s->tr = l.l<Rc>(); s->tdes = l.l<V2>(); int q = l.i4(); s->atlas = q & 1; s->aj = q >> 1; s->v.resize(l.i4()); for (auto& x : s->v) x = l.l<V4>(); s->i.resize(l.i4()); for (auto& x : s->i) x = l.l<uint16_t>(); return; }
    if (n->cls == 28) { Textura* t = (Textura*)n; t->nom = l.s(); t->w = l.i4(); t->h = l.i4(); t->fmt = l.i4(); t->filtro = l.i4(); t->envol = l.i4(); return; }
    if (n->cls == 83) { ClipSon* t = (ClipSon*)n; t->nom = l.s(); t->dur = l.f(); t->frec = l.i4(); t->can = l.i4(); return; } if (n->cls == 128) { n->nom = l.s(); return; }
    if (n->cls == 48) { Shader* s = (Shader*)n; s->nom = l.s(); s->p.resize(l.i4()); for (auto& p : s->p) { p.n = l.s(); p.id = prop_id(p.n); p.tipo = l.i4(); for (float& x : p.d) x = l.f(); p.tx = l.s(); } return; }
    if (n->cls == 687078895) { Atlas* s = (Atlas*)n; s->nom = l.s(); int q = l.i4(); for (int i = 0; i < q; i++) { Nat* o = ppL(l, a); std::string x = l.s(); s->s.push_back({ x, o }); } return; }
    if (n->cls == 74) { Clip* c = (Clip*)n; c->nom = l.s(); c->mu = l.f(); c->t0 = l.f(); c->t1 = l.f(); c->bucle = l.l<uint8_t>(); c->p.resize(l.i4()); for (auto& p : c->p) { p.ruta = l.i4(); p.attr = l.i4(); p.tipo = l.i4(); p.pp = l.l<uint8_t>(); p.n = l.l<uint8_t>(); p.guion = ppL(l, a); for (int j = 0; j < p.n; j++) { int q = l.i4(); if (p.pp) for (int i = 0; i < q; i++) { float t = l.f(); p.kp.push_back({ t, ppL(l, a) }); } else { p.k[j].resize(q); for (auto& x : p.k[j]) x = l.l<Pista::K>(); } } } c->ev.resize(l.i4()); for (auto& x : c->ev) { x.t = l.f(); x.f = l.s(); x.d = l.s(); x.fl = l.f(); x.i = l.i4(); x.obj = ppL(l, a); } return; }
    if (n->cls == 91) { Contr* c = (Contr*)n; c->nom = l.s(); c->par.resize(l.i4()); for (auto& p : c->par) { p.id = l.i4(); p.t = l.i4(); p.v = l.f(); } c->capa.resize(l.i4()); for (auto& p : c->capa) { p.maq = l.i4(); p.peso = l.f(); p.id = l.i4(); p.modo = l.i4(); } c->maq.resize(l.i4()); for (auto& m : c->maq) { m.def = l.i4(); m.e.resize(l.i4()); for (auto& s : m.e) { s.nom = l.i4(); s.ruta = l.i4(); s.etiq = l.i4(); s.vel = l.f(); s.velP = l.i4(); s.wd = l.l<uint8_t>(); s.clip = l.i4(); s.bp = l.i4(); s.bh.resize(l.i4()); for (auto& x : s.bh) { x.first = l.f(); x.second = l.i4(); } s.t = leeTr(l); } m.t = leeTr(l); } c->clips.resize(l.i4()); for (auto& x : c->clips) x = (Clip*)ppL(l, a); return; }
    V v = pak_v(e); if (!v) return;
    if (n->cls == 1) { GO* g = (GO*)n; g->nom = v["m_Name"].s(); g->capa = v["m_Layer"].i(); g->etiq = v["m_Tag"].i() & 0xFFFF; g->act = v["m_IsActive"].i() & 1; g->escena = escenaAct && archs[a].nom[0] == 'l' ? escenaAct : 0; for (Lis c(v["m_Component"]); c; c.sigue()) if (Comp* o = (Comp*)pptr(a, c.v["component"])) { g->c.push_back(o); o->go = g; if (o->cls == 4 || o->cls == 224) g->t = (Trans*)o; } return; }
    if (V g = v.n && n->cls != 21 && n->cls != 43 && n->cls != 49 && n->cls != 221 && n->cls != 241 && n->cls != 243 && n->cls != 245 && n->cls != 114 ? v["m_GameObject"] : V{}) { ((Comp*)n)->go = (GO*)pptr(a, g); }
    if (n->cls == 4 || n->cls == 224) { Trans* t = (Trans*)n; t->hab = true; if (V o = v["m_RootOrder"]) t->raizOrden = o.i(); t->rot = v["m_LocalRotation"].q(); t->pos = v["m_LocalPosition"].v3(); t->esc = v["m_LocalScale"].v3(); for (Lis c(v["m_Children"]); c; c.sigue()) if (Nat* h = pptr(a, c.v)) t->h.push_back((Trans*)h); t->padre = (Trans*)pptr(a, v["m_Father"]); if (t->rt) { t->amin = v["m_AnchorMin"].v2(); t->amax = v["m_AnchorMax"].v2(); t->ap = v["m_AnchoredPosition"].v2(); t->sd = v["m_SizeDelta"].v2(); t->piv = v["m_Pivot"].v2(); } return; }
    if (n->cls == 21) { Material* m = (Material*)n; m->nom = v["m_Name"].s(); m->sh = (Shader*)pptr(a, v["m_Shader"]); for (Lis c(v["m_ValidKeywords"]); c; c.sigue()) m->cl.push_back(c.v.s()); for (Lis c(v["m_InvalidKeywords"]); c; c.sigue()) m->cl.push_back(c.v.s()); m->cola = v["m_CustomRenderQueue"].i(); V s = v["m_SavedProperties"]; for (Lis c(s["m_TexEnvs"]); c; c.sigue()) { int id = prop_id(c.v["first"].s()); V x = c.v["second"]; m->tex[id] = (Textura*)pptr(a, x["m_Texture"]); V2 p = x["m_Scale"].v2(), q = x["m_Offset"].v2(); m->st[id] = { p.x, p.y, q.x, q.y }; } for (Lis c(s["m_Floats"]); c; c.sigue()) m->flo[prop_id(c.v["first"].s())] = c.v["second"].f(); for (Lis c(s["m_Colors"]); c; c.sigue()) m->col[prop_id(c.v["first"].s())] = c.v["second"].c(); return; }
    if (n->cls == 43) { malla_lee(a, v, (Malla*)n); return; } if (n->cls == 49) { n->nom = v["m_Name"].s(); ((Texto*)n)->d = v["m_Script"].s(); return; }
    if (n->cls == 221) { Contr* c = (Contr*)n; c->nom = v["m_Name"].s(); c->base = (Contr*)pptr(a, v["m_Controller"]); for (Lis x(v["m_Clips"]); x; x.sigue()) { c->clips.push_back((Clip*)pptr(a, x.v["m_OriginalClip"])); c->clips.push_back((Clip*)pptr(a, x.v["m_OverrideClip"])); } return; }
    if (n->cls == 241 || n->cls == 243 || n->cls == 245) { n->nom = v["m_Name"].s(); if (n->cls == 241) { pptr(a, v["m_MasterGroup"]); for (Lis x(v["m_Snapshots"]); x; x.sigue()) pptr(a, x.v); } return; }
    if (n->cls != 222 && n->cls != 33 && n->cls != 198) if (V h = v["m_Enabled"]) ((Comp*)n)->hab = h.i() & 1;
    if (n->cls == 222) { ((RendUI*)n)->transp = v["m_CullTransparentMesh"].i(); return; } if (n->cls == 33) { ((MallaF*)n)->ml = (Malla*)pptr(a, v["m_Mesh"]); return; }
    if (n->cls == 225) { Grupo* g = (Grupo*)n; g->a = v["m_Alpha"].f(); g->inter = v["m_Interactable"].i(); g->bloq = v["m_BlocksRaycasts"].i(); g->igno = v["m_IgnoreParentGroups"].i(); return; }
    if (n->cls == 223) { Lienzo* c = (Lienzo*)n; c->modo = v["m_RenderMode"].i(); c->cam = pptr(a, v["m_Camera"]); c->dist = v["m_PlaneDistance"].f(); c->pix = v["m_PixelPerfect"].i(); c->sobre = v["m_OverrideSorting"].i(); c->canales = v["m_AdditionalShaderChannelsFlag"].i(); c->capaOrd = v["m_SortingLayerID"].i(); c->orden = v["m_SortingOrder"].i(); return; }
    if (n->cls == 20) { Camara* c = (Camara*)n; c->limpia = v["m_ClearFlags"].i(); c->fondo = v["m_BackGroundColor"].c(); V4 r = v["m_NormalizedViewPortRect"].v4(); c->vista = { r.x, r.y, r.z, r.w }; c->cerca = v["near clip plane"].f(); c->lejos = v["far clip plane"].f(); c->fov = v["field of view"].f(); c->orto = v["orthographic"].i(); c->tam = v["orthographic size"].f(); c->prof = v["m_Depth"].f(); c->masc = v["m_CullingMask"]["m_Bits"].i(); return; }
    if (n->cls == 58) { CajaCol* c = (CajaCol*)n; c->des = v["m_Offset"].v2(); c->radio = v["m_Radius"].f(); return; }
    if (n->cls == 61) { CajaCol* c = (CajaCol*)n; c->des = v["m_Offset"].v2(); c->tam = v["m_Size"].v2(); return; }
    if (n->cls == 82) { Fuente* f = (Fuente*)n; f->grupo = pptr(a, v["OutputAudioMixerGroup"]); f->clip = pptr(a, v["m_audioClip"]); f->alDesp = v["m_PlayOnAwake"].i(); f->vol = v["m_Volume"].f(); f->tono = v["m_Pitch"].f(); f->bucle = v["Loop"].i(); f->mudo = v["Mute"].i(); return; }
    if (n->cls == 95) { Animador* x = (Animador*)n; x->c = (Contr*)pptr(a, v["m_Controller"]); x->modoT = v["m_UpdateMode"].i(); return; }
    if (n->cls == 320) { Director* d = (Director*)n; d->asset = pptr(a, v["m_PlayableAsset"]); d->inicial = v["m_InitialState"].i(); d->envol = v["m_WrapMode"].i(); for (Lis x(v["m_SceneBindings"]); x; x.sigue()) { Nat* k = pptr(a, x.v["key"]); d->lig.push_back({ k, pptr(a, x.v["value"]) }); } return; }
    if (n->cls == 198) { ((SisPart*)n)->d = ps_lee(a, v); return; }
    if (n->cls == 212 || n->cls == 199 || n->cls == 120 || n->cls == 96 || n->cls == 23) { Rend* r = (Rend*)n; for (Lis x(v["m_Materials"]); x; x.sigue()) r->mat.push_back((Material*)pptr(a, x.v)); r->capaOrd = v["m_SortingLayerID"].i(); r->orden = v["m_SortingOrder"].i(); }
    if (n->cls == 212) { SprR* r = (SprR*)n; r->s = (Sprite*)pptr(a, v["m_Sprite"]); r->c = v["m_Color"].c(); r->fx = v["m_FlipX"].i(); r->fy = v["m_FlipY"].i(); r->modo = v["m_DrawMode"].i(); r->tam = v["m_Size"].v2(); }
    if (n->cls == 199) { PartR* r = (PartR*)n; r->modo = v["m_RenderMode"].i(); r->ordenar = v["m_SortMode"].i(); r->largo = v["m_LengthScale"].f(); r->velEsc = v["m_VelocityScale"].f(); r->fudge = v["m_SortingFudge"].f(); r->maxT = v["m_MaxParticleSize"].f(); r->piv = v["m_Pivot"].v3(); r->flip = v["m_Flip"].v3(); r->roll = v["m_AllowRoll"].i(); r->alin = v["m_RenderAlignment"].i(); r->ml = (Malla*)pptr(a, v["m_Mesh"]); }
    if (n->cls == 120) { LineaR* r = (LineaR*)n; for (Lis x(v["m_Positions"]); x; x.sigue()) r->p.push_back(x.v.v3()); V q = v["m_Parameters"]; r->ancho = q["widthMultiplier"].f(); r->ca = lee_curva(q["widthCurve"]); r->g = lee_grad(q["colorGradient"]); r->modoT = q["textureMode"].i(); r->mundo = v["m_UseWorldSpace"].i(); r->bucle = v["m_Loop"].i(); }
    if (n->cls == 96) { EstelaR* r = (EstelaR*)n; V q = v["m_Parameters"]; r->ancho = q["widthMultiplier"].f(); r->ca = lee_curva(q["widthCurve"]); r->g = lee_grad(q["colorGradient"]); r->modoT = q["textureMode"].i(); r->vida = v["m_Time"].f(); r->dmin = v["m_MinVertexDistance"].f(); }
}
void obj_vacia_cola()
{
    if (vaciando) return; vaciando = true; std::vector<Nat*> hechos; while (colaP < cola.size()) { Nat* n = cola[colaP++]; if (!n->cargado) { llena(n); hechos.push_back(n); } } cola.clear(); colaP = 0; vaciando = false;
    for (Nat* n : hechos) if (n->cls == 224 && !((Trans*)n)->padre) rt_recalcula((Trans*)n);
    for (Nat* n : hechos) if (n->cls == 114 && !((Guion*)n)->go) { Guion* g = (Guion*)n; g->despierto = true; msj(g, M_Awake); msj(g, M_OnEnable); }
}
Comp* comp(GO* g, int c) { for (Comp* x : g->c) if (x->cls == c) return x; return 0; }
// --- activar y desactivar
static std::vector<Guion*> lu[3], porEmpezar; static bool luS[3]; static uint32_t nserie; static void cor_para(Guion*, GO*);
static void alta(Guion* g) { g->enab = true; static const int q[3] = { M_Update, M_LateUpdate, M_FixedUpdate }; for (int i = 0; i < 3; i++) if (g->ms->f[q[i]] && !(g->serie & (1 << i))) { g->serie |= 1 << i; lu[i].push_back(g); luS[i] = true; } }
static void enciende(Guion* g) { if (!g->ms || g->muerto || !g->go->enJer) return; if (!g->despierto) { g->despierto = true; msj(g, M_Awake); if (g->muerto) return; } if (g->hab && g->go->enJer && !g->enab) { alta(g); msj(g, M_OnEnable); msj(g, M_Grupo); /* su grupo pudo cambiar mientras estaba oculto: sin esto CONFIRMAR se quedaba sin responder */ if (!g->empezado && !(g->serie & 8)) { g->serie |= 8; porEmpezar.push_back(g); } } }
static void apaga(Guion* g) { if (g->enab) { g->enab = false; msj(g, M_OnDisable); } }
static void marcaJer(GO* g, bool on, std::vector<Comp*>& v) { if (!g->t || g->enJer == on) return; g->enJer = on; for (Comp* c : g->c) v.push_back(c); for (Trans* h : g->t->h) if (h->go && h->go->act) marcaJer(h->go, on, v); }
static void natActiva(Comp* c, bool on)
{
    switch (c->cls) { case 212: case 199: case 120: case 96: case 23: if (on) rends.push_back((Rend*)c); else quita(rends, (Rend*)c); if (c->cls == 96 && !on) ((EstelaR*)c)->p.clear(); break; case 20: if (on) camaras.push_back((Camara*)c); else quita(camaras, (Camara*)c); break; case 223: if (on) lienzos.push_back((Lienzo*)c); else quita(lienzos, (Lienzo*)c); break; case 95: if (on) animadores.push_back((Animador*)c); else quita(animadores, (Animador*)c); break; case 198: if (on) sistemas.push_back((SisPart*)c); else quita(sistemas, (SisPart*)c); break; case 320: if (on) directores.push_back((Director*)c); else quita(directores, (Director*)c); break; case 82: if (on) fuentes.push_back((Fuente*)c); else quita(fuentes, (Fuente*)c); break; case 61: case 58: if (on) cajas.push_back((CajaCol*)c); else quita(cajas, (CajaCol*)c); break; case 222: lienzos_sucio(); break; }
    if (c->cls != 114) c->activado(on);
}
static void prende(std::vector<Comp*>& v, bool ordena) { for (Comp* c : v) if (c->cls != 114) natActiva(c, true); std::vector<Guion*> g; for (Comp* c : v) if (c->cls == 114) g.push_back((Guion*)c); if (ordena) std::stable_sort(g.begin(), g.end(), [](Guion* a, Guion* b) { return a->ms->orden < b->ms->orden; }); for (Guion* x : g) enciende(x); }
static void aviva(GO* g, bool on, bool ordena) { std::vector<Comp*> v; marcaJer(g, on, v); if (on) { prende(v, ordena); return; } for (Comp* c : v) if (c->cls == 114) { cor_para((Guion*)c, 0); apaga((Guion*)c); } else natActiva(c, false); }
void go_activa(GO* g, bool on) { if (g->act == on) return; g->act = on; bool p = !g->t->padre ? g->escena != 0 : g->t->padre->go->enJer; if (p || !on) aviva(g, on, false); }
void go_fuerza(GO* g, bool on) { g->act = true; aviva(g, on, false); }
// --- destruir
static std::vector<Nat*> basura; struct Pend { Nat* n; int id; float t; }; static std::vector<Pend> pend;
static void muere(Nat* n) { if (n->muerto) return; n->muerto = true; if (n->m) PTR(n->m) = 0; basura.push_back(n); if (n->arch >= 0) { auto& v = archs[n->arch].e; auto it = std::lower_bound(v.begin(), v.end(), n->pid, [](const Ent& e, int p) { return e.pid < p; }); if (it != v.end() && it->pid == n->pid && it->n == n) it->n = 0; } }
static void mata(GO* g) { for (size_t i = 0; i < g->c.size(); i++) if (g->c[i]->cls == 114 && ((Guion*)g->c[i])->despierto) msj((Guion*)g->c[i], M_OnDestroy); auto h = g->t->h; for (Trans* t : h) mata(t->go); for (Comp* c : g->c) muere(c); muere(g); }
static void borraYa(Nat* n)
{
    if (!n || n->muerto) return; if (n->cls == 1) { GO* g = (GO*)n; aviva(g, false, false); if (Trans* p = g->t->padre) { quita(p->h, g->t); if (p->go->enJer) { std::vector<Trans*> v; (void)v; msj_go(p->go, M_Hijos); lienzos_sucio(); } g->t->padre = 0; } mata(g); return; }
    if (n->cls == 114) { Guion* g = (Guion*)n; if (!g->go) { if (g->arch < 0) { msj(g, M_OnDisable); msj(g, M_OnDestroy); muere(g); } return; } cor_para(g, 0); apaga(g); if (g->despierto) msj(g, M_OnDestroy); auto& c = g->go->c; c.erase(std::remove(c.begin(), c.end(), g), c.end()); muere(g); return; }
    if (n->cls == 4 || n->cls == 224) return; if (n->cls == 21 || n->cls == 43 || n->cls == 28 || n->cls == 84 || n->cls == 213 || n->cls == 74) { if (n->arch >= 0) return; if (n->m) PTR(n->m) = 0; n->m = 0; if (n->cls == 43) { Malla* m = (Malla*)n; Malla v; m->p.swap(v.p); m->uv.swap(v.uv); m->uv1.swap(v.uv1); m->c.swap(v.c); m->i.swap(v.i); } if (n->cls == 28) tex_borra((Textura*)n); return; }
    Comp* c = (Comp*)n; if (n->arch >= 0 && !c->go) return; if (c->go) { if (c->go->enJer) natActiva(c, false); auto& v = c->go->c; v.erase(std::remove(v.begin(), v.end(), c), v.end()); } muere(c);
}
void go_borra(Nat* n, bool ya) { if (!n) return; if (ya) borraYa(n); else pend.push_back({ n, n->id, 0 }); }
static void limpia() { if (!pend.empty()) { std::vector<Pend> v; v.swap(pend); for (auto& p : v) { if (tabla[p.id] != p.n || p.n->muerto) continue; if (p.t > reloj.t) pend.push_back(p); else borraYa(p.n); } } for (Nat* n : basura) { if (n->cls == 114) { Guion* g = (Guion*)n; for (int i = 0; i < 3; i++) if (g->serie & (1 << i)) lu[i].erase(std::remove(lu[i].begin(), lu[i].end(), g), lu[i].end()); if (g->serie & 8) porEmpezar.erase(std::remove(porEmpezar.begin(), porEmpezar.end(), g), porEmpezar.end()); } tabla[n->id] = 0; libres.push_back(n->id); delete n; } basura.clear(); }
// --- copiar (Instantiate)
typedef std::unordered_map<Nat*, Nat*> Mapa;
static void copiaCampos(Klass* k, char* s, char* d, Mapa& m, int prof);
static void copiaTipo(const char* t, char* s, char* d, Klass* k, Klass* ek, Mapa& m, int prof)
{
    switch (t[0]) {
    case 'P': if (t[1] == 'P') { Obj* o = *(Obj**)s; if (o) { Nat* n = nat(o); if (!n) o = 0; else { auto i = m.find(n); if (i != m.end()) o = man(i->second); } } *(Obj**)d = o; return; } break;
    case '[': { Obj* o = *(Obj**)s; bool li = !(k->fl & KF_ARR); Klass* ka = li ? ek->arr : k; int n = !o ? 0 : li ? ((LstE*)o)->n : ((Arr*)o)->len; Obj* oa = !o ? 0 : li ? ((LstE*)o)->it : o; Obj* a = il_newarr(ka, n); Obj* r = a; if (li) { r = il_new(k); construye(r); ((LstE*)r)->it = a; ((LstE*)r)->n = n; } *(Obj**)d = r; size_t te = tamEl(ek); const char* et = t + 1; if (ek->fl & KF_VT && !ek->nrefs) { if (n) memcpy(AD(a, char), AD(oa, char), n * te); return; } for (int i = 0; i < n; i++) copiaTipo(et, AD(oa, char) + i * te, AD(a, char) + i * te, ek, 0, m, prof); return; }
    case '{': { if (prof > 9) return; if (k->fl & KF_VT) { copiaCampos(k, s - sizeof(Obj), d - sizeof(Obj), m, prof + 1); return; } Obj* o = *(Obj**)s; Obj* r = il_new(k); *(Obj**)d = r; construye(r); if (o) copiaCampos(k, (char*)o, (char*)r, m, prof + 1); despues(r); return; }
    case 'S': if (!strcmp(t, "String")) { Obj* o = *(Obj**)s; *(Obj**)d = o ? o : il_cad(""); return; } break;
    case 'U': if (t[1] != 'n') break; if (!strcmp(t, "UnityEngine.AnimationCurve")) { Curva* c = curva_de(*(Obj**)s); *(Obj**)d = curva_obj(c ? *c : Curva()); return; } if (!strcmp(t, "UnityEngine.Gradient") || !strcmp(t, "UnityEngine.RectOffset")) { Obj* o = *(Obj**)s; bool g = t[12] == 'G'; intptr_t p = o ? ((T_UnityEngine_Gradient*)o)->f0_m_Ptr : 0; Obj* r = il_new(clase(t)); ((T_UnityEngine_Gradient*)r)->f0_m_Ptr = g ? (intptr_t)new Grad(p ? *(Grad*)p : Grad()) : (intptr_t)new int[4]{}; if (!g && p) memcpy((void*)((T_UnityEngine_Gradient*)r)->f0_m_Ptr, (void*)p, 16); *(Obj**)d = r; return; } memcpy(d, s, tamUn(t)); return;
    }
    memcpy(d, s, tamPrim(t));
}
static void copiaCampos(Klass* k, char* s, char* d, Mapa& m, int prof) { for (int i = 0; i < k->ncs; i++) { const CampoS& c = k->cs[i]; size_t o = (k->fl & KF_VT ? sizeof(Obj) : 0) + c.off; copiaTipo(c.t, s + o, d + o, c.k, c.ek, m, prof); } }
static GO* copiaGO(GO* g, Trans* padre, Mapa& m, std::vector<std::pair<Guion*, Guion*>>& gs)
{
    GO* n = (GO*)g->clona(); n->m = 0; n->arch = -1; n->enJer = false; n->escena = 0; nat_alta(n); m[g] = n; for (Comp*& c : n->c) { Comp* o = c; c = (Comp*)o->clona(); if (!c) c = (Comp*)nuevo(o->cls); c->m = 0; c->arch = -1; nat_alta(c); m[o] = c; c->go = n; if (c->cls == 4 || c->cls == 224) n->t = (Trans*)c; if (c->cls == 114) { Guion* x = (Guion*)c; Obj* q = il_new(x->k); x->m = q; PTR(q) = (intptr_t)x; construye(q); gs.push_back({ (Guion*)o, x }); } }
    n->t->padre = padre; n->t->sucio = true; for (Trans*& h : n->t->h) h = copiaGO(h->go, n->t, m, gs)->t; return n;
}
static Nat* copia(Nat* o, Trans* padre, bool mundo)
{
    if (o->cls == 114 && !((Guion*)o)->go) { Guion* s = (Guion*)o; Guion* g = guionNuevo(s->k); g->nom = s->nom + "(Clone)"; Mapa m; if (void* f = ifde(s->k, IF_ISerializationCallbackReceiver_OnBeforeSerialize)) Llama::f0(f, s->m); copiaCampos(s->k, (char*)s->m, (char*)g->m, m, 0); if (g->ms->serie) despues(g->m); g->despierto = true; msj(g, M_Awake); msj(g, M_OnEnable); return g; }
    if (o->cls != 1 && (o->cls == 21 || o->cls == 213 || o->cls == 28 || o->cls == 43 || o->cls == 74)) { Nat* n = o->clona(); if (!n) { if (o->cls == 43) n = new Malla(*(Malla*)o); else return o; } n->arch = -1; n->m = 0; nat_alta(n); n->nom += " (Instance)"; return n; }
    obj_vacia_cola(); GO* g = o->cls == 1 ? (GO*)o : ((Comp*)o)->go; if (!g) return o; Mapa m; std::vector<std::pair<Guion*, Guion*>> gs; GO* n = copiaGO(g, 0, m, gs); n->nom += "(Clone)"; n->act = g->act;
    for (auto& p : m) if (p.second->cls != 1) ((Comp*)p.second)->remapea(m); for (auto& p : gs) { if (void* f = ifde(p.first->k, IF_ISerializationCallbackReceiver_OnBeforeSerialize)) Llama::f0(f, p.first->m); copiaCampos(p.first->k, (char*)p.first->m, (char*)p.second->m, m, 0); if (p.second->ms->serie) despues(p.second->m); }
    n->escena = 1; Trans* t = n->t; if (padre) { t->padre = padre; padre->h.push_back(t); if (mundo) { Mx w = g->t->mundo(); (void)w; t->padre = 0; quita(padre->h, t); t->ensucia(); t_padre(t, padre, true); } } if (t->rt) rt_recalcula(t); t->ensucia(); lienzos_sucio();
    if (padre && padre->go->enJer) msj_go(padre->go, M_Hijos); if (n->act && (!padre || padre->go->enJer)) aviva(n, true, true); return m[o];
}
// --- corrutinas
struct Cor { Obj* it; Guion* g; Obj* man; Cor* sigue; int modo; float t; bool fin; int marco; }; static std::vector<Cor*> cors; static std::vector<Cor*> corFin; static bool corCorre(Cor*);
__attribute__((noinline)) static bool corMueve(Cor* c, uint8_t* hay) { quien = c->it->k->full; PROT(*hay = 0; MU_SetupCoroutine_InvokeMoveNext(c->it, (intptr_t)hay)) }
__attribute__((noinline)) static bool corActual(Cor* c, Obj** v) { PROT(static IfC q; *v = ((Obj * (*)(Obj*))il_if(c->it, IF_IEnumerator_get_Current, &q))(c->it)) }
static Klass *kWS, *kEF, *kFU, *kCo; static Cor* corNueva(Guion* g, Obj* it) { Cor* c = new Cor{ it, g, 0, 0, 0, 0, false, 0 }; cors.push_back(c); return c; }
static void corAcaba(Cor* c) { if (c->fin) return; c->fin = true; Cor* s = c->sigue; c->sigue = 0; if (s && !s->fin) corCorre(s); }
static bool corCorre(Cor* c)
{
    if (c->fin) return false; c->modo = 0; uint8_t hay = 0; Obj* volatile v = 0; if (!corMueve(c, &hay) || !hay) { corAcaba(c); return false; } if (c->fin) return false; if (!corActual(c, (Obj**)&v)) { corAcaba(c); return false; } c->marco = reloj.marco; c->modo = 1; if (!v) return true;
    if (v->k == kWS) { c->modo = 2; c->t = reloj.t + ((T_UnityEngine_WaitForSeconds*)v)->f0_m_Seconds; } else if (kEF && v->k == kEF) c->modo = 3; else if (kFU && v->k == kFU) c->modo = 4; else if (v->k == kCo) { for (Cor* o : cors) if (o->man == v && !o->fin) { o->sigue = c; c->modo = 5; break; } if (c->modo == 1) return corCorre(c); } else if (ifde(v->k, IF_IEnumerator_MoveNext)) { Cor* n = corNueva(c->g, v); n->sigue = c; c->modo = 5; corCorre(n); } return true;
}
static void cor_para(Guion* g, GO*) { for (Cor* c : cors) if (c->g == g) c->fin = true; }
static void corFase(int modo) { size_t n = cors.size(); for (size_t i = 0; i < n; i++) { Cor* c = cors[i]; if (c->fin) continue; if (modo == 1 ? (c->modo == 1 || (c->modo == 2 && reloj.t >= c->t)) && c->marco != reloj.marco : c->modo == modo) corCorre(c); } if (modo == 3) { size_t w = 0; for (Cor* c : cors) if (c->fin) delete c; else cors[w++] = c; cors.resize(w); } }
NAT(Obj*, N_UnityEngine_MonoBehaviour__StartCoroutineManaged2_1, Obj* a, Obj* it) { Guion* g = N<Guion>(a); if (!g->go->enJer) { registro("[error] corrutina en objeto apagado %s\n", g->go->nom.c_str()); return 0; } Cor* c = corNueva(g, it); Obj* m = il_new(kCo); c->man = m; corCorre(c); return m; }
NAT(void, N_UnityEngine_MonoBehaviour__StopAllCoroutines_0, Obj* a) { cor_para(N<Guion>(a), 0); }
static void corCorta(Cor* c) { c->fin = true; for (Cor* o : cors) if (o->sigue == c && !o->fin) corCorta(o); }
NAT(void, N_UnityEngine_MonoBehaviour__StopCoroutineFromEnumeratorManaged_1, Obj*, Obj* it) { for (size_t i = 0; i < cors.size(); i++) if (cors[i]->it == it) corCorta(cors[i]); }
NAT(void, N_UnityEngine_MonoBehaviour__StopCoroutineManaged_1, Obj*, Obj* m) { for (size_t i = 0; i < cors.size(); i++) if (cors[i]->man == m) corCorta(cors[i]); }
NAT(void, N_UnityEngine_Coroutine__ReleaseCoroutine_1, intptr_t) {}
// --- escenas
struct Esc { std::string nom; int id; }; static std::vector<Esc> escenas; static int nEsc; struct PidE { std::string n; bool ad; }; static std::vector<PidE> pidE;
void escena_carga(const char* nm, bool ad) { pidE.push_back({ nm, ad }); }
static const char* archivoDe(const std::string& n) { std::string x = n; size_t p = x.rfind('/'); if (p != std::string::npos) x = x.substr(p + 1); return x.rfind("Main", 0) == 0 ? "level0" : "level1"; }
static void escenaYa(const PidE& p)
{
    double t0 = ahora(); if (!p.ad) { std::vector<GO*> v; for (Nat* n : tabla) if (n && n->cls == 1 && !n->muerto && ((GO*)n)->escena > 0 && ((GO*)n)->t && !((GO*)n)->t->padre) v.push_back((GO*)n); for (GO* g : v) borraYa(g); limpia(); escenas.clear(); }
    escenas.push_back({ p.n, ++nEsc }); escenaAct = nEsc; int a = pak_archivo(archivoDe(p.n)); auto& v = archs[a].e; for (auto& e : v) e.n = 0; for (auto& e : v) obj_carga(a, e.pid); obj_vacia_cola(); double t1 = ahora();
    std::vector<Comp*> c; std::vector<Trans*> r; for (auto& e : v) if (e.n && (e.cls == 4 || e.cls == 224) && !((Trans*)e.n)->padre) r.push_back((Trans*)e.n); std::stable_sort(r.begin(), r.end(), [](Trans* a, Trans* b) { return a->raizOrden < b->raizOrden; }); for (Trans* t : r) if (t->go && t->go->act) marcaJer(t->go, true, c); lienzos_coloca(); prende(c, true); escenaAct = 0;
    registro("[motor] escena %s: %d objetos, leer %.2f s, arrancar %.2f s\n", p.n.c_str(), (int)v.size(), t1 - t0, ahora() - t1); T_UnityEngine_SceneManagement_Scene s{ escenas.back().id }; Eh e; e.prev = eh_top; eh_top = &e; if (EHSET(e)) { eh_top = e.prev; avisa("escena"); return; } MU_SceneManager_Internal_SceneLoaded(s, p.ad); eh_top = e.prev;
}
NAT(Obj*, N_UnityEngine_SceneManagement_SceneManagerAPIInternal__LoadSceneAsyncNameIndexInternal_Injected_4, Obj* n, int32_t i, intptr_t p, uint8_t) { escena_carga(n ? u8(n).c_str() : i ? "GamePlay" : "Main", *(int32_t*)p == 1); return 0; }
NAT(void, N_UnityEngine_SceneManagement_SceneManager__GetSceneAt_Injected_2, int32_t i, intptr_t r) { *(int32_t*)r = (size_t)i < escenas.size() ? escenas[i].id : 0; }
NAT(int32_t, N_UnityEngine_SceneManagement_SceneManager__get_sceneCount_0) { return escenas.size(); }
NAT(Obj*, N_UnityEngine_SceneManagement_Scene__GetNameInternal_1, int32_t h) { for (auto& e : escenas) if (e.id == h) return il_cad(e.nom); return il_cad(""); }
// --- cada fotograma
static void marcaTodo() { for (Nat* n : tabla) if (n && n->m) gc_marca(n->m); for (Cor* c : cors) if (!c->fin) { gc_marca(c->it); gc_marca(c->man); } ent_marca(); }
static void fase(int i, int q) { auto& v = lu[i]; if (luS[i]) { luS[i] = false; size_t w = 0; for (Guion* g : v) if (g->enab) v[w++] = g; else g->serie &= ~(1 << i); v.resize(w); std::stable_sort(v.begin(), v.end(), [](Guion* a, Guion* b) { return a->ms->orden < b->ms->orden; }); } size_t n = v.size(); bool muertos = false; for (size_t j = 0; j < n; j++) { Guion* g = v[j]; if (g->enab && !g->muerto) { if (g->empezado) Llama::f0(g->ms->f[q], g->m); } else muertos = true; } if (muertos) luS[i] = true; }
static void empieza() { if (porEmpezar.empty()) return; std::stable_sort(porEmpezar.begin(), porEmpezar.end(), [](Guion* a, Guion* b) { return a->ms->orden < b->ms->orden; }); for (size_t i = 0; i < porEmpezar.size(); i++) { Guion* g = porEmpezar[i]; g->serie &= ~8; if (g->muerto || g->empezado || !g->enab) continue; g->empezado = true; if (void* f = g->ms->f[M_Start]) { if (g->ms->np[M_Start] & 16) { Eh e; e.prev = eh_top; eh_top = &e; if (EHSET(e)) { eh_top = e.prev; avisa(g->k->full); continue; } Obj* it = ((Obj * (*)(Obj*))f)(g->m); eh_top = e.prev; if (it) corCorre(corNueva(g, it)); } else Llama::f0(f, g->m); } } porEmpezar.clear(); }
void mundo_inicia()
{
    kWS = clase("UnityEngine.WaitForSeconds"); kEF = clase("UnityEngine.WaitForEndOfFrame"); kFU = clase("UnityEngine.WaitForFixedUpdate"); kCo = clase("UnityEngine.Coroutine"); gc_gancho = marcaTodo;
    escena_carga("Main", false);
}
void precarga_paso(); void mundo_paso(float dt)
{
    if (!pidE.empty()) { std::vector<PidE> v; v.swap(pidE); for (auto& p : v) escenaYa(p); }
    reloj.marco++; reloj.udt = dt; reloj.ut += dt; if (dt > .1f) dt = .1f; reloj.dt = dt * reloj.esc; reloj.t += reloj.dt; reloj.suave = reloj.suave * .8f + reloj.dt * .2f; entrada_paso(); empieza(); static float ac; ac += reloj.dt; float gdt = reloj.dt; while (ac >= reloj.fdt) { ac -= reloj.fdt; reloj.dt = reloj.fdt; fase(2, M_FixedUpdate); corFase(4); reloj.dt = gdt; }
    fase(0, M_Update); corFase(1); obj_vacia_cola(); dir_paso(reloj.dt); anim_paso(reloj.dt, reloj.udt); fase(1, M_LateUpdate); lienzos_coloca(); Llama::s0((void*)MU_Canvas_SendWillRenderCanvases); part_paso(reloj.dt); son_paso(reloj.udt); dibuja_todo(); corFase(3); precarga_paso(); limpia();
}
// --- UnityEngine.Object
NAT(void, N_UnityEngine_Object__DestroyImmediate_2, Obj* a, uint8_t) { if (Nat* n = nat(a)) borraYa(n); }
NAT(void, N_UnityEngine_Object__Destroy_2, Obj* a, float t) { if (Nat* n = nat(a)) { if (n->cls == 4 || n->cls == 224) return; pend.push_back({ n, n->id, t > 0 ? reloj.t + t : -1 }); } }
NAT(void, N_UnityEngine_Object__DontDestroyOnLoad_1, Obj* a) { Nat* n = natNC(a); GO* g = n->cls == 1 ? (GO*)n : ((Comp*)n)->go; if (g) g->escena = -1; }
bool il_esNat(Nat* n, Klass* k) { if (n->cls == 114) return il_es(n->k, k); if (!n->k) n->k = claseN(n->cls); return il_es(n->k, k); }
static Obj* matriz(Klass* k, const std::vector<Obj*>& v) { Obj* a = il_newarr(k->arr ? k->arr : KObjArr, v.size()); for (size_t i = 0; i < v.size(); i++) AD(a, Obj*)[i] = v[i]; return a; }
NAT(Obj*, N_UnityEngine_Object__FindObjectsOfType_2, Obj* t, uint8_t inac) { Klass* k = il_klass(t); std::vector<Nat*> v; for (Nat* n : tabla) if (n && !n->muerto && n->cls != 0 && il_esNat(n, k)) { GO* g = n->cls == 1 ? (GO*)n : n->cls == 114 || n->cls == 4 || n->cls == 224 || (n->cls != 21 && n->cls != 28 && n->cls != 43 && n->cls != 48 && n->cls != 213) ? ((Comp*)n)->go : 0; if (g && g->escena != 0 && (inac || g->enJer)) v.push_back(n); } std::vector<Obj*> r; Obj* a = il_newarr(k->arr ? k->arr : KObjArr, v.size()); for (size_t i = 0; i < v.size(); i++) { Obj* o = man(v[i]); AD(a, Obj*)[i] = o; } return a; }
NAT(Obj*, N_UnityEngine_Object__GetName_1, Obj* a) { Nat* n = natNC(a); return il_cad(n->cls != 1 && n->cls != 114 && n->cls != 0 && n->nom.empty() && ((Comp*)n)->go && (n->cls == 4 || n->cls == 224 || n->cls == 212 || n->cls == 222 || n->cls == 223 || n->cls == 225 || n->cls == 198 || n->cls == 82 || n->cls == 95 || n->cls == 20) ? ((Comp*)n)->go->nom : n->cls == 114 && ((Guion*)n)->go ? ((Guion*)n)->go->nom : n->nom); }
NAT(void, N_UnityEngine_Object__SetName_2, Obj* a, Obj* s) { Nat* n = natNC(a); if (n->cls == 114 && ((Guion*)n)->go) n = ((Guion*)n)->go; else if (n->cls == 4 || n->cls == 224) n = ((Trans*)n)->go; n->nom = u8(s); }
NAT(int32_t, N_UnityEngine_Object__GetOffsetOfInstanceIDInCPlusPlusObject_0) { static Nat x; return (char*)&x.id - (char*)&x; }
NAT(Obj*, N_UnityEngine_Object__Internal_CloneSingleWithParent_3, Obj* a, Obj* p, uint8_t w) { double q = ahora(); Obj* r = man(copia(natNC(a), (Trans*)nat(p), w)); copT += ahora() - q; copN++; return r; }
NAT(Obj*, N_UnityEngine_Object__Internal_CloneSingle_1, Obj* a) { double q = ahora(); Obj* r = man(copia(natNC(a), 0, false)); copT += ahora() - q; copN++; return r; }
NAT(Obj*, N_UnityEngine_Object__ToString_1, Obj* a) { Nat* n = nat(a); return il_cad((n ? u8(N_UnityEngine_Object__GetName_1(a)) : "null") + " (" + a->k->full + ")"); }
NAT(void, N_UnityEngine_Object__set_hideFlags_1, Obj* a, int32_t f) { natNC(a)->ocultar = f; } NAT(int32_t, N_UnityEngine_Object__get_hideFlags_0, Obj* a) { return natNC(a)->ocultar; }
NAT(void, N_UnityEngine_ScriptableObject__CreateScriptableObject_1, Obj* a) { if (PTR(a)) return; Guion* g = new Guion; g->cls = 114; g->k = a->k; g->ms = mensajes(a->k); g->m = a; g->despierto = true; nat_alta(g); PTR(a) = (intptr_t)g; }
// --- Component y GameObject
static GO* goDe(Obj* a) { Nat* n = natNC(a); return n->cls == 1 ? (GO*)n : ((Comp*)n)->go; }
static Comp* busca(GO* g, Klass* k) { for (Comp* c : g->c) if (il_esNat(c, k)) return c; return 0; }
NAT(void, N_UnityEngine_Component__GetComponentFastPath_2, Obj* a, Obj* t, intptr_t p) { Comp* c = busca(goDe(a), il_klass(t)); ((Obj**)p)[-1] = man(c); }
NAT(void, N_UnityEngine_GameObject__GetComponentFastPath_2, Obj* a, Obj* t, intptr_t p) { N_UnityEngine_Component__GetComponentFastPath_2(a, t, p); }
NAT(Obj*, N_UnityEngine_GameObject__GetComponent_1_Type, Obj* a, Obj* t) { return man(busca(goDe(a), il_klass(t))); }
NAT(Obj*, N_UnityEngine_Component__get_gameObject_0, Obj* a) { return man(goDe(a)); } NAT(Obj*, N_UnityEngine_Component__get_transform_0, Obj* a) { return man(goDe(a)->t); } NAT(Obj*, N_UnityEngine_GameObject__get_transform_0, Obj* a) { return man(goDe(a)->t); }
NAT(Obj*, N_UnityEngine_GameObject__GetComponentInParent_2, Obj* a, Obj* t, uint8_t inac) { Klass* k = il_klass(t); for (Trans* x = goDe(a)->t; x; x = x->padre) if (inac || x->go->enJer) if (Comp* c = busca(x->go, k)) return man(c); return 0; }
Obj* lista_pon(Obj* l, const std::vector<Obj*>& v) { LstE* e = (LstE*)l; if (!e->it || ((Arr*)e->it)->len < (int)v.size()) { Klass* ka = l->k->ga[0]->arr; e->it = il_newarr(ka ? ka : KObjArr, v.size() < 4 ? 4 : v.size()); } Obj** d = AD(e->it, Obj*); for (int i = v.size(); i < e->n && i < ((Arr*)e->it)->len; i++) d[i] = 0; for (size_t i = 0; i < v.size(); i++) d[i] = v[i]; e->n = v.size(); e->ver++; return l; }
static void junta(GO* g, Klass* k, bool rec, bool inac, std::vector<Comp*>& v) { if (rec && !inac && !g->enJer) return; for (Comp* c : g->c) if (il_esNat(c, k)) v.push_back(c); if (rec) for (Trans* h : g->t->h) junta(h->go, k, true, inac, v); }
NAT(Obj*, N_UnityEngine_GameObject__GetComponentsInternal_6, Obj* a, Obj* t, uint8_t, uint8_t rec, uint8_t inac, uint8_t rev, Obj* li)
{
    Klass* k = il_klass(t); std::vector<Comp*> v; GO* g = goDe(a); if (rev && rec) { for (Trans* x = g->t; x; x = x->padre) if (inac || x->go->enJer) for (Comp* c : x->go->c) if (il_esNat(c, k)) v.push_back(c); } else junta(g, k, rec, inac, v);
    if (li) { std::vector<Obj*> r; for (Comp* c : v) r.push_back(man(c)); return lista_pon(li, r); } Obj* m = il_newarr(k->arr ? k->arr : KObjArr, v.size()); for (size_t i = 0; i < v.size(); i++) { Obj* o = man(v[i]); AD(m, Obj*)[i] = o; } return m;
}
NAT(void, N_UnityEngine_Component__GetComponentsForListInternal_2, Obj* a, Obj* t, Obj* l) { N_UnityEngine_GameObject__GetComponentsInternal_6(a, t, 1, 0, 1, 0, l); }
static Trans* aRect(GO* g) { Trans* t = g->t; if (!t->rt) { t->rt = true; t->cls = 224; t->k = 0; if (t->m) { PTR(t->m) = 0; t->m = 0; } t->ap = { t->pos.x, t->pos.y }; } return t; }
static Comp* anade(GO* g, Klass* k)
{
    static std::unordered_map<Klass*, int> inv; if (inv.empty()) for (int c : { 224, 222, 223, 225, 212, 198, 95, 82, 81, 20, 120, 96, 23, 33, 61, 50, 320 }) inv[claseN(c)] = c; auto i = inv.find(k); Comp* c; if (i != inv.end() || !strcmp(k->full, "UnityEngine.Renderer")) { int n = i == inv.end() ? 23 : i->second; if (n == 224) return aRect(g); c = (Comp*)conM(n); } else { if (il_es(k, clase("UnityEngine.UI.Graphic"))) { if (!g->t->rt) aRect(g); if (!busca(g, claseN(222))) anade(g, claseN(222)); } c = guionNuevo(k); }
    c->go = g; c->hab = true; g->c.push_back(c); if (c->cls == 114 && !g->t->rt && (il_es(k, clase("UnityEngine.EventSystems.UIBehaviour")) && strstr(k->full, "UI."))) aRect(g); if (c->cls == 222 || c->cls == 223) aRect(g); if (g->enJer) { if (c->cls == 114) enciende((Guion*)c); else natActiva(c, true); } return c;
}
NAT(Obj*, N_UnityEngine_GameObject__Internal_AddComponentWithType_1, Obj* a, Obj* t) { Klass* k = il_klass(t); if (k->fl & KF_ABS && strcmp(k->full, "UnityEngine.Renderer")) return 0; return man(anade(goDe(a), k)); }
NAT(void, N_UnityEngine_GameObject__Internal_CreateGameObject_2, Obj* a, Obj* s) { GO* g = (GO*)conM(1); g->k = a->k; g->m = a; PTR(a) = (intptr_t)g; g->nom = s ? u8(s) : "New Game Object"; Trans* t = (Trans*)conM(4); t->go = g; g->t = t; g->c.push_back(t); g->escena = 1; g->enJer = true; }
NAT(void, N_UnityEngine_GameObject__SetActive_1, Obj* a, uint8_t v) { go_activa(N<GO>(a), v); }
NAT(uint8_t, N_UnityEngine_GameObject__get_activeInHierarchy_0, Obj* a) { return N<GO>(a)->enJer; } NAT(uint8_t, N_UnityEngine_GameObject__get_activeSelf_0, Obj* a) { return N<GO>(a)->act; }
NAT(int32_t, N_UnityEngine_GameObject__get_layer_0, Obj* a) { return N<GO>(a)->capa; } NAT(void, N_UnityEngine_GameObject__set_layer_1, Obj* a, int32_t l) { N<GO>(a)->capa = l; }
NAT(uint8_t, N_UnityEngine_GameObject__CompareTag_1, Obj* a, Obj* s) { return N<GO>(a)->etiq == etiq_id(u8(s)); } NAT(Obj*, N_UnityEngine_GameObject__get_tag_0, Obj* a) { return il_cad(etiq_nom(N<GO>(a)->etiq)); } NAT(void, N_UnityEngine_GameObject__set_tag_1, Obj* a, Obj* s) { N<GO>(a)->etiq = etiq_id(u8(s)); }
// --- Behaviour
static bool habB(Comp* c) { return c->hab; }
NAT(uint8_t, N_UnityEngine_Behaviour__get_enabled_0, Obj* a) { return habB(N<Comp>(a)); } NAT(uint8_t, N_UnityEngine_Behaviour__get_isActiveAndEnabled_0, Obj* a) { Comp* c = N<Comp>(a); return c->go && c->go->enJer && c->hab; }
NAT(void, N_UnityEngine_Behaviour__set_enabled_1, Obj* a, uint8_t v) { Comp* c = N<Comp>(a); if (c->hab == !!v) return; c->hab = v; if (!c->go || !c->go->enJer) return; if (c->cls == 114) { if (v) enciende((Guion*)c); else apaga((Guion*)c); } else c->activado(v); }
NAT(uint8_t, N_UnityEngine_MonoBehaviour__IsObjectMonoBehaviour_1, Obj* a) { Nat* n = nat(a); return n && n->cls == 114 && ((Guion*)n)->go; }
NAT(Obj*, N_UnityEngine_NoAllocHelpers__ExtractArrayFromList_1, Obj* l) { NC(l); return ((LstE*)l)->it; }
// --- Resources, etiquetas y capas
static std::vector<std::string> etqs, capas; static std::vector<std::pair<std::string, int>> ords; static std::unordered_multimap<std::string, std::pair<int, int64_t>> recs;
static void gestores()
{
    static bool ya; if (ya) return; ya = true; int a = pak_archivo("globalgamemanagers"); for (auto& e : archs[a].e) { if (e.cls == 78) { V v = pak_v(e); for (Lis l(v["tags"]); l; l.sigue()) etqs.push_back(l.v.s()); for (Lis l(v["layers"]); l; l.sigue()) capas.push_back(l.v.s()); for (Lis l(v["m_SortingLayers"]); l; l.sigue()) ords.push_back({ l.v["name"].s(), (int)l.v["uniqueID"].i() }); }
        if (e.cls == 147) { V v = pak_v(e); for (Lis l(v["m_Container"]); l; l.sigue()) { V p = l.v["second"]; int f; int64_t q; memcpy(&f, p.p, 4); memcpy(&q, p.p + 4, 8); if (q) recs.insert({ l.v["first"].s(), { f ? archs[a].ext[f - 1] : a, q } }); } } }
}
static const char* ETQ[] = { "Untagged", "Respawn", "Finish", "EditorOnly", "", "MainCamera", "Player", "GameController" };
int etiq_id(const std::string& s, bool) { gestores(); for (int i = 0; i < 8; i++) if (s == ETQ[i]) return i; for (size_t i = 0; i < etqs.size(); i++) if (etqs[i] == s) return 20000 + i; return -1; } const char* etiq_nom(int i) { gestores(); return i >= 0 && i < 8 ? ETQ[i] : i >= 20000 && i - 20000 < (int)etqs.size() ? etqs[i - 20000].c_str() : "Untagged"; }
int capa_id(const std::string& s) { gestores(); for (size_t i = 0; i < capas.size(); i++) if (capas[i] == s) return i; return -1; } NAT(int32_t, N_UnityEngine_LayerMask__NameToLayer_1, Obj* s) { return capa_id(u8(s)); }
int ord_valor(int id) { gestores(); for (size_t i = 0; i < ords.size(); i++) if (ords[i].second == id) return i; return 0; } int ord_id(const std::string& s) { gestores(); for (auto& x : ords) if (x.first == s) return x.second; return 0; }
NAT(int32_t, N_UnityEngine_SortingLayer__GetLayerValueFromID_1, int32_t i) { return ord_valor(i) - ord_valor(0); } NAT(int32_t, N_UnityEngine_SortingLayer__NameToID_1, Obj* s) { return ord_id(u8(s)); }
NAT(Obj*, N_UnityEngine_ResourcesAPIInternal__Load_2, Obj* s, Obj* t) { gestores(); std::string p = u8(s); for (char& c : p) if (c >= 'A' && c <= 'Z') c += 32; Klass* k = t ? il_klass(t) : 0; auto r = recs.equal_range(p); for (auto i = r.first; i != r.second; ++i) { Nat* n = obj_carga(i->second.first, i->second.second); obj_vacia_cola(); if (n && (!k || il_esNat(n, k))) return man(n); if (n && n->cls == 1 && k) if (Comp* c = busca((GO*)n, k)) return man(c); } registro("[motor] recurso ausente %s\n", p.c_str()); return 0; }
NAT(Obj*, N_UnityEngine_GameObject__FindGameObjectsWithTag_1, Obj* s) { int e = etiq_id(u8(s)); std::vector<Obj*> v; for (Nat* n : tabla) if (n && !n->muerto && n->cls == 1 && ((GO*)n)->etiq == e && ((GO*)n)->enJer) v.push_back(man(n)); Obj* r = il_newarr(clase("UnityEngine.GameObject")->arr ? clase("UnityEngine.GameObject")->arr : KObjArr, v.size()); for (size_t i = 0; i < v.size(); i++) AD(r, Obj*)[i] = v[i]; return r; }
static Comp* enHijos(GO* g, Klass* k, bool inac) { if (!inac && !g->enJer) return 0; if (Comp* c = busca(g, k)) return c; for (Trans* h : g->t->h) if (Comp* c = enHijos(h->go, k, inac)) return c; return 0; }
NAT(Obj*, N_UnityEngine_GameObject__GetComponentInChildren_2, Obj* a, Obj* t, uint8_t inac) { return man(enHijos(goDe(a), il_klass(t), inac)); }
NAT(void, N_UnityEngine_GameObject__set_isStatic_1, Obj*, uint8_t) {}
