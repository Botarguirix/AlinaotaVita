// Pantalla de controles: una imagen propia a pantalla completa (tools/make_controls.py) que se abre desde el menu y se
// cierra con cualquier boton o tocando. Mientras esta abierta el juego no recibe nada.
#include "decl.h"
#include "unity.h"
#include "motor.h"
#include <string.h>
void tex_borra(Textura* t); bool arch_lee(const std::string&, std::string&);
static Textura* img; static bool abierta, suelta_ya; static int cuadros;
Textura* controles_tex() { return abierta ? img : nullptr; }
void controles_abre(bool espanol)
{
#ifdef __vita__
    std::string r = "app0:";
#else
    std::string r = "plataforma/arte/";
#endif
    std::string b; if (!arch_lee(r + (espanol ? "controles_es.tex" : "controles_en.tex"), b) || b.size() < 20 || memcmp(&b[0], "ATEX", 4)) { registro("[controles] falta la imagen\n"); return; }
    if (!img) img = new Textura(); else tex_borra(img); img->w = 960; img->h = 544; img->filtro = 1; img->envol = 1; img->arch = -1; img->nom = "controles";
    img->px.assign(b.begin() + 20, b.end()); abierta = true; suelta_ya = false; cuadros = 0;
}
// Cierra al pulsar algo nuevo (despues de soltar lo que abrio la pantalla) y no deja pasar nada al juego
void controles_entrada(EstEnt& e)
{
    static bool traga; bool algo = e.bot || e.rb;
    if (abierta) { if (!algo) suelta_ya = true; else if (suelta_ya && cuadros > 15) { abierta = false; traga = true; tex_borra(img); } cuadros++; }
    if (traga && !algo) traga = false; else if (abierta || traga) { e.bot = 0; e.rb = 0; e.ls = e.rs = { 0, 0 }; e.rueda = 0; e.raton = { -100, -100 }; }
}
