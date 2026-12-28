// Conversion completa: comprueba que la copia es la admitida y deja en destino lo que el motor lee.
#include "conv.h"
#include <dirent.h>
#include <sys/stat.h>
namespace conv {
namespace {
static void sha256(const Bytes& d, char out[65])
{
    static const uint32_t K[64] = { 0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
    uint32_t h[8] = { 0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19 };
    auto ro = [](uint32_t x, int n) { return x >> n | x << (32 - n); };
    size_t n = d.size(), bloques = (n + 9 + 63) / 64;
    for (size_t b = 0; b < bloques; b++)
    {
        uint8_t m[64] = {}; size_t desde = b * 64; if (desde < n) memcpy(m, &d[desde], n - desde < 64 ? n - desde : 64); if (n >= desde && n < desde + 64) m[n - desde] = 0x80;
        if (b == bloques - 1) { uint64_t bits = (uint64_t)n * 8; for (int i = 0; i < 8; i++) m[63 - i] = bits >> (8 * i); }
        uint32_t w[64], v[8]; for (int i = 0; i < 16; i++) w[i] = (uint32_t)m[i * 4] << 24 | m[i * 4 + 1] << 16 | m[i * 4 + 2] << 8 | m[i * 4 + 3];
        for (int i = 16; i < 64; i++) w[i] = w[i - 16] + (ro(w[i - 15], 7) ^ ro(w[i - 15], 18) ^ (w[i - 15] >> 3)) + w[i - 7] + (ro(w[i - 2], 17) ^ ro(w[i - 2], 19) ^ (w[i - 2] >> 10));
        memcpy(v, h, sizeof v);
        for (int i = 0; i < 64; i++) { uint32_t t1 = v[7] + (ro(v[4], 6) ^ ro(v[4], 11) ^ ro(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i], t2 = (ro(v[0], 2) ^ ro(v[0], 13) ^ ro(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2])); for (int j = 7; j > 0; j--) v[j] = v[j - 1]; v[4] += t1; v[0] = t1 + t2; }
        for (int i = 0; i < 8; i++) h[i] += v[i];
    }
    for (int i = 0; i < 8; i++) snprintf(out + i * 8, 9, "%08x", h[i]);
}
static const struct { const char *nombre, *huella; } COPIA[] = { // Steam 1.2.2, build 20395701
    { "globalgamemanagers", "ce31d3f0894264d5f2c2df2f280257036efd8e7f531c02744410e37c35430ccd" },
    { "globalgamemanagers.assets", "0b786e71feb3edc6a001f46d4cf7591411dbfca191863c56edc60f39f900659b" },
    { "resources.assets", "caa812d65a0da7cf81cb26fc60f50866bedc5a381011e49ad38b3e28bf3102da" },
    { "sharedassets0.assets", "e878d73348d8f42654ef7f11bdf94eba96b4d126cfdffbb185df20df1d2e4d62" },
    { "sharedassets1.assets", "dfa2f420b7acb8701764d1493e1b2ff93ba3c0c6966e51aa39132fa8414c7425" },
    { "level0", "195b95a5ccaa57050476d1e492a59eeb4eaabadfaabbd2a51a69fa931759af55" },
    { "level1", "b3d08a973005af878249e5f54a469f496283062afc43a2d6df85ade2949bfac6" } };
static const char* const DATA = "/Alina of the Arena_Data";
static bool es_carpeta(const std::string& r) { DIR* d = opendir(r.c_str()); if (d) closedir(d); return d; }
static void carpeta(const std::string& r) { mkdir(r.c_str()
#ifndef _WIN32
    , 0777
#endif
); }
static bool copia(const std::string& de, const std::string& a, int prof = 0)
{
    DIR* d = opendir(de.c_str()); if (!d || prof > 4) return false; carpeta(a); bool ok = true;
    while (dirent* e = readdir(d))
    {
        std::string n = e->d_name; if (n == "." || n == "..") continue; std::string x = de + "/" + n;
        if (es_carpeta(x)) ok = copia(x, a + "/" + n, prof + 1) && ok;
        else { Bytes b; ok = lee_archivo(x, b) && escribe(a + "/" + n, "", 0, b.data(), b.size()) && ok; }
    }
    closedir(d); return ok;
}
}
bool hay_originales(const std::string& origen) { FILE* f = fopen((origen + DATA + "/globalgamemanagers").c_str(), "rb"); if (f) fclose(f); return f; }
bool todo(const std::string& origen, const std::string& destino, const std::string& carpeta_ttf, Avance avance, void* ctx, std::string& error)
{
    std::string datos = origen + DATA, loc = origen + "/Localization";
    if (!es_carpeta(loc)) { error = "Falta la carpeta Localization junto a Alina of the Arena_Data"; return false; }
    int i = 0;
    for (auto& c : COPIA)
    {
        if (avance && !avance(ctx, "Comprobando la copia", i++, 7)) { error = "cancelado"; return false; }
        Bytes b; if (!lee_archivo(datos + "/" + c.nombre, b)) { error = std::string("Falta el archivo ") + c.nombre; return false; }
        char h[65]; sha256(b, h); if (strcmp(h, c.huella)) { error = std::string("Otra versión del juego o archivo dañado: ") + c.nombre; return false; }
    }
    carpeta(destino); for (const char* s : { "/img", "/son", "/fuentes" }) carpeta(destino + s);
    remove((destino + "/juego.pak").c_str()); // sin el, una conversion a medias se repite
    Bytes t;
    if (!imagenes(datos, destino, avance, ctx, error) || !sonidos(datos, destino, avance, ctx, error) || !letras(datos, loc, destino, avance, ctx, t, error, carpeta_ttf)) return false;
    if (!copia(loc, destino + "/Localization")) { error = "No puedo copiar los textos (¿espacio libre?)"; return false; }
    return escenas(datos, destino, t, avance, ctx, error); // juego.pak lo ultimo: es la señal de que todo acabo
}
}
