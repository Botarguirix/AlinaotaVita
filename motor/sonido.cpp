// Sonido: mezcla propia. Los cortos se quedan en memoria; la musica se lee por trozos en otro hilo.
#include "decl.h"
#include "unity.h"
#include <pthread.h>
#include <deque>
#include <algorithm>
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif
#ifdef __vita__
#include <psp2/io/fcntl.h>
#include <psp2/kernel/threadmgr.h>
struct Arq { SceUID f = -1; bool abre(const char* p) { f = sceIoOpen(p, SCE_O_RDONLY, 0); return f >= 0; } int lee(uint32_t o, void* d, int n) { return sceIoPread(f, d, n, o); } ~Arq() { if (f >= 0) sceIoClose(f); } };
#else
struct Arq { FILE* f = 0; bool abre(const char* p) { f = fopen(p, "rb"); return f; } int lee(uint32_t o, void* d, int n) { fseek(f, o, SEEK_SET); return fread(d, 1, n, f); } ~Arq() { if (f) fclose(f); } };
#endif
enum { BLO = 1024, TRO = 48, FS = 48000 };
struct DatSon { std::string ruta; int frec = 0, can = 0, mues = 0, porB = 1, nb = 0; uint32_t tam = 0; bool listo = false, mal = false, corto = false, pedido = false; std::vector<uint8_t> d; };
struct Voz { DatSon* s = 0; Fuente* f = 0; double pos = 0; float vol = 1, tono = 1, gan = 0; bool bucle = false, fin = false, muere = false, espera = true; int grupo = 0; int bl = -1; int16_t pcm[2048 * 2]; Arq* a = 0; struct Tr { int b0 = -1, n = 0; uint8_t d[TRO * BLO]; } * tr = 0; int quiere = -1; ~Voz() { delete a; delete[] tr; } };
static pthread_mutex_t mx = PTHREAD_MUTEX_INITIALIZER; struct Cer { Cer() { pthread_mutex_lock(&mx); } ~Cer() { pthread_mutex_unlock(&mx); } };
static std::vector<Voz*> voces; static std::vector<Voz*> basura; static std::deque<DatSon*> porLeer; static float gGan[4] = { 1, 1, 1, 1 }; double son_cpu, son_pico; int son_voces, son_max; bool son_calla;
static DatSon* dato(ClipSon* c) { if (!c) return 0; if (!c->dat) { auto* d = new DatSon; std::string a = archs[c->arch].nom; size_t p = a.rfind('.'); if (p != std::string::npos) a = a.substr(0, p); d->ruta = ruta_datos + "/son/" + a + "_" + std::to_string(c->pid) + ".snd"; d->mues = c->dur * c->frec; d->frec = c->frec; d->can = c->can; c->dat = d; } return (DatSon*)c->dat; }
static const int16_t PAS[89] = { 7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767 }; static const int8_t IDX[8] = { -1,-1,-1,-1,2,4,6,8 };
// Tabla [indice][4 bits] = salto e indice siguiente: evita calcularlos en cada muestra
static struct TabA { int32_t d[89][16]; uint8_t i[89][16]; TabA() { for (int x = 0; x < 89; x++) for (int q = 0; q < 16; q++) { int st = PAS[x], v = st >> 3, k = x + IDX[q & 7]; if (q & 1) v += st >> 2; if (q & 2) v += st >> 1; if (q & 4) v += st; d[x][q] = q & 8 ? -v : v; i[x][q] = k < 0 ? 0 : k > 88 ? 88 : k; } } } tabA;
static inline int corta16(int v) { return (int16_t)v == v ? v : v < 0 ? -32768 : 32767; }
static void abre(const uint8_t* b, int can, int16_t* o)
{
    const TabA& T = tabA; int p[2], x[2]; for (int c = 0; c < can; c++) { p[c] = (int16_t)(b[0] | b[1] << 8); x[c] = b[2] > 88 ? 88 : b[2]; o[c] = p[c]; b += 4; } int n = BLO - 4 * can; o += can;
#define ME(P, X, Q) { int q_ = Q; P = corta16(P + T.d[X][q_]); X = T.i[X][q_]; }
    if (can == 1) { int P = p[0], X = x[0]; for (int i = 0; i < n; i++) { int q = b[i]; ME(P, X, q & 15) *o++ = P; ME(P, X, q >> 4) *o++ = P; } }
    else for (int c = 0; c < 2; c++) { int P = p[c], X = x[c]; int16_t* w = o + c; for (int i = c * 4; i + 4 <= n; i += 8) for (int j = 0; j < 4; j++, w += 4) { int q = b[i + j]; ME(P, X, q & 15) w[0] = P; ME(P, X, q >> 4) w[2] = P; } }
#undef ME
}
static bool bloque(Voz* v, int b)
{
    if (v->bl == b) return true; DatSon* s = v->s; if (b < 0 || b >= s->nb) return false; if (s->corto) { abre(&s->d[b * BLO], s->can, v->pcm); v->bl = b; return true; } if (!v->tr) return false; for (int i = 0; i < 2; i++) { auto& t = v->tr[i]; if (t.b0 >= 0 && b >= t.b0 && b < t.b0 + t.n) { abre(&t.d[(b - t.b0) * BLO], s->can, v->pcm); v->bl = b; int sg = t.b0 + t.n; if (sg >= s->nb) sg = v->bucle ? 0 : -1; auto& u = v->tr[!i]; if (sg >= 0 && u.b0 != sg) v->quiere = sg; return true; } } v->quiere = b / 1; return false;
}
static inline int16_t suave(float x) { if (x > .9f || x < -.9f) { float a = x < 0 ? -x : x; a = .9f + (a - .9f) / (1 + (a - .9f) * 10); if (a > 1) a = 1; x = x < 0 ? -a : a; } return (int16_t)(x * 32767); }
// Paso final a 16 bits
void pasa16(const float* m, int16_t* out, int n)
{
    int i = 0;
#ifdef __ARM_NEON
    // De 4 en 4 mientras no haya que suavizar un pico; el resto, uno a uno
    if (!son_calla) for (float32x4_t t = vdupq_n_f32(.9f), z = vdupq_n_f32(32767); i + 4 <= n * 2; i += 4) { float32x4_t x = vld1q_f32(m + i); uint32x4_t g = vcagtq_f32(x, t); uint32x2_t h = vorr_u32(vget_low_u32(g), vget_high_u32(g)); if (vget_lane_u64(vreinterpret_u64_u32(h), 0)) { for (int k = i; k < i + 4; k++) out[k] = suave(m[k]); continue; } vst1_s16(out + i, vmovn_s32(vcvtq_s32_f32(vmulq_f32(x, z)))); }
#endif
    for (; i < n * 2; i++) out[i] = son_calla ? 0 : suave(m[i]);
}
int16_t pasa16_uno(float x) { return suave(x); }
void son_mezcla(int16_t* out, int n)
{
    double t0 = ahora(); static float m[2048 * 2]; memset(m, 0, n * 8); { Cer c; int viv = 0; for (size_t k = 0; k < voces.size(); k++) { Voz* v = voces[k]; DatSon* s = v->s; if (v->fin) { voces[k] = voces.back(); voces.pop_back(); basura.push_back(v); k--; continue; } if (s->mal) { v->fin = true; continue; } if (!s->listo) { if (v->muere) v->fin = true; continue; } viv++; float g0 = v->gan, g1 = v->muere ? 0 : v->vol * gGan[v->grupo] * (1.f / 32768); double paso = (double)s->frec / FS * v->tono; if (paso < 0) paso = 0; float dg = (g1 - g0) / n, g = g0; int st = s->can == 2, i = 0; double p = v->pos;
            while (i < n) { if (p >= s->mues) { if (v->bucle && s->mues) p = fmod(p, s->mues); else { v->fin = true; break; } } int q = (int)p, b = q / s->porB, ini = b * s->porB; if (!bloque(v, b)) break; int fb = std::min(s->porB, s->mues - ini); const int16_t* d = v->pcm; float fr = p - ini; float ps = paso; if (!st) while (i < n) { int e = (int)fr; if (e >= fb) break; int e2 = e + 1 < fb ? e + 1 : e; float f = fr - e, x = (d[e] + (d[e2] - d[e]) * f) * g; m[i * 2] += x; m[i * 2 + 1] += x; g += dg; fr += ps; i++; } else while (i < n) { int e = (int)fr; if (e >= fb) break; int e2 = e + 1 < fb ? e + 1 : e; float f = fr - e; m[i * 2] += (d[e * 2] + (d[e2 * 2] - d[e * 2]) * f) * g; m[i * 2 + 1] += (d[e * 2 + 1] + (d[e2 * 2 + 1] - d[e * 2 + 1]) * f) * g; g += dg; fr += ps; i++; } p = ini + (double)fr; if (ps <= 0) break; }
            v->pos = p; v->gan = i ? g1 : g0; if (v->muere) v->fin = true; } son_voces = viv; if (viv > son_max) son_max = viv; }
    pasa16(m, out, n); double d = ahora() - t0; son_cpu += d; if (d > son_pico) son_pico = d;
}
// Hilo de lectura
static void lector1(bool& hizo)
{
    DatSon* s = 0; { Cer c; if (!porLeer.empty()) { s = porLeer.front(); porLeer.pop_front(); } } if (s) { hizo = true; Arq a; uint8_t h[24]; bool ok = a.abre(s->ruta.c_str()) && a.lee(0, h, 24) == 24 && !memcmp(h, "ASND", 4); if (!ok) { Cer c; s->mal = true; return; } int32_t k[5]; memcpy(k, h + 4, 20); s->frec = k[0]; s->can = k[1]; s->mues = k[2]; s->tam = k[4]; s->porB = (BLO - 4 * s->can) * 2 / s->can + 1; s->nb = s->tam / BLO; s->corto = s->tam < 900000; if (s->tam % BLO) s->nb++; if (s->corto) { s->d.resize(s->nb * BLO); a.lee(24, s->d.data(), s->tam); } Cer c; s->listo = true; return; }
    Voz* v = 0; int q = -1; { Cer c; for (Voz* x : voces) if (x->s->listo && !x->s->corto && !x->fin && (x->quiere >= 0 || !x->tr)) { v = x; q = x->quiere >= 0 ? x->quiere : (int)x->pos / x->s->porB; x->quiere = -1; break; } if (v) { if (!v->tr) v->tr = new Voz::Tr[2]; if (!v->a) { v->a = new Arq; } } } if (!v) return; hizo = true;
    // Solo este hilo libera voces, asi que v sigue viva. Se llena el trozo que no contiene el bloque en uso.
    if (
#ifdef __vita__
        v->a->f < 0
#else
        !v->a->f
#endif
        && !v->a->abre(v->s->ruta.c_str())) { Cer c; v->fin = true; return; } int w; { Cer c; w = v->tr[0].b0 >= 0 && v->bl >= v->tr[0].b0 && v->bl < v->tr[0].b0 + v->tr[0].n ? 1 : 0; v->tr[w].b0 = -1; } int r = v->a->lee(24 + q * BLO, v->tr[w].d, TRO * BLO); { Cer c; if (r > 0) { if (r % BLO) memset(v->tr[w].d + r, 0, BLO - r % BLO); v->tr[w].n = (r + BLO - 1) / BLO; v->tr[w].b0 = q; } else v->fin = true; }
}
static void* lector(void*) { for (;;) { bool h = false; lector1(h); { std::vector<Voz*> b; { Cer c; b.swap(basura); } for (Voz* v : b) { if (v->f) { Cer c; if (v->f && v->f->voz == v) v->f->voz = 0; } delete v; } }
#ifdef __vita__
        if (!h) sceKernelDelayThread(5000);
#else
        if (!h) { timespec t{ 0, 5000000 }; nanosleep(&t, 0); }
#endif
    } return 0; }
void son_inicia() { pthread_t t; pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setstacksize(&a, 65536); pthread_create(&t, &a, lector, 0); }
// --- mesa: Master <- InUI <- BGM, Master <- SFX
static float dbUI = 0, dbIni = 0, dbFin = 0, tIr = 0, tDur = 0, dbB = 0, dbS = 0; static float lin(float d) { return d <= -80 ? 0 : powf(10, d / 20); }
void son_paso(float dt) { if (tIr < tDur) { tIr += dt; float k = tDur > 0 ? std::min(1.f, tIr / tDur) : 1; dbUI = dbIni + (dbFin - dbIni) * k; } float a = lin(dbB) * lin(dbUI), b = lin(dbS); Cer c; gGan[1] = lin(dbUI); gGan[2] = a; gGan[3] = b; }
static int grupoN(Nat* g) { return !g ? 0 : g->nom == "BGM" ? 2 : g->nom == "SFX" ? 3 : g->nom == "InUI" ? 1 : 0; }
static void para(Fuente* f) { Cer c; if (Voz* v = (Voz*)f->voz) { v->muere = true; v->f = 0; f->voz = 0; } }
static bool suena(Fuente* f) { Cer c; Voz* v = (Voz*)f->voz; return v && !v->fin; }
static Voz* lanza(Fuente* f, ClipSon* k, float vol, bool bucle) { DatSon* s = dato(k); if (!s) return 0; Voz* v = new Voz; v->s = s; v->vol = f->mudo ? 0 : vol; v->tono = f->tono; v->bucle = bucle; v->grupo = grupoN(f->grupo); v->gan = v->vol * gGan[v->grupo] * (1.f / 32768); Cer c; if (!s->pedido) { s->pedido = true; porLeer.push_back(s); } voces.push_back(v); return v; }
struct Pend { float t = 0; }; static std::unordered_map<Fuente*, double> inicio;
void fuente_toca(Fuente* f) { double p = 0; auto i = inicio.find(f); if (i != inicio.end()) { p = i->second; inicio.erase(i); } para(f); if (!f->clip || !f->go || !f->go->enJer || !f->hab) return; Voz* v = lanza(f, (ClipSon*)f->clip, f->vol, f->bucle); if (!v) return; Cer c; v->pos = p; v->f = f; f->voz = v; }
void Fuente::activado(bool on) { if (on) { if (alDesp && clip) fuente_toca(this); } else para(this); } Fuente::~Fuente() { para(this); inicio.erase(this); }
#define FT(o) N<Fuente>(o)
static double posS(Fuente* f) { Cer c; Voz* v = (Voz*)f->voz; if (v && !v->fin) return v->pos; auto i = inicio.find(f); return i == inicio.end() ? 0 : i->second; } static void ponS(Fuente* f, double p) { { Cer c; Voz* v = (Voz*)f->voz; if (v && !v->fin) { v->pos = p; v->quiere = v->s->listo && !v->s->corto ? (int)p / v->s->porB : -1; return; } } inicio[f] = p; }
NAT(float, N_UnityEngine_AudioClip__get_length_0, Obj* a) { return N<ClipSon>(a)->dur; } NAT(int32_t, N_UnityEngine_AudioClip__get_samples_0, Obj* a) { auto* c = N<ClipSon>(a); return (int)(c->dur * c->frec + .5f); }
NAT(void, N_UnityEngine_AudioSource__PlayHelper_2, Obj* a, uint64_t) { fuente_toca(FT(a)); } NAT(void, N_UnityEngine_AudioSource__PlayOneShotHelper_3, Obj* a, Obj* c, float v) { Fuente* f = FT(a); if (Nat* k = nat(c)) lanza(f, (ClipSon*)k, f->vol * v, false); }
NAT(void, N_UnityEngine_AudioSource__SetPitch_2, Obj* a, float v) { Fuente* f = FT(a); f->tono = v; Cer c; if (Voz* z = (Voz*)f->voz) z->tono = v; } NAT(void, N_UnityEngine_AudioSource__Stop_1, Obj* a, uint8_t) { Fuente* f = FT(a); para(f); inicio.erase(f); }
NAT(Obj*, N_UnityEngine_AudioSource__get_clip_0, Obj* a) { return man(FT(a)->clip); } NAT(void, N_UnityEngine_AudioSource__set_clip_1, Obj* a, Obj* c) { Fuente* f = FT(a); Nat* n = nat(c); if (f->clip == n) return; para(f); inicio.erase(f); f->clip = n; }
NAT(uint8_t, N_UnityEngine_AudioSource__get_isPlaying_0, Obj* a) { return suena(FT(a)); } NAT(int32_t, N_UnityEngine_AudioSource__get_timeSamples_0, Obj* a) { return (int)posS(FT(a)); } NAT(void, N_UnityEngine_AudioSource__set_timeSamples_1, Obj* a, int32_t v) { ponS(FT(a), v); }
NAT(void, N_UnityEngine_AudioSource__set_time_1, Obj* a, float v) { Fuente* f = FT(a); ponS(f, f->clip ? v * ((ClipSon*)f->clip)->frec : 0); } NAT(float, N_UnityEngine_AudioSource__get_volume_0, Obj* a) { return FT(a)->vol; } NAT(void, N_UnityEngine_AudioSource__set_volume_1, Obj* a, float v) { Fuente* f = FT(a); f->vol = v < 0 ? 0 : v > 1 ? 1 : v; Cer c; if (Voz* z = (Voz*)f->voz) z->vol = f->mudo ? 0 : f->vol; }
NAT(void, N_UnityEngine_AudioSource__set_loop_1, Obj* a, uint8_t v) { Fuente* f = FT(a); f->bucle = v; Cer c; if (Voz* z = (Voz*)f->voz) z->bucle = v; }
static Nat* mesa; NAT(Obj*, N_UnityEngine_Audio_AudioMixerSnapshot__get_audioMixer_0, Obj*) { return man(mesa); } NAT(Obj*, N_UnityEngine_Audio_AudioMixer__FindSnapshot_1, Obj* a, Obj* s) { mesa = nat(a); std::string q = u8(s); for (Nat* n : tabla) if (n && n->cls == 245 && n->nom == q) return man(n); return 0; }
NAT(uint8_t, N_UnityEngine_Audio_AudioMixer__SetFloat_2, Obj*, Obj* s, float v) { std::string q = u8(s); if (q == "BGM") dbB = v; else if (q == "SFX") dbS = v; else return 0; return 1; }
NAT(void, N_UnityEngine_Audio_AudioMixer__TransitionToSnapshotInternal_2, Obj*, Obj* s, float t) { std::string q = nat(s)->nom; dbIni = dbUI; dbFin = q == "UI" ? -10 : q == "GameOver" ? -20.151199f : q == "EndFightReward" ? -15.421314f : 0; tIr = 0; tDur = t; if (t <= 0) dbUI = dbFin; }
