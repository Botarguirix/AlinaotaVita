// Mensajes de diagnostico: en PC por la consola; en la Vita se añaden a un archivo y se cierra cada vez (no se pierden si algo se cuelga).
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
// La misma linea seguida solo se anota tres veces: hay fallos del propio juego que se repiten en cada cuadro y escribirlos en la tarjeta daria tirones.
static bool repetida(const char* b) { static char ant[256]; static int n; if (!strncmp(ant, b, sizeof ant - 1)) return ++n > 3; strncpy(ant, b, sizeof ant - 1); n = 1; return false; }
#ifdef __vita__
#include <psp2/io/fcntl.h>
const char* registro_ruta = "ux0:data/alina/registro.txt"; static int lineas;
void registro(const char* f, ...) { char b[1024]; va_list v; va_start(v, f); vsnprintf(b, sizeof b, f, v); va_end(v); if (repetida(b) || ++lineas > 4000) return; SceUID h = sceIoOpen(registro_ruta, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0777); if (h >= 0) { sceIoWrite(h, b, strlen(b)); sceIoClose(h); } }
#else
void registro(const char* f, ...) { char b[4096]; va_list v; va_start(v, f); vsnprintf(b, sizeof b, f, v); va_end(v); if (repetida(b)) return; fputs(b, stderr); fflush(stderr); }
#endif
