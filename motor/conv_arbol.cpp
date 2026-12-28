#include "conv_arbol.h"
#include "conv_arboles.h"
namespace conv {
static const Val VACIO;
const Val& Val::operator[](const char* nombre) const { for (size_t j = 0; j < k.size(); j++) if (!strcmp(ARB_CAD[k[j]], nombre)) return v[j]; return VACIO; }
bool Val::tiene(const char* nombre) const { return &(*this)[nombre] != &VACIO; }
const Val& Val::operator[](size_t j) const { return j < v.size() ? v[j] : VACIO; }
static int salta(int i) { int h = ARB[i].hijos; i++; while (h--) i = salta(i); return i; }
static void lee(Lector& r, int i, Val& o)
{
    const char* t = ARB_CAD[ARB[i].tipo]; bool al = ARB[i].alinea; if (!r.ok) return;
    auto es = [&](const char* q) { return !strcmp(t, q); };
    if (es("SInt8")) { o.t = Val::ENTERO; o.i = r.num<int8_t>(); }
    else if (es("UInt8") || es("char")) { o.t = Val::ENTERO; o.i = r.u8(); }
    else if (es("short") || es("SInt16")) { o.t = Val::ENTERO; o.i = r.num<int16_t>(); }
    else if (es("unsigned short") || es("UInt16")) { o.t = Val::ENTERO; o.i = r.num<uint16_t>(); }
    else if (es("int") || es("SInt32") || es("Type*")) { o.t = Val::ENTERO; o.i = r.i32(); }
    else if (es("unsigned int") || es("UInt32")) { o.t = Val::ENTERO; o.i = r.u32(); }
    else if (es("long long") || es("SInt64") || es("unsigned long long") || es("UInt64") || es("FileSize")) { o.t = Val::ENTERO; o.i = r.i64(); }
    else if (es("float")) { o.t = Val::REAL; o.d = r.num<float>(); }
    else if (es("double")) { o.t = Val::REAL; o.d = r.num<double>(); }
    else if (es("bool")) { o.t = Val::ENTERO; o.i = r.u8() != 0; }
    else if (es("string")) { o.t = Val::TEXTO; o.s = r.cad(); al = false; }
    else if (es("TypelessData")) { o.t = Val::BYTES; o.s = r.cad(); al = false; }
    else if (ARB[i].hijos && !strcmp(ARB_CAD[ARB[i + 1].tipo], "Array"))
    {
        int arr = i + 1, elem = salta(arr + 1); al = al || ARB[arr].alinea; uint32_t num = r.u32();
        if (num > r.n - r.p + 1) { r.ok = false; return; }
        const char* et = ARB_CAD[ARB[elem].tipo];
        if (ARB[elem].hijos == 0 && (!strcmp(et, "UInt8") || !strcmp(et, "char") || !strcmp(et, "SInt8"))) { o.t = Val::BYTES; if (r.p + num > r.n) { r.ok = false; return; } o.s.assign((const char*)r.b + r.p, num); r.p += num; }
        else { o.t = Val::LISTA; o.v.resize(num); for (uint32_t j = 0; j < num && r.ok; j++) lee(r, elem, o.v[j]); }
    }
    else { o.t = Val::CAMPOS; int h = ARB[i].hijos, c = i + 1; o.v.resize(h); o.k.resize(h); for (int j = 0; j < h; j++) { o.k[j] = ARB[c].nombre; lee(r, c, o.v[j]); c = salta(c); } }
    if (al) r.alinea();
}
bool lee_arbol(const uint8_t* b, size_t n, int clase, Val& v)
{
    for (auto& c : ARB_CLASE) if (c.clase == clase) { Lector r(b, n); lee(r, c.raiz, v); return r.ok; }
    return false;
}
}
