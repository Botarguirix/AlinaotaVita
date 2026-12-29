// Version de PC: ventana, teclado, raton, mando y guiones de prueba (pulsaciones y capturas en cuadros fijos).
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "unity.h"
#include "gl.h"
#include "plat.h"
#include "guion.h"
#include <stdio.h>
#include <string.h>
#define X(t, n) t n;
GLF(X)
#undef X
extern std::string ruta_datos, ruta_guardado; static SDL_Window* v; static SDL_GameController* mando; extern bool salir, son_calla; static float rue; static bool cerrado;
int pruebas(void*, const std::string&);
void captura(const std::string& n) { std::vector<uint8_t> p(pantW * pantH * 4); glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(0, 0, pantW, pantH, GL_BGRA, GL_UNSIGNED_BYTE, p.data()); SDL_Surface* s = SDL_CreateRGBSurface(0, pantW, pantH, 24, 0xFF0000, 0xFF00, 0xFF, 0); for (int y = 0; y < pantH; y++) { uint8_t* d = (uint8_t*)s->pixels + y * s->pitch; const uint8_t* o = &p[(pantH - 1 - y) * pantW * 4]; for (int x = 0; x < pantW; x++) memcpy(d + x * 3, o + x * 4, 3); } SDL_SaveBMP(s, n.c_str()); SDL_FreeSurface(s); }
bool arch_lee(const std::string&, std::string&);
void entrada_lee(EstEnt& e)
{
    if (guion) return guion_entrada(e);
    const uint8_t* k = SDL_GetKeyboardState(0); e.bot = 0; auto t = [&](int s, int b) { if (k[s]) e.bot |= b; }; t(SDL_SCANCODE_UP, B_ARR); t(SDL_SCANCODE_DOWN, B_ABA); t(SDL_SCANCODE_LEFT, B_IZQ); t(SDL_SCANCODE_RIGHT, B_DER); t(SDL_SCANCODE_X, B_SUR); t(SDL_SCANCODE_C, B_ESTE); t(SDL_SCANCODE_Z, B_OESTE); t(SDL_SCANCODE_V, B_NORTE); t(SDL_SCANCODE_Q, B_L); t(SDL_SCANCODE_W, B_R); t(SDL_SCANCODE_RETURN, B_START); t(SDL_SCANCODE_BACKSPACE, B_SELECT); e.ls = e.rs = {};
    int x, y; uint32_t m = SDL_GetMouseState(&x, &y); e.raton = { (float)x, (float)(pantH - y) }; e.rb = (m & SDL_BUTTON_LMASK ? 1 : 0) | (m & SDL_BUTTON_RMASK ? 2 : 0); e.rueda = rue; rue = 0; if (mando) { static const std::pair<SDL_GameControllerButton, int> T[] = { { SDL_CONTROLLER_BUTTON_A, B_SUR }, { SDL_CONTROLLER_BUTTON_B, B_ESTE }, { SDL_CONTROLLER_BUTTON_X, B_OESTE }, { SDL_CONTROLLER_BUTTON_Y, B_NORTE }, { SDL_CONTROLLER_BUTTON_DPAD_UP, B_ARR }, { SDL_CONTROLLER_BUTTON_DPAD_DOWN, B_ABA }, { SDL_CONTROLLER_BUTTON_DPAD_LEFT, B_IZQ }, { SDL_CONTROLLER_BUTTON_DPAD_RIGHT, B_DER }, { SDL_CONTROLLER_BUTTON_LEFTSHOULDER, B_L }, { SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, B_R }, { SDL_CONTROLLER_BUTTON_START, B_START }, { SDL_CONTROLLER_BUTTON_BACK, B_SELECT } }; for (auto& q : T) if (SDL_GameControllerGetButton(mando, q.first)) e.bot |= q.second; auto ej = [&](SDL_GameControllerAxis a) { float f = SDL_GameControllerGetAxis(mando, a) / 32767.f; return fabsf(f) < .2f ? 0 : f; }; e.ls = { ej(SDL_CONTROLLER_AXIS_LEFTX), -ej(SDL_CONTROLLER_AXIS_LEFTY) }; e.rs = { ej(SDL_CONTROLLER_AXIS_RIGHTX), -ej(SDL_CONTROLLER_AXIS_RIGHTY) }; }
}
static void SDLCALL pide(void*, uint8_t* d, int n) { son_mezcla((int16_t*)d, n / 4); } void plat_sonido() { SDL_AudioSpec a{}; a.freq = 48000; a.format = AUDIO_S16SYS; a.channels = 2; a.samples = 1024; a.callback = pide; if (SDL_OpenAudio(&a, 0) == 0) SDL_PauseAudio(0); else registro("[sonido] %s\n", SDL_GetError()); }
bool plat_sigue() { SDL_Event e; while (SDL_PollEvent(&e)) { if (e.type == SDL_QUIT) cerrado = true; if (e.type == SDL_MOUSEWHEEL) rue += e.wheel.y; } return !cerrado; }
extern bool vuelcaD; void vuelca(const char*); extern bool robot_on, salta_dibujo; void plat_medida() {} void plat_muestra() { vuelcaD = false; if (guion) for (auto& p : pasos) if (p.c == cuadro) { if (p.q == "foto") captura(p.a); else if (p.q == "arbol") vuelca(p.a.c_str()); else if (p.q == "ordenes") vuelcaD = true; else if (p.q == "fin") cerrado = true; } cuadro++; if (!salta_dibujo) SDL_GL_SwapWindow(v); static bool ligero = getenv("LIGERO"); /* partidas automaticas: solo se dibuja alrededor de las fotos */ if (ligero && robot_on) { salta_dibujo = cuadro % 60 != 0; for (auto& p : pasos) if (p.q == "foto" && p.c - cuadro >= 0 && p.c - cuadro < 4) salta_dibujo = false; } }
int main(int c, char** a)
{
    void* base; ruta_datos = "work/datos"; ruta_guardado = "work/guardado_pc"; if (c > 2 && !strcmp(a[1], "prueba")) return pruebas(&base, a[2]); float paso = 0; for (int i = 1; i < c; i++) { if (!strcmp(a[i], "-guion")) { paso = 1.f / (getenv("PASO") ? atoi(getenv("PASO")) : 60); std::string t; arch_lee(a[++i], t); guion_lee(t); } if (!strcmp(a[i], "-guardado")) ruta_guardado = a[++i]; if (!strcmp(a[i], "-calla")) son_calla = true; if (!strcmp(a[i], "-idioma")) { extern int idioma_sistema; idioma_sistema = atoi(a[++i]); } }
    SDL_SetMainReady(); SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER); SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8); SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1); v = SDL_CreateWindow("Alina of the Arena", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, pantW, pantH, SDL_WINDOW_OPENGL | (guion ? SDL_WINDOW_HIDDEN : 0)); if (!SDL_GL_CreateContext(v)) { registro("[gl] %s\n", SDL_GetError()); return 2; } SDL_GL_SetSwapInterval(guion ? 0 : 1);
#define X(t, n) { const char* s = #n; if (!strncmp(s, "p_", 2)) s += 2; n = (t)SDL_GL_GetProcAddress(s); }
    GLF(X)
#undef X
    for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_IsGameController(i)) { mando = SDL_GameControllerOpen(i); break; } registro("[pc] %s\n", glGetString(GL_RENDERER)); int r = juego(&base, paso); return r;
}
