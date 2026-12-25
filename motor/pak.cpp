// Lee juego.pak: objetos de las escenas en crudo con el arbol de campos de cada clase.
#include "unity.h"
#include <stdlib.h>
#include <algorithm>
bool arch_lee(const std::string&, std::string&);
static std::string dat; static std::vector<const char*> cads; static std::vector<std::string> cadS; static std::unordered_map<int, const Nodo*> esq; static std::unordered_map<std::string, int> ordenes; static const uint8_t* cuerpo; std::vector<Arch> archs;
const char* pak_cad(int i) { return cads[i]; } int pak_orden(const char* k) { auto i = ordenes.find(k); return i == ordenes.end() ? 0 : i->second; } int pak_archivo(const char* n) { for (size_t i = 0; i < archs.size(); i++) if (!strcmp(archs[i].nom, n)) return i; return -1; }
bool pak_abre(const std::string& r)
{
    if (!arch_lee(r, dat) || dat.size() < 16 || memcmp(dat.data(), "APK1", 4)) return false; Lec l((const uint8_t*)dat.data() + 4); int n = l.i4(); cadS.resize(n); for (auto& s : cadS) s = l.s(); for (auto& s : cadS) cads.push_back(s.c_str());
    n = l.i4(); for (int i = 0; i < n; i++) { int c = l.i4(), q = l.i4(); Nodo* v = (Nodo*)malloc(q * sizeof(Nodo)); memcpy(v, l.p, q * sizeof(Nodo)); l.p += q * sizeof(Nodo); esq[c] = v; }
    n = l.i4(); for (int i = 0; i < n; i++) { int c = l.i4(); ordenes[cads[c]] = l.i4(); }
    n = l.i4(); archs.resize(n); for (auto& a : archs) { a.nom = cads[l.i4()]; a.ext.resize(l.i4()); for (int& x : a.ext) x = l.i4(); a.e.resize(l.i4()); for (auto& e : a.e) { e.pid = l.i4(); e.cls = l.i4(); e.off = l.l<uint32_t>(); e.len = l.l<uint32_t>(); e.k = l.i4(); e.n = 0; } }
    uint32_t t = l.l<uint32_t>(); size_t o = ((const char*)l.p - dat.data() + 15) & ~(size_t)15; if (o + t > dat.size()) return false; cuerpo = (const uint8_t*)dat.data() + o; return true;
}
const uint8_t* pak_datos(const Ent& e) { return cuerpo + e.off; }
V pak_v(const Ent& e) { auto i = esq.find(e.cls); return i == esq.end() ? V{} : V{ i->second, cuerpo + e.off }; }
static inline const uint8_t* al4(const uint8_t* p) { return cuerpo + (((p - cuerpo) + 3) & ~(ptrdiff_t)3); }
static const uint8_t* salta(const Nodo* n, const uint8_t* p)
{
    switch (n->k) {
    case 3: p += n->sz; break; case 2: case 4: { int32_t c; memcpy(&c, p, 4); p += 4 + c; return al4(p); }
    case 1: { int32_t c; memcpy(&c, p, 4); p += 4; const Nodo* e = n + 1; if (e->fijo >= 0 && (!(e->fijo & 3) || e->k == 3)) p += (ptrdiff_t)c * e->fijo; else for (int i = 0; i < c; i++) p = salta(e, p); break; }
    default: if (n->fijo >= 0 && !((p - cuerpo) & 3)) return p + n->fijo; { const Nodo* h = n + 1; int t = n->fin; extern const Nodo* pak_base(const Nodo*); const Nodo* b = pak_base(n); while (h - b < t) { p = salta(h, p); h = b + h->fin; } } break; }
    return n->al ? al4(p) : p;
}
// Los indices "fin" son absolutos dentro del esquema: se busca su principio
const Nodo* pak_base(const Nodo* n) { static const Nodo* ult; static int tam; if (ult && n >= ult && n < ult + tam) return ult; for (auto& x : esq) if (n >= x.second && n < x.second + x.second->fin) { ult = x.second; tam = x.second->fin; return ult; } abort(); }
V V::operator[](const char* s) const { if (!n || n->k) return {}; const Nodo* b = pak_base(n); const uint8_t* q = p; for (const Nodo* h = n + 1; h - b < n->fin; h = b + h->fin) { if (!strcmp(cads[h->nom], s)) return { h, q }; q = salta(h, q); } static int nv; if (nv++ < 8) registro("[pak] sin campo %s en %s\n", s, cads[n->nom]); return {}; }
static V alista(V v) { while (v.n && v.n->k == 0) v = V{ v.n + 1, v.p }; return v; }
int V::cuenta() const { V a = alista(*this); if (!a.n || a.n->k != 1) return 0; int32_t c; memcpy(&c, a.p, 4); return c; }
V V::operator[](int i) const { V a = alista(*this); V e{ a.n + 1, a.p + 4 }; while (i--) e.p = salta(e.n, e.p); return e; }
V V::sig() const { return { n, salta(n, p) }; }
Lis::Lis(V l) { q = l.cuenta(); if (q) v = l[0]; } void Lis::sigue() { if (--q > 0) v = v.sig(); }
float V::f() const { if (!n) return 0; if (n->sz == 8) { double d; memcpy(&d, p, 8); return (float)d; } float r; memcpy(&r, p, 4); return r; }
int64_t V::i() const { if (!n) return 0; switch (n->sz) { case 1: return *(int8_t*)p; case 2: { int16_t v; memcpy(&v, p, 2); return v; } case 4: { int32_t v; memcpy(&v, p, 4); return v; } default: { int64_t v; memcpy(&v, p, 8); return v; } } }
std::string V::s() const { if (!n) return ""; int32_t c; memcpy(&c, p, 4); return std::string((const char*)p + 4, c); }
V2 V::v2() const { V2 r; if (n) memcpy(&r, p, 8); return r; } V3 V::v3() const { V3 r; if (n) memcpy(&r, p, 12); return r; } V4 V::v4() const { V4 r; if (n) memcpy(&r, p, 16); return r; } Q4 V::q() const { Q4 r; if (n) memcpy(&r, p, 16); return r; } Col V::c() const { Col r; if (n) memcpy(&r, p, 16); return r; }
