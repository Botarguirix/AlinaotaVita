// Posiciones, giros, tamaños de la interfaz y matematicas de Unity.
#include "decl.h"
#include "unity.h"
#include <algorithm>
static const float RAD = 0.017453292519943295f;
Mx mx_trs(V3 p, Q4 q, V3 s) { return { gira(q, { 1,0,0 }) * s.x, gira(q, { 0,1,0 }) * s.y, gira(q, { 0,0,1 }) * s.z, p }; }
Mx mx_inv(const Mx& m) { V3 a = cruz(m.y, m.z), b = cruz(m.z, m.x), c = cruz(m.x, m.y); float d = dot(m.x, a); float i = d != 0 ? 1 / d : 0; Mx r; r.x = { a.x * i, b.x * i, c.x * i }; r.y = { a.y * i, b.y * i, c.y * i }; r.z = { a.z * i, b.z * i, c.z * i }; r.t = r.dir(m.t) * -1; return r; }
Q4 q_euler(V3 e) { float x = e.x / 2, y = e.y / 2, z = e.z / 2; Q4 a{ sinf(x),0,0,cosf(x) }, b{ 0,sinf(y),0,cosf(y) }, c{ 0,0,sinf(z),cosf(z) }; return b * a * c; }
V3 q_aeuler(Q4 q)
{
    float n = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w); if (n < 1e-9f) return {}; q = { q.x / n, q.y / n, q.z / n, q.w / n }; float s = 2 * (q.w * q.x - q.y * q.z); V3 r;
    if (s > .999999f) { r = { (float)M_PI / 2, 2 * atan2f(q.y, q.x), 0 }; } else if (s < -.999999f) { r = { -(float)M_PI / 2, -2 * atan2f(q.y, q.x), 0 }; } else { r.x = asinf(s); r.y = atan2f(2 * (q.w * q.y + q.x * q.z), 1 - 2 * (q.x * q.x + q.y * q.y)); r.z = atan2f(2 * (q.w * q.z + q.x * q.y), 1 - 2 * (q.x * q.x + q.z * q.z)); }
    float D = 2 * (float)M_PI; for (float* f : { &r.x, &r.y, &r.z }) { if (*f < -1e-6f) *f += D; if (*f < 0) *f = 0; } return r;
}
static Q4 norma(Q4 q) { float n = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w); return n < 1e-9f ? Q4{} : Q4{ q.x / n, q.y / n, q.z / n, q.w / n }; }
static Q4 mira(V3 f, V3 u) { float n = sqrtf(dot(f, f)); if (n < 1e-6f) return {}; f = f * (1 / n); V3 r = cruz(u, f); n = sqrtf(dot(r, r)); if (n < 1e-6f) { r = cruz({ 0,0,1 }, f); n = sqrtf(dot(r, r)); if (n < 1e-6f) r = { 1,0,0 }, n = 1; } r = r * (1 / n); u = cruz(f, r); float t = r.x + u.y + f.z; Q4 q; if (t > 0) { float s = sqrtf(t + 1) * 2; q = { (u.z - f.y) / s, (f.x - r.z) / s, (r.y - u.x) / s, s / 4 }; } else if (r.x > u.y && r.x > f.z) { float s = sqrtf(1 + r.x - u.y - f.z) * 2; q = { s / 4, (u.x + r.y) / s, (f.x + r.z) / s, (u.z - f.y) / s }; } else if (u.y > f.z) { float s = sqrtf(1 + u.y - r.x - f.z) * 2; q = { (u.x + r.y) / s, s / 4, (f.y + u.z) / s, (f.x - r.z) / s }; } else { float s = sqrtf(1 + f.z - r.x - u.y) * 2; q = { (f.x + r.z) / s, (f.y + u.z) / s, s / 4, (r.y - u.x) / s }; } return norma(q); }
#define P3(p) (*(V3*)(p))
#define P2(p) (*(V2*)(p))
#define PQ(p) (*(Q4*)(p))
NAT(void, N_UnityEngine_Quaternion__AngleAxis_Injected_3, float a, intptr_t e, intptr_t r) { V3 v = P3(e); float n = sqrtf(dot(v, v)); if (n < 1e-6f) { PQ(r) = {}; return; } float s = sinf(a * RAD / 2) / n; PQ(r) = { v.x * s, v.y * s, v.z * s, cosf(a * RAD / 2) }; }
NAT(void, N_UnityEngine_Quaternion__Internal_FromEulerRad_Injected_2, intptr_t e, intptr_t r) { PQ(r) = q_euler(P3(e)); }
NAT(void, N_UnityEngine_Quaternion__Internal_ToEulerRad_Injected_2, intptr_t q, intptr_t r) { P3(r) = q_aeuler(PQ(q)); }
NAT(void, N_UnityEngine_Quaternion__Inverse_Injected_2, intptr_t q, intptr_t r) { PQ(r) = inv(PQ(q)); }
NAT(void, N_UnityEngine_Quaternion__LookRotation_Injected_3, intptr_t f, intptr_t u, intptr_t r) { PQ(r) = mira(P3(f), P3(u)); }
static void aM4(const Mx& m, intptr_t r) { float* f = (float*)r; f[0] = m.x.x; f[1] = m.x.y; f[2] = m.x.z; f[3] = 0; f[4] = m.y.x; f[5] = m.y.y; f[6] = m.y.z; f[7] = 0; f[8] = m.z.x; f[9] = m.z.y; f[10] = m.z.z; f[11] = 0; f[12] = m.t.x; f[13] = m.t.y; f[14] = m.t.z; f[15] = 1; }
static float largo(V3 v) { return sqrtf(dot(v, v)); }
NAT(void, N_UnityEngine_Matrix4x4__GetLossyScale_Injected_2, intptr_t m, intptr_t r) { float* f = (float*)m; V3 x{ f[0],f[1],f[2] }, y{ f[4],f[5],f[6] }, z{ f[8],f[9],f[10] }; V3 s{ largo(x), largo(y), largo(z) }; if (dot(cruz(x, y), z) < 0) s.x = -s.x; P3(r) = s; }
NAT(void, N_UnityEngine_Matrix4x4__TRS_Injected_4, intptr_t p, intptr_t q, intptr_t s, intptr_t r) { aM4(mx_trs(P3(p), PQ(q), P3(s)), r); }
NAT(uint8_t, N_UnityEngine_Mathf__IsPowerOfTwo_1, int32_t v) { return !(v & (v - 1)); }
NAT(int32_t, N_UnityEngine_Mathf__NextPowerOfTwo_1, int32_t v) { uint32_t n = v - 1; n |= n >> 1; n |= n >> 2; n |= n >> 4; n |= n >> 8; n |= n >> 16; return n + 1; }
// --- Transform
const Mx& Trans::mundo() { if (sucio) { Mx l = mx_trs(pos, rot, esc); w = padre ? padre->mundo() * l : l; sucio = false; ver++; } return w; }
void Trans::ensucia() { if (sucio) return; sucio = true; for (Trans* x : h) x->ensucia(); }
Q4 Trans::rotM() { Q4 r = rot; for (Trans* p = padre; p; p = p->padre) r = p->rot * r; return r; }
static V2 ancla(Trans* t) { if (!t->rt) return {}; V2 pt{}, pp{ .5f,.5f }; if (t->padre && t->padre->rt) { pt = t->padre->tam; pp = t->padre->piv; } return { (t->amin.x + (t->amax.x - t->amin.x) * t->piv.x - pp.x) * pt.x, (t->amin.y + (t->amax.y - t->amin.y) * t->piv.y - pp.y) * pt.y }; }
void rt_recalcula(Trans* t)
{
    if (!t->rt) { for (size_t i = 0; i < t->h.size(); i++) rt_recalcula(t->h[i]); return; }
    V2 pt{}; if (t->padre && t->padre->rt) pt = t->padre->tam; V2 n{ (t->amax.x - t->amin.x) * pt.x + t->sd.x, (t->amax.y - t->amin.y) * pt.y + t->sd.y }; bool cam = n.x != t->tam.x || n.y != t->tam.y; t->tam = n; V2 a = ancla(t); float x = a.x + t->ap.x, y = a.y + t->ap.y; if (x != t->pos.x || y != t->pos.y) { t->pos.x = x; t->pos.y = y; t->ensucia(); } if (!cam && !t->movido) return; t->movido = false;
    for (size_t i = 0; i < t->h.size(); i++) rt_recalcula(t->h[i]); if (cam && t->go && t->go->enJer) msj_go(t->go, M_RectDim);
}
void t_ponLocal(Trans* t, V3 p) { if (t->rt) { V2 a = ancla(t); t->ap = { p.x - a.x, p.y - a.y }; } if (p.x == t->pos.x && p.y == t->pos.y && p.z == t->pos.z) return; t->pos = p; t->ensucia(); }
void t_ponPos(Trans* t, V3 p) { t_ponLocal(t, t->padre ? mx_inv(t->padre->mundo()).pt(p) : p); }
bool padreDe(Trans* a, Trans* b) { for (; b; b = b->padre) if (a == b) return true; return false; }
void t_padre(Trans* t, Trans* p, bool mundo)
{
    if (t->padre == p) return; if (p && padreDe(t, p)) return; Mx w; Q4 r; if (mundo) { w = t->mundo(); r = t->rotM(); } msj_arbol(t->go, M_AntesPadre); Trans* v = t->padre; bool jer = t->go->enJer; if (v) { v->h.erase(std::find(v->h.begin(), v->h.end(), t)); }
    t->padre = p; if (p) { p->h.push_back(t); if (t->go->escena == 0 && p->go->escena) t->go->escena = 1; }
    t->sucio = false; t->ensucia(); if (mundo) { Mx pi = p ? mx_inv(p->mundo()) : Mx{}; Mx l = pi * w; t->rot = p ? norma(inv(p->rotM()) * r) : r; Q4 q = inv(t->rot); t->esc = { gira(q, l.x).x, gira(q, l.y).y, gira(q, l.z).z }; t_ponLocal(t, l.t); if (t->rt) { V2 a = ancla(t); t->ap = { l.t.x - a.x, l.t.y - a.y }; } }
    if (t->rt) { t->movido = true; rt_recalcula(t); } lienzos_sucio(); bool act = t->go->act && (p ? p->go->enJer : t->go->escena != 0); if (act != jer) { bool a = t->go->act; if (a) { t->go->act = !act; extern void go_fuerza(GO*, bool); go_fuerza(t->go, act); t->go->act = a; } }
    msj_arbol(t->go, M_Padre); if (v && v->go->enJer) msj_go(v->go, M_Hijos); if (p && p->go->enJer) msj_go(p->go, M_Hijos);
}
#define T(o) N<Trans>(o)
NAT(Obj*, N_UnityEngine_Transform__GetChild_1, Obj* a, int32_t i) { Trans* t = T(a); if ((size_t)i >= t->h.size()) il_error(KArg, "Transform child out of bounds"); return man(t->h[i]); }
NAT(Obj*, N_UnityEngine_Transform__GetParent_0, Obj* a) { return man(T(a)->padre); } NAT(int32_t, N_UnityEngine_Transform__get_childCount_0, Obj* a) { return T(a)->h.size(); }
NAT(void, N_UnityEngine_Transform__InverseTransformPoint_Injected_2, Obj* a, intptr_t p, intptr_t r) { P3(r) = mx_inv(T(a)->mundo()).pt(P3(p)); } NAT(void, N_UnityEngine_Transform__TransformPoint_Injected_2, Obj* a, intptr_t p, intptr_t r) { P3(r) = T(a)->mundo().pt(P3(p)); }
static void indice(Trans* t, int i) { if (!t->padre) return; auto& v = t->padre->h; auto it = std::find(v.begin(), v.end(), t); int n = v.size(); if (i >= n) i = n - 1; if (i < 0) i = 0; if (it - v.begin() == i) return; v.erase(it); v.insert(v.begin() + i, t); lienzos_sucio(); if (t->padre->go->enJer) msj_go(t->padre->go, M_Hijos); }
NAT(void, N_UnityEngine_Transform__SetAsFirstSibling_0, Obj* a) { indice(T(a), 0); } NAT(void, N_UnityEngine_Transform__SetAsLastSibling_0, Obj* a) { indice(T(a), 1 << 30); } NAT(void, N_UnityEngine_Transform__SetSiblingIndex_1, Obj* a, int32_t i) { indice(T(a), i); }
NAT(void, N_UnityEngine_Transform__SetParent_2, Obj* a, Obj* p, uint8_t w) { t_padre(T(a), (Trans*)nat(p), w); }
NAT(void, N_UnityEngine_Transform__get_localPosition_Injected_1, Obj* a, intptr_t r) { P3(r) = T(a)->pos; } NAT(void, N_UnityEngine_Transform__get_localRotation_Injected_1, Obj* a, intptr_t r) { PQ(r) = T(a)->rot; } NAT(void, N_UnityEngine_Transform__get_localScale_Injected_1, Obj* a, intptr_t r) { P3(r) = T(a)->esc; }
NAT(void, N_UnityEngine_Transform__get_localToWorldMatrix_Injected_1, Obj* a, intptr_t r) { aM4(T(a)->mundo(), r); } NAT(void, N_UnityEngine_Transform__get_worldToLocalMatrix_Injected_1, Obj* a, intptr_t r) { aM4(mx_inv(T(a)->mundo()), r); }
NAT(void, N_UnityEngine_Transform__get_lossyScale_Injected_1, Obj* a, intptr_t r) { Trans* t = T(a); Mx w = t->mundo(); Q4 q = inv(t->rotM()); P3(r) = { gira(q, w.x).x, gira(q, w.y).y, gira(q, w.z).z }; }
NAT(void, N_UnityEngine_Transform__get_position_Injected_1, Obj* a, intptr_t r) { P3(r) = T(a)->mundo().t; } NAT(void, N_UnityEngine_Transform__get_rotation_Injected_1, Obj* a, intptr_t r) { PQ(r) = T(a)->rotM(); }
NAT(void, N_UnityEngine_Transform__set_localPosition_Injected_1, Obj* a, intptr_t p) { t_ponLocal(T(a), P3(p)); } NAT(void, N_UnityEngine_Transform__set_position_Injected_1, Obj* a, intptr_t p) { t_ponPos(T(a), P3(p)); }
NAT(void, N_UnityEngine_Transform__set_localRotation_Injected_1, Obj* a, intptr_t p) { Trans* t = T(a); t->rot = norma(PQ(p)); t->ensucia(); } NAT(void, N_UnityEngine_Transform__set_rotation_Injected_1, Obj* a, intptr_t p) { Trans* t = T(a); t->rot = t->padre ? norma(inv(t->padre->rotM()) * PQ(p)) : norma(PQ(p)); t->ensucia(); }
NAT(void, N_UnityEngine_Transform__set_localScale_Injected_1, Obj* a, intptr_t p) { Trans* t = T(a); V3 e = P3(p); if (e.x == t->esc.x && e.y == t->esc.y && e.z == t->esc.z) return; t->esc = e; t->ensucia(); }
// --- RectTransform
NAT(void, N_UnityEngine_RectTransform__get_anchorMax_Injected_1, Obj* a, intptr_t r) { P2(r) = T(a)->amax; } NAT(void, N_UnityEngine_RectTransform__get_anchorMin_Injected_1, Obj* a, intptr_t r) { P2(r) = T(a)->amin; } NAT(void, N_UnityEngine_RectTransform__get_anchoredPosition_Injected_1, Obj* a, intptr_t r) { P2(r) = T(a)->ap; } NAT(void, N_UnityEngine_RectTransform__get_pivot_Injected_1, Obj* a, intptr_t r) { P2(r) = T(a)->piv; } NAT(void, N_UnityEngine_RectTransform__get_sizeDelta_Injected_1, Obj* a, intptr_t r) { P2(r) = T(a)->sd; }
NAT(void, N_UnityEngine_RectTransform__get_rect_Injected_1, Obj* a, intptr_t r) { *(Rc*)r = T(a)->rect(); }
static void ponR(Trans* t, V2& c, V2 v, bool hijos) { if (c.x == v.x && c.y == v.y) return; c = v; if (hijos) t->movido = true; rt_recalcula(t); if (hijos && t->go->enJer) msj_go(t->go, M_RectDim); }
NAT(void, N_UnityEngine_RectTransform__set_anchorMax_Injected_1, Obj* a, intptr_t r) { Trans* t = T(a); ponR(t, t->amax, P2(r), false); } NAT(void, N_UnityEngine_RectTransform__set_anchorMin_Injected_1, Obj* a, intptr_t r) { Trans* t = T(a); ponR(t, t->amin, P2(r), false); } NAT(void, N_UnityEngine_RectTransform__set_anchoredPosition_Injected_1, Obj* a, intptr_t r) { Trans* t = T(a); ponR(t, t->ap, P2(r), false); } NAT(void, N_UnityEngine_RectTransform__set_pivot_Injected_1, Obj* a, intptr_t r) { Trans* t = T(a); ponR(t, t->piv, P2(r), true); } NAT(void, N_UnityEngine_RectTransform__set_sizeDelta_Injected_1, Obj* a, intptr_t r) { Trans* t = T(a); ponR(t, t->sd, P2(r), false); }
