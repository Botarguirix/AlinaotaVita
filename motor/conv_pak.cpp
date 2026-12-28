// Escenas, objetos, animaciones y controladores -> juego.pak (formato de motor/pak.cpp). Igual que tools/datos/empaqueta.py
#include "conv.h"
#include "conv_arbol.h"
#include "conv_arboles.h"
#include <map>
#include <set>
#include <memory>
#include <algorithm>
namespace conv {
namespace {
struct Sal { // escritor
    std::string b;
    template<class T> void num(T v) { b.append((const char*)&v, sizeof v); }
    void u8(int v) { b += (char)v; } void u16(uint32_t v) { num<uint16_t>(v); } void i(int64_t v) { num<int32_t>((int32_t)v); } void u(int64_t v) { num<uint32_t>((uint32_t)v); } void q(int64_t v) { num<int64_t>(v); }
    void f(double v) { num<float>((float)v); } void cad(const std::string& s) { u(s.size()); b += s; } void pon(const std::string& s) { b += s; }
    void pp(const Val& p) { i(p["m_FileID"].e()); q(p["m_PathID"].e()); }
};
struct Destino { std::string archivo; int64_t pid; };
struct Mundo {
    Archivo A[8]; std::map<std::string, int> ix; std::map<int64_t, int> obj[8]; std::map<std::pair<int, int64_t>, std::unique_ptr<Val>> cache;
    std::vector<std::string> cads; std::map<std::string, int> ncad; std::string error;
    int cad(const std::string& s) { auto r = ncad.emplace(s, cads.size()); if (r.second) cads.push_back(s); return r.first->second; }
    int busca(const std::string& a) { auto i = ix.find(a); return i == ix.end() ? -1 : i->second; }
    const Val* arbol(const std::string& a, int64_t pid)
    {
        int f = busca(a); if (f < 0) return nullptr; auto k = std::make_pair(f, pid); auto c = cache.find(k); if (c != cache.end()) return c->second.get();
        auto o = obj[f].find(pid); if (o == obj[f].end()) return nullptr; Objeto& q = A[f].o[o->second];
        std::unique_ptr<Val> v(new Val()); if (!lee_arbol(A[f].b.data() + q.p, q.tam, q.clase, *v)) return nullptr;
        const Val* p = v.get(); cache[k] = std::move(v); return p;
    }
    bool destino(const std::string& a, const Val& p, Destino& d)
    {
        int64_t f = p["m_FileID"].e(); d.pid = p["m_PathID"].e(); if (f == 0) { d.archivo = a; return true; }
        int x = busca(a); if (x < 0 || f - 1 >= (int64_t)A[x].externos.size()) return false; d.archivo = A[x].externos[f - 1]; return true;
    }
    int rel(const std::string& a, const std::string& d) // numero de archivo d visto desde a
    {
        if (a == d) return 0; auto& e = A[busca(a)].externos; for (size_t i = 0; i < e.size(); i++) if (e[i] == d) return i + 1; return -1;
    }
    std::string nombre_script(const Val& d) { const std::string& ns = d["m_Namespace"].s; return (ns.empty() ? "" : ns + ".") + d["m_ClassName"].s; }
};
// --- formas de las clases que el motor lee en crudo
static const int CRUDO[] = { 1,4,224,212,222,198,199,225,95,21,221,82,120,96,20,223,320,23,33,241,243,245,61,58,49,147,78,5,141,50,114,30 };
static const int PLANO[] = { 28,83,48,128,213,74,91,687078895 };
static int primitivo(const char* t)
{
    static const struct { const char* t; int n; } P[] = { { "bool",1 }, { "UInt8",1 }, { "SInt8",1 }, { "char",1 }, { "SInt16",2 }, { "UInt16",2 }, { "short",2 }, { "unsigned short",2 }, { "int",4 }, { "unsigned int",4 }, { "SInt32",4 }, { "UInt32",4 }, { "float",4 }, { "SInt64",8 }, { "UInt64",8 }, { "long long",8 }, { "unsigned long long",8 }, { "double",8 }, { "FileSize",8 }, { "Type*",4 } };
    for (auto& p : P) if (!strcmp(p.t, t)) return p.n; return 0;
}
static int salta(int i) { int h = ARB[i].hijos; i++; while (h--) i = salta(i); return i; }
static int fijo(int m, int p)
{
    const char* t = ARB_CAD[ARB[m].tipo]; if (!strcmp(t, "string") || !strcmp(t, "TypelessData") || !strcmp(t, "Array")) return -1;
    if (int n = primitivo(t)) p += n; else for (int j = 0, c = m + 1; j < ARB[m].hijos; j++, c = salta(c)) { p = fijo(c, p); if (p < 0) return -1; }
    return ARB[m].alinea ? (p + 3) & ~3 : p;
}
static void rec(Mundo& M, std::vector<std::string>& out, int n)
{
    size_t i = out.size(); out.emplace_back(); const char* ty = ARB_CAD[ARB[n].tipo]; int al = ARB[n].alinea, k = 0, sz = 0, h = ARB[n].hijos;
    if (!strcmp(ty, "string")) k = 2, al = 1; else if (!strcmp(ty, "TypelessData")) k = 4, al = 1; else if (primitivo(ty)) k = 3, sz = primitivo(ty);
    else if (!strcmp(ty, "Array")) { k = 1; rec(M, out, salta(n + 1)); } else for (int j = 0, c = n + 1; j < h; j++, c = salta(c)) rec(M, out, c);
    Sal s; s.u16(M.cad(ARB_CAD[ARB[n].nombre])); s.u8(k); s.u8(sz); s.u16(al); s.u16(out.size()); s.i(fijo(n, 0)); out[i] = s.b;
}
// --- planos
static bool sprite(Mundo& M, const std::string& fn, const Val& d, Sal& o)
{
    const Val& rd = d["m_RD"]; const Val* q = &rd; int at = 0; std::string afn = fn;
    if (d["m_SpriteAtlas"]["m_PathID"].e())
    {
        Destino a; if (!M.destino(fn, d["m_SpriteAtlas"], a)) return false; const Val* A = M.arbol(a.archivo, a.pid); if (!A) return false; afn = a.archivo;
        // la clave es (guid de 4 enteros, identificador)
        auto igual = [](const Val& x, const Val& y) { const char* g[] = { "data[0]", "data[1]", "data[2]", "data[3]" }; for (auto n : g) if (x["first"][n].e() != y["first"][n].e()) return false; return x["second"].e() == y["second"].e(); };
        q = nullptr; for (auto& par : (*A)["m_RenderDataMap"].v) if (igual(par["first"], d["m_RenderDataKey"])) { q = &par["second"]; break; }
        if (!q) { M.error = "sprite sin atlas"; return false; }
        at = 1;
    }
    int tf = 0; int64_t tp = 0; double W = 1, H = 1;
    if ((*q)["texture"]["m_PathID"].e()) { Destino t; if (!M.destino(afn, (*q)["texture"], t)) return false; tf = M.rel(fn, t.archivo); tp = t.pid; if (tf < 0) return false;
        const Val* T = M.arbol(t.archivo, t.pid); if (!T) return false; W = (*T)["m_Width"].f(); H = (*T)["m_Height"].f(); }
    const Val& vd = rd["m_VertexData"]; size_t n = vd["m_VertexCount"].e(); const Val& ch = vd["m_Channels"]; const std::string& b = vd["m_DataSize"].s; size_t paso = 0; for (auto& c : ch.v) if (c["stream"].e() == 0) paso += c["dimension"].e() & 15; paso *= 4;
    const Val& u = (*q)["uvTransform"]; const std::string& ib = rd["m_IndexBuffer"].s; const Val &r = d["m_Rect"], &of = d["m_Offset"], &bd = d["m_Border"], &tr = (*q)["textureRect"], &to = (*q)["textureRectOffset"], &pv = d["m_Pivot"];
    o.cad(d["m_Name"].s); for (auto k : { "x", "y", "width", "height" }) o.f(r[k].f()); o.f(of["x"].f()); o.f(of["y"].f()); for (auto k : { "x", "y", "z", "w" }) o.f(bd[k].f()); o.f(pv["x"].f()); o.f(pv["y"].f()); o.f(d["m_PixelsToUnits"].f());
    o.i(tf); o.q(tp); for (auto k : { "x", "y", "width", "height" }) o.f(tr[k].f()); o.f(to["x"].f()); o.f(to["y"].f()); o.u(at | ((*q)["settingsRaw"].e() << 1)); o.u(n);
    size_t o0 = ch[(size_t)0]["offset"].e(); double ux = u["x"].f(), uy = u["y"].f(), uz = u["z"].f(), uw = u["w"].f();
    for (size_t i = 0; i < n; i++) { float p[3]; if (i * paso + o0 + 12 > b.size()) return false; memcpy(p, &b[i * paso + o0], 12); double x = p[0], y = p[1]; o.f(x); o.f(y); o.f((x * ux + uy) / W); o.f((y * uz + uw) / H); }
    o.u(ib.size() / 2); o.pon(ib); return true;
}
static bool clip(Mundo& M, const Val& d, Sal& o)
{
    const Val &m = d["m_MuscleClip"], &c = m["m_Clip"]["data"], &bc = d["m_ClipBindingConstant"], &dat = c["m_StreamedClip"]["data"], &k = c["m_ConstantClip"]["data"]; size_t ns = c["m_StreamedClip"]["curveCount"].e();
    if (c["m_DenseClip"]["m_CurveCount"].e()) { M.error = "animacion con curvas densas"; return false; }
    std::vector<uint32_t> w(dat.n()); for (size_t i = 0; i < w.size(); i++) w[i] = (uint32_t)dat[i].e();
    struct P { float t, a[4]; }; std::map<size_t, std::vector<P>> cur;
    for (size_t p = 0; p + 2 <= w.size();)
    {
        float t; memcpy(&t, &w[p], 4); int n = (int)w[p + 1]; p += 2;
        for (int j = 0; j < n; j++) { if (p + 5 > w.size()) return false; int i = (int)w[p]; P q; memcpy(q.a, &w[p + 1], 16); p += 5; q.t = t > -1e9f ? t : -1e9f; cur[i].push_back(q); }
    }
    for (size_t i = 0; i < k.n(); i++) cur[ns + i] = { P{ -1e9f, { 0, 0, 0, (float)k[i].f() } } };
    Sal T; size_t nt = 0, ci = 0;
    for (auto& g : bc["genericBindings"].v)
    {
        int64_t at = g["attribute"].e(), ty = g["typeID"].e(); bool pt = g["isPPtrCurve"].e(); size_t n = pt || ty != 4 ? 1 : at == 1 || at >= 3 ? 3 : 4;
        T.u(g["path"].e()); T.u(at); T.i(ty); T.u8(pt); T.u8(n); T.pp(g["script"]);
        for (size_t j = 0; j < n; j++)
        {
            auto& q = cur[ci + j]; T.u(q.size());
            for (auto& x : q) if (pt) { T.f(x.t); T.pp(bc["pptrCurveMapping"][(size_t)(int)x.a[3]]); } else { T.f(x.t); for (int z = 0; z < 4; z++) T.f(x.a[z]); }
        }
        ci += n; nt++;
    }
    if (ci != ns + k.n()) { M.error = "animacion descuadrada"; return false; }
    o.cad(d["m_Name"].s); o.f(d["m_SampleRate"].f()); o.f(m["m_StartTime"].f()); o.f(m["m_StopTime"].f()); o.u8(m["m_LoopTime"].e() ? 1 : 0); o.u(nt); o.pon(T.b);
    o.u(d["m_Events"].n()); for (auto& e : d["m_Events"].v) { o.f(e["time"].f()); o.cad(e["functionName"].s); o.cad(e["data"].s); o.f(e["floatParameter"].f()); o.i(e["intParameter"].e()); o.pp(e["objectReferenceParameter"]); }
    return true;
}
static void transiciones(const Val& L, Sal& r)
{
    r.u(L.n()); for (auto& x0 : L.v)
    {
        const Val& t = x0["data"]; const Val& cs = t["m_ConditionConstantArray"];
        r.u(t["m_DestinationState"].e()); r.f(t["m_TransitionDuration"].f()); r.f(t["m_TransitionOffset"].f()); r.f(t["m_ExitTime"].f()); r.u8(t["m_HasExitTime"].e()); r.u8(t["m_HasFixedDuration"].e()); r.u8(t["m_CanTransitionToSelf"].e()); r.u8(t["m_InterruptionSource"].e()); r.u(cs.n());
        for (auto& y : cs.v) { const Val& c = y["data"]; r.u(c["m_ConditionMode"].e()); r.u(c["m_EventID"].e()); r.f(c["m_EventThreshold"].f()); r.f(c["m_ExitTime"].f()); }
    }
}
static bool control(Mundo& M, const Val& d, Sal& o)
{
    const Val &c = d["m_Controller"], &vals = c["m_Values"]["data"]["m_ValueArray"], &df = c["m_DefaultValues"]["data"];
    o.cad(d["m_Name"].s); o.u(vals.n());
    for (auto& v : vals.v)
    {
        int64_t t = v["m_Type"].e(); size_t i = v["m_Index"].e(); double x = 0;
        if (t == 1) x = df["m_FloatValues"][i].f(); else if (t == 3) x = df["m_IntValues"][i].f();
        else if (t == 4 || t == 9) { const Val& b = df["m_BoolValues"]; x = b.t == Val::BYTES ? (i < b.s.size() ? (uint8_t)b.s[i] : 0) : b[i].f(); }
        else { M.error = "parametro de animacion desconocido"; return false; }
        o.u(v["m_ID"].e()); o.u(t); o.f(x);
    }
    const Val& L = c["m_LayerArray"]; o.u(L.n()); for (auto& l0 : L.v) { const Val& l = l0["data"]; o.u(l["m_StateMachineIndex"].e()); o.f(l["m_DefaultWeight"].f()); o.u(l["m_Binding"].e()); o.u(l["(int&)m_LayerBlendingMode"].e()); }
    const Val& SM = c["m_StateMachineArray"]; o.u(SM.n());
    for (auto& m0 : SM.v)
    {
        const Val& m = m0["data"]; const Val& SS = m["m_StateConstantArray"]; o.u(m["m_DefaultState"].e()); o.u(SS.n());
        for (auto& s0 : SS.v)
        {
            const Val& s = s0["data"]; const Val& b = s["m_BlendTreeConstantArray"]; int64_t ci = -1, bp = 0; std::vector<std::pair<double, int64_t>> bh;
            if (b.n())
            {
                const Val& N = b[(size_t)0]["data"]["m_NodeArray"];
                if (N.n())
                {
                    const Val& n0 = N[(size_t)0]["data"]; ci = n0["m_ClipID"].e(); if (ci == 0xFFFFFFFFll) ci = -1;
                    const Val& h = n0["m_ChildIndices"];
                    if (h.n()) { if (n0["m_BlendType"].e()) { M.error = "mezcla de animacion desconocida"; return false; } bp = n0["m_BlendEventID"].e(); const Val& th = n0["m_Blend1dData"]["data"]["m_ChildThresholdArray"];
                        for (size_t j = 0; j < th.n() && j < h.n(); j++) bh.push_back({ th[j].f(), N[(size_t)h[j].e()]["data"]["m_ClipID"].e() }); }
                }
            }
            o.u(s["m_NameID"].e()); o.u(s["m_FullPathID"].e()); o.u(s["m_TagID"].e()); o.f(s["m_Speed"].f()); o.u(s["m_SpeedParamID"].e()); o.u8(s["m_WriteDefaultValues"].e()); o.i(ci); o.u(bp); o.u(bh.size());
            for (auto& x : bh) { o.f(x.first); o.i(x.second); }
            transiciones(s["m_TransitionConstantArray"], o);
        }
        transiciones(m["m_AnyStateTransitionConstantArray"], o);
    }
    o.u(d["m_AnimationClips"].n()); for (auto& x : d["m_AnimationClips"].v) o.pp(x);
    return true;
}
static bool plano(Mundo& M, const std::string& fn, int64_t pid, int c, Sal& o)
{
    const Val* d = M.arbol(fn, pid); if (!d) return false;
    if (c == 213) return sprite(M, fn, *d, o);
    if (c == 74) return clip(M, *d, o);
    if (c == 91) return control(M, *d, o);
    if (c == 28) { const Val& s = (*d)["m_TextureSettings"]; o.cad((*d)["m_Name"].s); o.i((*d)["m_Width"].e()); o.i((*d)["m_Height"].e()); o.i((*d)["m_TextureFormat"].e()); o.i(s["m_FilterMode"].e()); o.i(s["m_WrapU"].e()); return true; }
    if (c == 83) { o.cad((*d)["m_Name"].s); o.f((*d)["m_Length"].f()); o.i((*d)["m_Frequency"].e()); o.i((*d)["m_Channels"].e()); return true; }
    if (c == 128) { o.cad((*d)["m_Name"].s); return true; }
    if (c == 48)
    {
        const Val& f = (*d)["m_ParsedForm"]; const Val& L = f["m_PropInfo"]["m_Props"]; o.cad(f["m_Name"].s); o.u(L.n());
        for (auto& p : L.v) { o.cad(p["m_Name"].s); o.i(p["m_Type"].e()); for (int i = 0; i < 4; i++) { std::string a = "m_DefValue_" + std::to_string(i) + "_", b = "m_DefValue[" + std::to_string(i) + "]"; o.f((p.tiene(a.c_str()) ? p[a.c_str()] : p[b.c_str()]).f()); } o.cad(p["m_DefTexture"]["m_DefaultName"].s); }
        return true;
    }
    if (c == 687078895) { const Val &s = (*d)["m_PackedSprites"], &n = (*d)["m_PackedSpriteNamesToIndex"]; o.cad((*d)["m_Name"].s); o.u(s.n()); for (size_t i = 0; i < s.n() && i < n.n(); i++) { o.pp(s[i]); o.cad(n[i].s); } return true; }
    return false;
}
// Añade a las tablas de la fuente las letras de conv_letras.cpp. Busca las dos listas recorriendo el objeto de la fuente
bool anade_letras(const uint8_t* b, size_t n, const Bytes& L, std::string& out);
}
bool fuente_listas(const uint8_t* b, size_t n, size_t pos[2][3]); // conv_letras.cpp: principio, fin y numero de las dos listas
namespace {
bool anade_letras(const uint8_t* b, size_t n, const Bytes& L, std::string& out)
{
    size_t p[2][3]; if (!fuente_listas(b, n, p)) return false; uint32_t num; memcpy(&num, &L[8], 4); if (L.size() != 12 + (size_t)num * 64) return false;
    size_t g0 = p[0][0], g1 = p[0][1], gn = p[0][2], c0 = p[1][0], c1 = p[1][1], cn = p[1][2]; if (g1 > c0) return false;
    Sal o; o.b.assign((const char*)b, g0); o.u(gn + num); o.b.append((const char*)b + g0 + 4, g1 - g0 - 4); o.b.append((const char*)&L[12], 48 * num); o.b.append((const char*)b + g1, c0 - g1);
    o.u(cn + num); o.b.append((const char*)b + c0 + 4, c1 - c0 - 4); o.b.append((const char*)&L[12 + 48 * num], 16 * num); o.b.append((const char*)b + c1, n - c1); out = o.b; return true;
}
}
bool escenas(const std::string& datos, const std::string& destino, const Bytes& letras, Avance avance, void* ctx, std::string& error)
{
    std::unique_ptr<Mundo> mp(new Mundo()); Mundo& M = *mp;
    for (int i = 0; i < 8; i++)
    {
        if (!abre(datos, ARCHIVOS[i], M.A[i])) { error = std::string("no puedo leer ") + ARCHIVOS[i]; return false; }
        M.ix[M.A[i].nombre] = i; for (size_t j = 0; j < M.A[i].o.size(); j++) M.obj[i][M.A[i].o[j].pid] = j;
    }
    int64_t pidLetras = 0; if (letras.size() >= 12) memcpy(&pidLetras, &letras[0], 8);
    std::string B; std::vector<std::pair<std::string, int>> orden; std::set<std::string> yaOrden; std::set<int> crudo(std::begin(CRUDO), std::end(CRUDO)), planos(std::begin(PLANO), std::end(PLANO));
    Sal E; int total = 0, hechos = 0; for (auto& a : M.A) total += a.o.size();
    for (int i = 0; i < 8; i++)
    {
        Archivo& A = M.A[i]; const std::string& fn = A.nombre; Sal L; int nl = 0;
        for (auto& kv : M.obj[i]) // por identificador, de menor a mayor
        {
            Objeto& q = A.o[kv.second]; int c = q.clase; int64_t pid = q.pid;
            if (avance && !(hechos & 1023) && !avance(ctx, "Escenas", hechos, total)) { error = "cancelado"; return false; }
            hechos++;
            if (c == 115) { const Val* d = M.arbol(fn, pid); if (!d) { error = "script ilegible"; return false; } std::string n = M.nombre_script(*d); int v = (*d)["m_ExecutionOrder"].e();
                if (yaOrden.insert(n).second) orden.push_back({ n, v }); else for (auto& o : orden) if (o.first == n) o.second = v; continue; }
            if (!crudo.count(c) && !planos.count(c)) continue;
            int k = -1; Sal o;
            if (planos.count(c)) { if (!plano(M, fn, pid, c, o)) { error = M.error.empty() ? "no puedo convertir un objeto de clase " + std::to_string(c) : M.error; return false; } }
            else
            {
                o.b.assign((const char*)A.b.data() + q.p, q.tam);
                if (c == 114)
                {
                    if (q.tam < 28) continue; int32_t fi; int64_t sp; memcpy(&fi, &o.b[16], 4); memcpy(&sp, &o.b[20], 8);
                    std::string da = fn; if (fi) { if (fi - 1 >= (int)A.externos.size()) continue; da = A.externos[fi - 1]; }
                    if (sp == 0 || M.busca(da) < 0 || !M.obj[M.busca(da)].count(sp)) continue;
                    const Val* d = M.arbol(da, sp); if (!d) { error = "script ilegible"; return false; }
                    k = M.cad(M.nombre_script(*d));
                    if ((*d)["m_ClassName"].s == "TMP_FontAsset" && fn == "sharedassets0.assets" && pid == pidLetras) { std::string z; if (!anade_letras((const uint8_t*)o.b.data(), o.b.size(), letras, z)) { error = "no puedo añadir las letras a la fuente"; return false; } o.b.swap(z); }
                }
            }
            while (B.size() & 3) B += '\0';
            L.i(pid); L.i(c); L.u(B.size()); L.u(o.b.size()); L.i(k); B += o.b; nl++;
        }
        E.u(M.cad(fn)); E.u(A.externos.size()); for (auto& e : A.externos) E.i(M.busca(e)); E.u(nl); E.pon(L.b);
    }
    Sal SC; std::vector<int> cl; for (int c : CRUDO) if (c != 114) cl.push_back(c); std::sort(cl.begin(), cl.end());
    SC.u(cl.size());
    for (int c : cl) { int raiz = -1; for (auto& a : ARB_CLASE) if (a.clase == c) raiz = a.raiz; if (raiz < 0) { error = "falta una forma"; return false; } std::vector<std::string> out; rec(M, out, raiz); SC.i(c); SC.u(out.size()); for (auto& x : out) SC.pon(x); }
    Sal OR; std::vector<std::pair<int, int>> ov; for (auto& o : orden) if (o.second) ov.push_back({ M.cad(o.first), o.second }); OR.u(ov.size()); for (auto& o : ov) { OR.i(o.first); OR.i(o.second); }
    Sal h; h.b = "APK1"; h.u(M.cads.size()); for (auto& s : M.cads) h.cad(s); h.pon(SC.b); h.pon(OR.b); h.u(8); h.pon(E.b); h.u(B.size()); while (h.b.size() & 15) h.b += '\0';
    if (!escribe(destino + "/juego.pak", h.b.data(), h.b.size(), B.data(), B.size())) { error = "no puedo escribir juego.pak (¿espacio libre?)"; return false; }
    return true;
}
}
