// Version de Vita: pantalla, botones, tactil (como raton), sonido y guiones de prueba.
#include "unity.h"
#include "gl.h"
#include "plat.h"
#include "guion.h"
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/audioout.h>
#include <psp2/power.h>
#include <psp2/apputil.h>
#include <psp2/system_param.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/io/stat.h>
#include <psp2/io/fcntl.h>
#include <stdlib.h>
#include <string.h>
int _newlib_heap_size_user = 176 * 1024 * 1024; unsigned int sceUserMainThreadStackSize = 4 * 1024 * 1024;
extern std::string ruta_datos, ruta_guardado; extern bool salir, vuelcaD; bool arch_lee(const std::string&, std::string&); void vuelca(const char*); int pruebas(void*, const std::string&); static bool cerrado;
static float eje(uint8_t v) { float f = (v - 127.5f) / 127.5f; return fabsf(f) < .25f ? 0 : f; }
void entrada_lee(EstEnt& e)
{
    if (guion) return guion_entrada(e);
    SceCtrlData c; memset(&c, 0, sizeof c); sceCtrlPeekBufferPositive(0, &c, 1); static const std::pair<uint32_t, int> T[] = { { SCE_CTRL_CROSS, B_SUR }, { SCE_CTRL_CIRCLE, B_ESTE }, { SCE_CTRL_SQUARE, B_OESTE }, { SCE_CTRL_TRIANGLE, B_NORTE }, { SCE_CTRL_UP, B_ARR }, { SCE_CTRL_DOWN, B_ABA }, { SCE_CTRL_LEFT, B_IZQ }, { SCE_CTRL_RIGHT, B_DER }, { SCE_CTRL_START, B_START } };
    e.bot = 0; for (auto& t : T) if (c.buttons & t.first) e.bot |= t.second;
    // SELECT mantenido convierte L y R en los gatillos L2 y R2 que la Vita no tiene
    static bool usado, antesS; bool sel = c.buttons & SCE_CTRL_SELECT; if (sel) { if (c.buttons & SCE_CTRL_LTRIGGER) { e.bot |= B_LT; usado = true; } if (c.buttons & SCE_CTRL_RTRIGGER) { e.bot |= B_RT; usado = true; } } else { if (c.buttons & SCE_CTRL_LTRIGGER) e.bot |= B_L; if (c.buttons & SCE_CTRL_RTRIGGER) e.bot |= B_R; }
    if (antesS && !sel && !usado) e.bot |= B_SELECT; if (!sel) usado = false; antesS = sel;
    e.ls = { eje(c.lx), -eje(c.ly) }; e.rs = { eje(c.rx), -eje(c.ry) };
    // Un dedo = raton con boton izquierdo; dos dedos = boton derecho. Al soltar, el raton espera ahi unos cuadros y se retira.
    SceTouchData t; memset(&t, 0, sizeof t); sceTouchPeek(SCE_TOUCH_PORT_FRONT, &t, 1); static int quieto = 99; static uint8_t rb; if (t.reportNum > 0) { float x = t.report[0].x * .5f, y = t.report[0].y * .5f; e.raton = { x, pantH - y }; if (quieto > 0) { quieto = 0; rb = 0; } else rb = t.reportNum > 1 || rb == 2 ? 2 : 1; } else { rb = 0; if (++quieto == 6) e.raton = { -100, -100 }; } e.rb = rb;
}
static int hiloSon(SceSize, void*) { int p = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM, 1024, 48000, SCE_AUDIO_OUT_MODE_STEREO); if (p < 0) { registro("[sonido] puerto %x\n", p); return 0; } static int16_t b[2][2048] __attribute__((aligned(64))); for (int i = 0;; i ^= 1) { son_mezcla(b[i], 1024); sceAudioOutOutput(p, b[i]); } }
void captura(const std::string& n) { std::vector<uint8_t> p(pantW * pantH * 4); glReadPixels(0, 0, pantW, pantH, GL_RGBA, GL_UNSIGNED_BYTE, p.data()); SceUID f = sceIoOpen(n.c_str(), SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777); if (f >= 0) { sceIoWrite(f, p.data(), p.size()); sceIoClose(f); } }
void plat_sonido() { SceUID h = sceKernelCreateThread("sonido", hiloSon, 64, 0x10000, 0, SCE_KERNEL_CPU_MASK_USER_1, 0); if (h >= 0) sceKernelStartThread(h, 0, 0); }
// Carga de cada nucleo y memoria grafica desde la medida anterior
void plat_medida()
{
    static uint64_t q[4], t0; SceKernelSystemInfo i; memset(&i, 0, sizeof i); i.size = sizeof i; int r = sceKernelGetSystemInfo(&i); uint64_t t = sceKernelGetSystemTimeWide(); float c[4];
    for (int k = 0; k < 4; k++) { uint64_t v; memcpy(&v, &i.cpuInfo[k].idleClock, 8); c[k] = r < 0 || !t0 ? -1 : 100 - 100.f * (v - q[k]) / (t - t0); q[k] = v; } t0 = t;
    registro("[nucleos] %.0f %.0f %.0f %.0f %%, relojes %d/%d, vitaGL usa VRAM %d y RAM %d MiB\n", c[0], c[1], c[2], c[3], scePowerGetArmClockFrequency(), scePowerGetGpuClockFrequency(), (int)((vglMemTotal(VGL_MEM_VRAM) - vglMemFree(VGL_MEM_VRAM)) >> 20), (int)((vglMemTotal(VGL_MEM_RAM) - vglMemFree(VGL_MEM_RAM)) >> 20));
}
bool plat_sigue() { return !cerrado; }
// 60 fps mientras llegue; si la carga aprieta, 30 fijos (decision del usuario, 28-12). La logica usa el tiempo real: la velocidad del juego no cambia.
// Baja: 6 cuadros tarde en un tramo de 60. Sube: tras 10 s con una media de menos de 11 ms de trabajo y no mas de 1 de cada 10 por encima de 14.
// Si vuelve a caer enseguida, la siguiente espera se dobla (hasta 160 s) para que no vaya saltando.
extern int plat_fps;
static void ritmo()
{
    static uint64_t libre, antes, suma; static int tramo, tarde, espera = 300, a60 = 100000; uint64_t t = sceKernelGetSystemTimeWide();
    int antes_fps = plat_fps;
    if (plat_fps == 60) { if (antes && t - antes > 20000) tarde++; tramo++; a60++; if (tarde >= 6) { plat_fps = 30; espera = a60 < 600 ? (espera < 4800 ? espera * 2 : espera) : 300; suma = 0; } if (tramo == 60 || tarde >= 6) tramo = tarde = 0; }
    else { uint64_t w = libre ? t - libre : 0; suma += w; if (w > 14000) tarde++; if (++tramo >= espera) { if (suma / tramo < 11000 && tarde * 10 <= tramo) { plat_fps = 60; a60 = 0; } suma = 0; tramo = tarde = 0; } }
    if (plat_fps != antes_fps) { eglSwapInterval(0, plat_fps == 30 ? 2 : 1); registro("[ritmo] a %d fps\n", plat_fps); } // un cuadro cada uno o dos refrescos
    antes = t; vglSwapBuffers(GL_FALSE); libre = sceKernelGetSystemTimeWide();
}
void plat_muestra() { vuelcaD = false; if (guion) for (auto& p : pasos) if (p.c == cuadro) { if (p.q == "foto") captura(ruta_datos + "/" + p.a.substr(p.a.rfind('/') + 1) + ".rgba"), registro("[foto] %s\n", p.a.c_str()); else if (p.q == "arbol") vuelca((ruta_datos + "/arbol.txt").c_str()); else if (p.q == "ordenes") vuelcaD = true; else if (p.q == "fin") cerrado = true; } cuadro++; ritmo(); }
// datos.paq: todos los datos en un archivo (tools/datos/paquete.py). Se desempaqueta una vez, se comprueba y se borra; si falla, se conserva para reintentar
static bool desempaca()
{
    std::string r = ruta_datos + "/datos.paq"; SceUID f = sceIoOpen(r.c_str(), SCE_O_RDONLY, 0); if (f < 0) return true;
    uint64_t t0 = sceKernelGetSystemTimeWide(); static uint8_t b[1 << 18]; uint32_t c[3]; int hechos = 0; bool ok = sceIoRead(f, c, 8) == 8 && !memcmp(c, "APQ1", 4); uint32_t n = ok ? c[1] : 0;
    for (uint32_t i = 0; ok && i < n; i++)
    {
        char q[256]; if (sceIoRead(f, c, 12) != 12 || c[0] >= sizeof q || sceIoRead(f, q, c[0]) != (int)c[0]) { ok = false; break; } q[c[0]] = 0; if (strstr(q, "..")) { ok = false; break; }
        std::string d = ruta_datos + "/" + q; for (size_t k = ruta_datos.size() + 1; (k = d.find('/', k)) != std::string::npos; k++) sceIoMkdir(d.substr(0, k).c_str(), 0777);
        SceUID o = sceIoOpen(d.c_str(), SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777); if (o < 0) { registro("[paquete] no puedo crear %s: %x\n", q, o); ok = false; break; }
        uint32_t x = 1, y = 0; for (uint32_t m = c[1]; ok && m;) { int l = sceIoRead(f, b, m < sizeof b ? m : sizeof b); if (l <= 0 || sceIoWrite(o, b, l) != l) { ok = false; break; } for (int k = 0; k < l;) { int h = k + 5552 < l ? k + 5552 : l; for (; k < h; k++) { x += b[k]; y += x; } x %= 65521; y %= 65521; } m -= l; }
        sceIoClose(o); if (ok && (y << 16 | x) != c[2]) ok = false; if (!ok) registro("[paquete] fallo en %s\n", q); else hechos++;
    }
    sceIoClose(f); registro("[paquete] %d de %u archivos en %.1f s\n", hechos, n, (sceKernelGetSystemTimeWide() - t0) * 1e-6); if (ok) sceIoRemove(r.c_str()); return ok;
}
bool prepara_datos(const std::string& ruta, bool espanol);
int main()
{
    void* base; ruta_datos = "ux0:data/alina"; ruta_guardado = "ux0:data/alina/guardado";
#ifdef PRUEBAS
    ruta_guardado = "ux0:data/alina/guardado_pruebas"; // las pruebas no tocan la partida del jugador
#endif
    sceIoMkdir("ux0:data", 0777); sceIoMkdir("ux0:data/alina", 0777); std::string t;
    // Idioma de la consola -> numeros de idioma de Unity; los que el juego no trae quedan en ingles. Solo cuenta la primera vez: luego manda la opcion guardada
    { extern int idioma_sistema; SceAppUtilInitParam ip; SceAppUtilBootParam bp; memset(&ip, 0, sizeof ip); memset(&bp, 0, sizeof bp); sceAppUtilInit(&ip, &bp); int l = -1; sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_LANG, &l); idioma_sistema = l == SCE_SYSTEM_PARAM_LANG_SPANISH ? 34 : l == SCE_SYSTEM_PARAM_LANG_GERMAN ? 15 : l == SCE_SYSTEM_PARAM_LANG_JAPANESE ? 22 : l == SCE_SYSTEM_PARAM_LANG_KOREAN ? 23 : l == SCE_SYSTEM_PARAM_LANG_RUSSIAN ? 30 : l == SCE_SYSTEM_PARAM_LANG_CHINESE_S ? 40 : l == SCE_SYSTEM_PARAM_LANG_CHINESE_T ? 41 : 10; if (arch_lee(ruta_datos + "/idioma.txt", t)) idioma_sistema = atoi(t.c_str()); registro("idioma de la consola %d, del juego %d\n", l, idioma_sistema); }
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE); sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START); sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(), SCE_KERNEL_CPU_MASK_USER_0);
    registro("relojes CPU %d GPU %d bus %d\n", scePowerGetArmClockFrequency(), scePowerGetGpuClockFrequency(), scePowerGetBusClockFrequency());
    if (!desempaca()) { registro("[fin] datos incompletos\n"); sceKernelExitProcess(1); }
#ifdef PRUEBAS
    if (arch_lee(ruta_datos + "/pruebas.txt", t)) { int r = pruebas(&base, ruta_datos + "/ref"); registro("pruebas %d\n", r); sceKernelExitProcess(0); }
    if (arch_lee(ruta_datos + "/guion.txt", t)) guion_lee(t);
    extern double aviso_lento; aviso_lento = .02;
#endif // la version para jugar a mano no tiene guiones, recorridos ni botones automaticos
    SceKernelFreeMemorySizeInfo m; m.size = sizeof m; sceKernelGetFreeMemorySize(&m); registro("[memoria] libre RAM %d MiB, VRAM %d MiB, continua %d MiB\n", m.size_user >> 20, m.size_cdram >> 20, m.size_phycont >> 20);
    // vitaGL solo se queda con 40 MiB de RAM: reservar mas cuesta arranque y no hace falta
    int q = m.size_user - (40 << 20); vglInitWithCustomThreshold(0, pantW, pantH, q > 0 ? q : 0, 0, m.size_phycont, 0, SCE_GXM_MULTISAMPLE_NONE); sceKernelGetFreeMemorySize(&m); registro("[memoria] tras graficos: RAM %d MiB, VRAM %d MiB\n", m.size_user >> 20, m.size_cdram >> 20);
    // Cerrar el logo de vitaGL antes de crear sombreadores: usa otro contexto grafico y, si se solapan, Vita3K deja de dibujar
    for (int k = 0; k < 3; k++) { glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); glViewport(0, 0, pantW, pantH); vglSwapBuffers(GL_FALSE); }
    { extern int idioma_sistema; if (!prepara_datos(ruta_datos, idioma_sistema == 34)) sceKernelExitProcess(0); }
    int r = juego(&base, 0); registro("[fin] %d\n", r); sceKernelExitProcess(0); return 0;
}
