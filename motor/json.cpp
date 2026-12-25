// JSON con el mismo formato de texto que usa el juego (compatible con las partidas de PC).
#include "decl.h"
#include "motor.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
static bool esLista(Klass* k) { return !strcmp(k->n, "List`1"); }
struct Lst : Obj { Obj* f_ITEMS; int32_t f_SIZE; int32_t f_VER; Obj* sync; }; // igual que List<T>
static void cita(std::string& o, const std::string& s) { o += '"'; for (size_t i = 0; i < s.size(); i++) { uint8_t c = s[i]; switch (c) { case '"': o += "\\\""; break; case '\\': o += "\\\\"; break; case '\n': o += "\\n"; break; case '\r': o += "\\r"; break; case '\t': o += "\\t"; break; case '\b': o += "\\b"; break; case '\f': o += "\\f"; break; default: if (c < 32) { char b[8]; snprintf(b, 8, "\\u%04x", c); o += b; } else if (c == 0xC2 && (uint8_t)s[i + 1] == 0x85) { o += "\\u0085"; i++; } else if (c == 0xE2 && (uint8_t)s[i + 1] == 0x80 && ((uint8_t)s[i + 2] | 1) == 0xA9) { o += (uint8_t)s[i + 2] == 0xA8 ? "\\u2028" : "\\u2029"; i += 2; } else o += (char)c; } } o += '"'; }
static void linea(std::string& o, bool b, int n) { if (b) { o += "\r\n"; o.append(n * 2, ' '); } }
static void escribe(std::string& o, Klass* k, const void* p, bool b, int n)
{
    if (k->fl & KF_VT) {
        if (k->fl & KF_ENUM) { o += std::to_string(il_entero(k, p)); return; } if (!strcmp(k->n, "Boolean")) { o += *(uint8_t*)p ? "true" : "false"; return; }
        if (!strcmp(k->n, "Single") || !strcmp(k->n, "Double")) { bool s = k->n[0] == 'S'; double v = s ? *(float*)p : *(double*)p; if (isnan(v) || isinf(v)) { o += '"' + num_f(v, s, "") + '"'; return; } std::string t = num_f(v, s, "R"); if (t.find_first_of(".Ee") == std::string::npos) t += ".0"; o += t; return; }
        if (k->fl & KF_PRIM) { o += k->n[0] == 'U' ? std::to_string((uint64_t)il_entero(k, p)) : std::to_string(il_entero(k, p)); return; }
        o += "null"; il_falta((std::string("json escribe ") + k->full).c_str()); return; }
    Obj* x = *(Obj**)p; if (!x) { o += "null"; return; } k = x->k; if (k == KString) { cita(o, u8(x)); return; }
    if (k->fl & KF_ARR || esLista(k)) { bool l = !(k->fl & KF_ARR); Klass* e = l ? k->ga[0] : k->el; Obj* a = l ? ((Lst*)x)->f_ITEMS : x; int m = l ? ((Lst*)x)->f_SIZE : ((Arr*)x)->len; if (!m) { o += "[]"; return; } size_t t = e->fl & KF_VT ? e->esize : sizeof(Obj*); o += '['; for (int i = 0; i < m; i++) { if (i) o += ','; linea(o, b, n + 1); escribe(o, e, AD(a, char) + i * t, b, n + 1); } linea(o, b, n); o += ']'; return; }
    if (!k->ncs) { o += "{}"; return; } o += '{'; for (int i = 0; i < k->ncs; i++) { if (i) o += ','; linea(o, b, n + 1); cita(o, k->cs[i].n); o += b ? ": " : ":"; if (!k->cs[i].k) { il_falta((std::string("json campo ") + k->cs[i].n).c_str()); o += "null"; } else escribe(o, k->cs[i].k, (char*)x + k->cs[i].off, b, n + 1); } linea(o, b, n); o += '}';
}
NAT(Obj*, N_MWUtil_JsonDotNetLinker__SerializeObject_2, Obj*, Obj* x, uint8_t bonito) { std::string o; escribe(o, KObject, &x, bonito, 0); auto u = u16(o); return il_cadena((uint16_t*)u.data(), (int)u.size()); }
// --- lectura
struct L { const char* p; const char* f; const char* i; };
[[noreturn]] static void mal(L& l, const char* m) { char b[200]; snprintf(b, sizeof b, "JSON no valido (%s) en la posicion %d", m, (int)(l.p - l.i)); il_error(KArg, b); }
static void bl(L& l) { while (l.p < l.f && (*l.p == ' ' || *l.p == '\t' || *l.p == '\r' || *l.p == '\n')) l.p++; }
static char ve(L& l) { bl(l); if (l.p >= l.f) mal(l, "se acaba"); return *l.p; }
static void pide(L& l, char c) { if (ve(l) != c) mal(l, "signo"); l.p++; }
static void cadena(L& l, std::string& s) { pide(l, '"'); std::u16string u; auto vac = [&]() { if (!u.empty()) { std::string u8c(const uint16_t*, int); s += u8c((uint16_t*)u.data(), (int)u.size()); u.clear(); } }; for (;;) { if (l.p >= l.f) mal(l, "texto"); char c = *l.p++; if (c == '"') break; if (c != '\\') { vac(); s += c; continue; } if (l.p >= l.f) mal(l, "texto"); c = *l.p++; if (c == 'u') { if (l.f - l.p < 4) mal(l, "texto"); char b[5] = { l.p[0], l.p[1], l.p[2], l.p[3], 0 }; u += (char16_t)strtoul(b, 0, 16); l.p += 4; continue; } vac(); s += c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c == 'b' ? '\b' : c == 'f' ? '\f' : c; } vac(); }
static void salta(L& l, int h = 0) { if (h > 100) mal(l, "demasiado hondo"); char c = ve(l); if (c == '"') { std::string s; cadena(l, s); } else if (c == '{' || c == '[') { char f = c == '{' ? '}' : ']'; l.p++; while (ve(l) != f) { if (c == '{') { std::string s; cadena(l, s); pide(l, ':'); } salta(l, h + 1); if (ve(l) == ',') l.p++; else if (*l.p != f) mal(l, "coma"); } l.p++; } else { const char* a = l.p; while (l.p < l.f && !strchr(",]} \t\r\n", *l.p)) l.p++; if (l.p == a) mal(l, "valor"); } }
static std::string suelto(L& l) { ve(l); std::string s; while (l.p < l.f && !strchr(",]} \t\r\n", *l.p)) s += *l.p++; if (s.empty()) mal(l, "valor"); return s; }
static Obj* objeto(L& l, Klass* k, Obj* previo, int h);
static void lee(L& l, Klass* k, void* p, bool reusa, int h)
{
    if (h > 100) mal(l, "demasiado hondo"); char c = ve(l);
    if (k->fl & KF_VT) { std::string s; if (c == '"') cadena(l, s); else if (c == '{' || c == '[') { salta(l); return; } else s = suelto(l); if (s == "null") return; if (!strcmp(k->n, "Boolean")) { *(uint8_t*)p = s == "true" || s == "True"; return; } if (!strcmp(k->n, "Single")) { *(float*)p = strtof(s.c_str(), 0); return; } if (!strcmp(k->n, "Double")) { *(double*)p = strtod(s.c_str(), 0); return; }
        int64_t v; if (k->fl & KF_ENUM && c == '"') { if (!il_enumlee(k, il_cad(s), true, &v)) mal(l, "nombre desconocido"); } else { char* e; v = strtoll(s.c_str(), &e, 10); if (*e == '.' || *e == 'e' || *e == 'E') v = (int64_t)strtod(s.c_str(), 0); else if (*e) mal(l, "numero"); } il_guarda(k, p, v); return; }
    if (c == 'n') { suelto(l); *(Obj**)p = 0; return; } if (k == KString) { std::string s; if (c == '"') cadena(l, s); else s = suelto(l); *(Obj**)p = il_cad(s); return; } Obj* o = objeto(l, k, reusa ? *(Obj**)p : 0, h); *(Obj**)p = o;
}
static Obj* objeto(L& l, Klass* k, Obj* previo, int h)
{
    if (k->fl & KF_ARR || esLista(k)) { bool li = !(k->fl & KF_ARR); Klass* e = li ? k->ga[0] : k->el; Klass* ka = e->arr; if (!ka) il_error(KArg, "json: lista sin clase"); size_t t = e->fl & KF_VT ? e->esize : sizeof(Obj*); Obj* volatile r = 0; int n = 0; if (li) { r = previo; if (!r) { r = il_new(k); ((void (*)(Obj*))k->ctor0)(r); } n = ((Lst*)r)->f_SIZE; } Obj* volatile a = il_newarr(ka, n + 8); if (n) memcpy(AD(a, char), AD(((Lst*)r)->f_ITEMS, char), n * t);
        pide(l, '['); while (ve(l) != ']') { if (n == ((Arr*)a)->len) { Obj* q = il_newarr(ka, n * 2); memcpy(AD(q, char), AD(a, char), n * t); a = q; } alignas(8) char v[64] = {}; if (t > sizeof v) mal(l, "elemento grande"); lee(l, e, v, false, h + 1); memcpy(AD(a, char) + n * t, v, t); n++; if (ve(l) == ',') l.p++; else if (*l.p != ']') mal(l, "coma"); } l.p++;
        if (li) { ((Lst*)r)->f_ITEMS = a; ((Lst*)r)->f_SIZE = n; ((Lst*)r)->f_VER++; return r; } Obj* q = il_newarr(ka, n); memcpy(AD(q, char), AD(a, char), n * t); return q; }
    if (!strcmp(k->n, "Dictionary`2")) { extern const IfC il_dics[]; const IfC* d = il_dics; while (d->k && d->k != k) d++; if (!d->k) il_error(KArg, "json: diccionario sin preparar"); Obj* volatile r = il_new(k); ((void (*)(Obj*))k->ctor0)(r); pide(l, '{'); while (ve(l) != '}') { std::string s; cadena(l, s); pide(l, ':'); Obj* volatile c = il_cad(s); alignas(8) Obj* volatile v = 0; lee(l, k->ga[1], (void*)&v, false, h + 1); ((void (*)(Obj*, Obj*, Obj*))d->fn)(r, c, v); if (ve(l) == ',') l.p++; else if (*l.p != '}') mal(l, "coma"); } l.p++; return r; }
    Obj* volatile r = previo; if (!r) { r = il_new(k); if (k->ctor0) ((void (*)(Obj*))k->ctor0)(r); else il_falta((std::string("json sin constructor ") + k->full).c_str()); } bool reusa = !(k->fl & KF_JCTOR);
    pide(l, '{'); while (ve(l) != '}') { std::string s; cadena(l, s); pide(l, ':'); const CampoS* c = 0; for (int i = 0; i < k->ncs && !c; i++) if (s == k->cs[i].n) c = &k->cs[i]; if (!c) for (int i = 0; i < k->ncs && !c; i++) { const char* q = k->cs[i].n; if (strlen(q) == s.size()) { size_t j = 0; while (j < s.size() && tolower((uint8_t)q[j]) == tolower((uint8_t)s[j])) j++; if (j == s.size()) c = &k->cs[i]; } } if (c && c->k) lee(l, c->k, (char*)r + c->off, reusa, h + 1); else salta(l); if (ve(l) == ',') l.p++; else if (*l.p != '}') mal(l, "coma"); } l.p++; return r;
}
Obj* il_json(Klass* k, Obj* s) { if (!s) il_error(KArg, "value"); std::string t = u8(s); L l{ t.data(), t.data() + t.size(), t.data() }; bl(l); if (l.p >= l.f) return 0; alignas(8) Obj* o = 0; lee(l, k, &o, false, 0); return o; }
NAT(Obj*, N_MWUtil_JsonDotNetLinker__DeserializeObject_2, Obj*, Obj* s, Obj* t) { Eh e; e.prev = eh_top; eh_top = &e; if (EHSET(e)) { eh_top = e.prev; Obj* x = eh_ex; registro("[json] %s: %s\n", il_klass(t)->full, u8(((T_System_Exception*)x)->f2__message).c_str()); return x; } Obj* r = il_json(il_klass(t), s); eh_top = e.prev; return r; }
