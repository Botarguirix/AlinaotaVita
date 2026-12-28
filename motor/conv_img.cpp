// Texturas -> .tex ('ATEX', ancho, alto, formato, tamano, datos). DXT y A8 van tal cual; lo demas a RGBA, y el BC7 grande a BC3.
#include "conv.h"
#include "conv_tablas.h"
#include <math.h>
#include <algorithm>
namespace conv {
static void bc7_bloque(const uint8_t* d, uint8_t out[16][4])
{
    static const uint8_t M[8][10] = { { 3,4,0,0,4,0,1,0,3,0 }, { 2,6,0,0,6,0,0,1,3,0 }, { 3,6,0,0,5,0,0,0,2,0 }, { 2,6,0,0,7,0,1,0,2,0 }, { 1,0,2,1,5,6,0,0,2,3 }, { 1,0,2,0,7,8,0,0,2,2 }, { 1,0,0,0,7,7,1,0,4,0 }, { 2,6,0,0,5,5,1,0,2,0 } };
    static const uint8_t W2[] = { 0,21,43,64 }, W3[] = { 0,9,18,27,37,46,55,64 }, W4[] = { 0,4,9,13,17,21,26,30,34,38,43,47,51,55,60,64 };
    int pos = 0; auto bits = [&](int n) { uint32_t v = 0; for (int i = 0; i < n; i++, pos++) v |= (uint32_t)((d[pos >> 3] >> (pos & 7)) & 1) << i; return v; };
    int modo = 0; while (modo < 8 && !bits(1)) modo++; if (modo == 8) { memset(out, 0, 64); return; }
    const uint8_t* m = M[modo]; int ns = m[0], part = bits(m[1]), rot = bits(m[2]), sel = bits(m[3]), cb = m[4], ab = m[5]; uint32_t e[6][4];
    for (int c = 0; c < 3; c++) for (int i = 0; i < ns * 2; i++) e[i][c] = bits(cb);
    for (int i = 0; i < ns * 2; i++) e[i][3] = ab ? bits(ab) : 255;
    if (m[6] || m[7]) { int pb[6]; if (m[6]) for (int i = 0; i < ns * 2; i++) pb[i] = bits(1); else for (int i = 0; i < ns; i++) pb[i * 2] = pb[i * 2 + 1] = bits(1);
        for (int i = 0; i < ns * 2; i++) { for (int c = 0; c < 3; c++) e[i][c] = e[i][c] << 1 | pb[i]; if (ab) e[i][3] = e[i][3] << 1 | pb[i]; } cb++; if (ab) ab++; }
    for (int i = 0; i < ns * 2; i++) { for (int c = 0; c < 3; c++) e[i][c] = e[i][c] << (8 - cb) | e[i][c] >> (2 * cb - 8); if (ab) e[i][3] = e[i][3] << (8 - ab) | e[i][3] >> (2 * ab - 8); }
    int sub[16], ancla[3] = { 0, 0, 0 };
    for (int i = 0; i < 16; i++) sub[i] = ns == 1 ? 0 : ns == 2 ? (BC7_P2[part] >> (i * 2)) & 3 : (BC7_P3[part] >> (i * 2)) & 3;
    if (ns == 2) ancla[1] = BC7_A2_1[part]; else if (ns == 3) { ancla[1] = BC7_A3_1[part]; ancla[2] = BC7_A3_2[part]; }
    int i1[16], i2[16], n1 = m[8], n2 = m[9];
    for (int i = 0; i < 16; i++) i1[i] = bits(n1 - (i == ancla[sub[i]] ? 1 : 0));
    if (n2) for (int i = 0; i < 16; i++) i2[i] = bits(n2 - (i == 0 ? 1 : 0));
    auto peso = [&](int n, int i) { return n == 2 ? W2[i] : n == 3 ? W3[i] : W4[i]; };
    for (int i = 0; i < 16; i++)
    {
        int wc = peso(n1, i1[i]), wa = wc; if (n2) { wa = peso(n2, i2[i]); if (sel) std::swap(wc, wa); }
        const uint32_t *a = e[sub[i] * 2], *b = e[sub[i] * 2 + 1];
        for (int c = 0; c < 4; c++) { int w = c < 3 ? wc : wa; out[i][c] = (uint8_t)(((64 - w) * a[c] + w * b[c] + 32) >> 6); }
        if (rot) std::swap(out[i][rot - 1], out[i][3]);
    }
}
// BC3: alfa por minimo y maximo; color por el eje principal de los pixeles que se ven, con un ajuste por minimos cuadrados
static uint16_t a565(const float* c) { auto q = [](float v, int m) { int x = (int)(v * m / 255 + .5f); return x < 0 ? 0 : x > m ? m : x; }; return q(c[0], 31) << 11 | q(c[1], 63) << 5 | q(c[2], 31); }
static void de565(uint16_t v, int* c) { int r = v >> 11, g = v >> 5 & 63, b = v & 31; c[0] = r << 3 | r >> 2; c[1] = g << 2 | g >> 4; c[2] = b << 3 | b >> 2; }
static uint32_t reparte(const uint8_t p[16][4], uint16_t c0, uint16_t c1, long* error)
{
    int P[4][3]; de565(c0, P[0]); de565(c1, P[1]); for (int k = 0; k < 3; k++) { P[2][k] = (2 * P[0][k] + P[1][k]) / 3; P[3][k] = (P[0][k] + 2 * P[1][k]) / 3; }
    uint32_t idx = 0; long E = 0;
    for (int i = 0; i < 16; i++) { long mejor = 1L << 30; int q = 0; for (int j = 0; j < 4; j++) { long d = 0; for (int k = 0; k < 3; k++) { int x = p[i][k] - P[j][k]; d += x * x; } if (d < mejor) { mejor = d; q = j; } } idx |= (uint32_t)q << (i * 2); E += mejor * (p[i][3] + 1); }
    *error = E; return idx;
}
static void bc3_bloque(const uint8_t p[16][4], uint8_t* o)
{
    int lo = 255, hi = 0; for (int i = 0; i < 16; i++) { lo = std::min<int>(lo, p[i][3]); hi = std::max<int>(hi, p[i][3]); }
    o[0] = hi; o[1] = lo; uint64_t ia = 0;
    if (hi > lo) for (int i = 0; i < 16; i++) { int t = ((p[i][3] - lo) * 7 + (hi - lo) / 2) / (hi - lo); int q = t == 7 ? 0 : t == 0 ? 1 : 8 - t; ia |= (uint64_t)q << (i * 3); }
    for (int i = 0; i < 6; i++) o[2 + i] = ia >> (i * 8);
    float med[3] = {}, peso = 0; for (int i = 0; i < 16; i++) { float w = p[i][3] + 1; peso += w; for (int k = 0; k < 3; k++) med[k] += w * p[i][k]; } for (int k = 0; k < 3; k++) med[k] /= peso;
    float C[3][3] = {}; for (int i = 0; i < 16; i++) { float w = p[i][3] + 1; for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) C[a][b] += w * (p[i][a] - med[a]) * (p[i][b] - med[b]); }
    float v[3] = { 1, 1, 1 }; for (int it = 0; it < 6; it++) { float u[3]; for (int a = 0; a < 3; a++) u[a] = C[a][0] * v[0] + C[a][1] * v[1] + C[a][2] * v[2]; float m = fmaxf(fabsf(u[0]), fmaxf(fabsf(u[1]), fabsf(u[2]))); if (m < 1e-6f) break; for (int a = 0; a < 3; a++) v[a] = u[a] / m; }
    float mn = 1e9f, mx = -1e9f, nn = v[0] * v[0] + v[1] * v[1] + v[2] * v[2]; for (int i = 0; i < 16; i++) { float t = ((p[i][0] - med[0]) * v[0] + (p[i][1] - med[1]) * v[1] + (p[i][2] - med[2]) * v[2]) / nn; mn = fminf(mn, t); mx = fmaxf(mx, t); }
    float A[3], B[3]; for (int k = 0; k < 3; k++) { A[k] = med[k] + mx * v[k]; B[k] = med[k] + mn * v[k]; }
    uint16_t c0 = a565(A), c1 = a565(B); long err; uint32_t idx = reparte(p, c0, c1, &err);
    for (int vuelta = 0; vuelta < 2; vuelta++)
    {
        static const float F[4] = { 1, 0, 2.f / 3, 1.f / 3 }; float aa = 0, ab = 0, bb = 0, ax[3] = {}, bx[3] = {};
        for (int i = 0; i < 16; i++) { float a = F[idx >> (i * 2) & 3], b = 1 - a, w = p[i][3] + 1; aa += w * a * a; ab += w * a * b; bb += w * b * b; for (int k = 0; k < 3; k++) { ax[k] += w * a * p[i][k]; bx[k] += w * b * p[i][k]; } }
        float det = aa * bb - ab * ab; if (fabsf(det) < 1e-4f) break; for (int k = 0; k < 3; k++) { A[k] = (ax[k] * bb - bx[k] * ab) / det; B[k] = (bx[k] * aa - ax[k] * ab) / det; }
        uint16_t n0 = a565(A), n1 = a565(B); long e2; uint32_t i2 = reparte(p, n0, n1, &e2); if (e2 >= err) break; c0 = n0; c1 = n1; idx = i2; err = e2;
    }
    if (c0 < c1) { std::swap(c0, c1); idx ^= 0x55555555; } else if (c0 == c1) idx = 0;
    memcpy(o + 8, &c0, 2); memcpy(o + 10, &c1, 2); memcpy(o + 12, &idx, 4);
}
bool imagenes(const std::string& datos, const std::string& destino, Avance avance, void* ctx, std::string& error)
{
    struct T { int archivo; int64_t pid; int w, h, f; uint64_t off; uint32_t tam; std::string ruta; size_t dentro; uint32_t ndentro; };
    std::vector<T> L;
    for (int a = 0; a < 8; a++)
    {
        Archivo A; if (!abre(datos, ARCHIVOS[a], A)) { error = std::string("no puedo leer ") + ARCHIVOS[a]; return false; }
        for (auto& o : A.o) if (o.clase == 28)
        {
            Lector r(A.b.data(), o.p + o.tam, o.p); T t; t.archivo = a; t.pid = o.pid; r.cad(); r.i32(); r.u8(); r.u8(); r.alinea();
            t.w = r.i32(); t.h = r.i32(); r.i32(); r.i32(); t.f = r.i32(); r.i32(); r.salta(4); r.alinea(); r.i32(); r.i32(); r.i32(); r.salta(24); r.i32(); r.i32(); uint32_t pl = r.u32(); r.salta(pl); r.alinea();
            t.ndentro = r.u32(); t.dentro = r.p; r.salta(t.ndentro); r.alinea(); t.off = (uint64_t)r.i64(); t.tam = r.u32(); t.ruta = r.cad();
            if (!r.ok) { error = "textura ilegible"; return false; }
            if (t.w) L.push_back(t);
        }
    }
    int hechas = 0;
    for (auto& t : L)
    {
        if (avance && !avance(ctx, "Imágenes", hechas++, L.size())) { error = "cancelado"; return false; }
        const char* nom = ARCHIVOS[t.archivo]; const char* q = strrchr(nom, '/'); std::string base = q ? q + 1 : nom;
        Bytes d; if (t.tam) { if (!lee_trozo(datos + "/" + t.ruta, t.off, t.tam, d)) { error = "falta " + t.ruta; return false; } }
        else if (!lee_trozo(datos + "/" + nom, t.dentro, t.ndentro, d)) { error = "textura sin datos"; return false; }
        size_t w = t.w, h = t.h, n = ((w + 3) / 4) * ((h + 3) / 4), px = w * h; int F = 32; Bytes o;
        size_t pide = t.f == 10 ? n * 8 : t.f == 12 || t.f == 25 ? n * 16 : t.f == 1 ? px : t.f == 3 ? px * 3 : px * 4;
        if (d.size() < pide) { error = "datos cortos en una textura"; return false; }
        if (t.f == 10) { F = 1; o.assign(d.begin(), d.begin() + n * 8); }
        else if (t.f == 12) { F = 5; o.assign(d.begin(), d.begin() + n * 16); }
        else if (t.f == 1) { F = 8; o.assign(d.begin(), d.begin() + px); }
        else if (t.f == 25 && px > 4096)
        {
            // fila de bloques a fila de bloques, para no tener la imagen entera en memoria; los bordes se repiten hasta multiplo de 4
            F = 5; o.resize(n * 16); size_t bw = (w + 3) / 4, bh = (h + 3) / 4; std::vector<uint8_t> fila(bw * 64);
            for (size_t by = 0; by < bh; by++)
            {
                for (size_t bx = 0; bx < bw; bx++) { uint8_t p[16][4], e[16][4]; bc7_bloque(&d[(by * bw + bx) * 16], p); for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { size_t sx = std::min<size_t>(bx * 4 + x, w - 1) - bx * 4, sy = std::min<size_t>(by * 4 + y, h - 1) - by * 4; memcpy(e[y * 4 + x], p[sy * 4 + sx], 4); } bc3_bloque(e, &o[(by * bw + bx) * 16]); }
            }
        }
        else
        {
            o.resize(px * 4);
            if (t.f == 25) { size_t bw = (w + 3) / 4; for (size_t b = 0; b < n; b++) { uint8_t p[16][4]; bc7_bloque(&d[b * 16], p); for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { size_t X = b % bw * 4 + x, Y = b / bw * 4 + y; if (X < w && Y < h) memcpy(&o[(Y * w + X) * 4], p[y * 4 + x], 4); } } }
            else if (t.f == 4) memcpy(o.data(), d.data(), px * 4);
            else if (t.f == 5) for (size_t i = 0; i < px; i++) { o[i * 4] = d[i * 4 + 1]; o[i * 4 + 1] = d[i * 4 + 2]; o[i * 4 + 2] = d[i * 4 + 3]; o[i * 4 + 3] = d[i * 4]; }
            else if (t.f == 3) for (size_t i = 0; i < px; i++) { memcpy(&o[i * 4], &d[i * 3], 3); o[i * 4 + 3] = 255; }
            else if (t.f == 14) for (size_t i = 0; i < px; i++) { o[i * 4] = d[i * 4 + 2]; o[i * 4 + 1] = d[i * 4 + 1]; o[i * 4 + 2] = d[i * 4]; o[i * 4 + 3] = d[i * 4 + 3]; }
            else { error = "formato de textura desconocido " + std::to_string(t.f); return false; }
        }
        uint32_t cab[5]; memcpy(cab, "ATEX", 4); cab[1] = t.w; cab[2] = t.h; cab[3] = F; cab[4] = o.size();
        if (!escribe(destino + "/img/" + base.substr(0, base.find('.')) + "_" + std::to_string(t.pid) + ".tex", cab, 20, o.data(), o.size())) { error = "no puedo escribir una imagen (¿espacio libre?)"; return false; }
    }
    return true;
}
}
