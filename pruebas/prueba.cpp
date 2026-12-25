// Pruebas del nucleo con el codigo traducido del juego. Uso: alina.exe [carpeta de referencias]
#include "decl.h"
#include "motor.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <vector>
#include "nombres_prueba.h"
bool arch_lee(const std::string&, std::string&); std::vector<std::string> arch_lista(const std::string&);
static int bien, mal_; static void ok(bool b, const std::string& q) { if (b) bien++; else { if (++mal_ <= 25) registro("MAL %s\n", q.c_str()); } }
static Klass* clase(const char* n) { for (int i = 0; i < il_nclases; i++) if (!strcmp(il_clases[i]->full, n)) return il_clases[i]; return 0; }
static void numeros(const std::string& d)
{
    std::string s; ok(arch_lee(d + "/numeros.txt", s), "numeros.txt"); size_t p = 0; int n0 = bien, tot = 0; while (p < s.size()) { size_t e = s.find('\n', p); std::string l = s.substr(p, e - p); p = e + 1; char t = l[0]; size_t a = l.find('|'), b = l.find('|', a + 1); long long v = atoll(l.c_str() + 2); std::string f = l.substr(a + 1, b - a - 1), q = l.substr(b + 1), r;
        if (t == 'f') { int32_t x = (int32_t)v; float y; memcpy(&y, &x, 4); r = num_f(y, true, f); } else if (t == 'i') r = num_i(v, (uint64_t)v, true, 4, f); else if (t == 't') { int64_t k = v; r = u8(N_System_TimeSpan__ToString_1((intptr_t)&k, il_cad(f))); } else { uint64_t k = v; r = u8(N_System_DateTime__ToString_1_String((intptr_t)&k, il_cad(f))); } tot++; ok(r == q, l + " -> " + r); }
    registro("numeros y fechas: %d de %d\n", bien - n0, tot);
}
static void jsons(const std::string& d)
{
    int n = 0, n0 = bien; for (auto& f : arch_lista(d)) { size_t i = f.find("/json_"); if (i == std::string::npos) continue; std::string t = f.substr(i + 6), s; t = t.substr(0, t.find('_')); arch_lee(f, s); Klass* k = clase(("Survivor." + t).c_str()); n++; if (!k) { ok(false, "sin clase " + t); continue; }
        Eh e; e.prev = eh_top; eh_top = &e; if (EHSET(e)) { eh_top = e.prev; ok(false, f + ": " + u8(((T_System_Exception*)eh_ex)->f2__message)); continue; } Obj* o = il_json(k, il_cad(s)); std::string r = u8(N_MWUtil_JsonDotNetLinker__SerializeObject_2(0, o, f[f.size() - 6] % 2)); eh_top = e.prev;
        if (t == "GameProgress") { size_t a = s.rfind(",\"status\":"); size_t b = s.rfind(",\r\n  \"status\":"); if (b != std::string::npos) s = s.substr(0, b) + "\r\n}"; else if (a != std::string::npos) s = s.substr(0, a) + "}"; } size_t q = 0; while (q < s.size() && q < r.size() && s[q] == r[q]) q++; ok(r == s, f + " difiere en " + std::to_string(q) + ": <" + s.substr(q > 30 ? q - 30 : 0, 80) + "> <" + r.substr(q > 30 ? q - 30 : 0, 80) + ">"); }
    registro("partidas guardadas (ida y vuelta): %d de %d\n", bien - n0, n);
}
static void errores()
{
    Eh e; e.prev = eh_top; eh_top = &e; volatile int paso = 0; const char* malos[] = { "{", "{\"fps\":", "{\"fps\":abc}", "[1,2", "{\"fps\":1 2}" }; for (volatile int i = 0; i < 5; i++) { eh_top = &e; if (EHSET(e)) { paso++; continue; } il_json(clase("Survivor.OptionInfo"), il_cad(malos[i])); } eh_top = e.prev; ok(paso == 5, "errores json recogidos: " + std::to_string(paso));
    eh_top = &e; volatile bool nulo = false; if (EHSET(e)) nulo = eh_ex->k == KNre; else PR_ListAdd(0, 0); eh_top = e.prev; ok(nulo, "referencia nula"); 
}
static void memoria()
{
    clock_t t = clock(); Obj* volatile l = il_new(PR_KList); PR_ListCtor(l); uint32_t h = 1; std::vector<std::string> copia; int n = 0;
#ifdef __vita__
    const int N = 300000;
#else
    const int N = 1500000;
#endif
    for (int i = 0; i < N; i++) { h = h * 1664525 + 1013904223; Obj* s = il_cad("elemento " + std::to_string(h >> 8)); if (i % 50 == 0) { PR_ListAdd(l, s); copia.push_back(u8(s)); n++; } else if (i % 5000 == 1) il_newarr(KObjArr, 3000 + h % 9000); if (i % 100000 == 99999) { PR_ListClear(l); copia.clear(); n = 0; } if (i % 100000 == 77777) for (int j = 0; j < n; j++) if (u8(PR_ListGet(l, j)) != copia[j]) { ok(false, "memoria: elemento cambiado"); return; } }
    for (int j = 0; j < n; j++) if (u8(PR_ListGet(l, j)) != copia[j]) { ok(false, "memoria: elemento cambiado"); return; } gc_recoge(); GcInfo g = gc_info(); ok(g.vivo < (16u << 20) && g.veces > 1, "memoria: se acumula"); registro("memoria: %.2f s, en uso %.2f MB, pico %.2f MB, reservado %.2f MB, limpiezas %d, ultima %.2f ms\n", (double)(clock() - t) / CLOCKS_PER_SEC, g.vivo / 1e6, g.tope / 1e6, g.reservado / 1e6, g.veces, g.ms);
}
void vigia(int); void traza(const char*); extern void (*il_traza)(const char*);
// El paso rapido del sonido debe dar lo mismo que hacerlo muestra a muestra, tambien en los picos
void pasa16(const float* m, int16_t* out, int n); int16_t pasa16_uno(float x); extern bool son_calla;
static void sonido() { bool c = son_calla; son_calla = false; static float m[2048]; static int16_t o[2048]; uint32_t r = 7; for (int v = 0; v < 200; v++) { float a = v < 100 ? .85f : v < 150 ? 1.1f : 3; for (float& x : m) { r = r * 1664525 + 1013904223; x = ((int32_t)r / 2147483648.f) * a; } m[v] = .9f; m[v + 300] = -.9f; m[v + 600] = 0; pasa16(m, o, 1024); bool b = true; for (int i = 0; i < 2048; i++) if (o[i] != pasa16_uno(m[i])) b = false; ok(b, "sonido a 16 bits " + std::to_string(v)); } son_calla = c; }
int pruebas(void* base, const std::string& d) { gc_inicia(base); vigia(20); if (getenv("TRAZA")) il_traza = traza; il_textos(); numeros(d); jsons(d); errores(); memoria(); sonido(); registro("BIEN %d  MAL %d\n", bien, mal_); return mal_ != 0; }
