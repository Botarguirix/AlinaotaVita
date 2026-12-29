// Arranque y bucle del juego
#include "unity.h"
#include "gl.h"
#include "plat.h"
#ifdef __vita__
#include <psp2/kernel/threadmgr.h>
double ahora() { static uint64_t b = sceKernelGetSystemTimeWide(); return (sceKernelGetSystemTimeWide() - b) * 1e-6; }
#else
#include <chrono>
double ahora() { static auto b = std::chrono::steady_clock::now(); return std::chrono::duration<double>(std::chrono::steady_clock::now() - b).count(); }
#endif
int plat_fps = 60; // ritmo actual: la Vita lo baja a 30 cuando no llega
void sis_inicia(); void traza(const char*); extern void (*il_traza)(const char*); bool salir = false; int idioma_sistema = 10; void vigia(int); void vigia_late(); void son_inicia(); void dibuja_inicia(); void il_textos(); void gc_inicia(void*); extern struct EstDib { int ordenes, verts, texs; double cpu; } dib; extern size_t texMem; extern double son_cpu, son_pico; extern int son_max;
// Diagnostico: anota los cuadros que pasan de estos segundos y en que se fueron (0 = no). En PC, LENTO=ms.
double aviso_lento = getenv("LENTO") ? atof(getenv("LENTO")) / 1000 : 0; extern int texN, texB, objN, copN; extern double texT, guarda_t, copT;
void arch_espera(); void mods_fin(); int juego(void* base, float paso)
{
    ahora(); gc_inicia(base); vigia(20); if (getenv("TRAZA")) il_traza = traza; il_textos(); sis_inicia(); if (!pak_abre(ruta_datos + "/juego.pak")) { registro("[arranque] falta juego.pak en %s\n", ruta_datos.c_str()); return 1; }
    dibuja_inicia(); son_inicia(); plat_sonido(); double t0 = ahora(); mundo_inicia(); registro("[arranque] mundo listo en %.2f s\n", ahora() - t0); double ant = ahora(), pico = 0, suma = 0, tr = 0, ini = ahora(); int n = 0, tarde = 0, cuantos = 0;
    while (!salir && plat_sigue()) { double t = ahora(); float dt = paso > 0 ? paso : (float)(t - ant); if (t - ant > (plat_fps == 30 ? .035 : .0175)) tarde++; ant = t; if (dt > .1f) dt = .1f; mundo_paso(dt); mods_fin(); double u = ahora() - t; if (u > pico) pico = u; if (aviso_lento > 0) { static int antes, lentos; int rec = gc_info().veces; if (u > aviso_lento && lentos < 200) { lentos++; registro("[lento] cuadro %d: %.1f ms (imagenes %d, %.1f MB, %.1f ms; objetos leidos %d; copias %d, %.1f ms; guardar %.1f ms; recogidas %d, ultima %.1f ms)\n", cuantos + n, u * 1000, texN, texB / 1048576., texT * 1000, objN, copN, copT * 1000, guarda_t * 1000, rec - antes, gc_info().ms); } antes = rec; } texN = texB = objN = copN = 0; texT = guarda_t = copT = 0; suma += u; tr += ahora() - t; vigia_late(); plat_muestra(); if (++n == 300) { static bool limpia = getenv("LIMPIA"); if (limpia) gc_recoge(); /* diagnostico de perdidas en PC */ GcInfo g = gc_info(); registro("[fps] %.1f reales, %d de %d cuadros tarde, cuadro %d\n", n / (ahora() - ini), tarde, n, cuantos += n); plat_medida(); if (n / (ahora() - ini) < plat_fps - 1) registro(suma / n > .93 / plat_fps ? "[CPU-bound] logica y ordenes de dibujo: %.1f ms por cuadro\n" : "[GPU-bound] pintar pixeles: el procesador solo usa %.1f ms por cuadro\n", suma / n * 1000); registro("[ritmo] media %.2f ms, peor %.1f ms, dibujo %.2f ms, ordenes %d, vertices %d, sonido %.2f%% de un nucleo (%.3f ms por cuadro a 60, peor bloque %.2f de 21.3 ms, %d voces), memoria juego %.1f MB, imagenes %.1f MB\n", suma / n * 1000, pico * 1000, dib.cpu * 1000, dib.ordenes, dib.verts, son_cpu / (ahora() - ini) * 100, son_cpu / (ahora() - ini) * 1000 / 60, son_pico * 1000, son_max, g.vivo / 1048576., texMem / 1048576.); n = tarde = 0; suma = pico = 0; son_cpu = son_pico = 0; son_max = 0; ini = ahora(); } }
    arch_espera(); // que no quede una partida a medio guardar
    return 0;
}
// Diagnostico: arbol de objetos activos con su posicion
static void vu(FILE* f, Trans* t, int n) { GO* g = t->go; V3 p = t->mundo().t; fprintf(f, "%*s%s%s (%.2f %.2f %.2f)", n * 2, "", g->enJer ? "" : "-", g->nom.c_str(), p.x, p.y, p.z); if (t->rt) fprintf(f, " [%gx%g]", t->tam.x, t->tam.y); for (Comp* c : g->c) if (c->cls == 114) { const char* q = strrchr(c->k->full, '.'); fprintf(f, " %s%s", c->hab ? "" : "!", q ? q + 1 : c->k->full); } else if (c->cls == 222) { RendUI* r = (RendUI*)c; fprintf(f, " ui{v%d a%.2f %s%s}", (int)r->v.size(), r->c.a, r->tex ? r->tex->nom.c_str() : "", r->cull ? " tapado" : ""); } else if (c->cls == 212) { SprR* r = (SprR*)c; fprintf(f, " spr{%s a%.2f o%d}", r->s ? r->s->nom.c_str() : "", r->c.a, r->orden); } else if (c->cls == 225) fprintf(f, " grupo{%.2f}", ((Grupo*)c)->a); else if (c->cls != 4 && c->cls != 224) fprintf(f, " #%d", c->cls); fprintf(f, "\n"); if (g->enJer) for (Trans* h : t->h) vu(f, h, n + 1); }
void vuelca(const char* r) { FILE* f = fopen(r, "w"); if (!f) return; for (Nat* n : tabla) if (n && n->cls == 1 && !n->muerto && ((GO*)n)->t && !((GO*)n)->t->padre && ((GO*)n)->escena) vu(f, ((GO*)n)->t, 0); fclose(f); }
