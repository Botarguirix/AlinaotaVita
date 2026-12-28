// Letras. (1) Las que Unity crea sobre la marcha (tildes, kana, cirilico...) dibujadas con la fuente original del juego y puestas
// en su atlas, como tools/datos/letras.py. (2) Las 15 fuentes comunes del menu MODS, como tools/datos/fuentes.py.
#include "conv.h"
#include "conv_arbol.h"
#include "conv_serie.h"
#include <map>
#include <set>
#include <math.h>
#include <dirent.h>
#include <algorithm>
#if __has_include(<ft2build.h>)
#include <ft2build.h>
#include FT_FREETYPE_H
#define CON_LETRAS 1
#endif
namespace conv {
namespace {
struct J { std::vector<J> v; std::vector<const char*> k; double d = 0; std::string s; size_t ini = 0, fin = 0;
    const J& operator[](const char* n) const { static const J nada; for (size_t i = 0; i < k.size(); i++) if (!strcmp(k[i], n)) return v[i]; return nada; } };
static int clase_serie(const std::string& n) { for (size_t i = 0; i < sizeof SERIE / sizeof *SERIE; i++) if (!SERIE[i].b && n == SERIE[i].a) return i; return -1; }
static void junta(const std::string& s, std::set<uint32_t>& q) // letras de un texto UTF-8
{
    for (size_t i = 0; i < s.size();) { uint8_t c = s[i]; int n = c < 0x80 ? 0 : c >> 5 == 6 ? 1 : c >> 4 == 14 ? 2 : c >> 3 == 30 ? 3 : -1; uint32_t u = n <= 0 ? (n ? 0xFFFD : c) : c & (0x3F >> n); i++; for (int j = 0; j < n && i < s.size() && (s[i] & 0xC0) == 0x80; j++) u = u << 6 | (s[i++] & 63); q.insert(u); }
}
struct Serie { // lee un MonoBehaviour con la forma que calculo el traductor; q recibe las letras de todos sus textos
    Lector r; std::set<uint32_t>* q;
    bool prim(const std::string& t, double& d)
    {
        if (t == "Boolean" || t == "Byte") d = r.u8(); else if (t == "SByte") d = r.num<int8_t>(); else if (t == "Char" || t == "UInt16") d = r.num<uint16_t>(); else if (t == "Int16") d = r.num<int16_t>();
        else if (t == "Int32") d = r.i32(); else if (t == "UInt32") d = r.u32(); else if (t == "Single") d = r.num<float>(); else if (t == "Int64") d = (double)r.i64(); else if (t == "UInt64") d = (double)r.num<uint64_t>(); else if (t == "Double") d = r.num<double>(); else return false;
        return true;
    }
    size_t cuenta() { int32_t n = r.i32(); if (n < 0 || (size_t)n > r.n - r.p) r.ok = false, n = 0; return n; }
    void t(const std::string& tipo, int prof, J& o)
    {
        if (!r.ok) return;
        if (prim(tipo, o.d)) { r.alinea(); return; }
        if (tipo == "String") { o.s = r.cad(); if (q) junta(o.s, *q); return; }
        if (tipo == "PPtr") { r.i32(); o.d = (double)r.i64(); return; }
        if (tipo[0] == '[') { std::string e = tipo.substr(1); size_t n = cuenta(); double x; Serie prueba{ Lector(r.b, r.n, r.p), nullptr }; if (prueba.prim(e, x)) { for (size_t i = 0; i < n && r.ok; i++) prim(e, x); r.alinea(); return; } o.v.resize(n); for (size_t i = 0; i < n && r.ok; i++) t(e, prof, o.v[i]); return; }
        if (tipo[0] == '{') { if (prof <= 9) campos(tipo.substr(1), prof + 1, o); return; }
        if (tipo.compare(0, 12, "UnityEngine.") == 0)
        {
            std::string n = tipo.substr(12);
            static const struct { const char* n; int k; } V[] = { { "Vector2",2 }, { "Vector3",3 }, { "Vector4",4 }, { "Rect",4 }, { "Quaternion",4 }, { "Matrix4x4",16 }, { "Color",4 }, { "Color32",1 }, { "LayerMask",1 }, { "Vector2Int",2 }, { "Vector3Int",3 }, { "RectInt",4 }, { "Bounds",6 }, { "RectOffset",4 }, { "Hash128",4 } };
            for (auto& v : V) if (n == v.n) { r.salta(4 * v.k); return; }
            if (n == "AnimationCurve") { size_t k = cuenta(); r.salta(k * 28 + 12); return; }
            if (n == "Gradient") { r.salta(32 * 4 + 16 * 2 + 4 + 2); r.alinea(); return; }
        }
        r.ok = false;
    }
    void campos(const std::string& clase, int prof, J& o)
    {
        int c = clase_serie(clase); if (c < 0) { r.ok = false; return; }
        for (size_t i = c + 1; i < sizeof SERIE / sizeof *SERIE && SERIE[i].b && r.ok; i++) { o.k.push_back(SERIE[i].a); o.v.emplace_back(); o.v.back().ini = r.p; t(SERIE[i].b, prof, o.v.back()); o.v.back().fin = r.p; }
    }
    // un objeto entero: GameObject, activo, script, nombre y sus campos
    bool objeto(const std::string& clase, std::string& nombre, J& d) { r.i32(); r.i64(); r.u8(); r.alinea(); r.i32(); r.i64(); nombre = r.cad(); campos(clase, 0, d); return r.ok; }
};
}
bool fuente_listas(const uint8_t* b, size_t n, size_t pos[2][3])
{
    Serie s{ Lector(b, n), nullptr }; std::string nom; J d; if (!s.objeto("TMPro.TMP_FontAsset", nom, d)) return false;
    const char* k[2] = { "m_GlyphTable", "m_CharacterTable" }; for (int i = 0; i < 2; i++) { const J& x = d[k[i]]; if (!x.fin) return false; pos[i][0] = x.ini; pos[i][1] = x.fin; pos[i][2] = x.v.size(); if (x.fin - x.ini - 4 != x.v.size() * (i ? 16 : 48)) return false; }
    return true;
}
#ifdef CON_LETRAS
namespace {
const int TAM = 42, PAD = 9, K = 8;
// distancia (con signo, como la guarda TextMeshPro) desde el centro de cada pixel de salida hasta el borde del dibujo a (ancho aw, alto ah)
static void distancia(const std::vector<uint8_t>& a, int aw, int ah, int W, int H, double medio, Bytes& o)
{
    const int C = (PAD + 1) * K; int cw = aw / C + 2, chh = ah / C + 2; std::vector<std::vector<std::pair<float, float>>> caja((size_t)cw * chh);
    auto pon = [&](float y, float x) { caja[(size_t)(y / C) * cw + (size_t)(x / C)].push_back({ y, x }); };
    for (int y = 0; y < ah; y++) for (int x = 0; x < aw; x++) { uint8_t v = a[(size_t)y * aw + x]; if (y && v != a[(size_t)(y - 1) * aw + x]) pon(y, x + .5f); if (x && v != a[(size_t)y * aw + x - 1]) pon(y + .5f, x); }
    o.assign((size_t)W * H, 0);
    for (int j = 0; j < H; j++) for (int i = 0; i < W; i++)
    {
        float Y = (j + medio) * K, X = (i + medio) * K, mejor = 1e12f; int cy = (int)(Y / C), cx = (int)(X / C);
        for (int u = std::max(0, cy - 1); u <= std::min(chh - 1, cy + 1); u++) for (int v = std::max(0, cx - 1); v <= std::min(cw - 1, cx + 1); v++) for (auto& p : caja[(size_t)u * cw + v]) { float dy = p.first - Y, dx = p.second - X, d = dy * dy + dx * dx; if (d < mejor) mejor = d; }
        float D = sqrtf(mejor) / K; int yy = (int)Y, xx = (int)X; bool dentro = yy < ah && xx < aw && a[(size_t)yy * aw + xx]; if (!dentro) D = -D;
        float v = (.5f + D / (2 * (PAD + 1))) * 255 + .5f; o[(size_t)(H - 1 - j) * W + i] = v < 0 ? 0 : v > 255 ? 255 : (uint8_t)v; // de abajo arriba
    }
}
struct Tinta { std::vector<uint8_t> a; int x0 = 0, y0 = 0, w = 0, h = 0; double avance = 0; }; // recorte a lo pintado, respecto al punto de escritura
static bool tinta(FT_Face f, uint32_t u, Tinta& t)
{
    t = Tinta(); if (FT_Load_Char(f, u, FT_LOAD_DEFAULT)) return false; t.avance = f->glyph->advance.x / 64.0; if (FT_Render_Glyph(f->glyph, FT_RENDER_MODE_NORMAL)) return false;
    FT_Bitmap& b = f->glyph->bitmap; int x0 = 1 << 30, y0 = 1 << 30, x1 = -1, y1 = -1; for (int y = 0; y < (int)b.rows; y++) for (int x = 0; x < (int)b.width; x++) if (b.buffer[y * b.pitch + x]) { x0 = std::min(x0, x); x1 = std::max(x1, x + 1); y0 = std::min(y0, y); y1 = std::max(y1, y + 1); }
    if (x1 < 0) return false; t.w = x1 - x0; t.h = y1 - y0; t.x0 = f->glyph->bitmap_left + x0; t.y0 = -f->glyph->bitmap_top + y0; t.a.resize((size_t)t.w * t.h); for (int y = 0; y < t.h; y++) memcpy(&t.a[(size_t)y * t.w], b.buffer + (y + y0) * b.pitch + x0, t.w);
    return true;
}
static int suelo(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
struct Glifo { uint32_t u; int w = 0, h = 0; Bytes px; float me[5] = {}; };
static void dibuja(FT_Face f, uint32_t u, Glifo& g)
{
    g.u = u; Tinta t; bool hay = tinta(f, u, t); g.me[4] = (float)(t.avance / K); if (!hay) return;
    int x1 = t.x0 + t.w, y1 = t.y0 + t.h, gx = suelo(t.x0, K), gy = suelo(t.y0, K), GX = -suelo(-x1, K), GY = -suelo(-y1, K), w = GX - gx, h = GY - gy, m = (PAD + 1) * K, aw = w * K + 2 * m, ah = h * K + 2 * m;
    std::vector<uint8_t> a((size_t)aw * ah, 0); for (int y = 0; y < t.h; y++) for (int x = 0; x < t.w; x++) a[(size_t)(y + t.y0 - gy * K + m) * aw + x + t.x0 - gx * K + m] = t.a[(size_t)y * t.w + x] > 127;
    g.w = w + 2 * PAD; g.h = h + 2 * PAD; distancia(a, aw, ah, g.w, g.h, 1.5, g.px);
    g.me[0] = (float)((x1 - t.x0) / (double)K); g.me[1] = (float)((y1 - t.y0) / (double)K); g.me[2] = (float)(t.x0 / (double)K); g.me[3] = (float)(-t.y0 / (double)K);
}
struct Hueco { int x, y, w, h; double by; };
// Fuente del juego en sharedassets0: su identificador, su forma y los datos que hacen falta
struct Activa { int64_t pid = 0; J d; size_t p = 0, tam = 0; };
static bool activa(const Archivo& A, const std::map<int64_t, std::string>& clases, Activa& r)
{
    for (auto& o : A.o) if (o.clase == 114 && o.tam >= 28)
    {
        int64_t sp; memcpy(&sp, &A.b[o.p + 20], 8); auto c = clases.find(sp); if (c == clases.end() || c->second != "TMPro.TMP_FontAsset") continue;
        Serie s{ Lector(A.b.data() + o.p, o.tam), nullptr }; std::string nom; J d; if (s.objeto(c->second, nom, d) && nom.find("NotoSans") != std::string::npos) { r.pid = o.pid; r.d = d; return true; }
    }
    return false;
}
static void textos_json(const std::string& t, std::set<uint32_t>& q) // las cadenas que son valores (no los nombres)
{
    for (size_t i = 0; i < t.size(); i++)
    {
        if (t[i] != '"') continue; std::string s; size_t j = i + 1;
        for (; j < t.size() && t[j] != '"'; j++)
        {
            if (t[j] != '\\' || j + 1 >= t.size()) { s += t[j]; continue; }
            char c = t[++j]; if (c == 'n') s += '\n'; else if (c == 't') s += '\t'; else if (c == 'r') s += '\r'; else if (c == 'b') s += '\b'; else if (c == 'f') s += '\f';
            else if (c == 'u' && j + 4 < t.size()) { uint32_t u = strtoul(t.substr(j + 1, 4).c_str(), 0, 16); j += 4; if (u < 0x80) s += (char)u; else if (u < 0x800) { s += (char)(0xC0 | u >> 6); s += (char)(0x80 | (u & 63)); } else { s += (char)(0xE0 | u >> 12); s += (char)(0x80 | (u >> 6 & 63)); s += (char)(0x80 | (u & 63)); } }
            else s += c;
        }
        size_t k = j + 1; while (k < t.size() && (t[k] == ' ' || t[k] == '\t' || t[k] == '\r' || t[k] == '\n')) k++;
        if (k >= t.size() || t[k] != ':') junta(s, q); i = j;
    }
}
static void textos_carpeta(const std::string& ruta, std::set<uint32_t>& q)
{
    DIR* d = opendir(ruta.c_str()); if (!d) return;
    while (dirent* e = readdir(d))
    {
        std::string n = e->d_name; if (n == "." || n == "..") continue; std::string r = ruta + "/" + n;
        if (DIR* s = opendir(r.c_str())) { closedir(s); textos_carpeta(r, q); }
        else if (n.size() > 5 && n.compare(n.size() - 5, 5, ".json") == 0) { Bytes b; if (lee_archivo(r, b)) textos_json(std::string(b.begin(), b.end()), q); }
    }
    closedir(d);
}
// --- fuentes del menu MODS: cada letra latina y rusa redibujada dentro del hueco que ya ocupa en el atlas
static std::vector<uint8_t> reduce(const Tinta& t, int an, int al) // Lanczos 3, como el de PIL
{
    auto eje = [](int de, int a, std::vector<int>& ini, std::vector<std::vector<float>>& c) {
        double esc = (double)de / a, f = std::max(esc, 1.0), sop = 3 * f; ini.resize(a); c.resize(a);
        auto sinc = [](double x) { if (x == 0) return 1.0; x *= M_PI; return sin(x) / x; };
        for (int i = 0; i < a; i++) { double cen = (i + .5) * esc; int x0 = std::max(0, (int)(cen - sop + .5)), x1 = std::min(de, (int)(cen + sop + .5)); double total = 0; ini[i] = x0; c[i].clear(); for (int x = x0; x < x1; x++) { double d = (x - cen + .5) / f, w = d > -3 && d < 3 ? sinc(d) * sinc(d / 3) : 0; c[i].push_back((float)w); total += w; } if (total) for (float& w : c[i]) w = (float)(w / total); } };
    std::vector<int> ix, iy; std::vector<std::vector<float>> cx, cy; eje(t.w, an, ix, cx); eje(t.h, al, iy, cy);
    auto byte = [](float v) { return v < 0 ? 0 : v > 255 ? 255 : (uint8_t)(v + .5f); };
    std::vector<uint8_t> m((size_t)an * t.h), o((size_t)an * al);
    for (int y = 0; y < t.h; y++) for (int i = 0; i < an; i++) { float v = 0; for (size_t j = 0; j < cx[i].size(); j++) v += cx[i][j] * t.a[(size_t)y * t.w + ix[i] + j]; m[(size_t)y * an + i] = byte(v); }
    for (int i = 0; i < al; i++) for (int x = 0; x < an; x++) { float v = 0; for (size_t j = 0; j < cy[i].size(); j++) v += cy[i][j] * m[(size_t)(iy[i] + j) * an + x]; o[(size_t)i * an + x] = byte(v); }
    return o;
}
static bool una_fuente(FT_Library lib, const std::string& ruta, const std::vector<std::pair<uint32_t, Hueco>>& H, const std::string& sal)
{
    Bytes ttf; FT_Face f; if (!lee_archivo(ruta, ttf) || FT_New_Memory_Face(lib, ttf.data(), ttf.size(), 0, &f)) return false;
    FT_Set_Pixel_Sizes(f, 0, 400); int altoH = 0; for (auto& h : H) if (h.first == 'H') altoH = h.second.h; Tinta t;
    if (!altoH || !tinta(f, 'H', t)) { FT_Done_Face(f); return false; }
    double esc = (double)altoH * K / t.h; Bytes out; uint32_t n = 0;
    for (auto& par : H)
    {
        uint32_t u = par.first; const Hueco& h = par.second; if (!FT_Get_Char_Index(f, u) || !tinta(f, u, t)) continue;
        double arr = t.y0 * esc, aba = (t.y0 + t.h) * esc; int techo = (int)floor(-h.by) * K, suelo_ = techo + h.h * K, an = std::min(std::max(1, (int)nearbyint(t.w * esc)), h.w * K); arr = std::max(arr, (double)techo); aba = std::min(aba, (double)suelo_);
        if (aba - arr < K) continue;
        int al = std::max(1, (int)nearbyint(aba - arr)), W = h.w + 2 * PAD, Q = h.h + 2 * PAD, gw = W * K, gh = Q * K, px = PAD * K + (h.w * K - an) / 2, py = PAD * K + (int)nearbyint(arr - techo);
        std::vector<uint8_t> im = reduce(t, an, al), g((size_t)gw * gh, 0); bool hay = false;
        for (int y = 0; y < al && py + y < gh; y++) for (int x = 0; x < an && px + x < gw; x++) if (im[(size_t)y * an + x] > 127) g[(size_t)(py + y) * gw + px + x] = 1, hay = true;
        if (!hay) continue;
        Bytes d; distancia(g, gw, gh, W, Q, .5, d); uint16_t c[4] = { (uint16_t)(h.x - PAD), (uint16_t)(h.y - PAD), (uint16_t)W, (uint16_t)Q }; out.insert(out.end(), (uint8_t*)c, (uint8_t*)c + 8); out.insert(out.end(), d.begin(), d.end()); n++;
    }
    FT_Done_Face(f);
    uint8_t cab[8]; memcpy(cab, "ALET", 4); memcpy(cab + 4, &n, 4); return escribe(sal, cab, 8, out.data(), out.size());
}
static bool fuentes_mods(const Activa& F, const Bytes& tablas, const std::string& origen, const std::string& destino, Avance avance, void* ctx, std::string& error)
{
    std::map<uint32_t, Hueco> todo; std::map<uint32_t, const J*> G; for (auto& g : F.d["m_GlyphTable"].v) G[(uint32_t)g["m_Index"].d] = &g;
    for (auto& c : F.d["m_CharacterTable"].v) { auto g = G.find((uint32_t)c["m_GlyphIndex"].d); if (g == G.end()) continue; const J& r = (*g->second)["m_GlyphRect"]; if (r["m_Width"].d == 0) continue; const J& m = (*g->second)["m_Metrics"]; todo[(uint32_t)c["m_Unicode"].d] = { (int)r["m_X"].d, (int)r["m_Y"].d, (int)r["m_Width"].d, (int)r["m_Height"].d, m["m_HorizontalBearingY"].d }; }
    uint32_t n; memcpy(&n, &tablas[8], 4); std::map<uint32_t, Hueco> nuevas;
    for (uint32_t i = 0; i < n; i++) { const uint8_t* g = &tablas[12 + 48 * (size_t)i]; const uint8_t* c = &tablas[12 + 48 * (size_t)n + 16 * (size_t)i]; float me[5]; int32_t r[4]; uint32_t u; memcpy(me, g + 4, 20); memcpy(r, g + 24, 16); memcpy(&u, c + 4, 4); if (r[2]) todo[u] = { r[0], r[1], r[2], r[3], me[3] }; }
    std::vector<uint32_t> quiere; for (uint32_t u = 33; u < 0x180; u++) quiere.push_back(u); for (uint32_t u = 0x400; u < 0x460; u++) quiere.push_back(u); for (uint32_t u : { 0x201Cu, 0x201Du, 0x201Eu, 0x2018u, 0x2019u, 0x2013u, 0x2014u, 0x2026u, 0x2022u, 0x20ACu, 0x2122u }) quiere.push_back(u);
    std::vector<std::pair<uint32_t, Hueco>> H; for (uint32_t u : quiere) { auto i = todo.find(u); if (i != todo.end()) H.push_back(*i); }
    std::vector<std::string> L; if (DIR* d = opendir(origen.c_str())) { while (dirent* e = readdir(d)) { std::string s = e->d_name; if (s.size() > 4 && s.compare(s.size() - 4, 4, ".ttf") == 0) L.push_back(s); } closedir(d); }
    std::sort(L.begin(), L.end()); FT_Library lib; if (FT_Init_FreeType(&lib)) { error = "FreeType no arranca"; return false; }
    int hechas = 0;
    for (auto& s : L)
    {
        if (avance && !avance(ctx, "Fuentes", hechas++, L.size())) { error = "cancelado"; return false; }
        std::string nom = s.substr(0, s.size() - 4); for (char& c : nom) if (c == ' ') c = '_';
        if (!una_fuente(lib, origen + "/" + s, H, destino + "/fuentes/" + nom + ".let")) { error = "no puedo preparar la fuente " + s; return false; }
    }
    FT_Done_FreeType(lib); return true;
}
}
bool letras(const std::string& datos, const std::string& loc, const std::string& destino, Avance avance, void* ctx, Bytes& tablas, std::string& error, const std::string& ttfs)
{
    std::map<int64_t, std::string> clases;
    { Archivo G; if (!abre(datos, "globalgamemanagers.assets", G)) { error = "no puedo leer globalgamemanagers.assets"; return false; }
      for (auto& o : G.o) if (o.clase == 115) { Val v; if (!lee_arbol(G.b.data() + o.p, o.tam, 115, v)) { error = "script ilegible"; return false; } std::string ns = v["m_Namespace"].s; clases[o.pid] = (ns.empty() ? "" : ns + ".") + v["m_ClassName"].s; } }
    Archivo A; if (!abre(datos, "sharedassets0.assets", A)) { error = "no puedo leer sharedassets0.assets"; return false; }
    Activa F; if (!activa(A, clases, F)) { error = "no encuentro la fuente del juego"; return false; }
    Bytes otf; for (auto& o : A.o) if (o.clase == 128) { const uint8_t* b = A.b.data() + o.p; for (size_t i = 0; i + 4 <= o.tam && otf.empty(); i++) if (!memcmp(b + i, "OTTO", 4)) otf.assign(b + i, b + o.tam); if (!otf.empty()) break; }
    FT_Library lib; FT_Face f; if (otf.empty() || FT_Init_FreeType(&lib) || FT_New_Memory_Face(lib, otf.data(), otf.size(), 0, &f) || FT_Set_Pixel_Sizes(f, 0, TAM * K)) { error = "no puedo abrir la fuente del juego"; return false; }
    std::set<uint32_t> q;
    for (uint32_t u = 0xA1; u < 0x180; u++) q.insert(u); for (uint32_t u = 0x401; u < 0x460; u++) q.insert(u); for (uint32_t u = 0x3041; u < 0x3097; u++) q.insert(u); for (uint32_t u = 0x30A1; u < 0x30FF; u++) q.insert(u);
    junta("\xc2\xa0“”„‘’–—…«»•€™、。「」『』・ー〜！？（）：；，．％＋－×÷→←↑↓★☆○●◎△▲▽▼□■◆◇", q);
    textos_carpeta(loc, q);
    for (int a = 2; a < 7; a++) // textos fijos de las escenas (creditos y demas)
    {
        Archivo S; if (!abre(datos, ARCHIVOS[a], S)) { error = "no puedo leer las escenas"; return false; }
        for (auto& o : S.o) if (o.clase == 114 && o.tam >= 28)
        {
            int64_t sp; memcpy(&sp, &S.b[o.p + 20], 8); auto c = clases.find(sp); if (c == clases.end() || clase_serie(c->second) < 0) continue;
            std::set<uint32_t> t; Serie s{ Lector(S.b.data() + o.p, o.tam), &t }; std::string nom; J d; if (!s.objeto(c->second, nom, d)) continue;
            std::set<uint32_t> n; junta(nom, n); for (uint32_t u : t) q.insert(u);
        }
    }
    for (auto& c : F.d["m_CharacterTable"].v) q.erase((uint32_t)c["m_Unicode"].d);
    std::vector<uint32_t> pide; for (uint32_t u : q) if (u > 32 && u != 0xFFFD && u != 0xFEFF && u != 0x200B && !(u >= 0xD800 && u < 0xF900) && (FT_Get_Char_Index(f, u) || u == 0x3000)) pide.push_back(u);
    std::vector<Glifo> L(pide.size()); for (size_t i = 0; i < pide.size(); i++) { if (avance && !(i & 31) && !avance(ctx, "Letras", i, pide.size())) { error = "cancelado"; return false; } dibuja(f, pide[i], L[i]); }
    FT_Done_Face(f); FT_Done_FreeType(lib);
    // atlas original y sitio libre
    int W = F.d["m_AtlasWidth"].d, Hh = F.d["m_AtlasHeight"].d; if (F.d["m_AtlasTextures"].v.empty()) { error = "fuente sin atlas"; return false; } int64_t ap = (int64_t)F.d["m_AtlasTextures"].v[0].d;
    Bytes px; for (auto& o : A.o) if (o.pid == ap && o.clase == 28) { Val v; if (!lee_arbol(A.b.data() + o.p, o.tam, 28, v)) break; const Val& s = v["m_StreamData"]; if (s["size"].e()) lee_trozo(datos + "/" + s["path"].s, s["offset"].e(), s["size"].e(), px); else px.assign(v["image data"].s.begin(), v["image data"].s.end()); }
    if (px.size() < (size_t)W * Hh) { error = "no encuentro el atlas de letras"; return false; } px.resize((size_t)W * Hh);
    std::vector<uint8_t> lleno((size_t)W * Hh, 0);
    for (auto& r : F.d["m_UsedGlyphRects"].v) { int x = r["m_X"].d, y = r["m_Y"].d, w = r["m_Width"].d, h = r["m_Height"].d; for (int j = std::max(0, y - 1); j < std::min(Hh, y + h + 1); j++) for (int i = std::max(0, x - 1); i < std::min(W, x + w + 1); i++) lleno[(size_t)j * W + i] = 1; }
    std::vector<uint32_t> ii((size_t)(W + 1) * (Hh + 1), 0); for (int y = 0; y < Hh; y++) for (int x = 0; x < W; x++) ii[(size_t)(y + 1) * (W + 1) + x + 1] = ii[(size_t)y * (W + 1) + x + 1] + ii[(size_t)(y + 1) * (W + 1) + x] - ii[(size_t)y * (W + 1) + x] + lleno[(size_t)y * W + x];
    auto suma = [&](int x, int y) { return ii[(size_t)y * (W + 1) + x]; };
    std::stable_sort(L.begin(), L.end(), [](const Glifo& a, const Glifo& b) { return a.h > b.h; });
    Bytes gl, ct; auto mete = [](Bytes& v, const void* d, size_t n) { v.insert(v.end(), (const uint8_t*)d, (const uint8_t*)d + n); };
    uint32_t n = 0; const uint32_t ix = 1 << 20; int x = 0, y = 0, alto = 0;
    for (auto& g : L)
    {
        int32_t r[4] = { 0, 0, 0, 0 };
        if (g.w)
        {
            int w = g.w, h = g.h; bool ok = false;
            while (y + h <= Hh) { if (x + w > W) { x = 0; y += alto; alto = 0; continue; } if (!alto) alto = h; if (suma(x + w, y + h) - suma(x + w, y) - suma(x, y + h) + suma(x, y) == 0) { ok = true; break; } x += 8; }
            if (!ok) continue;
            for (int j = 0; j < h; j++) memcpy(&px[(size_t)(y + j) * W + x], &g.px[(size_t)j * w], w);
            r[0] = x + PAD; r[1] = y + PAD; r[2] = w - 2 * PAD; r[3] = h - 2 * PAD; x += w;
        }
        uint32_t id = ix + n; float uno = 1; int32_t cero = 0, tipo = 1; mete(gl, &id, 4); mete(gl, g.me, 20); mete(gl, r, 16); mete(gl, &uno, 4); mete(gl, &cero, 4);
        mete(ct, &tipo, 4); mete(ct, &g.u, 4); mete(ct, &id, 4); mete(ct, &uno, 4); n++;
    }
    tablas.clear(); mete(tablas, &F.pid, 8); mete(tablas, &n, 4); tablas.insert(tablas.end(), gl.begin(), gl.end()); tablas.insert(tablas.end(), ct.begin(), ct.end());
    uint32_t cab[5]; memcpy(cab, "ATEX", 4); cab[1] = W; cab[2] = Hh; cab[3] = 8; cab[4] = px.size();
    if (!escribe(destino + "/img/sharedassets0_" + std::to_string(ap) + ".tex", cab, 20, px.data(), px.size())) { error = "no puedo escribir el atlas de letras"; return false; }
    return ttfs.empty() || fuentes_mods(F, tablas, ttfs, destino, avance, ctx, error);
}
#else
bool letras(const std::string&, const std::string&, const std::string&, Avance, void*, Bytes&, std::string& error, const std::string&) { error = "compilado sin FreeType"; return false; }
#endif
}
