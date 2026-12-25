// Nucleo: objetos, clases, matrices, excepciones y memoria del codigo traducido.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <math.h>
#include <setjmp.h>
#ifdef _WIN32
#include <malloc.h>
#else
#include <alloca.h>
#endif
struct Klass; struct Obj { Klass* k; uintptr_t gc; };
struct Arr : Obj { int32_t len; int32_t pad_; };
struct IfE { int id; void* fn; }; struct EnE { const char* n; int64_t v; }; struct RaizE { void* p; size_t n; }; struct IfC { Klass* k; void* fn; }; struct MsgE { const char* n; void* fn; int np; };
struct CampoS { const char* n; const char* t; Klass* k; Klass* ek; uint32_t off; };
enum { KF_VT = 1, KF_ENUM = 2, KF_ARR = 4, KF_IF = 8, KF_VAR = 16, KF_ABS = 32, KF_PRIM = 64, KF_UOBJ = 128, KF_OPEN = 256, KF_JCTOR = 512, KF_FLAGS = 1024 };
struct Klass {
    const char *ns, *n, *full; Klass *base, *el, *arr; uint32_t fl; int id, rank; uint32_t size, esize; void* const* vt; const IfE* ift; int nift; const uint16_t* sup; int nsup; const uint16_t* refs; int nrefs;
    Klass* const* ga; int nga; const EnE* en; int nen; const CampoS* cs; int ncs; const MsgE* ms; int nms; void (*cctor)(); void* ctor0; void* fin; Obj* tipo;
};
#define LIKELY(x) __builtin_expect(!!(x),1)
#define UNLIKELY(x) __builtin_expect(!!(x),0)
#define AD(a,t) ((t*)((char*)(a)+sizeof(Arr)))
#define MDO(r) (sizeof(Arr)+8*(((r)+1)/2))
[[noreturn]] void il_lanza(Obj*); [[noreturn]] void il_nre(); [[noreturn]] void il_ior(); [[noreturn]] void il_dbz(); [[noreturn]] void il_ice(Obj*, Klass*); void il_falta(const char*);
#define NC(p) do{ if(UNLIKELY(!(p))) il_nre(); }while(0)
#define AC(a,i) do{ if(UNLIKELY(!(a))) il_nre(); if(UNLIKELY((uintptr_t)(i)>=(uintptr_t)((Arr*)(a))->len)) il_ior(); }while(0)
#define CC(t) do{ if(UNLIKELY(!b_##t)) cc_##t(); }while(0)
#define UB(o,K) do{ if(UNLIKELY(!(o))) il_nre(); if(UNLIKELY((o)->k!=(K))) il_ub(o,K); }while(0)
#define LS(n) il_str[n]
#define IL_ALLOCA(n) ({ size_t z_=(n); void* y_=alloca(z_+8); memset(y_,0,z_); (intptr_t)y_; })
extern Obj* il_str[]; extern const int il_nstr; void il_textos(); extern Klass* const il_clases[]; extern const int il_nclases; extern const RaizE il_raices[];
extern Klass *const KObject, *const KString, *const KRtType, *const KNre, *const KIore, *const KIce, *const KDbz, *const KNie, *const KArg, *const KInt32, *const KUtf8, *const KDelArr, *const KObjArr, *const KStrArr, *const KByteArr, *const KCharArr;
Obj* il_new(Klass*); Obj* il_newarr(Klass*, intptr_t); Obj* il_newmd(Klass*, int, const int32_t*); Obj* il_newdel(Klass*, Obj*, intptr_t, bool abierto); void il_ub(Obj*, Klass*);
Obj* il_cadena(const uint16_t*, int); Obj* il_cadena_fija(const uint16_t*, int); Obj* il_cad(const char* utf8); const char* il_utf8(Obj*); Obj* il_tipo(Klass*);
bool il_es(Klass* k, Klass* a); bool il_enumlee(Klass*, Obj* s, bool sinCaja, int64_t* v); Obj* il_json(Klass*, Obj*); [[noreturn]] void il_error(Klass*, const char* msg);
void gc_inicia(void* basePila); void gc_recoge(); struct GcInfo { size_t vivo, reservado, tope; int veces; float ms; }; GcInfo gc_info(); void gc_raiz(void* p, size_t n);
static inline Obj* il_isinst(Obj* o, Klass* k) { return !o || o->k == k || il_es(o->k, k) ? o : 0; }
static inline Obj* il_cast(Obj* o, Klass* k) { if (LIKELY(!o || o->k == k || il_es(o->k, k))) return o; il_ice(o, k); }
void* il_ifbusca(Obj*, int);
static inline void* il_if(Obj* o, int id, IfC* c) { NC(o); if (LIKELY(c->k == o->k)) return c->fn; void* f = il_ifbusca(o, id); c->k = o->k; c->fn = f; return f; }
static inline void* const* il_vt(Obj* o) { NC(o); return o->k->vt; }
template<class V> static inline Obj* il_box(Klass* k, V v) { Obj* o = il_new(k); *(V*)(o + 1) = v; return o; }
template<class V> static inline V il_div(V a, V b) { if (UNLIKELY(b == 0)) il_dbz(); if (UNLIKELY((V)-1 < 0 && b == (V)-1)) return -a; return a / b; }
template<class V> static inline V il_rem(V a, V b) { if (UNLIKELY(b == 0)) il_dbz(); if (UNLIKELY((V)-1 < 0 && b == (V)-1)) return 0; return a % b; }
// Igual que x64: fuera de rango da el minimo
template<class V> static inline V il_f2i(double d) { if (sizeof(V) == 8) { if (d > -9223372036854775808.0 && d < 9223372036854775808.0) return (V)(int64_t)d; if ((V)-1 > 0 && d > 0 && d < 18446744073709551616.0) return (V)(uint64_t)d; return (V)INT64_MIN; } if (d > -2147483649.0 && d < 2147483648.0) return (V)(int32_t)d; if (sizeof(V) == 4 && (V)-1 > 0 && d >= 0 && d < 4294967296.0) return (V)(uint32_t)d; return (V)INT32_MIN; }
template<class V> static inline V il_f2i(float d) { if (sizeof(V) <= 4 && d > -2147483648.0f && d < 2147483648.0f) return (V)(int32_t)d; return il_f2i<V>((double)d); }
static inline float il_bf(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }
static inline double il_bd(uint64_t u) { double f; memcpy(&f, &u, 8); return f; }
// Excepciones con setjmp
struct Eh { Eh* prev; void* sp_; __attribute__((aligned(16))) jmp_buf b; }; extern Eh* eh_top; extern Obj* eh_ex;
#ifdef _WIN32
#define EHSET(e) __builtin_setjmp((void**)(e).b)
#define EHJMP(e) __builtin_longjmp((void**)(e).b,1)
#else
#define EHSET(e) setjmp((e).b)
#define EHJMP(e) longjmp((e).b,1)
#endif
template<class V> static inline V il_def() { V v; memset((void*)&v, 0, sizeof v); return v; }
#define ESC(L) __asm__ volatile("" : : "r"(&L) : "memory")
// Funciones del motor: el traductor busca NAT(tipo, N_nombre, parametros)
#define NAT(ret, nom, ...) ret nom(__VA_ARGS__)
