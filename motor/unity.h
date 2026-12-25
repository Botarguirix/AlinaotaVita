// Motor propio compatible con Unity: objetos nativos, escenas y componentes.
#pragma once
#include "motor.h"
#include <vector>
#include <unordered_map>
// --- mates
struct V2 { float x = 0, y = 0; }; struct V3 { float x = 0, y = 0, z = 0; }; struct V4 { float x = 0, y = 0, z = 0, w = 0; }; struct Q4 { float x = 0, y = 0, z = 0, w = 1; }; struct Col { float r = 1, g = 1, b = 1, a = 1; }; struct Rc { float x = 0, y = 0, w = 0, h = 0; };
static inline V2 operator+(V2 a, V2 b) { return { a.x + b.x, a.y + b.y }; } static inline V2 operator-(V2 a, V2 b) { return { a.x - b.x, a.y - b.y }; }
static inline V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; } static inline V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; } static inline V3 operator*(V3 a, float f) { return { a.x * f, a.y * f, a.z * f }; } static inline V3 por(V3 a, V3 b) { return { a.x * b.x, a.y * b.y, a.z * b.z }; }
static inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; } static inline V3 cruz(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static inline Q4 operator*(Q4 a, Q4 b) { return { a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y + a.y * b.w + a.z * b.x - a.x * b.z, a.w * b.z + a.z * b.w + a.x * b.y - a.y * b.x, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z }; }
static inline V3 gira(Q4 q, V3 v) { V3 u{ q.x, q.y, q.z }, t = cruz(u, v) * 2; return v + t * q.w + cruz(u, t); } static inline Q4 inv(Q4 q) { return { -q.x, -q.y, -q.z, q.w }; }
// Matriz 3x4 por columnas: x,y,z ejes; t traslado
struct Mx { V3 x{ 1,0,0 }, y{ 0,1,0 }, z{ 0,0,1 }, t; V3 pt(V3 p) const { return x * p.x + y * p.y + z * p.z + t; } V3 dir(V3 p) const { return x * p.x + y * p.y + z * p.z; } };
static inline Mx operator*(const Mx& a, const Mx& b) { return { a.dir(b.x), a.dir(b.y), a.dir(b.z), a.pt(b.t) }; } Mx mx_trs(V3, Q4, V3); Mx mx_inv(const Mx&); Q4 q_euler(V3 rad); V3 q_aeuler(Q4);
// --- datos del paquete
struct Nodo { uint16_t nom; uint8_t k, sz; uint16_t al, fin; int32_t fijo; };
struct V { const Nodo* n = 0; const uint8_t* p = 0; explicit operator bool() const { return n; } V operator[](const char*) const; V operator[](int) const; int cuenta() const; V sig() const; float f() const; int64_t i() const; std::string s() const; V2 v2() const; V3 v3() const; V4 v4() const; Q4 q() const; Col c() const; };
// Recorre una lista sin repetir saltos: for (Lis l(v); l; l.sigue()) l.v
struct Lis { V v; int q; Lis(V l); explicit operator bool() const { return q > 0; } void sigue(); };
struct Nat; struct GO; struct Comp; struct Trans;
struct Ent { int pid, cls; uint32_t off, len; int k; Nat* n; };
struct Arch { const char* nom; std::vector<int> ext; std::vector<Ent> e; };
extern std::vector<Arch> archs; bool pak_abre(const std::string&); const uint8_t* pak_datos(const Ent&); V pak_v(const Ent&); const char* pak_cad(int); int pak_orden(const char*); int pak_archivo(const char*);
struct Lec { const uint8_t *p, *i; Lec(const uint8_t* a) : p(a), i(a) {} template<class T> T l() { T v; memcpy(&v, p, sizeof v); p += sizeof v; return v; } void al() { p = (const uint8_t*)(((uintptr_t)p + 3) & ~(uintptr_t)3); } int i4() { return l<int32_t>(); } float f() { return l<float>(); } std::string s() { int n = i4(); std::string r((const char*)p, n); p += n; return r; } };
// --- objetos nativos
struct Nat { int cls = 0, id = 0; Obj* m = 0; Klass* k = 0; std::string nom; int16_t arch = -1; int pid = 0; bool cargado = false, muerto = false; int ocultar = 0; virtual ~Nat() {} virtual Nat* clona() { return 0; } };
struct RefN { Nat* p = 0; int id = 0; void operator=(Nat* n) { p = n; id = n ? n->id : 0; } Nat* get() const; };
struct GO : Nat { std::vector<Comp*> c; Trans* t = 0; int capa = 0, etiq = 0; bool act = true, enJer = false; int escena = 0; Nat* clona() override { return new GO(*this); } };
struct Comp : Nat { GO* go = 0; bool hab = true; virtual void remapea(std::unordered_map<Nat*, Nat*>&) {} virtual void activado(bool) {} };
struct Trans : Comp
{
    V3 pos; Q4 rot; V3 esc{ 1,1,1 }; Trans* padre = 0; std::vector<Trans*> h; Mx w; bool sucio = true, rt = false, movido = true; int raizOrden = 0; uint32_t ver = 0;
    V2 amin{ .5f,.5f }, amax{ .5f,.5f }, ap, sd{ 100,100 }, piv{ .5f,.5f }, tam; Nat* clona() override { return new Trans(*this); }
    const Mx& mundo(); void ensucia(); Q4 rotM(); Rc rect() const { return { -piv.x * tam.x, -piv.y * tam.y, tam.x, tam.y }; }
};
struct Msj { void* f[40]; int8_t np[40]; bool serie; Klass* k; int orden; };
enum { M_Awake, M_Start, M_Update, M_LateUpdate, M_FixedUpdate, M_OnEnable, M_OnDisable, M_OnDestroy, M_OnApplicationQuit, M_OnApplicationPause, M_OnApplicationFocus, M_RectDim, M_AntesPadre, M_Padre, M_Hijos, M_Grupo, M_Jerarquia, M_Anim, M_N };
struct Guion : Comp { Msj* ms = 0; bool despierto = false, empezado = false, enab = false; uint32_t serie = 0; Nat* clona() override { auto* g = new Guion(*this); g->despierto = g->empezado = g->enab = false; g->serie = 0; return g; } };
struct Textura; struct Sprite; struct Material; struct Malla;
struct Vert { V3 p; V2 uv; uint32_t c; V2 uv1; };
struct Rend : Comp { std::vector<Material*> mat; int capaOrd = 0, orden = 0; struct Bloque* blq = 0; Nat* clona() override { return new Rend(*this); } };
struct SprR : Rend { Sprite* s = 0; Col c; bool fx = false, fy = false; int modo = 0; V2 tam; Nat* clona() override { auto* r = new SprR(*this); r->blq = 0; return r; } };
struct Bloque { std::vector<std::pair<int, Col>> c; std::vector<std::pair<int, float>> f; Col* col(int i) { for (auto& x : c) if (x.first == i) return &x.second; return 0; } float* flo(int i) { for (auto& x : f) if (x.first == i) return &x.second; return 0; } };
struct Curva { struct K { float t, v, a, b; int w; float wa, wb; }; std::vector<K> k; int pre = 8, post = 8; float ev(float t) const; };
struct Grad { Col c[8]; uint16_t ct[8]{}, at[8]{}; int modo = 0, nc = 2, na = 2; Col ev(float t) const; };
struct LineaR : Rend { std::vector<V3> p; float ancho = 1; Curva ca; Grad g; bool mundo = true, bucle = false; int modoT = 0; Nat* clona() override { return new LineaR(*this); } };
struct EstelaR : Rend { float vida = 5, ancho = 1, dmin = .1f; Curva ca; Grad g; int modoT = 0; struct P { V3 p; float t; }; std::vector<P> p; Nat* clona() override { auto* r = new EstelaR(*this); r->p.clear(); return r; } };
struct MallaR : Rend { Nat* clona() override { return new MallaR(*this); } }; struct MallaF : Comp { Malla* ml = 0; Nat* clona() override { return new MallaF(*this); } };
struct Camara : Comp { int limpia = 2; Col fondo; bool orto = true; float tam = 5, prof = 0, fov = 60, cerca = .3f, lejos = 1000, aspecto = 0; uint32_t masc = ~0u; Rc vista{ 0,0,1,1 }; Nat* clona() override { return new Camara(*this); } };
struct Lienzo : Comp { int modo = 0; RefN cam; float dist = 100, esc = 1, ppu = 100; int capaOrd = 0, orden = 0, canales = 0; bool sobre = false, pix = false; Nat* clona() override { return new Lienzo(*this); } void remapea(std::unordered_map<Nat*, Nat*>& m) override { auto i = m.find(cam.p); if (i != m.end()) cam = i->second; } void activado(bool) override; };
struct Grupo : Comp { float a = 1; bool inter = true, bloq = true, igno = false; Nat* clona() override { return new Grupo(*this); } void activado(bool) override; };
struct RendUI : Comp { std::vector<Material*> mat, pop; Textura* tex = 0; std::vector<Vert> v; std::vector<uint16_t> i; std::vector<int> sub; Col c; bool cull = false, transp = true, recorta = false, haypop = false; Rc rec; int prof = -1; uint32_t verT = 0; Nat* clona() override { auto* r = new RendUI(*this); r->v.clear(); r->i.clear(); r->mat.clear(); r->pop.clear(); r->tex = 0; r->sub.clear(); return r; } };
struct CajaCol : Comp { V2 des, tam{ 1,1 }; float radio = 0; Nat* clona() override { return new CajaCol(*this); } };
struct Fuente : Comp { Nat* clip = 0; Nat* grupo = 0; float vol = 1, tono = 1; bool bucle = false, alDesp = false, mudo = false; void* voz = 0; Nat* clona() override { auto* r = new Fuente(*this); r->voz = 0; return r; } void activado(bool) override; ~Fuente() override; };
struct Textura : Nat { int w = 1, h = 1, filtro = 1, envol = 1, fmt = 0; unsigned gl = 0; bool pedida = false, propia = false; std::vector<uint8_t> px; int usada = 0; };
struct Sprite : Nat { Rc r, tr; V2 des, piv, tdes; V4 borde; float ppu = 100; Textura* tex = 0; bool atlas = false; int aj = 0; std::vector<V4> v; std::vector<uint16_t> i; V4 uv() const; };
struct Shader : Nat { struct P { std::string n; int id, tipo; float d[4]; std::string tx; }; std::vector<P> p; };
struct Material : Nat { Shader* sh = 0; std::unordered_map<int, Col> col; std::unordered_map<int, float> flo; std::unordered_map<int, Textura*> tex; std::unordered_map<int, V4> st; std::vector<std::string> cl; int cola = -1; int tipo = 0; uint32_t ver = 0; Material* base = 0; Nat* clona() override { auto* m = new Material(*this); m->arch = -1; return m; } };
struct Malla : Nat { std::vector<V3> p; std::vector<V4> uv, uv1; std::vector<uint32_t> c; std::vector<std::vector<uint16_t>> i; V3 bc, be; };
struct Texto : Nat { std::string d; }; struct Letra : Nat { Material* mat = 0; int tam = 16; };
struct Atlas : Nat { std::vector<std::pair<std::string, Nat*>> s; };
struct ClipSon : Nat { float dur = 0; int frec = 44100, can = 2; void* dat = 0; };
struct Pista { uint32_t ruta, attr; int tipo; bool pp; int n; Nat* guion; struct K { float t, a, b, c, d; }; struct KP { float t; Nat* o; }; std::vector<K> k[4]; std::vector<KP> kp; };
struct Clip : Nat { float mu = 60, t0 = 0, t1 = 1; bool bucle = false; std::vector<Pista> p; struct Ev { float t; std::string f, d; float fl; int i; Nat* obj; }; std::vector<Ev> ev; };
struct Contr : Nat { struct Par { uint32_t id; int t; float v; }; struct Con { uint32_t modo, ev; float um, sal; }; struct Tr { int d; float dur, des, sal; bool haySal, fija, yo; int inter; std::vector<Con> c; }; struct Est { uint32_t nom, ruta, etiq; float vel; uint32_t velP; bool wd; int clip; uint32_t bp; std::vector<std::pair<float, int>> bh; std::vector<Tr> t; }; struct Maq { int def; std::vector<Est> e; std::vector<Tr> t; }; struct Cap { int maq; float peso; uint32_t id; int modo; };
    std::vector<Par> par; std::vector<Cap> capa; std::vector<Maq> maq; std::vector<Clip*> clips; Contr* base = 0; }; // base: AnimatorOverrideController
struct Animador : Comp { Contr* c = 0; struct Alma* al = 0; int modoT = 0; Nat* clona() override { auto* a = new Animador(*this); a->al = 0; return a; } void activado(bool) override; ~Animador() override; };
struct Director : Comp { Nat* asset = 0; int inicial = 0, envol = 0; double t = 0; bool toca = false; std::vector<std::pair<Nat*, Nat*>> lig; struct Cine* ci = 0; Nat* clona() override { auto* d = new Director(*this); d->ci = 0; return d; } void remapea(std::unordered_map<Nat*, Nat*>& m) override { for (auto& x : lig) { auto i = m.find(x.second); if (i != m.end()) x.second = i->second; } } void activado(bool) override; ~Director() override; };
struct DatPS; struct Emisor; struct SisPart : Comp { DatPS* d = 0; Emisor* e = 0; bool propio = false; Nat* clona() override; void activado(bool) override; ~SisPart() override; }; struct PartR : Rend { int modo = 0, ordenar = 0; float largo = 0, velEsc = 0, fudge = 0, maxT = .5f; V3 piv, flip; bool roll = true; int alin = 0; Malla* ml = 0; Nat* clona() override { return new PartR(*this); } };
struct EstEnt { uint32_t bot = 0; V2 ls, rs, raton; uint8_t rb = 0; float rueda = 0; std::vector<std::string> tec; }; extern EstEnt ent; enum { B_SUR = 1, B_ESTE = 2, B_OESTE = 4, B_NORTE = 8, B_ARR = 16, B_ABA = 32, B_IZQ = 64, B_DER = 128, B_L = 256, B_R = 512, B_LT = 1024, B_RT = 2048, B_START = 4096, B_SELECT = 8192 }; void cam_rayo(Camara*, V2, V3&, V3&); Shader* shader_nom(const std::string&); Material* mat_ui(); Textura* tex_blanca();
extern std::vector<Nat*> tabla; int nat_alta(Nat*); inline Nat* RefN::get() const { return p && (size_t)id < tabla.size() && tabla[id] == p && !p->muerto ? p : 0; }
Klass* clase(const char* full); Obj* man(Nat*); Nat* nat(Obj*); Nat* natNC(Obj*); template<class T> static inline T* N(Obj* o) { return (T*)natNC(o); }
Nat* obj_carga(int arch, int64_t pid); Nat* pptr(int arch, V p); void obj_vacia_cola(); template<class T> static inline T* aT(Nat* n, int cls) { return n && n->cls == cls ? (T*)n : 0; }
Comp* comp(GO*, int cls); static inline SprR* sprR(GO* g) { return (SprR*)comp(g, 212); }
void escena_carga(const char* nom, bool aditiva); void mundo_inicia(); void mundo_paso(float dt); void go_activa(GO*, bool); void go_borra(Nat*, bool ya); bool padreDe(Trans* a, Trans* b); void t_padre(Trans*, Trans*, bool mundo); void rt_recalcula(Trans*); void t_ponPos(Trans*, V3); void t_ponLocal(Trans*, V3);
void msj(Guion*, int m); void msj_go(GO*, int m); void msj_arbol(GO*, int m); struct Llama { static bool f0(void* f, Obj* a); static bool f1(void* f, Obj* a, Obj* b); static bool s0(void* f); static bool fi(void* f, Obj* a, int i); };
extern struct Reloj { float t = 0, dt = 0, fdt = .02f, ut = 0, udt = 0, esc = 1, suave = .016f; double real = 0; int marco = 0, objetivo = 60, vs = 1; } reloj;
int etiq_id(const std::string&, bool crea = true); const char* etiq_nom(int); int capa_id(const std::string&); int prop_id(const std::string&); const std::string& prop_nom(int); int ord_valor(int id); int ord_id(const std::string&);
extern int pantW, pantH; void lienzos_coloca(); void lienzos_sucio(); Lienzo* lienzo_de(Trans*); Lienzo* lienzo_raiz(Trans*); float grupo_alfa(Trans*); void lienzos_prof();
void anim_paso(float dt, float udt); void part_paso(float dt); void part_marca(); void dir_paso(float); void son_paso(float); void entrada_paso(); void dibuja_todo(); void son_marca(); void gc_marca(Obj*); void gc_raiz(void*, size_t); extern void (*gc_gancho)(); void ent_marca();
Obj* lista_pon(Obj* lista, const std::vector<Obj*>&); Curva* curva_de(Obj*); Obj* curva_obj(const Curva&); Grad* grad_de(Obj*); Curva lee_curva(V); Grad lee_grad(V); Mx cam_vista(Camara*); void cam_proy(Camara*, float m[16]); void tex_sube(Textura*); void tex_borra(Textura*); double ahora();
extern std::vector<Camara*> camaras; extern std::vector<Lienzo*> lienzos; extern std::vector<Rend*> rends; extern std::vector<Animador*> animadores; extern std::vector<SisPart*> sistemas; extern std::vector<Director*> directores; extern std::vector<Fuente*> fuentes; extern std::vector<CajaCol*> cajas;
template<class T> static inline void quita(std::vector<T*>& v, T* x) { for (size_t i = 0; i < v.size(); i++) if (v[i] == x) { v[i] = v.back(); v.pop_back(); return; } }
