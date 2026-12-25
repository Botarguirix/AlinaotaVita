// Mensajes de diagnostico: en PC por la consola; en la Vita se añaden a un archivo y se cierra cada vez (no se pierden si algo se cuelga).
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#ifdef __vita__
#include <psp2/io/fcntl.h>
const char* registro_ruta = "ux0:data/alina/registro.txt"; static int lineas;
void registro(const char* f, ...) { if (++lineas > 4000) return; char b[1024]; va_list v; va_start(v, f); vsnprintf(b, sizeof b, f, v); va_end(v); SceUID h = sceIoOpen(registro_ruta, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0777); if (h >= 0) { sceIoWrite(h, b, strlen(b)); sceIoClose(h); } }
#else
void registro(const char* f, ...) { va_list v; va_start(v, f); vfprintf(stderr, f, v); va_end(v); fflush(stderr); }
#endif
