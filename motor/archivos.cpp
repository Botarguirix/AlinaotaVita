// Lectura y guardado. Guarda en un archivo nuevo y despues lo cambia por el viejo: un corte no estropea la partida.
#include <string>
#include <vector>
#include <stdio.h>
#ifdef __vita__
#include <psp2/io/fcntl.h>
#include <psp2/io/dirent.h>
#include <psp2/io/stat.h>
static bool lee1(const std::string& p, std::string& s) { SceUID f = sceIoOpen(p.c_str(), SCE_O_RDONLY, 0); if (f < 0) return false; SceOff n = sceIoLseek(f, 0, SCE_SEEK_END); sceIoLseek(f, 0, SCE_SEEK_SET); s.resize(n); SceOff q = 0; while (q < n) { int r = sceIoRead(f, &s[q], n - q); if (r <= 0) break; q += r; } sceIoClose(f); return q == n; }
static bool escribe(const std::string& p, const std::string& s) { SceUID f = sceIoOpen(p.c_str(), SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777); if (f < 0) return false; size_t q = 0; while (q < s.size()) { int r = sceIoWrite(f, s.data() + q, s.size() - q); if (r <= 0) break; q += r; } sceIoSyncByFd(f, 0); sceIoClose(f); return q == s.size(); }
static bool hay1(const std::string& p, bool d) { SceIoStat t; return sceIoGetstat(p.c_str(), &t) >= 0 && (SCE_S_ISDIR(t.st_mode) != 0) == d; }
static void crea1(const std::string& p) { sceIoMkdir(p.c_str(), 0777); }
static void borra1(const std::string& p) { sceIoRemove(p.c_str()); }
static bool mueve(const std::string& a, const std::string& b) { return sceIoRename(a.c_str(), b.c_str()) >= 0; }
static std::vector<std::string> lista1(const std::string& p) { std::vector<std::string> v; SceUID d = sceIoDopen(p.c_str()); if (d < 0) return v; SceIoDirent e = {}; while (sceIoDread(d, &e) > 0) { if (!SCE_S_ISDIR(e.d_stat.st_mode)) v.push_back(p + "/" + e.d_name); e = {}; } sceIoDclose(d); return v; }
#else
#include <filesystem>
namespace fs = std::filesystem; static fs::path P(const std::string& p) { return fs::path((const char8_t*)p.c_str()); }
static FILE* abre(const std::string& p, bool w) {
#ifdef _WIN32
    return _wfopen(P(p).c_str(), w ? L"wb" : L"rb");
#else
    return fopen(p.c_str(), w ? "wb" : "rb");
#endif
}
static bool lee1(const std::string& p, std::string& s) { FILE* f = abre(p, false); if (!f) return false; char b[65536]; size_t n; s.clear(); while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n); fclose(f); return true; }
static bool escribe(const std::string& p, const std::string& s) { FILE* f = abre(p, true); if (!f) return false; bool ok = fwrite(s.data(), 1, s.size(), f) == s.size(); return fclose(f) == 0 && ok; }
static bool hay1(const std::string& p, bool d) { std::error_code e; auto s = fs::status(P(p), e); return d ? fs::is_directory(s) : fs::is_regular_file(s); }
static void crea1(const std::string& p) { std::error_code e; fs::create_directory(P(p), e); }
static void borra1(const std::string& p) { std::error_code e; fs::remove(P(p), e); }
static bool mueve(const std::string& a, const std::string& b) { std::error_code e; fs::rename(P(a), P(b), e); return !e; }
static std::vector<std::string> lista1(const std::string& p) { std::vector<std::string> v; std::error_code e; for (auto& x : fs::directory_iterator(P(p), e)) if (x.is_regular_file()) { auto n = x.path().filename().u8string(); v.push_back(p + "/" + std::string((const char*)n.data(), n.size())); } return v; }
#endif
void arch_crea(const std::string& p) { for (size_t i = 1; i <= p.size(); i++) if (i == p.size() || p[i] == '/' || p[i] == '\\') if (p[i - 1] != ':') crea1(p.substr(0, i)); }
static bool guarda1(const std::string& p, const std::string& s) { std::string t = p + ".tmp", o = p + ".old"; if (!escribe(t, s)) return false; borra1(o); bool habia = hay1(p, false); if (habia && !mueve(p, o)) return false; if (!mueve(t, p)) { if (habia) mueve(o, p); return false; } if (habia) borra1(o); return true; }
// --- Guardar en otro hilo: escribir y asegurar en la tarjeta tarda 0,1-0,2 s y se notaba como un tiron. Se guarda en orden; leer y buscar
// responden con lo que esta en cola; borrar, listar y salir esperan a que no quede nada por escribir (arch_espera).
#include <pthread.h>
#include <deque>
#ifdef __vita__
#include <psp2/kernel/threadmgr.h>
#endif
void registro(const char*, ...);
struct Pend { std::string p, s; }; static std::deque<Pend> porGuardar; static pthread_mutex_t mG = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t cHay = PTHREAD_COND_INITIALIZER, cNada = PTHREAD_COND_INITIALIZER; static int hiloG; // 0 sin crear, 1 en marcha, -1 no se pudo
static void* guardador(void*)
{
#ifdef __vita__
    sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(), SCE_KERNEL_CPU_MASK_USER_2);
#endif
    pthread_mutex_lock(&mG);
    for (;;) {
        while (porGuardar.empty()) pthread_cond_wait(&cHay, &mG);
        Pend& q = porGuardar.front(); pthread_mutex_unlock(&mG); // la cola solo crece por detras: el primero no se mueve
        if (!guarda1(q.p, q.s)) registro("[grave] no se pudo guardar %s\n", q.p.c_str());
        pthread_mutex_lock(&mG); porGuardar.pop_front(); if (porGuardar.empty()) pthread_cond_broadcast(&cNada);
    }
}
void arch_espera() { pthread_mutex_lock(&mG); while (!porGuardar.empty()) pthread_cond_wait(&cNada, &mG); pthread_mutex_unlock(&mG); }
// Lo ultimo que se mando guardar en p, aunque aun no este escrito: el juego lee y busca el archivo justo despues de guardarlo
static bool pendiente(const std::string& p, std::string* s) { pthread_mutex_lock(&mG); bool r = false; for (auto q = porGuardar.rbegin(); !r && q != porGuardar.rend(); ++q) if (q->p == p) { r = true; if (s) *s = q->s; } pthread_mutex_unlock(&mG); return r; }
bool arch_guarda(const std::string& p, const std::string& s)
{
    pthread_mutex_lock(&mG); if (!hiloG) { pthread_t h; pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setstacksize(&a, 65536); hiloG = pthread_create(&h, &a, guardador, 0) ? -1 : 1; }
    if (hiloG > 0) { porGuardar.push_back({ p, s }); pthread_cond_signal(&cHay); } pthread_mutex_unlock(&mG); return hiloG > 0 || guarda1(p, s);
}
bool arch_lee(const std::string& p, std::string& s) { return pendiente(p, &s) || lee1(p, s); }
bool arch_hay(const std::string& p, bool d) { return pendiente(p, 0) ? !d : hay1(p, d); }
void arch_borra(const std::string& p) { arch_espera(); borra1(p); }
std::vector<std::string> arch_lista(const std::string& p) { arch_espera(); return lista1(p); }
