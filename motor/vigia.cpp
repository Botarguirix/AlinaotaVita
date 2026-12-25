// Si algo se queda colgado o falla, dice en que funciones estaba.
#ifdef _WIN32
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
static HANDLE hp; static volatile long latido; static uintptr_t base() { return (uintptr_t)GetModuleHandle(0); }
static void pila(uintptr_t ip, uintptr_t* p, int max) { uintptr_t b = base(); IMAGE_NT_HEADERS* n = (IMAGE_NT_HEADERS*)(b + ((IMAGE_DOS_HEADER*)b)->e_lfanew); uintptr_t f = b + n->OptionalHeader.SizeOfCode + 0x1000, img = 0x140000000ull; fprintf(stderr, "COLGADO:"); if (ip) fprintf(stderr, " %llx", (unsigned long long)(ip - b + img)); MEMORY_BASIC_INFORMATION m; VirtualQuery(p, &m, sizeof m); uintptr_t* e = (uintptr_t*)((char*)m.BaseAddress + m.RegionSize); for (int k = 0; p < e && k < max; p++) if (*p > b + 0x1000 && *p < f) { fprintf(stderr, " %llx", (unsigned long long)(*p - 1 - b + img)); k++; } fprintf(stderr, "\n"); fflush(stderr); }
static DWORD WINAPI mira(void* s) { int q = 0; long a = -1; for (;;) { Sleep(1000); if (latido == a) q++; else { q = 0; a = latido; } if (q >= (int)(intptr_t)s) break; } SuspendThread(hp); CONTEXT c = {}; c.ContextFlags = CONTEXT_FULL; GetThreadContext(hp, &c); pila(c.Rip, (uintptr_t*)c.Rsp, 60); _exit(9); }
static LONG WINAPI fallo(EXCEPTION_POINTERS* e) { fprintf(stderr, "[fallo] codigo %lx direccion %llx\n", e->ExceptionRecord->ExceptionCode, (unsigned long long)(e->ExceptionRecord->NumberParameters > 1 ? e->ExceptionRecord->ExceptionInformation[1] : 0)); pila(e->ContextRecord->Rip, (uintptr_t*)e->ContextRecord->Rsp, 60); _exit(8); }
#include <signal.h>
static void aborta(int) { uintptr_t x; pila(0, &x, 60); _exit(7); }
static LONG WINAPI primero(EXCEPTION_POINTERS* e) { DWORD c = e->ExceptionRecord->ExceptionCode; return c == EXCEPTION_ACCESS_VIOLATION || c == EXCEPTION_STACK_OVERFLOW || c == EXCEPTION_ILLEGAL_INSTRUCTION || c == EXCEPTION_INT_DIVIDE_BY_ZERO ? fallo(e) : EXCEPTION_CONTINUE_SEARCH; }
__attribute__((noinline)) void traza(const char* q) { static uintptr_t vis[24]; static int v; uintptr_t h = 0, *p = (uintptr_t*)&q, b = base(); int k = 0; for (int i = 0; i < 160 && k < 7; i++) if (p[i] > b + 0x1000 && p[i] < b + 0x4000000) { h = h * 31 + p[i]; k++; } for (int i = 0; i < v; i++) if (vis[i] == h) return; if (v >= 24) return; vis[v++] = h; pila(0, p, 24); }
void vigia_late() { latido++; }
void vigia(int seg) { DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &hp, 0, FALSE, DUPLICATE_SAME_ACCESS); AddVectoredExceptionHandler(1, primero); signal(SIGABRT, aborta); ULONG g = 65536; SetThreadStackGuarantee(&g); CreateThread(0, 0, mira, (void*)(intptr_t)seg, 0, 0); }
#else
void traza(const char*) {}
void vigia(int) {}
void vigia_late() {}
#endif
