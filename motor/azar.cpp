// Numeros al azar con el mismo metodo que Unity (xorshift128): la misma semilla da la misma partida.
#include "decl.h"
#include "motor.h"
#include <time.h>
#include <string.h>
double ahora();
static uint32_t S[4] = { 1, 1812433254u, 3713160357u, 3109174145u };
void azar_semilla(int32_t v) { S[0] = v; for (int i = 1; i < 4; i++) S[i] = S[i - 1] * 1812433253u + 1; }
static uint32_t sig() { uint32_t t = S[0] ^ (S[0] << 11); S[0] = S[1]; S[1] = S[2]; S[2] = S[3]; return S[3] = S[3] ^ (S[3] >> 19) ^ t ^ (t >> 8); }
float azar() { return (sig() & 0x7FFFFF) * (1.0f / 8388607.0f); }
int32_t azar_ent(int32_t a, int32_t b) { if (a == b) return a; uint32_t r = sig(); return a < b ? a + (int32_t)(r % (uint32_t)(b - a)) : a - (int32_t)(r % (uint32_t)(a - b)); }
float azar_dec(float a, float b) { float t = azar(); return t * a + (1 - t) * b; }
NAT(int32_t, N_UnityEngine_Random__RandomRangeInt_2, int32_t a, int32_t b) { return azar_ent(a, b); }
NAT(float, N_UnityEngine_Random__Range_2_Single_Single, float a, float b) { return azar_dec(a, b); }
NAT(float, N_UnityEngine_Random__get_value_0) { return azar(); }
// Guid solo se usa en el juego como semilla para barajar.
NAT(T_System_Guid, N_System_Guid__NewGuid_0) { static uint64_t x = 0; if (!x) x = (uint64_t)(ahora() * 1e6) ^ (uint64_t)time(0) * 0x9E3779B97F4A7C15ull; T_System_Guid g; for (int i = 0; i < 2; i++) { uint64_t z = (x += 0x9E3779B97F4A7C15ull); z = (z ^ z >> 30) * 0xBF58476D1CE4E5B9ull; z = (z ^ z >> 27) * 0x94D049BB133111EBull; z ^= z >> 31; memcpy((char*)&g + i * 8, &z, 8); } return g; }
NAT(int32_t, N_System_Guid__GetHashCode_0, intptr_t a) { int32_t v[4]; memcpy(v, (void*)a, 16); return v[0] ^ v[1] ^ v[2] ^ v[3]; }
NAT(uint32_t, N_Interop_BCrypt__BCryptGenRandom_4, intptr_t, intptr_t p, int32_t n, int32_t) { for (int i = 0; i < n; i += 16) { T_System_Guid g = N_System_Guid__NewGuid_0(); memcpy((char*)p + i, &g, n - i < 16 ? n - i : 16); } return 0; }
