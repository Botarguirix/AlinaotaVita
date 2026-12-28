// Archivos serializados de Unity (version 22)
#include "conv.h"
namespace conv {
const char* const ARCHIVOS[8] = { "globalgamemanagers", "globalgamemanagers.assets", "resources.assets", "sharedassets0.assets", "sharedassets1.assets", "level0", "level1", "Resources/unity_builtin_extra" };
bool lee_trozo(const std::string& ruta, uint64_t desde, size_t tam, Bytes& b)
{
    FILE* f = fopen(ruta.c_str(), "rb"); if (!f) return false; b.resize(tam); bool ok = !fseek(f, (long)desde, SEEK_SET) && fread(b.data(), 1, tam, f) == tam; fclose(f); return ok;
}
bool lee_archivo(const std::string& ruta, Bytes& b)
{
    FILE* f = fopen(ruta.c_str(), "rb"); if (!f) return false; fseek(f, 0, SEEK_END); long n = ftell(f); fclose(f); return n >= 0 && lee_trozo(ruta, 0, n, b);
}
bool escribe(const std::string& ruta, const void* cab, size_t ncab, const void* d, size_t nd)
{
    std::string t = ruta + ".tmp"; FILE* f = fopen(t.c_str(), "wb"); if (!f) return false;
    bool ok = fwrite(cab, 1, ncab, f) == ncab && fwrite(d, 1, nd, f) == nd; ok = !fclose(f) && ok; if (!ok) return false;
    remove(ruta.c_str()); return !rename(t.c_str(), ruta.c_str());
}
bool abre(const std::string& datos, const char* nombre, Archivo& a)
{
    const char* q = strrchr(nombre, '/'); a.nombre = q ? q + 1 : nombre; a.o.clear(); a.externos.clear();
    if (!lee_archivo(datos + "/" + nombre, a.b)) return false;
    Lector r(a.b.data(), a.b.size()); r.grande = true; r.u32(); r.u32(); uint32_t ver = r.u32(); r.u32(); if (ver != 22 || a.b.size() < 48) return false;
    bool be = a.b[16]; r.p = 20; r.u32(); r.i64(); int64_t ini = r.i64(); r.i64(); r.grande = be;
    while (r.ok && r.u8()) {} r.i32(); uint8_t arbol = r.u8(); int nt = r.i32(); std::vector<int> clases;
    for (int i = 0; r.ok && i < nt; i++)
    {
        int c = r.i32(); r.u8(); r.num<int16_t>(); if (c == 114) r.salta(16); r.salta(16);
        if (arbol) { int nn = r.i32(), sl = r.i32(); r.salta((size_t)nn * 32 + sl); int k = r.i32(); r.salta(4 * (size_t)k); }
        clases.push_back(c);
    }
    int n = r.i32();
    for (int i = 0; r.ok && i < n; i++) { r.alinea(); Objeto o; o.pid = r.i64(); o.p = (size_t)(ini + r.i64()); o.tam = r.u32(); int t = r.i32(); if (t < 0 || t >= (int)clases.size() || o.p + o.tam > a.b.size()) return false; o.clase = clases[t]; a.o.push_back(o); }
    int ns = r.i32(); for (int i = 0; r.ok && i < ns; i++) { r.i32(); r.i64(); } // tipos de script
    auto hasta0 = [&] { std::string s; while (r.ok) { char c = r.u8(); if (!c) break; s += c; } return s; };
    int ne = r.i32(); for (int i = 0; r.ok && i < ne; i++) { hasta0(); r.salta(16); r.i32(); std::string s = hasta0(); size_t k = s.rfind('/'); a.externos.push_back(k == std::string::npos ? s : s.substr(k + 1)); }
    return r.ok;
}
}
