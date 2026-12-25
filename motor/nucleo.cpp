// Clases, excepciones, tipos y delegados.
#include "decl.h"
#include "motor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <set>
Eh* eh_top; Obj* eh_ex; void (*il_traza)(const char*);
[[noreturn]] void il_lanza(Obj* e) { if (!e) il_nre(); eh_ex = e; if (il_traza) il_traza(e->k->full); if (!eh_top) { std::string s = u8(((T_System_Exception*)e)->f2__message); registro("EXCEPCION SIN RECOGER %s: %s\n", e->k->full, s.c_str()); abort(); } Eh* h = eh_top; eh_top = h->prev; EHJMP(*h); }
[[noreturn]] void il_error(Klass* k, const char* m) { Obj* o = il_new(k); ((T_System_Exception*)o)->f2__message = il_cad(m); ((T_System_Exception*)o)->f11__HResult = -2146233088; il_lanza(o); }
[[noreturn]] void il_nre() { il_error(KNre, "Object reference not set to an instance of an object"); }
[[noreturn]] void il_ior() { il_error(KIore, "Index was outside the bounds of the array."); }
[[noreturn]] void il_dbz() { il_error(KDbz, "Attempted to divide by zero."); }
[[noreturn]] void il_ice(Obj* o, Klass* k) { char b[600]; snprintf(b, sizeof b, "Unable to cast object of type '%s' to type '%s'.", o->k->full, k->full); il_error(KIce, b); }
void il_falta(const char* n) { static std::set<std::string> v; if (v.insert(n).second) { registro("[falta] %s\n", n); } }
void il_ub(Obj* o, Klass* k) { Klass* a = o->k->fl & KF_ENUM ? o->k->el : o->k; Klass* b = k->fl & KF_ENUM ? k->el : k; if (a != b) il_ice(o, k); }
bool il_es(Klass* k, Klass* a) { if (!(a->fl & (KF_IF | KF_ARR))) for (Klass* b = k; b; b = b->base) if (b == a) return true; if (a == KObject) return true; int l = 0, h = k->nsup - 1; while (l <= h) { int m = (l + h) / 2; if (k->sup[m] == a->id) return true; if (k->sup[m] < a->id) l = m + 1; else h = m - 1; } return false; }
void* il_ifbusca(Obj* o, int id) { const IfE* t = o->k->ift; int l = 0, h = o->k->nift - 1; while (l <= h) { int m = (l + h) / 2; if (t[m].id == id) { if (!t[m].fn) break; return t[m].fn; } if (t[m].id < id) l = m + 1; else h = m - 1; } char b[400]; snprintf(b, sizeof b, "metodo de interfaz %d sin destino en %s", id, o->k->full); registro("[grave] %s\n", b); il_error(KNie, b); }
Obj* il_tipo(Klass* k) { if (!k->tipo) { k->tipo = il_new(KRtType); ((T_System_Type*)k->tipo)->f8__impl.f0_value = (intptr_t)k; } return k->tipo; }
Klass* il_klass(Obj* t) { NC(t); return (Klass*)((T_System_Type*)t)->f8__impl.f0_value; }
Obj* il_newdel(Klass* k, Obj* o, intptr_t f, bool ab) { Obj* d = il_new(k); auto* p = (T_System_Delegate*)d; p->f0_method_ptr = f; p->f2_m_target = o; p->f5_extra_arg = ab; return d; }
int64_t il_entero(Klass* e, const void* p) { if (e->fl & KF_ENUM) e = e->el; bool s = e->n[0] != 'U' && strcmp(e->n, "Byte") && strcmp(e->n, "Char") && strcmp(e->n, "Boolean"); switch (e->esize) { case 1: return s ? (int64_t)*(int8_t*)p : (int64_t)*(uint8_t*)p; case 2: return s ? (int64_t)*(int16_t*)p : (int64_t)*(uint16_t*)p; case 4: return s ? (int64_t)*(int32_t*)p : (int64_t)*(uint32_t*)p; default: return *(int64_t*)p; } }
void il_guarda(Klass* e, void* p, int64_t v) { switch (e->esize) { case 1: *(int8_t*)p = v; break; case 2: *(int16_t*)p = v; break; case 4: *(int32_t*)p = v; break; default: *(int64_t*)p = v; } }
// --- delegados
#define MC(d) ((T_System_MulticastDelegate*)(d))
static int cuantos(Obj* d) { return MC(d)->f0_delegates ? ((Arr*)MC(d)->f0_delegates)->len : 1; }
static Obj* uno(Obj* d, int i) { return MC(d)->f0_delegates ? AD(MC(d)->f0_delegates, Obj*)[i] : d; }
static bool igual1(Obj* a, Obj* b) { return a == b || (a->k == b->k && MC(a)->f0_method_ptr == MC(b)->f0_method_ptr && MC(a)->f2_m_target == MC(b)->f2_m_target); }
static bool igualD(Obj* a, Obj* b) { if (!a || !b || a->k != b->k) return a == b; int n = cuantos(a); if (n != cuantos(b)) return false; for (int i = 0; i < n; i++) if (!igual1(uno(a, i), uno(b, i))) return false; return true; }
static Obj* lista(Obj* mod, int n) { Obj* a = il_newarr(KDelArr, n); Obj* r = il_new(mod->k); MC(r)->f0_delegates = a; return r; }
NAT(Obj*, N_System_Delegate__Combine_2, Obj* a, Obj* b) { if (!a) return b; if (!b) return a; if (a->k != b->k) il_error(KArg, "Incompatible Delegate Types."); int n = cuantos(a), m = cuantos(b); Obj* r = lista(a, n + m); Obj** d = AD(MC(r)->f0_delegates, Obj*); for (int i = 0; i < n; i++) d[i] = uno(a, i); for (int i = 0; i < m; i++) d[n + i] = uno(b, i); return r; }
NAT(Obj*, N_System_Delegate__Remove_2, Obj* a, Obj* b) { if (!a || !b) return a; int n = cuantos(a), m = cuantos(b); for (int i = n - m; i >= 0; i--) { int j = 0; while (j < m && igual1(uno(a, i + j), uno(b, j))) j++; if (j < m) continue; if (n == m) return 0; if (n - m == 1) return uno(a, i == 0 ? n - 1 : 0); Obj* r = lista(a, n - m); Obj** d = AD(MC(r)->f0_delegates, Obj*); int w = 0; for (int q = 0; q < n; q++) if (q < i || q >= i + m) d[w++] = uno(a, q); return r; } return a; }
NAT(Obj*, N_System_Delegate__get_Target_0, Obj* a) { NC(a); Obj* u = uno(a, cuantos(a) - 1); return MC(u)->f2_m_target; }
NAT(uint8_t, N_System_MulticastDelegate__Equals_1, Obj* a, Obj* b) { NC(a); return b && igualD(a, b); }
NAT(int32_t, N_System_MulticastDelegate__GetHashCode_0, Obj* a) { NC(a); Obj* u = uno(a, cuantos(a) - 1); return (int32_t)(((uintptr_t)MC(u)->f0_method_ptr >> 2) * 31 + ((uintptr_t)MC(u)->f2_m_target >> 4)); }
// --- Object, ValueType, Enum
NAT(Obj*, N_System_Object__GetType_0, Obj* a) { NC(a); return il_tipo(a->k); }
NAT(int32_t, N_System_Object__InternalGetHashCode_1, Obj* a) { return a ? (int32_t)((uintptr_t)a >> 4) * 0x9E3779B1u >> 1 : 0; }
size_t il_tam(Obj* o) { Klass* k = o->k; if (k == KString) return sizeof(Obj) + 4 + 2 * (*(int32_t*)(o + 1) + 1); if (k->fl & KF_ARR) return (k->rank > 1 ? MDO(k->rank) : sizeof(Arr)) + (size_t)((Arr*)o)->len * (k->el->fl & KF_VT ? k->el->esize : sizeof(Obj*)); return k->size; }
NAT(Obj*, N_System_Object__MemberwiseClone_0, Obj* a) { NC(a); Klass* k = a->k; Obj* r; if (k->fl & KF_ARR) r = k->rank > 1 ? il_newmd(k, k->rank, (int32_t*)((Arr*)a + 1)) : il_newarr(k, ((Arr*)a)->len); else if (k == KString) return a; else r = il_new(k); memcpy((void*)(r + 1), (void*)(a + 1), il_tam(a) - sizeof(Obj)); return r; }
static bool igualV(Obj* a, Obj* b) { NC(a); if (!b || a->k != b->k) return false; if (!a->k->nrefs) return !memcmp(a + 1, b + 1, a->k->esize); il_falta("ValueType.Equals con referencias"); return !memcmp(a + 1, b + 1, a->k->esize); }
NAT(uint8_t, N_System_ValueType__Equals_1, Obj* a, Obj* b) { return igualV(a, b); }
NAT(int32_t, N_System_ValueType__GetHashCode_0, Obj* a) { NC(a); uint32_t h = 17; uint8_t* p = (uint8_t*)(a + 1); for (uint32_t i = 0; i < a->k->esize; i++) h = h * 31 + p[i]; return h; }
NAT(Obj*, N_System_ValueType__ToString_0, Obj* a) { NC(a); return il_cad(a->k->full); }
NAT(uint8_t, N_System_Enum__Equals_1, Obj* a, Obj* b) { return igualV(a, b); }
NAT(int32_t, N_System_Enum__GetHashCode_0, Obj* a) { NC(a); return (int32_t)il_entero(a->k, a + 1); }
NAT(int32_t, N_System_Enum__CompareTo_1, Obj* a, Obj* b) { NC(a); if (!b) return 1; int64_t x = il_entero(a->k, a + 1), y = il_entero(b->k, b + 1); return x < y ? -1 : x > y; }
NAT(uint8_t, N_System_Enum__HasFlag_1, Obj* a, Obj* b) { NC(a); NC(b); int64_t v = il_entero(b->k, b + 1); return (il_entero(a->k, a + 1) & v) == v; }
NAT(void, N_System_Enum___cctor_0) {}
static bool il_flags(Klass* k) { return k->fl & KF_FLAGS; }
std::string il_enumtxt(Klass* k, int64_t v)
{
    for (int i = 0; i < k->nen; i++) if (k->en[i].v == v) return k->en[i].n;
    if (il_flags(k) && v) { std::string s; int64_t r = v; for (int i = k->nen - 1; i >= 0; i--) if (k->en[i].v && (r & k->en[i].v) == k->en[i].v) { r &= ~k->en[i].v; s = s.empty() ? k->en[i].n : std::string(k->en[i].n) + ", " + s; } if (!r) return s; } return std::to_string(v);
}
NAT(Obj*, N_System_Enum__ToString_0, Obj* a) { NC(a); return il_cad(il_enumtxt(a->k, il_entero(a->k, a + 1)).c_str()); }
NAT(Obj*, N_System_Enum__ToString_2, Obj* a, Obj* f, Obj*) { NC(a); int64_t v = il_entero(a->k, a + 1); std::string s = u8(f); if (s == "D" || s == "d") return il_cad(std::to_string(v).c_str()); if (s == "X" || s == "x") { char b[20]; snprintf(b, 20, "%0*llX", a->k->esize * 2, (long long)v); return il_cad(b); } return il_cad(il_enumtxt(a->k, v).c_str()); }
static bool igualSC(const std::string& a, const char* b, bool sc) { size_t n = strlen(b); if (a.size() != n) return false; for (size_t i = 0; i < n; i++) { char x = a[i], y = b[i]; if (sc) { if (x >= 'A' && x <= 'Z') x += 32; if (y >= 'A' && y <= 'Z') y += 32; } if (x != y) return false; } return true; }
bool il_enumlee(Klass* k, Obj* s, bool sc, int64_t* v)
{
    *v = 0; if (!s) return false; std::string t = u8(s); size_t p = 0; bool alguno = false; int64_t r = 0; auto rec = [](std::string x) { size_t a = x.find_first_not_of(" \t\r\n"), b = x.find_last_not_of(" \t\r\n"); return a == std::string::npos ? std::string() : x.substr(a, b - a + 1); }; t = rec(t); if (t.empty()) return false;
    if (isdigit((uint8_t)t[0]) || t[0] == '-' || t[0] == '+') { char* e; long long q = strtoll(t.c_str(), &e, 10); if (*e) return false; *v = q; return true; }
    while (p <= t.size()) { size_t c = t.find(',', p); std::string x = rec(t.substr(p, c == std::string::npos ? c : c - p)); bool ok = false; for (int i = 0; i < k->nen && !ok; i++) if (igualSC(x, k->en[i].n, sc)) { r |= k->en[i].v; ok = true; } if (!ok) return false; alguno = true; if (c == std::string::npos) break; p = c + 1; } *v = r; return alguno;
}
Obj* il_boxi(Klass* k, int64_t v) { Obj* o = il_new(k); il_guarda(k, o + 1, v); return o; }
NAT(Obj*, N_System_Enum__Parse_2_Type_String, Obj* t, Obj* s) { Klass* k = il_klass(t); int64_t v; if (!s || !il_enumlee(k, s, false, &v)) il_error(KArg, ("Requested value '" + u8(s) + "' was not found.").c_str()); return il_boxi(k, v); }
// Orden de Enum.GetValues: por valor sin signo
static int orden(Klass* k, int* ix) { for (int i = 0; i < k->nen; i++) { int j = i; while (j > 0 && (uint64_t)k->en[ix[j - 1]].v > (uint64_t)k->en[i].v) { ix[j] = ix[j - 1]; j--; } ix[j] = i; } return k->nen; }
NAT(Obj*, N_System_Enum__GetNames_1, Obj* t) { Klass* k = il_klass(t); int* ix = (int*)alloca(4 * (k->nen + 1)); int n = orden(k, ix); Obj* a = il_newarr(KStrArr, n); for (int i = 0; i < n; i++) AD(a, Obj*)[i] = il_cad(k->en[ix[i]].n); return a; }
NAT(Obj*, N_System_Enum__GetValues_1, Obj* t) { Klass* k = il_klass(t); int* ix = (int*)alloca(4 * (k->nen + 1)); int n = orden(k, ix); if (k->arr) { Obj* a = il_newarr(k->arr, n); for (int i = 0; i < n; i++) il_guarda(k, AD(a, char) + i * k->esize, k->en[ix[i]].v); return a; } Obj* a = il_newarr(KObjArr, n); for (int i = 0; i < n; i++) { Obj* b = il_boxi(k, k->en[ix[i]].v); AD(a, Obj*)[i] = b; } return a; }
NAT(uint8_t, N_System_Enum__IsDefined_2, Obj* t, Obj* o) { Klass* k = il_klass(t); NC(o); if (o->k == KString) { std::string s = u8(o); for (int i = 0; i < k->nen; i++) if (s == k->en[i].n) return 1; return 0; } int64_t v = il_entero(o->k, o + 1); for (int i = 0; i < k->nen; i++) if (k->en[i].v == v) return 1; return 0; }
NAT(float, N_System_Enum__System_IConvertible_ToSingle_1, Obj* a, Obj*) { NC(a); return (float)il_entero(a->k, a + 1); }
NAT(uint32_t, N_System_Enum__System_IConvertible_ToUInt32_1, Obj* a, Obj*) { NC(a); return (uint32_t)il_entero(a->k, a + 1); }
// --- tipos
NAT(Obj*, N_System_Type__GetTypeFromHandle_1, T_System_RuntimeTypeHandle h) { return h.f0_value ? il_tipo((Klass*)h.f0_value) : 0; }
NAT(void, N_System_Type___cctor_0) {}
NAT(uint8_t, N_System_Type__get_IsInterface_0, Obj* t) { return (il_klass(t)->fl & KF_IF) != 0; }
NAT(uint8_t, N_System_Type__get_IsPointer_0, Obj*) { return 0; }
NAT(uint8_t, N_System_Type__get_IsValueType_0, Obj* t) { return (il_klass(t)->fl & KF_VT) != 0; }
NAT(uint8_t, N_System_Type__op_Equality_2, Obj* a, Obj* b) { return a == b; }
NAT(uint8_t, N_System_Type__op_Inequality_2, Obj* a, Obj* b) { return a != b; }
NAT(uint8_t, N_System_RuntimeType__Equals_1, Obj* a, Obj* b) { return a == b; }
NAT(int32_t, N_System_RuntimeType__GetHashCode_0, Obj* a) { return il_klass(a)->id; }
NAT(Obj*, N_System_RuntimeType__GetElementType_0, Obj* a) { Klass* k = il_klass(a); return k->fl & KF_ARR ? il_tipo(k->el) : 0; }
NAT(uint8_t, N_System_RuntimeType__IsAssignableFrom_1_Type, Obj* a, Obj* b) { return b && (a == b || il_es(il_klass(b), il_klass(a))); }
NAT(Obj*, N_System_RuntimeType__ToString_0, Obj* a) { return il_cad(il_klass(a)->full); }
NAT(Obj*, N_System_RuntimeType__get_FullName_0, Obj* a) { return il_cad(il_klass(a)->full); }
NAT(Obj*, N_System_RuntimeType__get_Name_0, Obj* a) { return il_cad(il_klass(a)->n); }
NAT(uint8_t, N_System_RuntimeType__get_IsEnum_0, Obj* a) { return (il_klass(a)->fl & KF_ENUM) != 0; }
// --- matrices y memoria
static char* datos(Obj* a) { return (char*)a + (a->k->rank > 1 ? MDO(a->k->rank) : sizeof(Arr)); }
static size_t tamE(Obj* a) { Klass* e = a->k->el; return e->fl & KF_VT ? e->esize : sizeof(Obj*); }
NAT(void, N_System_Array__ClearInternal_3, Obj* a, int32_t i, int32_t n) { NC(a); if (i < 0 || n < 0 || i > ((Arr*)a)->len - n) il_ior(); size_t t = tamE(a); memset(datos(a) + i * t, 0, n * t); }
NAT(uint8_t, N_System_Array__FastCopy_5, Obj* a, int32_t i, Obj* b, int32_t j, int32_t n) { NC(a); NC(b); Klass *x = a->k->el, *y = b->k->el; if (a->k->rank != b->k->rank || i < 0 || j < 0 || n < 0 || i > ((Arr*)a)->len - n || j > ((Arr*)b)->len - n) return 0; bool vx = x->fl & KF_VT, vy = y->fl & KF_VT; if (vx != vy) return 0; if (vx) { Klass *p = x->fl & KF_ENUM ? x->el : x, *q = y->fl & KF_ENUM ? y->el : y; if (p != q) return 0; } else if (x != y && !il_es(x, y)) return 0; size_t t = tamE(a); memmove(datos(b) + j * t, datos(a) + i * t, n * t); return 1; }
NAT(int32_t, N_System_Array__GetLength_1, Obj* a, int32_t d) { NC(a); if (d < 0 || d >= (a->k->rank > 1 ? a->k->rank : 1)) il_ior(); return a->k->rank > 1 ? ((int32_t*)((Arr*)a + 1))[d] : ((Arr*)a)->len; }
NAT(int32_t, N_System_Array__GetLowerBound_1, Obj* a, int32_t) { NC(a); return 0; }
NAT(int32_t, N_System_Array__GetRank_0, Obj* a) { NC(a); return a->k->rank > 1 ? a->k->rank : 1; }
NAT(Obj*, N_System_Array__GetValueImpl_1, Obj* a, int32_t i) { NC(a); if ((uint32_t)i >= (uint32_t)((Arr*)a)->len) il_ior(); Klass* e = a->k->el; if (!(e->fl & KF_VT)) return ((Obj**)datos(a))[i]; Obj* o = il_new(e); memcpy((void*)(o + 1), datos(a) + i * e->esize, e->esize); return o; }
NAT(void, N_System_Array__SetValueImpl_2, Obj* a, Obj* v, int32_t i) { NC(a); if ((uint32_t)i >= (uint32_t)((Arr*)a)->len) il_ior(); Klass* e = a->k->el; if (!(e->fl & KF_VT)) { ((Obj**)datos(a))[i] = il_cast(v, e); return; } if (!v) { memset(datos(a) + i * e->esize, 0, e->esize); return; } il_ub(v, e); memcpy(datos(a) + i * e->esize, v + 1, e->esize); }
NAT(void, N_System_Buffer__InternalMemcpy_3, intptr_t d, intptr_t s, int32_t n) { memcpy((void*)d, (void*)s, n); }
NAT(void, N_System_Runtime_RuntimeImports__Memmove_3, intptr_t d, intptr_t s, uint32_t n) { memmove((void*)d, (void*)s, n); }
NAT(void, N_System_Runtime_CompilerServices_RuntimeHelpers__InitializeArray_2_Array_IntPtr, Obj* a, intptr_t r) { NC(a); struct R { intptr_t n; uint8_t d[1] __attribute__((aligned(8))); }; size_t t = tamE(a) * ((Arr*)a)->len; memcpy(datos(a), ((R*)r)->d, t); }
NAT(int32_t, N_System_Runtime_CompilerServices_RuntimeHelpers__get_OffsetToStringData_0) { return sizeof(Obj) + 4; }
// --- metodos por nombre (solo los que usa la maquina de estados del juego: Estado_Suceso)
Klass* clase(const char*);
#define MHDL(o) (((T_System_Reflection_RuntimeMethodInfo*)(o))->f0_mhandle)
NAT(Obj*, N_System_RuntimeType__GetMethods_1, Obj* a, int32_t) {
    Klass* k = il_klass(a); int n = 0; for (int i = 0; i < k->nms; i++) n += strchr(k->ms[i].n, '_') != 0;
    Obj* r = il_newarr(KObjArr, n); n = 0; for (int i = 0; i < k->nms; i++) if (strchr(k->ms[i].n, '_')) { Obj* m = il_new(clase("System.Reflection.RuntimeMethodInfo")); MHDL(m) = (intptr_t)&k->ms[i]; AD(r, Obj*)[n++] = m; } return r; }
NAT(Obj*, N_System_Reflection_RuntimeMethodInfo__get_Name_0, Obj* a) { return il_cad(((MsgE*)MHDL(a))->n); }
NAT(Obj*, N_System_Reflection_RuntimeMethodInfo__get_ReturnType_0, Obj* a) { return il_tipo(((MsgE*)MHDL(a))->np & 16 ? clase("System.Collections.IEnumerator") : KObject); }
NAT(Obj*, N_System_Reflection_RuntimeMethodInfo__GetCustomAttributes_2, Obj*, Obj*, uint8_t) { return il_newarr(KObjArr, 0); }
NAT(Obj*, N_System_Delegate__CreateDelegate_3_Type_Object_MethodInfo, Obj* t, Obj* o, Obj* m) { return il_newdel(il_klass(t), o, (intptr_t)((MsgE*)MHDL(m))->fn, false); }
// Metodo de un delegado: solo se usa para comparar al quitar un oyente. Guarda la funcion en lugar de la ficha.
NAT(Obj*, N_System_Delegate__get_Method_0, Obj* d) { Obj* m = il_new(clase("System.Reflection.RuntimeMethodInfo")); MHDL(m) = ((T_System_Delegate*)d)->f0_method_ptr; return m; }
NAT(uint8_t, N_System_Reflection_MethodInfo__Equals_1, Obj* a, Obj* b) { return b && a->k == b->k && MHDL(a) == MHDL(b); } NAT(int32_t, N_System_Reflection_MethodInfo__GetHashCode_0, Obj* a) { return (int32_t)(MHDL(a) >> 4); }
