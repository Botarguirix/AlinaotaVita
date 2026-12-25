// Memoria del codigo traducido: marca y barrido, sin mover objetos; pila y registros se miran de forma prudente.
#include "motor.h"
#include <stdio.h>
#include <stdlib.h>
#include <chrono>
#ifdef __vita__
static constexpr size_t MONTON = 80u << 20;
#else
static constexpr size_t MONTON = 256u << 20;
#endif
static constexpr size_t PAG = 16384, NPAG = MONTON / PAG; static constexpr int NCL = 28; static const uint16_t TAM[NCL] = { 16,32,48,64,80,96,112,128,160,192,224,256,320,384,448,512,640,768,896,1024,1360,1632,2032,2720,3264,4080,5456,8176 };
enum : uint8_t { P_LIBRE, P_CHICA, P_GRANDE, P_RESTO };
struct Pag { uint8_t tipo, cl; uint16_t sinbarrer; uint32_t n; }; // n: grande = paginas; resto = distancia a la primera
struct Hueco { Klass* k; Hueco* sig; };
static char* M; static Pag pg[NPAG]; static Hueco* lib[NCL]; static uint8_t clDe[8176 / 16 + 1]; static size_t cursor[NCL]; static uint32_t npl[NCL]; static size_t busca = 0, altas = 0; static uintptr_t epoca = 1; static void* base_;
static size_t usado, desde, umbral = 12u << 20, pico; static int veces; static float ultimo;
struct Raiz { void* p; size_t n; }; static Raiz rz[64]; static int nrz; static Obj** pend; static size_t npend, cpend;
static Obj** finl; static size_t nfin, cfin; static Obj** colaF; static size_t nCola, cCola; static bool enFin;
static void mete(Obj**& v, size_t& n, size_t& c, Obj* o) { if (n == c) { c = c ? c * 2 : 1024; v = (Obj**)realloc(v, c * sizeof(Obj*)); if (!v) { registro("sin memoria (lista)\n"); abort(); } } v[n++] = o; }
void gc_raiz(void* p, size_t n) { if (nrz < 64) rz[nrz++] = { p, n }; }
void gc_inicia(void* b) { base_ = b; char* m = (char*)malloc(MONTON + PAG); if (!m) { registro("sin memoria (monton)\n"); abort(); } M = (char*)(((uintptr_t)m + PAG - 1) & ~(uintptr_t)(PAG - 1)); int c = 0; for (int i = 0; i <= 8176 / 16; i++) { while (TAM[c] < i * 16) c++; clDe[i] = c; } }
// --- barrido perezoso de una pagina pequeña
static void barre(size_t i)
{
    Pag& p = pg[i]; p.sinbarrer = 0; size_t t = TAM[p.cl]; char* b = M + i * PAG; int n = PAG / t, vivos = 0; Hueco* cab = lib[p.cl]; Hueco* ini = cab;
    for (int j = 0; j < n; j++) { Obj* o = (Obj*)(b + j * t); if (o->k && (o->gc & 3) == epoca) { vivos++; continue; } if (o->k) { usado -= t; o->k = 0; } ((Hueco*)o)->sig = cab; cab = (Hueco*)o; }
    if (!vivos) { p.tipo = P_LIBRE; npl[p.cl]--; if (i < busca) busca = i; lib[p.cl] = ini; } else lib[p.cl] = cab;
}
static size_t paginas(size_t n) { size_t r = 0; for (size_t i = n == 1 ? busca : 0; i < NPAG; i++) { if (pg[i].tipo == P_LIBRE) { if (++r == n) { if (n == 1) busca = i + 1; if (i + 1 > altas) altas = i + 1; return i + 1 - n; } } else r = 0; } return (size_t)-1; }
static bool rellena(int c)
{
    for (size_t& i = cursor[c]; i < altas; i++) if (pg[i].tipo == P_CHICA && pg[i].cl == c && pg[i].sinbarrer) { barre(i); if (lib[c]) return true; }
    size_t i = paginas(1); if (i == (size_t)-1) return false; pg[i] = { P_CHICA, (uint8_t)c, 0, 0 }; npl[c]++; size_t t = TAM[c]; char* b = M + i * PAG; for (int j = PAG / t - 1; j >= 0; j--) { Hueco* h = (Hueco*)(b + j * t); h->k = 0; h->sig = lib[c]; lib[c] = h; } return true;
}
static inline Obj* objetoDe(uintptr_t x)
{
    uintptr_t d = x - (uintptr_t)M; if (d >= MONTON) return 0; size_t i = d / PAG; Pag* p = &pg[i]; if (p->tipo == P_CHICA) { size_t t = TAM[p->cl], j = (d % PAG) / t; if (j >= PAG / t) return 0; Obj* o = (Obj*)(M + i * PAG + j * t); return o->k ? o : 0; }
    if (p->tipo == P_RESTO) i -= p->n; else if (p->tipo != P_GRANDE) return 0; Obj* o = (Obj*)(M + i * PAG); return o->k ? o : 0;
}
static inline void marca(Obj* o) { if (o && (o->gc & 3) != epoca) { uintptr_t d = (uintptr_t)o - (uintptr_t)M; if (d >= MONTON) return; o->gc = (o->gc & ~(uintptr_t)3) | epoca; mete(pend, npend, cpend, o); } }
static void zona(void* a, void* b) { uintptr_t* p = (uintptr_t*)(((uintptr_t)a + sizeof(void*) - 1) & ~(uintptr_t)(sizeof(void*) - 1)); for (; p + 1 <= (uintptr_t*)b; p++) if (Obj* o = objetoDe(*p)) marca(o); }
static void sigue()
{
    while (npend) { Obj* o = pend[--npend]; Klass* k = o->k;
        if (k->fl & KF_ARR) { Arr* a = (Arr*)o; Klass* e = k->el; char* d = (char*)a + (k->rank > 1 ? MDO(k->rank) : sizeof(Arr)); if (!e) continue; if (!(e->fl & KF_VT)) { Obj** p = (Obj**)d; for (int i = 0; i < a->len; i++) marca(p[i]); } else if (e->nrefs) for (int i = 0; i < a->len; i++, d += e->esize) for (int j = 0; j < e->nrefs; j++) marca(*(Obj**)(d + e->refs[j])); continue; }
        char* d = (char*)o + (k->fl & KF_VT ? sizeof(Obj) : 0); for (int j = 0; j < k->nrefs; j++) marca(*(Obj**)(d + k->refs[j])); }
}
void (*gc_gancho)(); void gc_marca(Obj* o) { marca(o); }
__attribute__((noinline)) static void pila() { jmp_buf r; setjmp(r); __asm__ volatile("" : : "r"(&r) : "memory"); zona(&r, base_); }
void gc_recoge()
{
    auto t0 = std::chrono::steady_clock::now(); for (size_t i = 0; i < altas; i++) if (pg[i].tipo == P_CHICA && pg[i].sinbarrer) barre(i);
    epoca = epoca == 1 ? 2 : 1; for (const RaizE* r = il_raices; r->p; r++) zona(r->p, (char*)r->p + r->n); for (int i = 0; i < il_nstr; i++) marca(il_str[i]); for (int i = 0; i < il_nclases; i++) marca(il_clases[i]->tipo); for (int i = 0; i < nrz; i++) zona(rz[i].p, (char*)rz[i].p + rz[i].n);
    if (gc_gancho) gc_gancho(); marca(eh_ex); for (size_t i = 0; i < nCola; i++) marca(colaF[i]); pila(); sigue();
    size_t w = 0; for (size_t i = 0; i < nfin; i++) { if ((finl[i]->gc & 3) == epoca) finl[w++] = finl[i]; else { mete(colaF, nCola, cCola, finl[i]); } } nfin = w; for (size_t i = 0; i < nCola; i++) marca(colaF[i]); sigue();
    for (size_t i = 0; i < altas; i++) { Pag& p = pg[i]; if (p.tipo == P_CHICA) p.sinbarrer = 1; else if (p.tipo == P_GRANDE) { Obj* o = (Obj*)(M + i * PAG); size_t n = p.n; if ((o->gc & 3) != epoca) { usado -= n * PAG; o->k = 0; for (size_t j = 0; j < n; j++) pg[i + j] = {}; if (i < busca) busca = i; } i += n - 1; } }
    memset(lib, 0, sizeof lib); memset(cursor, 0, sizeof cursor); desde = 0; veces++; ultimo = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
    if (!enFin) { enFin = true; while (nCola) { Obj* o = colaF[--nCola]; ((void (*)(Obj*))o->k->fin)(o); } enFin = false; }
}
GcInfo gc_info() { return { usado, altas * PAG, pico, veces, ultimo }; }
static Obj* toma(Klass* k, size_t n)
{
    if (UNLIKELY(desde > umbral)) gc_recoge(); Obj* o; n = (n + 15) & ~(size_t)15; size_t t;
    if (LIKELY(n <= 8176)) { int c = clDe[n / 16]; t = TAM[c]; if (UNLIKELY(!lib[c]) && !rellena(c)) { gc_recoge(); if (!lib[c] && !rellena(c)) goto fallo; } Hueco* h = lib[c]; lib[c] = h->sig; o = (Obj*)h; memset((void*)o, 0, t); }
    else { size_t np = (n + PAG - 1) / PAG, i = paginas(np); if (i == (size_t)-1) { gc_recoge(); for (size_t j = 0; j < altas; j++) if (pg[j].tipo == P_CHICA && pg[j].sinbarrer) barre(j); i = paginas(np); if (i == (size_t)-1) goto fallo; } pg[i] = { P_GRANDE, 0, 0, (uint32_t)np }; for (size_t j = 1; j < np; j++) pg[i + j] = { P_RESTO, 0, 0, (uint32_t)j }; t = np * PAG; o = (Obj*)(M + i * PAG); memset((void*)o, 0, n); }
    usado += t; desde += t; if (usado > pico) pico = usado; o->k = k; o->gc = epoca; return o;
fallo: registro("MEMORIA LLENA: piden %u, en uso %u\n", (unsigned)n, (unsigned)usado); abort();
}
Obj* il_new(Klass* k) { Obj* o = toma(k, k->size); if (UNLIKELY(k->fin != 0)) mete(finl, nfin, cfin, o); return o; }
Obj* il_newarr(Klass* k, intptr_t n) { size_t es = k->el->fl & KF_VT ? k->el->esize : sizeof(Obj*); if (UNLIKELY(n < 0 || (size_t)n > MONTON / es)) il_error(KArg, "tamaño de lista no valido"); Arr* a = (Arr*)toma(k, sizeof(Arr) + n * es); a->len = (int32_t)n; return a; }
Obj* il_newmd(Klass* k, int r, const int32_t* d) { size_t es = k->el->fl & KF_VT ? k->el->esize : sizeof(Obj*); size_t n = 1; for (int i = 0; i < r; i++) { if (d[i] < 0) il_error(KArg, "tamaño de matriz no valido"); n *= d[i]; } Arr* a = (Arr*)toma(k, MDO(r) + n * es); a->len = (int32_t)n; memcpy(a + 1, d, r * 4); return a; }
Obj* gc_cadena(int n) { Obj* o = toma(KString, sizeof(Obj) + 4 + 2 * (n + 1)); *(int32_t*)(o + 1) = n; return o; }
