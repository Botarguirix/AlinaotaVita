// Textos, numeros, fechas y archivos (siempre cultura invariante).
#include "decl.h"
#include "motor.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <vector>
std::string u8c(const uint16_t* p, int n) { std::string r; r.reserve(n); for (int i = 0; i < n; i++) { uint32_t c = p[i]; if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && p[i + 1] >= 0xDC00 && p[i + 1] < 0xE000) c = 0x10000 + ((c - 0xD800) << 10) + (p[++i] - 0xDC00); else if (c >= 0xD800 && c < 0xE000) c = 0xFFFD; if (c < 0x80) r += (char)c; else if (c < 0x800) { r += (char)(0xC0 | c >> 6); r += (char)(0x80 | (c & 63)); } else if (c < 0x10000) { r += (char)(0xE0 | c >> 12); r += (char)(0x80 | (c >> 6 & 63)); r += (char)(0x80 | (c & 63)); } else { r += (char)(0xF0 | c >> 18); r += (char)(0x80 | (c >> 12 & 63)); r += (char)(0x80 | (c >> 6 & 63)); r += (char)(0x80 | (c & 63)); } } return r; }
std::string u8(Obj* s) { return s ? u8c(sdat(s), slen(s)) : std::string(); }
std::u16string u16(const std::string& s)
{
    std::u16string r; r.reserve(s.size()); size_t n = s.size(); for (size_t i = 0; i < n;) { uint8_t c = s[i]; int k = c < 0x80 ? 0 : c >= 0xC2 && c < 0xE0 ? 1 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xF0 && c < 0xF5 ? 3 : -1; if (k < 0 || i + k >= n) { r += k < 0 || k > 0 ? u'\xFFFD' : (char16_t)c; i++; continue; }
        uint32_t v = k == 0 ? c : c & (0x3F >> k); bool ok = true; for (int j = 1; j <= k; j++) { uint8_t d = s[i + j]; if ((d & 0xC0) != 0x80) { ok = false; break; } v = v << 6 | (d & 63); } if (!ok) { r += u'\xFFFD'; i++; continue; } i += k + 1; if (v >= 0x10000) { v -= 0x10000; r += (char16_t)(0xD800 + (v >> 10)); r += (char16_t)(0xDC00 + (v & 1023)); } else r += (char16_t)v; } return r;
}
Obj* il_cadena(const uint16_t* p, int n) { if (n == 0) { static Obj* v; if (!v) { v = gc_cadena(0); gc_raiz(&v, sizeof v); } return v; } Obj* o = gc_cadena(n); memcpy(sdat(o), p, n * 2); return o; }
Obj* il_cadena_fija(const uint16_t* p, int n) { return il_cadena(p, n); }
Obj* il_cad(const char* s) { size_t n = strlen(s); bool asc = true; for (size_t i = 0; i < n; i++) if ((uint8_t)s[i] >= 0x80) { asc = false; break; } if (asc) { if (!n) return il_cadena(0, 0); Obj* o = gc_cadena((int)n); uint16_t* d = sdat(o); for (size_t i = 0; i < n; i++) d[i] = (uint8_t)s[i]; return o; } auto u = u16(std::string(s, n)); return il_cadena((const uint16_t*)u.data(), (int)u.size()); }
// --- Char
static uint16_t may(uint16_t c) { if (c < 128) return c >= 'a' && c <= 'z' ? c - 32 : c; if ((c >= 0xE0 && c <= 0xFE && c != 0xF7) || (c >= 0x3B1 && c <= 0x3C9 && c != 0x3C2) || (c >= 0x430 && c <= 0x44F)) return c - 32; if (c == 0xFF) return 0x178; if (c >= 0x450 && c <= 0x45F) return c - 80; if (c >= 0x100 && c < 0x138) return c == 0x131 ? 'I' : c & ~1; if (c >= 0x139 && c <= 0x148) return (c & 1) ? c : c - 1; if (c >= 0x14A && c <= 0x177) return c & ~1; if (c == 0x17A || c == 0x17C || c == 0x17E) return c - 1; if (c >= 0x460 && c <= 0x52F && (c < 0x482 || c > 0x48A) && !(c >= 0x4C0 && c <= 0x4CF)) return c & ~1; if (c >= 0x1EA0 && c <= 0x1EFF) return c & ~1; if (c >= 0xFF41 && c <= 0xFF5A) return c - 32; return c; }
static uint16_t min_(uint16_t c) { if (c < 128) return c >= 'A' && c <= 'Z' ? c + 32 : c; if ((c >= 0xC0 && c <= 0xDE && c != 0xD7) || (c >= 0x391 && c <= 0x3A9 && c != 0x3A2) || (c >= 0x410 && c <= 0x42F)) return c + 32; if (c == 0x178) return 0xFF; if (c >= 0x400 && c <= 0x40F) return c + 80; if (c >= 0x100 && c < 0x138) return c == 0x130 ? 'i' : c | 1; if (c >= 0x139 && c <= 0x148) return (c & 1) ? c + 1 : c; if (c >= 0x14A && c <= 0x177) return c | 1; if (c == 0x179 || c == 0x17B || c == 0x17D) return c + 1; if (c >= 0x460 && c <= 0x52F && (c < 0x482 || c > 0x489) && !(c >= 0x4C0 && c <= 0x4CF)) return c | 1; if (c >= 0x1EA0 && c <= 0x1EFF) return c | 1; if (c >= 0xFF21 && c <= 0xFF3A) return c + 32; return c; }
static bool esMay(uint16_t c) { return min_(c) != c; } static bool esMin(uint16_t c) { return may(c) != c || c == 0xDF || c == 0x3C2; }
static bool esLetra(uint16_t c) { if (c < 128) return (c | 32) >= 'a' && (c | 32) <= 'z'; if (c == 0xAA || c == 0xB5 || c == 0xBA) return true; if (c < 0xC0) return false; if (c <= 0x2C1) return c != 0xD7 && c != 0xF7; if (c < 0x370) return false; if (c <= 0x52F) return c != 0x37E && c != 0x387 && c != 0x375 && c != 0x384 && c != 0x385 && !(c >= 0x482 && c <= 0x489); if (c >= 0xE00 && c <= 0xE3A) return c != 0xE00 && c != 0xE31 && !(c >= 0xE34); if (c >= 0xE40 && c <= 0xE46) return true; return (c >= 0x5D0 && c <= 0x5EA) || (c >= 0x620 && c <= 0x64A) || (c >= 0x1100 && c <= 0x11FF) || (c >= 0x1E00 && c <= 0x1FBC) || c == 0x3005 || c == 0x3006 || (c >= 0x3031 && c <= 0x3035) || (c >= 0x3041 && c <= 0x3096) || (c >= 0x309D && c <= 0x309F) || (c >= 0x30A1 && c <= 0x30FA) || (c >= 0x30FC && c <= 0x318E) || (c >= 0x31A0 && c <= 0x31FF) || (c >= 0x3400 && c <= 0x9FFF) || (c >= 0xAC00 && c <= 0xD7A3) || (c >= 0xF900 && c <= 0xFAFF) || (c >= 0xFF21 && c <= 0xFF3A) || (c >= 0xFF41 && c <= 0xFF5A) || (c >= 0xFF66 && c <= 0xFFDC); }
static bool esDig(uint16_t c) { return (c >= '0' && c <= '9') || (c >= 0xFF10 && c <= 0xFF19); }
static bool esBl(uint16_t c) { return c == 32 || (c >= 9 && c <= 13) || c == 0x85 || c == 0xA0 || c == 0x1680 || (c >= 0x2000 && c <= 0x200A) || c == 0x2028 || c == 0x2029 || c == 0x202F || c == 0x205F || c == 0x3000; }
NAT(uint8_t, N_System_Char__IsControl_1, uint16_t c) { return c < 32 || (c >= 127 && c < 160); }
NAT(uint8_t, N_System_Char__IsHighSurrogate_1, uint16_t c) { return c >= 0xD800 && c < 0xDC00; }
NAT(uint8_t, N_System_Char__IsLowSurrogate_1, uint16_t c) { return c >= 0xDC00 && c < 0xE000; }
NAT(uint8_t, N_System_Char__IsSurrogate_1, uint16_t c) { return c >= 0xD800 && c < 0xE000; }
static uint16_t car(Obj* s, int i) { NC(s); if ((uint32_t)i >= (uint32_t)slen(s)) il_ior(); return sdat(s)[i]; }
NAT(uint8_t, N_System_Char__IsHighSurrogate_2, Obj* s, int32_t i) { uint16_t c = car(s, i); return c >= 0xD800 && c < 0xDC00; }
NAT(uint8_t, N_System_Char__IsSurrogate_2, Obj* s, int32_t i) { uint16_t c = car(s, i); return c >= 0xD800 && c < 0xE000; }
NAT(uint8_t, N_System_Char__IsLetterOrDigit_1, uint16_t c) { return esLetra(c) || esDig(c); }
NAT(uint8_t, N_System_Char__IsLetter_1, uint16_t c) { return esLetra(c); }
NAT(uint8_t, N_System_Char__IsLower_1, uint16_t c) { return esMin(c); }
NAT(uint8_t, N_System_Char__IsUpper_1, uint16_t c) { return esMay(c); }
NAT(uint8_t, N_System_Char__IsPunctuation_1, uint16_t c) { if (c < 128) return c && strchr("!\"#%&'()*,-./:;?@[\\]_{}", c) != 0; return c == 0xA1 || c == 0xA7 || c == 0xAB || c == 0xB6 || c == 0xB7 || c == 0xBB || c == 0xBF || (c >= 0x2010 && c <= 0x2027) || (c >= 0x2030 && c <= 0x205E && c != 0x2044 && c != 0x2052) || (c >= 0x3001 && c <= 0x3003) || (c >= 0x3008 && c <= 0x3011) || (c >= 0x3014 && c <= 0x301F) || c == 0x30FB || (c >= 0xFF01 && c <= 0xFF0F && c != 0xFF04 && c != 0xFF0B) || c == 0xFF1A || c == 0xFF1B || c == 0xFF1F || c == 0xFF20 || (c >= 0xFF5F && c <= 0xFF65); }
NAT(uint8_t, N_System_Char__IsSeparator_1, uint16_t c) { return c == 32 || c == 0xA0 || c == 0x1680 || (c >= 0x2000 && c <= 0x200A) || c == 0x2028 || c == 0x2029 || c == 0x202F || c == 0x205F || c == 0x3000; }
NAT(uint8_t, N_System_Char__IsWhiteSpace_1, uint16_t c) { return esBl(c); }
NAT(uint16_t, N_System_Char__ToLower_1, uint16_t c) { return min_(c); }
NAT(uint16_t, N_System_Char__ToUpper_1, uint16_t c) { return may(c); }
NAT(Obj*, N_System_Char__ToString_0, intptr_t a) { return il_cadena((uint16_t*)a, 1); }
// --- String
static bool igual(Obj* a, Obj* b) { return a == b || (a && b && slen(a) == slen(b) && !memcmp(sdat(a), sdat(b), slen(a) * 2)); }
static int busca(const uint16_t* a, int n, const uint16_t* b, int m, int i) { if (!m) return i; for (; i + m <= n; i++) if (a[i] == b[0] && !memcmp(a + i, b, m * 2)) return i; return -1; }
// Orden parecido al de cultura invariante: primero sin mayusculas, luego minuscula antes que mayuscula
static int clase(uint16_t c) { return esLetra(c) ? 2 : esDig(c) ? 1 : 0; }
static int compara(Obj* a, Obj* b) { if (a == b) return 0; if (!a) return -1; if (!b) return 1; int n = slen(a), m = slen(b), k = n < m ? n : m, d = 0; for (int i = 0; i < k; i++) { uint16_t x = sdat(a)[i], y = sdat(b)[i]; if (x == y) continue; uint16_t p = min_(x), q = min_(y); if (p != q) { int c = clase(p), e = clase(q); return c != e ? (c < e ? -1 : 1) : p < q ? -1 : 1; } if (!d) d = x == p ? -1 : 1; } return n != m ? (n < m ? -1 : 1) : d; }
NAT(int32_t, N_System_String__CompareTo_1_String, Obj* a, Obj* b) { NC(a); return compara(a, b); }
NAT(uint8_t, N_System_String__Contains_1_String, Obj* a, Obj* b) { NC(a); if (!b) il_error(KArg, "value"); return busca(sdat(a), slen(a), sdat(b), slen(b), 0) >= 0; }
NAT(uint8_t, N_System_String__Equals_1_Object, Obj* a, Obj* b) { NC(a); return b && b->k == KString && igual(a, b); }
NAT(uint8_t, N_System_String__Equals_1_String, Obj* a, Obj* b) { NC(a); return igual(a, b); }
NAT(uint8_t, N_System_String__op_Equality_2, Obj* a, Obj* b) { return igual(a, b); }
NAT(uint8_t, N_System_String__op_Inequality_2, Obj* a, Obj* b) { return !igual(a, b); }
NAT(Obj*, N_System_String__FastAllocateString_1, int32_t n) { if (n < 0) il_error(KArg, "longitud"); return gc_cadena(n); }
NAT(int32_t, N_System_String__GetHashCode_0, Obj* a) { NC(a); uint32_t h1 = 5381, h2 = h1; const uint16_t* p = sdat(a); for (int i = 0, n = slen(a); i < n; i += 2) { h1 = ((h1 << 5) + h1) ^ p[i]; if (i + 1 < n) h2 = ((h2 << 5) + h2) ^ p[i + 1]; } return (int32_t)(h1 + h2 * 1566083941u); }
static int deAlguno(Obj* a, Obj* cs, int i) { NC(a); NC(cs); if (i < 0 || i > slen(a)) il_ior(); for (; i < slen(a); i++) for (int j = 0; j < ((Arr*)cs)->len; j++) if (sdat(a)[i] == AD(cs, uint16_t)[j]) return i; return -1; }
NAT(int32_t, N_System_String__IndexOfAny_1, Obj* a, Obj* c) { return deAlguno(a, c, 0); }
NAT(int32_t, N_System_String__IndexOfAny_2, Obj* a, Obj* c, int32_t i) { return deAlguno(a, c, i); }
NAT(int32_t, N_System_String__IndexOf_2_Char_Int32, Obj* a, uint16_t c, int32_t i) { NC(a); if ((uint32_t)i > (uint32_t)slen(a)) il_ior(); for (; i < slen(a); i++) if (sdat(a)[i] == c) return i; return -1; }
NAT(int32_t, N_System_String__IndexOf_1_Char, Obj* a, uint16_t c) { return N_System_String__IndexOf_2_Char_Int32(a, c, 0); }
NAT(int32_t, N_System_String__IndexOf_1_String, Obj* a, Obj* b) { NC(a); NC(b); return busca(sdat(a), slen(a), sdat(b), slen(b), 0); }
NAT(int32_t, N_System_String__LastIndexOfAny_2, Obj* a, Obj* c, int32_t i) { NC(a); NC(c); if (!slen(a)) return -1; if ((uint32_t)i >= (uint32_t)slen(a)) il_ior(); for (; i >= 0; i--) for (int j = 0; j < ((Arr*)c)->len; j++) if (sdat(a)[i] == AD(c, uint16_t)[j]) return i; return -1; }
NAT(int32_t, N_System_String__LastIndexOf_1_String, Obj* a, Obj* b) { NC(a); NC(b); int m = slen(b); if (!m) return slen(a) ? slen(a) - 1 : 0; for (int i = slen(a) - m; i >= 0; i--) if (!memcmp(sdat(a) + i, sdat(b), m * 2)) return i; return -1; }
NAT(Obj*, N_System_String__Replace_2_String_String, Obj* a, Obj* b, Obj* c) { NC(a); if (!b || !slen(b)) il_error(KArg, "oldValue"); int n = slen(a), m = slen(b), k = c ? slen(c) : 0; std::u16string r; int i = 0; bool hay = false; for (;;) { int j = busca(sdat(a), n, sdat(b), m, i); if (j < 0) break; hay = true; r.append((char16_t*)sdat(a) + i, j - i); if (k) r.append((char16_t*)sdat(c), k); i = j + m; } if (!hay) return a; r.append((char16_t*)sdat(a) + i, n - i); return il_cadena((uint16_t*)r.data(), (int)r.size()); }
template<class F> static Obj* parte(Obj* a, F corta, bool sinVacias) { NC(a); std::vector<std::pair<int, int>> v; int n = slen(a), i = 0; for (int j = 0; j <= n; j++) if (j == n || corta(sdat(a)[j])) { if (!sinVacias || j > i) v.push_back({ i, j - i }); i = j + 1; } Obj* r = il_newarr(KStrArr, v.size()); for (size_t k = 0; k < v.size(); k++) { Obj* s = v[k].second == n ? a : il_cadena(sdat(a) + v[k].first, v[k].second); AD(r, Obj*)[k] = s; } return r; }
NAT(Obj*, N_System_String__Split_1, Obj* a, Obj* c) { int m = c ? ((Arr*)c)->len : 0; return parte(a, [&](uint16_t x) { if (!m) return esBl(x); for (int j = 0; j < m; j++) if (AD(c, uint16_t)[j] == x) return true; return false; }, false); }
NAT(Obj*, N_System_String__Split_2_Char_StringSplitOptions, Obj* a, uint16_t c, int32_t o) { return parte(a, [&](uint16_t x) { return x == c; }, o & 1); }
// --- numeros
struct Dig { std::string d; int e; bool neg; }; // 0.d * 10^e
static Dig digitos(double v, int prec) { char b[48]; snprintf(b, sizeof b, "%.*e", prec - 1, v); Dig r; r.neg = b[0] == '-'; const char* p = b + r.neg; for (; *p && *p != 'e'; p++) if (*p != '.') r.d += *p; r.e = atoi(p + 1) + 1; while (!r.d.empty() && r.d.back() == '0') r.d.pop_back(); if (r.d.empty()) { r.e = 0; } return r; }
static void redondea(Dig& x, int n) { if (n < 0) { x.d.clear(); x.e = 0; return; } if ((int)x.d.size() > n) { bool s = x.d[n] >= '5'; x.d.resize(n); if (s) { int i = n - 1; while (i >= 0 && x.d[i] == '9') { x.d.resize(i); i--; } if (i >= 0) x.d[i]++; else { x.d = "1"; x.e++; } } } while (!x.d.empty() && x.d.back() == '0') x.d.pop_back(); if (x.d.empty()) x.e = 0; }
static std::string fija(const Dig& x, int dec, bool miles) { std::string e, f; for (int i = 0; i < x.e; i++) e += i < (int)x.d.size() ? x.d[i] : '0'; if (e.empty()) e = "0"; for (int i = 0; i < dec; i++) { int j = x.e + i; f += j >= 0 && j < (int)x.d.size() ? x.d[j] : '0'; } if (miles) for (int i = (int)e.size() - 3; i > 0; i -= 3) e.insert(i, ","); return dec ? e + "." + f : e; }
static std::string general(const Dig& x, int prec, char E) { if (x.d.empty()) return "0"; std::string r = x.neg ? "-" : ""; if (x.e > prec || x.e < -3) { r += x.d[0]; if (x.d.size() > 1) r += "." + x.d.substr(1); char b[16]; snprintf(b, 16, "%c%+03d", E, x.e - 1); return r + b; } if (x.e > 0) { r += fija(x, (int)x.d.size() > x.e ? (int)x.d.size() - x.e : 0, false); return r; } return r + "0." + std::string(-x.e, '0') + x.d; }
static std::string custom(Dig x, const std::string& f0)
{
    bool eraCero = x.d.empty();
    std::vector<std::string> sec(1); bool q = false; for (size_t i = 0; i < f0.size(); i++) { char c = f0[i]; if (c == '\\' && i + 1 < f0.size()) { sec.back() += c; sec.back() += f0[++i]; continue; } if (c == '\'' || c == '"') q = !q; if (c == ';' && !q) sec.push_back(""); else sec.back() += c; }
    int s = x.d.empty() && sec.size() > 2 && !sec[2].empty() ? 2 : x.neg && sec.size() > 1 && !sec[1].empty() ? 1 : 0; bool signo = x.neg && s == 0; const std::string& f = sec[s]; int ent = 0, dec = 0, c0 = -1, cN = -1; bool pt = false, miles = false; int coma = 0; int por = 0; q = false;
    for (size_t i = 0; i < f.size(); i++) { char c = f[i]; if (c == '\\') { i++; continue; } if (c == '\'' || c == '"') { q = !q; continue; } if (q) continue; if (c == '0' || c == '#') { if (coma) miles = true, coma = 0; if (pt) { dec++; if (c == '0') cN = dec; } else { if (c == '0' && c0 < 0) c0 = ent; ent++; } } else if (c == '.') { pt = true; } else if (c == ',') { if (ent && !pt) coma++; } else if (c == '%') por += 2; }
    if (!x.d.empty()) x.e += por - 3 * coma; redondea(x, x.e + dec); if (x.d.empty()) { signo = false; if (!eraCero && sec.size() > 2) return custom(x, f0); } int minE = c0 < 0 ? 0 : ent - c0; std::string e; for (int i = 0; i < x.e; i++) e += i < (int)x.d.size() ? x.d[i] : '0'; while ((int)e.size() < minE) e = "0" + e; int nf = (int)x.d.size() - x.e; if (nf < 0) nf = 0; if (nf > dec) nf = dec; if (nf < cN) nf = cN; std::string fr; for (int i = 0; i < nf; i++) { int j = x.e + i; fr += j >= 0 && j < (int)x.d.size() ? x.d[j] : '0'; }
    std::string r = signo ? "-" : ""; int pos = 0, sobra = (int)e.size() - ent; size_t ei = 0; int fi = 0; pt = false; q = false; auto pon = [&]() { r += e[ei++]; int quedan = (int)(e.size() - ei); if (miles && quedan && quedan % 3 == 0) r += ','; };
    for (size_t i = 0; i < f.size(); i++) { char c = f[i]; if (c == '\\') { if (++i < f.size()) r += f[i]; continue; } if (c == '\'' || c == '"') { q = !q; continue; } if (q) { r += c; continue; } if (c == '0' || c == '#') { if (!pt) { if (pos == 0) while (sobra > 0) { pon(); sobra--; } if (pos >= -sobra) pon(); pos++; } else { if (fi < (int)fr.size()) r += fr[fi]; fi++; } } else if (c == '.') { if (!pt) { pt = true; if (ent == 0) while (ei < e.size()) pon(); if (!fr.empty()) r += '.'; } } else if (c == ',') {} else r += c; } return r;
}
static bool espec(const std::string& f, char& c, int& n) { if (f.empty()) { c = 'G'; n = -1; return true; } if (!isalpha((uint8_t)f[0]) || f.size() > 3) return false; n = -1; for (size_t i = 1; i < f.size(); i++) { if (!isdigit((uint8_t)f[i])) return false; n = (n < 0 ? 0 : n) * 10 + f[i] - '0'; } c = f[0]; return true; }
static std::string formato(Dig x, char c, int n, int precG) { char u = c & ~32; switch (u) { case 'F': case 'N': case 'P': { if (n < 0) n = 2; if (u == 'P' && !x.d.empty()) x.e += 2; redondea(x, x.e + n); std::string s = fija(x, n, u != 'F'); if (x.neg && !x.d.empty()) s = "-" + s; return u == 'P' ? s + " %" : s; } case 'E': { if (n < 0) n = 6; redondea(x, n + 1); std::string d = x.d.empty() ? "0" : x.d; while ((int)d.size() < n + 1) d += '0'; char b[16]; snprintf(b, 16, "%c%+04d", c, x.d.empty() ? 0 : x.e - 1); return (x.neg && !x.d.empty() ? "-" : "") + d.substr(0, 1) + (n ? "." + d.substr(1) : "") + b; } default: if (n > 0) { redondea(x, n); return general(x, n, c == 'g' ? 'e' : 'E'); } return general(x, precG, c == 'g' ? 'e' : 'E'); } }
std::string num_f(double v, bool s, const std::string& f)
{
    if (v != v) return "NaN"; if (v > 1.7976931348623157e308) return "Infinity"; if (v < -1.7976931348623157e308) return "-Infinity"; int p = s ? 7 : 15; char c; int n; if (!espec(f, c, n)) return custom(digitos(v, p), f); char u = c & ~32;
    if (u == 'R') { Dig x = digitos(v, p); std::string r = general(x, p, 'E'); double w = strtod(r.c_str(), 0); if (s ? (float)w == (float)v : w == v) return r; p = s ? 9 : 17; return general(digitos(v, p), p, 'E'); } if ((u == 'G' && n > p) || (u == 'E' && n > p - 1)) p = s ? 9 : 17; return formato(digitos(v, p), c, n, p);
}
std::string num_i(int64_t v, uint64_t uv, bool sig, int bytes, const std::string& f)
{
    bool neg = sig && v < 0; uint64_t a = neg ? 0 - (uint64_t)v : uv; std::string d = std::to_string(a); char c; int n; bool e = espec(f, c, n); char u = c & ~32; if (e && ((u == 'G' && n <= 0) || u == 'D')) { while ((int)d.size() < n) d = "0" + d; return neg ? "-" + d : d; }
    if (e && u == 'X') { uint64_t m = bytes == 8 ? uv : uv & ((1ull << bytes * 8) - 1); char b[80]; snprintf(b, sizeof b, c == 'X' ? "%0*llX" : "%0*llx", n < 0 ? 1 : n, (unsigned long long)m); return b; } Dig x{ a ? d : "", a ? (int)d.size() : 0, neg }; while (!x.d.empty() && x.d.back() == '0') x.d.pop_back(); if (!e) return custom(x, f); return formato(x, c, n, bytes == 8 ? 19 : 10);
}
#define ENT(T, C, S) NAT_ENT(T, C, S)
template<class V> static std::string tx(V v, const std::string& f) { return num_i((int64_t)v, (uint64_t)(int64_t)v, (V)-1 < 0, sizeof(V), f); }
NAT(Obj*, N_System_Int32__ToString_0, intptr_t a) { return il_cad(std::to_string(*(int32_t*)a)); }
NAT(Obj*, N_System_Int32__ToString_2, intptr_t a, Obj* f, Obj*) { return il_cad(tx(*(int32_t*)a, u8(f))); }
NAT(Obj*, N_System_Int64__ToString_0, intptr_t a) { return il_cad(std::to_string(*(int64_t*)a)); }
NAT(Obj*, N_System_Int64__ToString_2, intptr_t a, Obj* f, Obj*) { return il_cad(tx(*(int64_t*)a, u8(f))); }
NAT(Obj*, N_System_UInt32__ToString_0, intptr_t a) { return il_cad(std::to_string(*(uint32_t*)a)); }
NAT(Obj*, N_System_UInt32__ToString_2, intptr_t a, Obj* f, Obj*) { return il_cad(tx(*(uint32_t*)a, u8(f))); }
NAT(Obj*, N_System_UInt64__ToString_0, intptr_t a) { return il_cad(std::to_string(*(uint64_t*)a)); }
NAT(Obj*, N_System_UInt64__ToString_2, intptr_t a, Obj* f, Obj*) { return il_cad(tx(*(uint64_t*)a, u8(f))); }
NAT(Obj*, N_System_Byte__ToString_0, intptr_t a) { return il_cad(std::to_string(*(uint8_t*)a)); }
NAT(Obj*, N_System_Byte__ToString_2, intptr_t a, Obj* f, Obj*) { return il_cad(tx(*(uint8_t*)a, u8(f))); }
NAT(Obj*, N_System_IntPtr__ToString_0, intptr_t a) { return il_cad(std::to_string(*(intptr_t*)a)); }
NAT(Obj*, N_System_Single__ToString_0, intptr_t a) { return il_cad(num_f(*(float*)a, true, "")); }
NAT(Obj*, N_System_Single__ToString_2, intptr_t a, Obj* f, Obj*) { return il_cad(num_f(*(float*)a, true, u8(f))); }
NAT(Obj*, N_System_Double__ToString_0, intptr_t a) { return il_cad(num_f(*(double*)a, false, "")); }
NAT(Obj*, N_System_Double__ToString_2, intptr_t a, Obj* f, Obj*) { return il_cad(num_f(*(double*)a, false, u8(f))); }
typedef T_System_ReadOnlySpan_1_System_Char__2514cddc RoS; typedef T_System_Span_1_System_Char__e4d33d2e SpC;
static uint8_t vuelca(const std::string& s, SpC d, intptr_t w) { intptr_t p; memcpy(&p, &d.f0__pointer, sizeof p); if ((int)s.size() > d.f1__length) { *(int32_t*)w = 0; return 0; } for (size_t i = 0; i < s.size(); i++) ((uint16_t*)p)[i] = (uint8_t)s[i]; *(int32_t*)w = (int32_t)s.size(); return 1; }
static std::string ros(RoS f) { intptr_t p; memcpy(&p, &f.f0__pointer, sizeof p); return u8c((uint16_t*)p, f.f1__length); }
NAT(void, N_System_Number___cctor_0) {}
NAT(uint8_t, N_System_Number__TryFormatDouble_5, double v, RoS f, Obj*, SpC d, intptr_t w) { return vuelca(num_f(v, false, ros(f)), d, w); }
NAT(uint8_t, N_System_Number__TryFormatSingle_5, float v, RoS f, Obj*, SpC d, intptr_t w) { return vuelca(num_f(v, true, ros(f)), d, w); }
NAT(uint8_t, N_System_Number__TryFormatInt32_5, int32_t v, RoS f, Obj*, SpC d, intptr_t w) { return vuelca(tx(v, ros(f)), d, w); }
NAT(uint8_t, N_System_Number__TryFormatInt64_5, int64_t v, RoS f, Obj*, SpC d, intptr_t w) { return vuelca(tx(v, ros(f)), d, w); }
NAT(uint8_t, N_System_Number__TryFormatUInt32_5, uint32_t v, RoS f, Obj*, SpC d, intptr_t w) { return vuelca(tx(v, ros(f)), d, w); }
NAT(uint8_t, N_System_Number__TryFormatUInt64_5, uint64_t v, RoS f, Obj*, SpC d, intptr_t w) { return vuelca(tx(v, ros(f)), d, w); }
static std::string recorta(Obj* s) { if (!s) il_error(KArg, "Value cannot be null."); std::string t = u8(s); size_t a = t.find_first_not_of(" \t\r\n"), b = t.find_last_not_of(" \t\r\n"); return a == std::string::npos ? "" : t.substr(a, b - a + 1); }
static int64_t leeE(Obj* s, int base, int64_t lo, int64_t hi) { std::string t = recorta(s); char* e; const char* p = t.c_str(); if (t.empty() || (!isxdigit((uint8_t)*p) && *p != '-' && *p != '+')) il_error(KArg, "Input string was not in a correct format."); long long v = strtoll(p, &e, base); if (*e || e == p) il_error(KArg, "Input string was not in a correct format."); if (v < lo || v > hi) il_error(KArg, "Value was either too large or too small."); return v; }
NAT(int32_t, N_System_Int32__Parse_2_String_IFormatProvider, Obj* s, Obj*) { return (int32_t)leeE(s, 10, INT32_MIN, INT32_MAX); }
NAT(uint32_t, N_System_UInt32__Parse_3_String_NumberStyles_IFormatProvider, Obj* s, int32_t st, Obj*) { return (uint32_t)leeE(s, st & 0x200 ? 16 : 10, 0, UINT32_MAX); }
NAT(float, N_System_Single__Parse_3_String_NumberStyles_IFormatProvider, Obj* s, int32_t, Obj*) { std::string t = recorta(s), r; for (char c : t) if (c != ',') r += c; char* e; if (r.empty() || strpbrk(r.c_str(), "xXpPnN")) il_error(KArg, "Input string was not in a correct format."); float v = strtof(r.c_str(), &e); if (*e) il_error(KArg, "Input string was not in a correct format."); return v; }
// --- Math
NAT(float, N_System_Math__Abs_1_Single, float a) { return fabsf(a); }
NAT(double, N_System_Math__Acos_1, double a) { return acos(a); }
NAT(double, N_System_Math__Asin_1, double a) { return asin(a); }
NAT(double, N_System_Math__Ceiling_1_Double, double a) { return ceil(a); }
NAT(double, N_System_Math__Cos_1, double a) { return cos(a); }
NAT(double, N_System_Math__Floor_1_Double, double a) { return floor(a); }
NAT(double, N_System_Math__Log_1, double a) { return log(a); }
NAT(double, N_System_Math__ModF_2, double a, intptr_t p) { return modf(a, (double*)p); }
NAT(double, N_System_Math__Pow_2, double a, double b) { return pow(a, b); }
NAT(double, N_System_Math__Round_1_Double, double a) { double f = floor(a), d = a - f; if (d > 0.5 || (d == 0.5 && fmod(f, 2) != 0)) f += 1; return copysign(f, a); }
NAT(double, N_System_Math__Sin_1, double a) { return sin(a); }
NAT(double, N_System_Math__Sqrt_1, double a) { return sqrt(a); }
// --- fechas
static const int64_t T0 = 621355968000000000LL;
NAT(T_System_DateTime, N_System_DateTime__get_Now_0) { time_t t = time(0); struct tm l = *localtime(&t), g = *gmtime(&t); g.tm_isdst = l.tm_isdst; int64_t dif = (int64_t)difftime(mktime(&l), mktime(&g)); T_System_DateTime d; d.f46__dateData = (uint64_t)(T0 + ((int64_t)t + dif) * 10000000LL) | 0x8000000000000000ull; return d; }
static void fecha(int64_t tk, int& y, int& m, int& d) { int64_t z = tk / 864000000000LL + 306, era = z / 146097; int doe = (int)(z - era * 146097), yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153; d = doy - (153 * mp + 2) / 5 + 1; m = mp < 10 ? mp + 3 : mp - 9; y = (int)(yoe + era * 400) + (m <= 2); }
static std::string plantilla(const std::string& f, int y, int M, int d, int64_t h, int m, int s) { std::string r; char b[24]; for (size_t i = 0; i < f.size();) { char c = f[i]; if (c == '\\') { if (i + 1 < f.size()) r += f[i + 1]; i += 2; continue; } size_t j = i; while (j < f.size() && f[j] == c) j++; int n = (int)(j - i); int64_t v; switch (c) { case 'y': v = n <= 2 ? y % 100 : y; break; case 'M': v = M; break; case 'd': v = d; break; case 'H': v = h; break; case 'h': v = M ? (h % 12 ? h % 12 : 12) : h; break; case 'm': v = m; break; case 's': v = s; break; default: r.append(n, c); i = j; continue; } snprintf(b, sizeof b, "%0*lld", n, (long long)v); r += b; i = j; } return r; }
NAT(Obj*, N_System_DateTime__ToString_1_String, intptr_t a, Obj* f) { int64_t t = *(uint64_t*)a & 0x3FFFFFFFFFFFFFFFull; int y, m, d; fecha(t, y, m, d); int64_t s = t / 10000000 % 86400; return il_cad(plantilla(f && slen(f) ? u8(f) : "MM/dd/yyyy HH:mm:ss", y, m, d, s / 3600, s / 60 % 60, s % 60)); }
NAT(Obj*, N_System_TimeSpan__ToString_1, intptr_t a, Obj* f) { int64_t t = *(int64_t*)a; if (t < 0) t = -t; int64_t s = t / 10000000; if (!f || !slen(f)) return il_cad(plantilla("HH:mm:ss", 0, 0, 0, s / 3600 % 24, s / 60 % 60, s % 60)); return il_cad(plantilla(u8(f), 0, 0, (int)(s / 86400), s / 3600 % 24, s / 60 % 60, s % 60)); }
// --- Environment, Exception, Encoding
NAT(Obj*, N_System_Environment__GetResourceString_1, Obj* a) { return a; }
NAT(Obj*, N_System_Environment__GetResourceString_2_String_ObjectA, Obj* a, Obj*) { return a; }
NAT(int32_t, N_System_Environment__get_CurrentManagedThreadId_0) { return 1; }
NAT(Obj*, N_System_Environment__get_NewLine_0) { return il_cad("\r\n"); }
NAT(Obj*, N_System_Exception__ToString_0, Obj* a) { NC(a); std::string s = a->k->full; Obj* m = ((T_System_Exception*)a)->f2__message; if (m) s += ": " + u8(m); return il_cad(s); }
NAT(Obj*, N_System_Text_Encoding__get_UTF8_0) { static Obj* u; if (!u) { gc_raiz(&u, sizeof u); u = il_new(KUtf8); ((T_System_Text_Encoding*)u)->f55_m_codePage = 65001; } return u; }
NAT(void, N_System_Text_Encoding___ctor_1, Obj* a, int32_t c) { ((T_System_Text_Encoding*)a)->f55_m_codePage = c; }
NAT(int32_t, N_System_Text_Encoding__get_CodePage_0, Obj* a) { return ((T_System_Text_Encoding*)a)->f55_m_codePage; }
// --- rutas y archivos
std::string ruta_guardado = "guardado", ruta_datos = "datos";
NAT(void, N_System_IO_Path___cctor_0) {}
NAT(Obj*, N_System_IO_Path__Combine_2, Obj* a, Obj* b) { if (!a || !b) il_error(KArg, "path"); std::string x = u8(a), y = u8(b); if (y.empty()) return a; if (x.empty() || y[0] == '/' || y[0] == '\\' || y.find(':') != std::string::npos) return b; char c = x.back(); if (c != '/' && c != '\\') x += '/'; return il_cad(x + y); }
static size_t nombre(const std::string& s) { size_t p = s.find_last_of("/\\:"); return p == std::string::npos ? 0 : p + 1; }
NAT(Obj*, N_System_IO_Path__GetFileName_1_String, Obj* a) { if (!a) return 0; std::string s = u8(a); return il_cad(s.substr(nombre(s))); }
NAT(Obj*, N_System_IO_Path__GetExtension_1_String, Obj* a) { if (!a) return 0; std::string s = u8(a); size_t p = s.rfind('.'); return il_cad(p == std::string::npos || p < nombre(s) || p + 1 == s.size() ? "" : s.substr(p)); }
NAT(Obj*, N_System_IO_Path__ChangeExtension_2, Obj* a, Obj* e) { if (!a) return 0; std::string s = u8(a); size_t p = s.rfind('.'); if (p != std::string::npos && p >= nombre(s)) s.resize(p); if (e) { std::string x = u8(e); if (x.empty() || x[0] != '.') s += '.'; s += x; } return il_cad(s); }
bool arch_lee(const std::string&, std::string&); bool arch_guarda(const std::string&, const std::string&); bool arch_hay(const std::string&, bool carpeta); void arch_crea(const std::string&); void arch_borra(const std::string&); std::vector<std::string> arch_lista(const std::string&);
static Obj* bytes(const std::string& s) { Obj* a = il_newarr(KByteArr, s.size()); memcpy(AD(a, char), s.data(), s.size()); return a; }
static std::string sinBom(const std::string& s) { return s.size() > 2 && !memcmp(s.data(), "\xEF\xBB\xBF", 3) ? s.substr(3) : s; }
static Obj* texto(const std::string& s) { auto u = u16(sinBom(s)); return il_cadena((uint16_t*)u.data(), (int)u.size()); }
static std::string rut(Obj* p) { std::string s = u8(p); return s.rfind("./", 0) == 0 ? ruta_datos + s.substr(1) : s; } // lo que el juego busca junto a su .exe
NAT(void, N_MWUtil_FileSystem___ctor_0, Obj*) {}
NAT(void, N_MWUtil_FileSystem__MWUtil_IFileSystem_CreateDirectory_1, Obj*, Obj* p) { arch_crea(rut(p)); }
NAT(void, N_MWUtil_FileSystem__MWUtil_IFileSystem_DeleteFile_1, Obj*, Obj* p) { arch_borra(rut(p)); }
NAT(uint8_t, N_MWUtil_FileSystem__MWUtil_IFileSystem_DirectoryExists_1, Obj*, Obj* p) { return arch_hay(rut(p), true); }
NAT(uint8_t, N_MWUtil_FileSystem__MWUtil_IFileSystem_FileExists_1, Obj*, Obj* p) { return arch_hay(rut(p), false); }
NAT(Obj*, N_MWUtil_FileSystem__MWUtil_IFileSystem_GetFiles_1, Obj*, Obj* p) { auto v = arch_lista(rut(p)); Obj* a = il_newarr(KStrArr, v.size()); for (size_t i = 0; i < v.size(); i++) { Obj* s = il_cad(v[i]); AD(a, Obj*)[i] = s; } return a; }
NAT(Obj*, N_MWUtil_FileSystem__MWUtil_IFileSystem_LoadBytes_1, Obj*, Obj* p) { std::string s; return arch_lee(rut(p), s) ? bytes(s) : 0; }
NAT(Obj*, N_MWUtil_FileSystem__MWUtil_IFileSystem_LoadText_1, Obj*, Obj* p) { std::string s; return arch_lee(rut(p), s) ? texto(s) : 0; }
double ahora(), guarda_t; NAT(void, N_MWUtil_FileSystem__MWUtil_IFileSystem_SaveText_2, Obj*, Obj* p, Obj* t) { double q = ahora(); if (!arch_guarda(rut(p), u8(t))) registro("[grave] no se pudo guardar %s\n", rut(p).c_str()); guarda_t += ahora() - q; }
NAT(Obj*, N_MWUtil_FileLoaderWWW__GetStreaingAssetBytes_1, Obj*, Obj* p) { std::string s; return arch_lee(ruta_datos + "/" + u8(p), s) ? bytes(s) : 0; }
NAT(Obj*, N_MWUtil_FileLoaderWWW__GetStreaingAssetText_1, Obj*, Obj* p) { std::string s; return arch_lee(ruta_datos + "/" + u8(p), s) ? texto(s) : 0; }

static Obj* cultura() { static Obj* c; if (!c) { gc_raiz(&c, sizeof c); c = il_new(&K_T_System_Globalization_CultureInfo); } return c; }
NAT(Obj*, N_System_Globalization_CultureInfo__get_InvariantCulture_0) { return cultura(); } NAT(Obj*, N_System_Globalization_CultureInfo__get_CurrentCulture_0) { return cultura(); }
void sis_inicia() { s_T_System_String.f6_Empty = il_cad(""); }
