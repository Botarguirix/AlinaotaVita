// Primer arranque: si faltan los datos, se convierten en la consola desde los archivos originales del jugador, con una pantalla
// de progreso (fondo, paso, barra y version). El texto se dibuja con FreeType sobre una imagen que se sube como textura.
#ifdef __vita__
#include "conv.h"
#include <vitaGL.h>
#include <psp2/ctrl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/io/stat.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <algorithm>
namespace {
const int W = 960, H = 544;
struct Pantalla {
    conv::Bytes fondo, img, ttf; FT_Library lib = 0; FT_Face f = 0; GLuint tex = 0; bool es = false; uint64_t ultima = 0;
    void abre()
    {
        if (!conv::lee_archivo("app0:carga.rgba", fondo) || fondo.size() != (size_t)W * H * 4) fondo.assign((size_t)W * H * 4, 0);
        for (size_t i = 0; i < fondo.size(); i += 4) { for (int k = 0; k < 3; k++) fondo[i + k] = fondo[i + k] * 2 / 5; fondo[i + 3] = 255; } // oscurecido para que se lea
        if (conv::lee_archivo("app0:fuentes/Quantico.ttf", ttf) && !FT_Init_FreeType(&lib)) FT_New_Memory_Face(lib, ttf.data(), ttf.size(), 0, &f);
        glGenTextures(1, &tex);
    }
    void texto(int y, const std::string& s, int px, uint32_t rgb) // centrado; y = linea de escritura
    {
        if (!f) return; std::vector<uint32_t> u; for (size_t i = 0; i < s.size();) { uint8_t c = s[i++]; int n = c < 0x80 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3; uint32_t v = n ? c & (0x3F >> n) : c; while (n-- && i < s.size()) v = v << 6 | (s[i++] & 63); u.push_back(v); }
        int ancho = 0; for (;; px -= 2) { FT_Set_Pixel_Sizes(f, 0, px); ancho = 0; for (uint32_t c : u) if (!FT_Load_Char(f, c, FT_LOAD_DEFAULT)) ancho += f->glyph->advance.x >> 6; if (ancho <= W - 60 || px <= 14) break; }
        int x = (W - ancho) / 2;
        for (uint32_t c : u)
        {
            if (FT_Load_Char(f, c, FT_LOAD_RENDER)) continue; FT_Bitmap& b = f->glyph->bitmap;
            for (int j = 0; j < (int)b.rows; j++) for (int i = 0; i < (int)b.width; i++) { int X = x + f->glyph->bitmap_left + i, Y = y - f->glyph->bitmap_top + j, a = b.buffer[j * b.pitch + i]; if (X < 0 || Y < 0 || X >= W || Y >= H || !a) continue; uint8_t* p = &img[((size_t)Y * W + X) * 4]; for (int k = 0; k < 3; k++) p[k] += (((rgb >> (16 - 8 * k)) & 255) - p[k]) * a / 255; }
            x += f->glyph->advance.x >> 6;
        }
    }
    void barra(float t) { for (int y = 380; y < 400; y++) for (int x = 180; x < 780; x++) { uint8_t* p = &img[((size_t)y * W + x) * 4]; bool lleno = x - 180 < 600 * t; p[0] = lleno ? 214 : 60; p[1] = lleno ? 176 : 52; p[2] = lleno ? 120 : 52; } }
    void muestra()
    {
        static const float P[] = { -1,1, 1,1, 1,-1, -1,-1 }, T[] = { 0,0, 1,0, 1,1, 0,1 };
        glViewport(0, 0, W, H); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); glDisable(GL_BLEND); glMatrixMode(GL_PROJECTION); glLoadIdentity(); glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, tex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, img.data()); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glEnableClientState(GL_VERTEX_ARRAY); glEnableClientState(GL_TEXTURE_COORD_ARRAY); glColor4f(1, 1, 1, 1); glVertexPointer(2, GL_FLOAT, 0, P); glTexCoordPointer(2, GL_FLOAT, 0, T); glDrawArrays(GL_TRIANGLE_FAN, 0, 4); glDisableClientState(GL_VERTEX_ARRAY); glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        vglSwapBuffers(GL_FALSE);
    }
    void pinta(const std::string& titulo, const std::string& linea, const std::string& pie, float t)
    {
        img = fondo; texto(150, "Alina of the Arena", 52, 0xF0ECE4); texto(250, titulo, 32, 0xFFFFFF); texto(340, linea, 24, 0xC9C2B8); if (t >= 0) barra(t);
        texto(470, pie, 20, 0xAAA096); texto(515, "Steam 1.2.2 (build 20395701)", 18, 0x8C8278); muestra();
    }
    void cierra() { if (f) FT_Done_Face(f); if (lib) FT_Done_FreeType(lib); glDeleteTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, 0); glDisable(GL_TEXTURE_2D); conv::Bytes().swap(fondo); conv::Bytes().swap(img); conv::Bytes().swap(ttf); }
};
static bool avance(void* ctx, const char* que, int hecho, int total)
{
    Pantalla& p = *(Pantalla*)ctx; sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);
    uint64_t t = sceKernelGetProcessTimeWide(); if (hecho && t - p.ultima < 100000) return true; p.ultima = t;
    std::string q = que; if (!p.es) q = q == "Comprobando la copia" ? "Checking your copy" : q == "Imágenes" ? "Images" : q == "Sonidos" ? "Sounds" : q == "Letras" ? "Text glyphs" : q == "Fuentes" ? "Fonts" : "Scenes";
    static const char* const ORDEN[] = { "Comprobando la copia", "Imágenes", "Sonidos", "Letras", "Fuentes", "Escenas" }; static const float DESDE[] = { 0, .06f, .2f, .55f, .8f, .95f, 1 };
    int n = 0; while (n < 5 && strcmp(ORDEN[n], que)) n++; float f = DESDE[n] + (DESDE[n + 1] - DESDE[n]) * (total ? (float)hecho / total : 0);
    p.pinta(p.es ? "Preparando los datos (solo la primera vez)" : "Preparing game data (first run only)", q + "  " + std::to_string(hecho + 1) + " / " + std::to_string(total), p.es ? "No apagues la consola" : "Do not turn off the console", f);
    return true;
}
static void espera_salir() { SceCtrlData d; do { sceKernelDelayThread(50000); sceCtrlPeekBufferPositive(0, &d, 1); } while (!(d.buttons & SCE_CTRL_CROSS)); }
}
// true = hay datos y se puede seguir
bool prepara_datos(const std::string& ruta, bool espanol)
{
    SceIoStat st; if (sceIoGetstat((ruta + "/juego.pak").c_str(), &st) >= 0) return true;
    Pantalla p; p.es = espanol; p.abre(); std::string origen = ruta + "/game", error; bool ok = false;
    if (!conv::hay_originales(origen)) error = espanol ? "Faltan los archivos del juego" : "Game files are missing";
    else ok = conv::todo(origen, ruta, "app0:fuentes", avance, &p, error);
    if (!ok)
    {
        FILE* f = fopen((ruta + "/conversion_fallo.txt").c_str(), "w"); if (f) { fprintf(f, "%s\n", error.c_str()); fclose(f); }
        bool faltan = !conv::hay_originales(origen);
        for (int i = 0; i < 3; i++) p.pinta(error, faltan ? (espanol ? "Copia Alina of the Arena_Data y Localization en ux0:data/alina/game/" : "Copy Alina of the Arena_Data and Localization to ux0:data/alina/game/") : "", espanol ? "Pulsa ✕ para salir" : "Press ✕ to exit", -1);
        espera_salir();
    }
    p.cierra(); return ok;
}
#endif
