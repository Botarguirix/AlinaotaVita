// Animaciones por estados, clips de dibujos y pequeñas escenas de las arenas.
#include "decl.h"
#include "unity.h"
#include <algorithm>
static uint32_t crc(const std::string& s) { static uint32_t t[256]; if (!t[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; t[i] = c; } uint32_t c = ~0u; for (unsigned char x : s) c = t[(c ^ x) & 255] ^ (c >> 8); return ~c; }
void part_emision(SisPart*, bool); bool part_emite(SisPart*);
enum { A_NADA, A_POS, A_ESC, A_ROT, A_SPR, A_ALFA, A_ACT, A_IMG, A_EMI, A_APY };
struct Ranura { uint32_t ruta, attr; int tipo; int que; Trans* t; int tid; Nat* o; int oid; float def[4]; Nat* dn; float val[4]; Nat* vn; bool puesto, algo; int n; };
struct Capa { int maq, est = 0, sig = -1; float t = 0, ts = 0, dur = 0, tt = 0; float t0 = 0; int inter = 0; bool nuevo = true; };
struct Alma { std::vector<Contr::Par> par; std::vector<Capa> ca; std::vector<Ranura> r; std::unordered_map<Clip*, std::vector<int>> mapa; Contr* base; std::unordered_map<Clip*, Clip*> sus; };
Animador::~Animador() { delete al; } void Animador::activado(bool on) { if (!on && go && !go->enJer) { delete al; al = 0; } }
static int queEs(const Pista& p) { if (p.tipo == 4 || p.tipo == 224) { if (p.attr == 1) return A_POS; if (p.attr == 3) return A_ESC; if (p.attr == 4) return A_ROT; if (p.attr == 538195251u) return A_APY; } if (p.tipo == 212) return p.attr == 0 || p.pp ? A_SPR : p.attr == 304273561u ? A_ALFA : A_NADA; if (p.tipo == 1 && p.attr == 2086281974u) return A_ACT; if (p.tipo == 114 && p.pp) return A_IMG; if (p.tipo == 198) return A_EMI; return A_NADA; }
static bool vale(int id, Nat* p) { return p && (size_t)id < tabla.size() && tabla[id] == p && !p->muerto; }
static void leeDef(Ranura& r)
{
    r.n = 1; switch (r.que) { case A_POS: r.n = 3; memcpy(r.def, &r.t->pos, 12); break; case A_ESC: r.n = 3; memcpy(r.def, &r.t->esc, 12); break; case A_ROT: { r.n = 3; V3 e = q_aeuler(r.t->rot) * 57.2957795f; memcpy(r.def, &e, 12); break; } case A_APY: r.def[0] = r.t->ap.y; break; case A_SPR: r.dn = ((SprR*)r.o)->s; break; case A_ALFA: r.def[0] = ((SprR*)r.o)->c.a; break; case A_ACT: r.def[0] = r.t->go->act; break; case A_IMG: r.dn = nat(((T_UnityEngine_UI_Image*)((Guion*)r.o)->m)->f1_m_Sprite); break; case A_EMI: r.def[0] = part_emite((SisPart*)r.o); break; }
}
static void escribe(Ranura& r, const float* v, Nat* n)
{
    if (!vale(r.tid, r.t) || (r.o && !vale(r.oid, r.o))) return;
    switch (r.que) { case A_POS: t_ponLocal(r.t, { v[0], v[1], v[2] }); break; case A_ESC: if (r.t->esc.x != v[0] || r.t->esc.y != v[1] || r.t->esc.z != v[2]) { r.t->esc = { v[0], v[1], v[2] }; r.t->ensucia(); } break; case A_ROT: if (!r.puesto || memcmp(r.val, v, 12)) { r.t->rot = q_euler(V3{ v[0], v[1], v[2] } * .0174532925f); r.t->ensucia(); } break; case A_APY: if (r.t->ap.y != v[0]) { r.t->ap.y = v[0]; rt_recalcula(r.t); } break; case A_SPR: ((SprR*)r.o)->s = (Sprite*)n; break; case A_ALFA: ((SprR*)r.o)->c.a = v[0]; break; case A_ACT: go_activa(r.t->go, v[0] > .5f); break; case A_IMG: { Guion* g = (Guion*)r.o; Obj* s = man(n); if (((T_UnityEngine_UI_Image*)g->m)->f1_m_Sprite != s) { ((T_UnityEngine_UI_Image*)g->m)->f1_m_Sprite = s; msj(g, M_Anim); } break; } case A_EMI: part_emision((SisPart*)r.o, v[0] > .5f); break; }
    memcpy(r.val, v, sizeof r.val); r.puesto = true;
}
static void rutas(Trans* t, const std::string& p, std::unordered_map<uint32_t, Trans*>& m) { for (Trans* h : t->h) { std::string q = p.empty() ? h->go->nom : p + "/" + h->go->nom; m.insert({ crc(q), h }); rutas(h, q, m); } }
static void liga(Alma* a, Clip* c, std::unordered_map<uint32_t, Trans*>& m)
{
    if (!c || a->mapa.count(c)) return; auto& v = a->mapa[c]; for (auto& p : c->p) { int i = -1; for (size_t j = 0; j < a->r.size(); j++) if (a->r[j].ruta == p.ruta && a->r[j].attr == p.attr && a->r[j].tipo == p.tipo) i = j; if (i < 0) { Ranura r{}; r.ruta = p.ruta; r.attr = p.attr; r.tipo = p.tipo; r.que = queEs(p); auto t = m.find(p.ruta); if (t == m.end()) r.que = A_NADA; else { r.t = t->second; r.tid = r.t->id; GO* g = r.t->go; if (r.que == A_SPR || r.que == A_ALFA) r.o = comp(g, 212); if (r.que == A_EMI) r.o = comp(g, 198); if (r.que == A_IMG) for (Comp* x : g->c) if (x->cls == 114 && il_es(x->k, clase("UnityEngine.UI.Image"))) r.o = x; if ((r.que == A_SPR || r.que == A_ALFA || r.que == A_EMI || r.que == A_IMG) && !r.o) r.que = A_NADA; if (r.o) r.oid = r.o->id; } if (r.que) leeDef(r); i = a->r.size(); a->r.push_back(r); } v.push_back(i); }
}
static Alma* alma(Animador* x)
{
    if (x->al || !x->c) return x->al; obj_vacia_cola(); Contr* c = x->c->base ? x->c->base : x->c; Alma* a = x->al = new Alma; a->base = c; a->par = c->par; if (x->c->base) for (size_t i = 0; i + 1 < x->c->clips.size(); i += 2) if (x->c->clips[i + 1]) a->sus[x->c->clips[i]] = x->c->clips[i + 1]; for (auto& k : c->capa) { Capa q; q.maq = k.maq; if ((size_t)k.maq < c->maq.size()) q.est = c->maq[k.maq].def; a->ca.push_back(q); }
    std::unordered_map<uint32_t, Trans*> m; m[0] = x->go->t; rutas(x->go->t, "", m); for (Clip* k : c->clips) { auto s = a->sus.find(k); liga(a, s == a->sus.end() ? k : s->second, m); } return a;
}
static Clip* clipDe(Alma* a, int i) { if (i < 0 || (size_t)i >= a->base->clips.size()) return 0; Clip* c = a->base->clips[i]; auto s = a->sus.find(c); return s == a->sus.end() ? c : s->second; }
static float par(Alma* a, uint32_t id) { for (auto& p : a->par) if (p.id == id) return p.v; return 0; }
static void hijos(Alma* a, const Contr::Est& e, std::vector<std::pair<Clip*, float>>& v) { if (e.bh.empty()) { if (Clip* c = clipDe(a, e.clip)) v.push_back({ c, 1 }); return; } float x = par(a, e.bp); size_t n = e.bh.size(), i = 0; while (i < n && e.bh[i].first < x) i++; if (i == 0) v.push_back({ clipDe(a, e.bh[0].second), 1 }); else if (i == n) v.push_back({ clipDe(a, e.bh[n - 1].second), 1 }); else { float d = e.bh[i].first - e.bh[i - 1].first, f = d > 0 ? (x - e.bh[i - 1].first) / d : 1; v.push_back({ clipDe(a, e.bh[i - 1].second), 1 - f }); v.push_back({ clipDe(a, e.bh[i].second), f }); } for (size_t j = 0; j < v.size();) if (!v[j].first) v.erase(v.begin() + j); else j++; }
static float durEst(Alma* a, const Contr::Est& e) { std::vector<std::pair<Clip*, float>> v; hijos(a, e, v); float d = 0; for (auto& x : v) d += (x.first->t1 - x.first->t0) * x.second; return d > 1e-5f ? d : 1; }
static float velEst(Alma* a, const Contr::Est& e) { float v = e.vel; if (e.velP) v *= par(a, e.velP); return v; }
static void muestra(const Pista& p, float t, float* v) { for (int j = 0; j < p.n && j < 4; j++) { auto& k = p.k[j]; if (k.empty()) { v[j] = 0; continue; } size_t lo = 0, hi = k.size(); while (hi - lo > 1) { size_t m = (lo + hi) / 2; if (k[m].t <= t) lo = m; else hi = m; } auto& q = k[lo]; float d = t - q.t; v[j] = q.t < -1e8f ? q.d : ((q.a * d + q.b) * d + q.c) * d + q.d; } }
static Nat* muestraP(const Pista& p, float t) { Nat* o = p.kp.empty() ? 0 : p.kp[0].o; for (auto& k : p.kp) if (k.t <= t + 1e-5f) o = k.o; else break; return o; }
static float tiempo(Clip* c, float n) { float d = c->t1 - c->t0; if (c->bucle) n -= floorf(n); else n = n < 0 ? 0 : n > 1 ? 1 : n; return c->t0 + n * d; }
struct Acum { float v[4]; Nat* n; float w, wn; };
static void aplica(Alma* a, const Contr::Est& e, float tn, float peso, std::vector<Acum>& ac) { std::vector<std::pair<Clip*, float>> v; hijos(a, e, v); for (auto& x : v) { auto& idx = a->mapa[x.first]; float w = peso * x.second, t = tiempo(x.first, tn); if (w <= 0) continue; for (size_t i = 0; i < x.first->p.size(); i++) { auto& p = x.first->p[i]; auto& r = a->r[idx[i]]; if (!r.que) continue; Acum& q = ac[idx[i]]; if (p.pp) { if (w >= q.wn) { q.wn = w; q.n = muestraP(p, t); } } else { float f[4] = {}; muestra(p, t, f); for (int j = 0; j < 4; j++) q.v[j] += f[j] * w; } q.w += w; } } }
static bool cumple(Alma* a, const Contr::Tr& t, float n0, float n1) { if (t.haySal) { float s = t.sal, x0 = n0, x1 = n1; if (s < 1 && s >= 0) { float b = floorf(n0); x0 -= b; x1 -= b; if (x0 > s) s += 1; } if (!(x1 >= s)) return false; } if (t.c.empty()) return t.haySal; for (auto& c : t.c) { float v = par(a, c.ev); switch (c.modo) { case 1: if (!v) return false; break; case 2: if (v) return false; break; case 3: if (!(v > c.um)) return false; break; case 4: if (!(v < c.um)) return false; break; case 6: if (v != c.um) return false; break; case 7: if (v == c.um) return false; break; } } return true; }
static bool prueba(Alma* a, Capa& k, const Contr::Maq& m, const std::vector<Contr::Tr>& ts, bool any, float n0, float n1, float durA)
{
    for (auto& t : ts) { int d = t.d; if (d >= 30000) d = m.def; if (d < 0 || (size_t)d >= m.e.size()) continue; if (any && !t.yo && d == (k.sig >= 0 ? k.sig : k.est)) continue; if (!cumple(a, t, n0, n1)) continue; for (auto& c : t.c) for (auto& p : a->par) if (p.id == c.ev && p.t == 9) p.v = 0; k.sig = d; k.dur = t.fija ? t.dur : t.dur * durA; k.tt = 0; k.ts = t.des; k.inter = t.inter; return true; } return false;
}
static void eventos(Animador* x, Clip* c, float n0, float n1)
{
    if (c->ev.empty() || n1 <= n0) return; float d = c->t1 - c->t0; for (auto& e : c->ev) { float n = d > 0 ? (e.t - c->t0) / d : 0; bool si; if (c->bucle) si = floorf(n1 - n) != floorf(n0 - n); else si = n0 <= n && n < n1 && n0 < 1; if (!si) continue; for (Comp* o : std::vector<Comp*>(x->go->c)) if (o->cls == 114) { Guion* g = (Guion*)o; for (int i = 0; i < g->k->nms; i++) if (e.f == g->k->ms[i].n && (g->k->ms[i].np & 15) == 1) { Obj* s = e.obj ? man(e.obj) : 0; if (g->enab || g->despierto) Llama::f1(g->k->ms[i].fn, g->m, s); } } }
}
static void pasoA(Animador* x, float dt)
{
    Alma* a = alma(x); if (!a) return; static std::vector<Acum> ac; ac.assign(a->r.size(), Acum{}); bool wd = false; std::vector<Acum> fin(a->r.size(), Acum{}); int id = x->id;
    for (size_t ci = 0; ci < a->ca.size(); ci++)
    {
        Capa& k = a->ca[ci]; if ((size_t)k.maq >= a->base->maq.size()) continue; auto& m = a->base->maq[k.maq]; if (m.e.empty()) continue; float resto = dt; auto* e = &m.e[k.est]; float dA = durEst(a, *e), n0 = k.t; k.t += resto * velEst(a, *e) / dA;
        if (k.sig < 0) { if (!prueba(a, k, m, m.t, true, n0, k.t, dA)) prueba(a, k, m, e->t, false, n0, k.t, dA); }
        else { auto& s = m.e[k.sig]; float s0 = k.ts, dS = durEst(a, s); k.ts += resto * velEst(a, s) / dS; k.tt += resto; std::vector<std::pair<Clip*, float>> v; hijos(a, s, v); for (auto& q : v) { eventos(x, q.first, s0, k.ts); if (!vale(id, x) || x->al != a) return; } if (k.inter && k.tt < k.dur) { if (!prueba(a, k, m, m.t, true, n0, k.t, dA)) { if (k.inter & 1) prueba(a, k, m, e->t, false, n0, k.t, dA); } } }
        { std::vector<std::pair<Clip*, float>> v; hijos(a, *e, v); for (auto& q : v) { eventos(x, q.first, n0 == 0 ? -1e-6f : n0, k.t); if (!vale(id, x) || x->al != a) return; } }
        float w = 0; if (k.sig >= 0) { w = k.dur > 0 ? k.tt / k.dur : 1; if (w >= 1) { k.est = k.sig; k.sig = -1; k.t = k.ts; w = 0; e = &m.e[k.est]; } }
        wd |= e->wd; std::fill(ac.begin(), ac.end(), Acum{}); aplica(a, *e, k.t, 1 - w, ac); if (k.sig >= 0) aplica(a, m.e[k.sig], k.ts, w, ac);
        float peso = ci == 0 ? 1 : a->base->capa[ci].peso; if (peso <= 0) continue; for (size_t i = 0; i < ac.size(); i++) if (ac[i].w > 0) { auto& r = a->r[i]; auto& q = ac[i]; if (q.w < 1) for (int j = 0; j < 4; j++) q.v[j] += r.def[j] * (1 - q.w); if (fin[i].w == 0 || peso >= 1) fin[i] = q; else { for (int j = 0; j < 4; j++) fin[i].v[j] += (q.v[j] - fin[i].v[j]) * peso; if (peso >= .5f) fin[i].n = q.n; } fin[i].w = 1; }
    }
    for (size_t i = 0; i < fin.size(); i++) { auto& r = a->r[i]; if (!r.que) continue; if (fin[i].w > 0) { escribe(r, fin[i].v, fin[i].n); } else if (wd && r.puesto) { escribe(r, r.def, r.dn); r.puesto = false; } if (!vale(id, x) || x->al != a) return; }
}
void anim_paso(float dt, float udt) { std::vector<Animador*> v(animadores); std::vector<int> id; for (auto* a : v) id.push_back(a->id); for (size_t i = 0; i < v.size(); i++) if (vale(id[i], v[i]) && v[i]->hab && v[i]->go->enJer) pasoA(v[i], v[i]->modoT == 2 ? udt * reloj.esc / (reloj.esc ? reloj.esc : 1) : dt); }
#define AN(o) N<Animador>(o)
static Contr::Par* parN(Obj* o, Obj* s) { Animador* x = AN(o); if (!x->go->enJer) return 0; Alma* a = alma(x); if (!a) return 0; uint32_t h = crc(u8(s)); for (auto& p : a->par) if (p.id == h) return &p; return 0; }
NAT(float, N_UnityEngine_Animator__GetFloatString_1, Obj* a, Obj* s) { auto* p = parN(a, s); return p ? p->v : 0; } NAT(void, N_UnityEngine_Animator__ResetTriggerString_1, Obj* a, Obj* s) { if (auto* p = parN(a, s)) p->v = 0; } NAT(void, N_UnityEngine_Animator__SetFloatString_2, Obj* a, Obj* s, float v) { if (auto* p = parN(a, s)) p->v = v; } NAT(void, N_UnityEngine_Animator__SetIntegerString_2, Obj* a, Obj* s, int32_t v) { if (auto* p = parN(a, s)) p->v = v; } NAT(void, N_UnityEngine_Animator__SetTriggerString_1, Obj* a, Obj* s) { if (auto* p = parN(a, s)) p->v = 1; }
NAT(void, N_UnityEngine_Animator__Rebind_1, Obj* a, uint8_t w) { Animador* x = AN(a); if (!x->al) return; if (w) for (auto& r : x->al->r) if (r.que && r.puesto) escribe(r, r.def, r.dn); delete x->al; x->al = 0; } NAT(uint8_t, N_UnityEngine_Animator__get_hasBoundPlayables_0, Obj* a) { return AN(a)->c != 0; } NAT(Obj*, N_UnityEngine_Animator__get_runtimeAnimatorController_0, Obj* a) { return man(AN(a)->c); }
NAT(void, N_UnityEngine_Animator__set_runtimeAnimatorController_1, Obj* a, Obj* c) { Animador* x = AN(a); Contr* n = (Contr*)nat(c); if (x->c == n) return; x->c = n; if (x->al) { for (auto& r : x->al->r) if (r.que && r.puesto) escribe(r, r.def, r.dn); delete x->al; x->al = 0; } }
// --- escenas cortas (Timeline): pistas que encienden objetos o animan uno
struct Cine { std::vector<Ranura> r; struct P { Clip* c; std::vector<int> i; Nat* act; float a, b; }; std::vector<P> p; float dur = 0; };
Director::~Director() { delete ci; } void Director::activado(bool on) { if (on) { if (inicial == 1 && hab) { toca = true; t = 0; } } else toca = false; }
static Nat* ligado(Director* d, Nat* k) { for (auto& x : d->lig) if (x.first == k) return x.second; return 0; }
static Cine* monta(Director* d)
{
    if (d->ci) return d->ci; Cine* c = d->ci = new Cine; if (!d->asset || d->asset->cls != 114) return c; auto* ta = (T_UnityEngine_Timeline_TimelineAsset*)d->asset->m; struct LE : Obj { Obj* it; int32_t n; }; LE* l = (LE*)ta->f2_m_Tracks; if (!l) return c;
    for (int i = 0; i < l->n; i++) { Obj* o = AD(l->it, Obj*)[i]; Nat* tn = nat(o); if (!tn) continue; Nat* b = ligado(d, tn); if (!b || b->muerto) continue; GO* g = b->cls == 1 ? (GO*)b : ((Comp*)b)->go; if (!strcmp(o->k->n, "ActivationTrack")) { c->p.push_back({ 0, {}, g, 0, 3 }); if (c->dur < 3) c->dur = 3; } else if (!strcmp(o->k->n, "AnimationTrack")) { Clip* k = aT<Clip>(nat(((T_UnityEngine_Timeline_AnimationTrack*)o)->f16_m_InfiniteClip), 74); if (!k) continue; Alma a; std::unordered_map<uint32_t, Trans*> m; m[0] = g->t; rutas(g->t, "", m); liga(&a, k, m); Cine::P p{ k, {}, 0, 0, k->t1 }; for (int j : a.mapa[k]) { p.i.push_back(c->r.size()); c->r.push_back(a.r[j]); } c->p.push_back(p); if (c->dur < k->t1) c->dur = k->t1; } } return c;
}
void dir_paso(float dt) { std::vector<Director*> v(directores); for (Director* d : v) { if (!d->toca || !d->hab) continue; Cine* c = monta(d); d->t += dt; bool fin = false; if (d->t >= c->dur) { if (d->envol == 2 && c->dur > 0) d->t = fmod(d->t, c->dur); else { fin = d->envol == 0; d->t = c->dur; } } for (auto& p : c->p) { if (p.act) { if (!p.act->muerto) go_activa((GO*)p.act, d->t >= p.a && d->t < p.b); continue; } for (size_t i = 0; i < p.i.size(); i++) { auto& r = c->r[p.i[i]]; if (!r.que) continue; float f[4] = {}; auto& q = p.c->p[i]; if (q.pp) escribe(r, f, muestraP(q, d->t)); else { muestra(q, d->t, f); escribe(r, f, 0); } } } if (fin) d->toca = false; } }
#define DR(o) N<Director>(o)
NAT(void, N_UnityEngine_Playables_PlayableDirector__Stop_0, Obj* a) { Director* d = DR(a); if (d->ci) for (auto& r : d->ci->r) if (r.que && r.puesto) escribe(r, r.def, r.dn); d->toca = false; d->t = 0; }
NAT(void, N_UnityEngine_Playables_PlayableDirector__Play_0, Obj* a) { Director* d = DR(a); if (d->toca) return; if (d->ci && d->t >= d->ci->dur) d->t = 0; d->toca = true; dir_paso(0); }
