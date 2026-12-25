// Convierte el cuerpo de un metodo.
using System.Reflection.Emit;
using System.Reflection.Metadata;
using System.Reflection.Metadata.Ecma335;
using System.Text;
namespace Traductor;

public sealed partial class Gen
{
    static readonly OpCode[] op1 = new OpCode[256], op2 = new OpCode[256];
    static Gen() { foreach (var f in typeof(OpCodes).GetFields()) if (f.GetValue(null) is OpCode o) { ushort v = (ushort)o.Value; if (o.Size == 1) op1[v] = o; else op2[v & 255] = o; } }
    struct Ins { public int Off, Next; public OpCode Op; public long I; public double R; public int[]? Sw; }
    static List<Ins> Lee(byte[] b)
    {
        var l = new List<Ins>(); int p = 0;
        while (p < b.Length)
        {
            var i = new Ins { Off = p }; int c = b[p++]; i.Op = c == 0xFE ? op2[b[p++]] : op1[c];
            switch (i.Op.OperandType)
            {
                case OperandType.InlineNone: break;
                case OperandType.ShortInlineBrTarget: i.I = (sbyte)b[p++] + p; break;
                case OperandType.ShortInlineI: i.I = i.Op == OpCodes.Ldc_I4_S ? (sbyte)b[p] : b[p]; p++; break;
                case OperandType.ShortInlineVar: i.I = b[p++]; break;
                case OperandType.InlineVar: i.I = BitConverter.ToUInt16(b, p); p += 2; break;
                case OperandType.InlineI8: i.I = BitConverter.ToInt64(b, p); p += 8; break;
                case OperandType.InlineR: i.R = BitConverter.ToDouble(b, p); p += 8; break;
                case OperandType.ShortInlineR: i.R = BitConverter.ToSingle(b, p); p += 4; break;
                case OperandType.InlineBrTarget: i.I = BitConverter.ToInt32(b, p); p += 4; i.I += p; break;
                case OperandType.InlineSwitch: { int n = BitConverter.ToInt32(b, p); p += 4; i.Sw = new int[n]; for (int k = 0; k < n; k++) i.Sw[k] = BitConverter.ToInt32(b, p + 4 * k) + p + 4 * n; p += 4 * n; break; }
                default: i.I = BitConverter.ToInt32(b, p); p += 4; break;
            }
            i.Next = p; l.Add(i);
        }
        return l;
    }
    sealed class E { public string K = "", V = ""; public T? Ty; public M? Fn; }

    string Cuerpo(M m)
    {
        string modo = Modo(m); string fir = Firma(m); foreach (var p in m.Params) CT(p);
        if (Intrinseco(m) is { } ib) return fir + "{ " + ib + " }\n";
        string ret0 = CT(m.Ret) == "void" ? "" : $"return {{}};";
        if (modo == "nulo") return fir + "{ " + ret0 + " }\n";
        if (modo == "error") return fir + $"{{ il_falta(\"{Names.San(m.Name)}\"); {ret0} }}\n";
        if (m.D.Owner.IsDelegate && m.D.Name == "Invoke") return Invoca(m);
        if (m.D.Native || modo == "nativo")
        {
            string n = NomNativa(m); nativas[n] = Firma(m, n) + "; // " + m.Name; var ar = Enumerable.Range(0, m.Params.Length + (m.D.Static ? 0 : 1)).Select(i => "a" + i);
            return fir + (hechas.Contains(n) ? $"{{ return {n}({string.Join(",", ar)}); }}\n" : $"{{ il_falta(\"{n}\"); {ret0} }}\n");
        }
        if (m.D.Abstract) return fir + "{ il_falta(\"abstracto\"); " + ret0 + " }\n";
        return new Cu(this, m).Hace(fir);
    }
    string Invoca(M m)
    {
        string r = CT(m.Ret), ta = string.Concat(m.Params.Select(p => "," + CT(p))), va = string.Concat(m.Params.Select((p, i) => ",a" + (i + 1))), va0 = va.TrimStart(','), ta0 = ta.TrimStart(','), rv = r == "void" ? "" : "r=";
        var md = W.Fields(W.Find("System.MulticastDelegate")).First(f => f.D.Name == "delegates"); Usa(md.Owner); string D = CN(W.Find("System.Delegate")), MD = CN(md.Owner);
        var fs = W.Fields(W.Find("System.Delegate")); string mp = fs.First(f => f.D.Name == "method_ptr").C, tg = fs.First(f => f.D.Name == "m_target").C, ea = fs.First(f => f.D.Name == "extra_arg").C;
        return Firma(m) + $"{{ if(!a0) il_nre(); {(r == "void" ? "" : r + " r={};")} Arr* l=(Arr*)(({MD}*)a0)->{md.C}; int n=l?l->len:1; for(int i=0;i<n;i++){{ {D}* d=({D}*)(l?AD(l,Obj*)[i]:a0); if(d->{ea}) {rv}(({r}(*)({ta0}))d->{mp})({va0}); else {rv}(({r}(*)(Obj*{ta}))d->{mp})(d->{tg}{va}); }} {(r == "void" ? "" : "return r;")} }}\n";
    }
    string NuevoCtor(T t, string v = "o") { Crea(t); var c = W.Full(t.Def!).Methods.FirstOrDefault(x => x.Name == ".ctor" && x.Params.Length == 0); if (c == null) return $"Obj* {v}=il_new({KL(t)});"; var mm = W.Inst(t, c, []); Llega(mm); return $"Obj* {v}=il_new({KL(t)}); {Sym(mm)}({v});"; }
    T Gen1(string n, T a) { var asm = W.Asms["mscorlib"]; return W.Of(W.Def(asm, asm.Types[n]), a); }
    string? Intrinseco(M m)
    {
        string on = m.Owner.Kind == K.Def ? m.Owner.Def!.FullName : "", n = m.D.Name;
        if (n == "CreateComparer" && on is "System.Collections.Generic.EqualityComparer`1" or "System.Collections.Generic.Comparer`1" && n == "CreateComparer")
        {
            bool eq = on.Contains("Equality"); string p = "System.Collections.Generic."; var a = m.Owner.Args[0]; bool nul = a.Kind == K.Def && a.Def!.FullName == "System.Nullable`1";
            T c = eq ? (a.Name == "System.Byte" ? W.Find(p + "ByteEqualityComparer") : W.Assignable(a, Gen1("System.IEquatable`1", a)) ? Gen1(p + "GenericEqualityComparer`1", a) : a.Kind == K.Def && a.Def!.IsEnum && KD(a) == "i4" ? Gen1(p + "EnumEqualityComparer`1", a) : nul && W.Assignable(a.Args[0], Gen1("System.IEquatable`1", a.Args[0])) ? Gen1(p + "NullableEqualityComparer`1", a.Args[0]) : Gen1(p + "ObjectEqualityComparer`1", a))
                : W.Assignable(a, Gen1("System.IComparable`1", a)) ? Gen1(p + "GenericComparer`1", a) : Gen1(p + "ObjectComparer`1", a);
            return NuevoCtor(c) + " return o;";
        }
        if (m.Args.Length == 1 && (n == "AddComponent" && on is "UnityEngine.GameObject" or "MWUtil.GameObjectExtension" && n == "AddComponent" || n == "CreateInstance" && on == "UnityEngine.ScriptableObject") && !m.Args[0].IsVT && m.Args[0].Kind == K.Def && (m.Args[0].Def!.Attr & System.Reflection.TypeAttributes.Abstract) == 0) { if (!guiones.Contains(m.Args[0])) Guion(m.Args[0]); return null; }
        if (on == "System.Activator" && n == "CreateInstance" && m.Args.Length == 1) { var a = m.Args[0]; return a.IsVT ? "return {};" : NuevoCtor(a) + " return o;"; }
        if (on == "System.Enum" && n == "TryParse" && m.Args.Length == 1) { var a = m.Args[0]; bool ic = m.Params.Length == 3; Crea(a); return $"int64_t v=0; bool ok=il_enumlee({KL(a)},a0,{(ic ? "a1" : "0")},&v); *({CT(a)}*){(ic ? "a2" : "a1")}=({CT(a)})v; return ok;"; }
        if (on == "System.Array" && n is "GetRawSzArrayData" or "GetRawArrayData") return "NC(a0); return (intptr_t)AD(a0,char);";
        if (on == "MWUtil.JsonDotNetLinker" && n == "DeserializeObject" && m.Args.Length == 1) { var a = m.Args[0]; Json(a); return $"return il_json({KL(a)},a1);"; }
        if (on == "System.ByReference`1" && n == ".ctor") return "*(intptr_t*)a0=(intptr_t)a1;"; if (on == "System.ByReference`1" && n == "get_Value") return "return *(intptr_t*)a0;";
        if (n is "UnsafeEnumCast" or "UnsafeEnumCastLong") return $"return a0;";
        if (n == "IsReferenceOrContainsReferences" && m.Args.Length == 1) return "return " + (ConRefs(m.Args[0]) ? "1" : "0") + ";";
        if (n == "GetGenericValue_icall") { var c = CT(m.Args[0]); return $"*({c}*)a2=AD(*(Arr**)a0,{c})[a1];"; }
        if (n == "SetGenericValue_icall") { var c = CT(m.Args[0]); return $"AD(*(Arr**)a0,{c})[a1]=*({c}*)a2;"; }
        if (on == "System.Threading.Interlocked" && m.Args.Length == 1) return n == "CompareExchange" ? "Obj* r=*(Obj**)a0; if(r==a2) *(Obj**)a0=a1; return r;" : "Obj* r=*(Obj**)a0; *(Obj**)a0=a1; return r;";
        if (on == "System.Threading.Volatile" && n == "Read") return $"return *({CT(m.Ret)}*)a0;"; if (on == "System.Threading.Volatile" && n == "Write") return $"*({CT(m.Params[1])}*)a0=a1;";
        if (m.ArrayFn != null) return ArrFn(m); return null;
    }
    string ArrFn(M m)
    {
        var t = m.ArrayFn!; int r = t.Rank; string c = CT(t.El!), chk = "if(!a0) il_nre(); int32_t* d=(int32_t*)((Arr*)a0+1); (void)d; "; string ix = "a1"; for (int i = 1; i < r; i++) ix = $"({ix})*d[{i}]+a{i + 1}"; for (int i = 0; i < r; i++) chk += $"if((uint32_t)a{i + 1}>=(uint32_t)d[{i}]) il_ior(); ";
        string p = $"(({c}*)((char*)a0+MDO({r})))[{ix}]"; return m.D.Name switch { "Get" => chk + "return " + p + ";", "Set" => chk + p + $"=a{r + 1};", "Address" => chk + "return (intptr_t)&" + p + ";", _ => "" };
    }
    public bool ConRefs(T t) { if (t.IsRef) return true; if (t.IsPtr || EsPrim(t) || !t.IsVT) return false; return W.Fields(t).Any(f => !f.D.Static && f.Type != t && ConRefs(f.Type)); }

    sealed class Cu
    {
        readonly Gen g; readonly M m; readonly World W; readonly Asm A; readonly StringBuilder o = new(); List<E> st = new(); readonly Dictionary<string, string> vars = new(); readonly MethodBodyBlock body; readonly ExceptionRegion[] R; readonly string L;
        readonly Dictionary<int, List<E>> ent = new(); readonly List<(int off, int len)> grupos = new(); readonly Dictionary<int, SortedDictionary<int, int>> salidas = new(); bool muerto; int tmp;
        public Cu(Gen g, M m) { this.g = g; this.m = m; W = g.W; A = m.D.Owner.A; body = m.D.Body; R = body.ExceptionRegions.ToArray(); L = R.Length > 0 ? "L." : ""; }
        T Ty(long tok) => W.ResolveType(A, (int)tok, m.Owner.Args, m.Args);
        string Var(int d, string k) { string n = (k.Length <= 2 ? k : "v" + Names.Hash(k).ToString("x")) + "_" + d; vars[n] = KC(k); return L + n; }
        void P(string s) => o.Append("  ").Append(s).Append('\n');
        E Push(string k, string expr, T? ty = null) { var e = new E { K = k, V = Var(st.Count, k), Ty = ty }; P($"{e.V}={expr};"); st.Add(e); return e; }
        E Pop() { if (st.Count == 0) throw new Exception("pila vacia"); var e = st[^1]; st.RemoveAt(st.Count - 1); return e; }
        string Conv(E e, T t) { string c = g.CT(t); string k = g.KD(t); if (k.Length > 2 && !IsBasic(k)) return e.K == k ? e.V : e.K == "ni" ? $"*({c}*){e.V}" : e.V; return c == KC(e.K) ? e.V : $"({c})" + e.V; }
        static bool IsBasic(string k) => k is "i4" or "i8" or "ni" or "f4" or "f8" or "o";
        void Lab(int off) => o.Append($"I{off:x}:;\n");
        void Enlaza(int off) { if (!ent.TryGetValue(off, out var l)) { ent[off] = st.Select(x => new E { K = x.K, V = x.V, Ty = x.Ty }).ToList(); return; } for (int i = 0; i < Math.Min(l.Count, st.Count); i++) if (l[i].V != st[i].V) P($"{l[i].V}=({KC(l[i].K)}){st[i].V};"); }
        bool En(int p, int off, int len) => p >= off && p < off + len;
        string Destino(int desde, int a) { for (int k = 0; k < grupos.Count; k++) if (grupos[k].off == a && En(desde, grupos[k].off, grupos[k].len)) return $"D{a:x}"; return $"I{a:x}"; }
        string Salta(int desde, int a) { Enlaza(a); return "goto " + Destino(desde, a) + ";"; }
        void Sale(int desde, int a)
        {
            string pop = ""; 
            foreach (var x in grupos.Select((q, k) => (q, k)).Where(x => En(desde, x.q.off, x.q.len) && !En(a, x.q.off, x.q.len)).OrderBy(x => x.q.len))
            {
                pop = $"eh_top=L.e[{x.k}].prev;"; int f = Array.FindIndex(R, r => r.Kind == ExceptionRegionKind.Finally && r.TryOffset == x.q.off && r.TryLength == x.q.len);
                if (f >= 0) { if (!salidas.TryGetValue(f, out var d)) salidas[f] = d = new(); if (!d.TryGetValue(a, out int n)) d[a] = n = d.Count + 1; P($"{{ {pop} L.lt[{f}]={n}; L.ex[{x.k}]=0; goto F{f}; }}"); return; }
            }
            if (!ent.ContainsKey(a)) ent[a] = new(); P($"{{ {pop} goto {Destino(desde, a)}; }}");
        }
        void Cc(T t) { if (t.Kind != K.Def) return; var d = W.Full(t.Def!); if (d.Cctor == null) return; if (t == m.Owner && (!d.BeforeFieldInit || m.D.Name == ".cctor")) return; g.conCctor.Add(t); g.Clase(t); var c = W.Inst(t, d.Cctor, []); g.Llega(c); P($"CC({g.CN(t)});"); }
        string St(FI f) { g.statics.Add(f.Owner); g.Usa(f.Owner); foreach (var x in W.Fields(f.Owner)) if (x.D.Static && !x.D.Literal) g.CT(x.Type); Cc(f.Owner); return $"s_{g.CN(f.Owner)}.{f.C}"; }
        string Campo(E e, FI f)
        {
            if (g.EsPrim(f.Owner)) return e.K == "ni" ? $"*({g.CT(f.Owner)}*){e.V}" : e.V; string c = g.CT(f.Type); g.Usa(f.Owner); 
            if (e.K == "o") { P($"NC({e.V});"); return $"(({g.CN(f.Owner)}*){e.V})->{f.C}"; } if (e.K == "ni") return f.Owner.IsVT ? $"(({g.CN(f.Owner)}*){e.V})->{f.C}" : $"(({g.CN(f.Owner)}*){e.V})->{f.C}"; return $"{e.V}.{f.C}";
        }
        static string Ar(string k) => k;
        void Bin(string op, bool un = false)
        {
            var b = Pop(); var a = Pop(); string k = a.K == "f8" || b.K == "f8" ? "f8" : a.K == "f4" || b.K == "f4" ? "f4" : a.K == "ni" || b.K == "ni" || a.K == "o" || b.K == "o" ? "ni" : a.K == "i8" || b.K == "i8" ? "i8" : "i4"; string c = KC(k); string u = k switch { "i4" => "uint32_t", "i8" => "uint64_t", "ni" => "uintptr_t", _ => c }; if (un) c = u;
            if (op is "/" or "%") { if (k[0] == 'f') Push(k, op == "/" ? $"({c}){a.V}/({c}){b.V}" : (k == "f4" ? "fmodf" : "fmod") + $"({a.V},{b.V})"); else Push(k, $"{(op == "/" ? "il_div" : "il_rem")}<{c}>({a.V},{b.V})"); }
            else Push(k, $"({c}){a.V}{op}({c}){b.V}");
        }
        void Des(string op, bool un) { var b = Pop(); var a = Pop(); string c = un ? a.K switch { "i4" => "uint32_t", "i8" => "uint64_t", _ => "uintptr_t" } : KC(a.K); Push(a.K, $"({c}){a.V}{op}({b.V}&{(a.K == "i8" ? "63" : a.K == "ni" ? "(sizeof(intptr_t)*8-1)" : "31")})"); }
        string Cmp(string op, bool un)
        {
            var b = Pop(); var a = Pop(); bool f = a.K[0] == 'f' && b.K[0] == 'f'; if (f) { if (un && op != "!=" && op != "==") { string inv = op switch { "<" => ">=", ">" => "<=", "<=" => ">", ">=" => "<", _ => op }; return $"!({a.V}{inv}{b.V})"; } return $"{a.V}{op}{b.V}"; }
            if (a.K == b.K && !un) return $"{a.V}{op}{b.V}"; string c = a.K is "o" or "ni" || b.K is "o" or "ni" ? un ? "uintptr_t" : "intptr_t" : a.K == "i8" || b.K == "i8" ? un ? "uint64_t" : "int64_t" : un ? "uint32_t" : "int32_t"; return $"({c}){a.V}{op}({c}){b.V}";
        }
        string Cast(string c, string v) => c is "intptr_t" or "uintptr_t" ? $"({c}){v}" : $"({c}){v}";
        void ConvN(string k, string c, bool un = false) { var a = Pop(); string v = a.V; if (un) v = a.K switch { "i4" => "(uint32_t)" + v, "i8" => "(uint64_t)" + v, "ni" => "(uintptr_t)" + v, _ => v }; if (a.K[0] == 'f' && k[0] != 'f') v = $"il_f2i<{c}>({v})"; else if (a.K == "o") v = $"({c})(intptr_t){v}"; else v = $"({c}){v}"; Push(k, v); }
        void LdInd(string c, string k) { var a = Pop(); P($"NC({a.V});"); Push(k, $"*({c}*){a.V}"); }
        void StInd(string c) { var v = Pop(); var a = Pop(); P($"NC({a.V}); *({c}*){a.V}=({c}){v.V};"); }
        void LdEl(string c, string k) { var i = Pop(); var a = Pop(); P($"AC({a.V},{i.V});"); Push(k, $"AD({a.V},{c})[{i.V}]"); }
        void StEl(string c, T? t = null) { var v = Pop(); var i = Pop(); var a = Pop(); P($"AC({a.V},{i.V}); AD({a.V},{c})[{i.V}]={(t != null ? Conv(v, t) : $"({c}){v.V}")};"); }
        void Caja(E e, T t)
        {
            if (t.IsRef) { st.Add(e); return; }
            if (t.Kind == K.Def && t.Def!.FullName == "System.Nullable`1") { var fs = W.Fields(t); var hv = fs.First(f => f.D.Name.EndsWith("asValue", StringComparison.OrdinalIgnoreCase)); var va = fs.First(f => f.D.Name == "value"); g.Crea(t.Args[0]); g.CT(t); Push("o", $"{e.V}.{hv.C}?il_box({g.KL(t.Args[0])},{e.V}.{va.C}):0"); return; }
            g.Crea(t); Push("o", $"il_box<{g.CT(t)}>({g.KL(t)},{Conv(e, t)})");
        }
        void Llama(M c, bool virt, T? con)
        {
            int n = c.Params.Length; var ar = new E[n]; for (int i = n - 1; i >= 0; i--) ar[i] = Pop(); string args = string.Concat(ar.Select((e, i) => "," + Conv(e, c.Params[i]))); E? th = null; string fn = "";
            foreach (var p in c.Params) g.CT(p); string rt = g.CT(c.Ret);
            if (!c.D.Static)
            {
                th = Pop();
                if (con != null)
                {
                    if (con.IsRef) { th = new E { K = "o", V = Var(st.Count, "o") }; P($"{th.V}=*(Obj**){L0(th, "ni")};"); }
                    else
                    {
                        M? im = null; if (c.Owner.Def!.IsInterface) im = g.ResuelveIf(con, c); else { var v = g.VT(con); int s = g.Slot(c); if (s < v.Count) im = v[s]; if (im != null && im.D.GenericCount > 0) im = W.Inst(im.Owner, im.D, c.Args); }
                        if (im != null && im.Owner.IsVT) { c = im; virt = false; }
                        else { string pv = Var(st.Count, "ni"); Caja(new E { K = g.KD(con), V = $"(*({g.CT(con)}*){pv})", Ty = con }, con); th = Pop(); }
                    }
                }
                if (!c.Owner.IsVT) P($"NC({th.V});"); string self = c.Owner.IsVT ? (th.K == "o" ? $"(intptr_t)({th.V}+1)" : $"(intptr_t){th.V}") : (th.K == "o" ? th.V : $"(Obj*){th.V}"); args = self + args;
                bool sellado = !c.D.Virtual || c.D.Final || c.Owner.Def != null && (c.Owner.Def.Attr & System.Reflection.TypeAttributes.Sealed) != 0 || c.Owner.IsVT;
                if (virt && (!sellado || c.Owner.Def!.IsInterface))
                {
                    g.LlamaVirtual(c); string sg = $"(({rt}(*)(Obj*{string.Concat(c.Params.Select(p => "," + g.CT(p)))}))"; if (c.IfId >= 0) { int q = tmp++; P($"static IfC c{q};"); fn = $"{sg}il_if({th.V},{c.IfId},&c{q}))"; } else fn = $"{sg}il_vt({th.V})[{g.Slot(c)}])";
                }
            }
            else args = args.TrimStart(',');
            if (fn == "") { if (c.D.Static || c.D.Name == ".ctor") Cc(c.Owner); if (c.D.Abstract && c.ArrayFn == null) throw new Exception("llamada a abstracto " + c); g.Llega(c); fn = g.Sym(c); }
            if (rt == "void") P($"{fn}({args});"); else Push(g.KD(c.Ret), $"{fn}({args})", c.Ret);
        }
        string L0(E e, string k) => Var(st.Count, k);
        void Nuevo(M c, E? _)
        {
            int n = c.Params.Length; var t = c.Owner;
            if (t.Kind == K.MdArray) { var ds = new string[n]; for (int i = n - 1; i >= 0; i--) ds[i] = Pop().V; if (n != t.Rank) throw new Exception("matriz con limites"); g.Crea(t); Push("o", $"il_newmd({g.KL(t)},{n},(int32_t[]){{{string.Join(",", ds)}}})"); return; }
            if (t.Def!.IsDelegate) { var f = Pop(); var ob = Pop(); g.Crea(t); g.Crea(W.Arr(W.Find("System.Delegate"))); Push("o", $"il_newdel({g.KL(t)},{ob.V},{f.V},{(f.Fn != null && f.Fn.D.Static ? $"{ob.V}==0" : "0")})"); return; }
            var ar = new E[n]; for (int i = n - 1; i >= 0; i--) ar[i] = Pop(); string args = string.Concat(ar.Select((e, i) => "," + Conv(e, c.Params[i])));
            if (t.Name == "System.String") { var cs = W.Full(t.Def).Methods.First(x => x.Name == "CreateString" && x.Params.SequenceEqual(c.D.Params)); var cm = W.Inst(t, cs, []); g.Llega(cm); Push("o", $"{g.Sym(cm)}(0{args})"); return; }
            Cc(t); g.Llega(c); int q = tmp++;
            if (t.IsVT) { string ct = g.CT(t); g.Clase(t); var e = new E { K = g.KD(t), V = Var(st.Count, g.KD(t)), Ty = t }; P($"{{ {ct} n{q}={{}}; {g.Sym(c)}((intptr_t)&n{q}{args}); {e.V}=n{q}; }}"); st.Add(e); }
            else { g.Crea(t); var e = new E { K = "o", V = Var(st.Count, "o"), Ty = t }; P($"{{ Obj* n{q}=il_new({g.KL(t)}); {g.Sym(c)}(n{q}{args}); {e.V}=n{q}; }}"); st.Add(e); }
        }
        public string Hace(string firma)
        {
            var ins = Lee(body.GetILBytes()!); var loc = body.LocalSignature.IsNil ? [] : A.R.GetStandaloneSignature(body.LocalSignature).DecodeLocalSignature(W, null).Select(t => W.Sub(t, m.Owner.Args, m.Args)).ToArray();
            var par = new List<(string c, T? t)>(); if (!m.D.Static) par.Add((m.Owner.IsVT ? "intptr_t" : "Obj*", null)); foreach (var p in m.Params) par.Add((g.CT(p), p));
            foreach (var r in R) if (!grupos.Contains((r.TryOffset, r.TryLength))) grupos.Add((r.TryOffset, r.TryLength)); // del interior al exterior segun la tabla
            var sm = new StringBuilder(); var labels = new HashSet<int>(); foreach (var i in ins) { if (i.Op.OperandType is OperandType.InlineBrTarget or OperandType.ShortInlineBrTarget) labels.Add((int)i.I); if (i.Sw != null) foreach (var x in i.Sw) labels.Add(x); }
            foreach (var r in R) { labels.Add(r.HandlerOffset); labels.Add(r.TryOffset); if (r.Kind == ExceptionRegionKind.Filter) labels.Add(r.FilterOffset); }
            foreach (var r in R) if (r.Kind == ExceptionRegionKind.Catch) ent[r.HandlerOffset] = [new E { K = "o", V = Var(0, "o"), Ty = W.TypeOf(A, r.CatchType) }]; else if (r.Kind == ExceptionRegionKind.Filter) { ent[r.HandlerOffset] = [new E { K = "o", V = Var(0, "o") }]; ent[r.FilterOffset] = [new E { K = "o", V = Var(0, "o") }]; } else ent[r.HandlerOffset] = [];
            T? con = null; bool volat = false; _ = volat;
            foreach (var i in ins)
            {
                for (int k = 0; k < R.Length; k++) if (R[k].HandlerOffset + R[k].HandlerLength == i.Off) Fin(k);
                if (labels.Contains(i.Off)) { if (!muerto) Enlaza(i.Off); st = ent.TryGetValue(i.Off, out var es) ? new(es) : new(); Lab(i.Off); muerto = false; }
                else if (muerto) { st = new(); muerto = false; if (!labels.Contains(i.Off)) { } }
                foreach (var (q, k) in grupos.Select((q, k) => (q, k)).Where(x => x.q.off == i.Off).OrderByDescending(x => x.q.len)) { P($"L.e[{k}].prev=eh_top; eh_top=&L.e[{k}]; if(EHSET(L.e[{k}])) goto H{k};"); }
                if (grupos.Any(q => q.off == i.Off)) o.Append($"D{i.Off:x}:;\n");
                Una(i, ref con, loc, par);
            }
            for (int k = 0; k < R.Length; k++) if (R[k].HandlerOffset + R[k].HandlerLength == ins[^1].Next) Fin(k);
            Despacho();
            var h = new StringBuilder(); h.Append(firma).Append("{\n"); string z(string c) => c;
            if (R.Length > 0)
            {
                h.Append($"  struct {{ Eh e[{grupos.Count}]; Obj* ex[{grupos.Count}]; int lt[{R.Length}];"); for (int k = 0; k < par.Count; k++) h.Append($" {par[k].c} a{k};"); for (int k = 0; k < loc.Length; k++) h.Append($" {g.CT(loc[k])} l{k};"); foreach (var v in vars) h.Append($" {v.Value} {v.Key};"); h.Append(" } L; memset((void*)&L,0,sizeof L); ESC(L);\n"); for (int k = 0; k < par.Count; k++) h.Append($"  L.a{k}=a{k};\n");
            }
            else { for (int k = 0; k < loc.Length; k++) h.Append($"  {g.CT(loc[k])} l{k}={{}};\n"); foreach (var v in vars) h.Append($"  {z(v.Value)} {v.Key};\n"); }
            h.Append(o); h.Append("}\n"); return h.ToString();
        }
        void Fin(int k)
        {
            var r = R[k]; if (r.Kind is not (ExceptionRegionKind.Finally or ExceptionRegionKind.Fault)) return; int gr = grupos.IndexOf((r.TryOffset, r.TryLength)); o.Append($"E{k}:;\n"); P($"if(L.ex[{gr}]) il_lanza(L.ex[{gr}]);");
            if (salidas.TryGetValue(k, out var d)) { P($"switch(L.lt[{k}]){{"); foreach (var (a, n) in d.ToArray()) { P($"case {n}:"); Sale(r.HandlerOffset, a); } P("}"); } P("__builtin_unreachable();"); muerto = true; st = new();
        }
        void Despacho()
        {
            for (int q = 0; q < grupos.Count; q++)
            {
                o.Append($"H{q}: L.ex[{q}]=eh_ex;\n"); bool fin = false;
                for (int k = 0; k < R.Length; k++)
                {
                    var r = R[k]; if ((r.TryOffset, r.TryLength) != grupos[q]) continue;
                    if (r.Kind == ExceptionRegionKind.Catch) { var t = W.Sub(W.TypeOf(A, r.CatchType), m.Owner.Args, m.Args); g.casts.Add(t); P($"if(il_isinst(L.ex[{q}],{g.KL(t)})){{ {Var(0, "o")}=L.ex[{q}]; goto I{r.HandlerOffset:x}; }}"); }
                    else if (r.Kind == ExceptionRegionKind.Filter) { P($"{Var(0, "o")}=L.ex[{q}]; goto I{r.FilterOffset:x};"); o.Append($"N{k}:;\n"); }
                    else { P($"goto F{k};"); fin = true; }
                }
                if (!fin) P($"il_lanza(L.ex[{q}]);");
            }
        }
        void Una(Ins i, ref T? con, T[] loc, List<(string c, T? t)> par)
        {
            foreach (var (r, k) in R.Select((r, k) => (r, k))) if (r.HandlerOffset == i.Off && r.Kind is ExceptionRegionKind.Finally or ExceptionRegionKind.Fault && r.HandlerOffset == i.Off) o.Append($"F{k}:;\n");
            string n = i.Op.Name!; int v = (int)i.I; int dot = n.LastIndexOf('.');
            if (n.StartsWith("ldarg") || n.StartsWith("starg") || n.StartsWith("ldloc") || n.StartsWith("stloc"))
            {
                if (dot > 0 && char.IsDigit(n[^1])) v = n[^1] - '0'; bool arg = n.Contains("arg"); string nm = L + (arg ? "a" : "l") + v; T? t = arg ? par[v].t : loc[v]; string ct = arg ? par[v].c : g.CT(t!); string kd = t == null ? (ct == "Obj*" ? "o" : "ni") : g.KD(t);
                if (n.StartsWith("ldarga") || n.StartsWith("ldloca")) Push("ni", "(intptr_t)&" + nm, null); else if (n[0] == 'l') Push(kd, nm, t); else { var e = Pop(); P($"{nm}={(t != null ? Conv(e, t) : e.V)};"); }
                return;
            }
            if (n.StartsWith("ldc.i4")) { if (n == "ldc.i4.m1") v = -1; else if (char.IsDigit(n[^1]) && n.Length == 8) v = n[^1] - '0'; Push("i4", v == int.MinValue ? "(-2147483647-1)" : v.ToString()); return; }
            switch (n)
            {
                case "nop": case "volatile.": case "readonly.": case "tail.": case "unaligned.": case "break": return;
                case "constrained.": con = Ty(i.I); return;
                case "ldnull": Push("o", "0"); return;
                case "ldc.i8": Push("i8", i.I == long.MinValue ? "(-9223372036854775807LL-1)" : i.I + "LL"); return;
                case "ldc.r4": Push("f4", $"il_bf(0x{BitConverter.SingleToUInt32Bits((float)i.R):x8})"); return;
                case "ldc.r8": Push("f8", $"il_bd(0x{BitConverter.DoubleToUInt64Bits(i.R):x16}ull)"); return;
                case "dup": { var e = st[^1]; var x = Push(e.K, e.V, e.Ty); x.Fn = e.Fn; return; }
                case "pop": Pop(); return;
                case "ldstr": Push("o", $"LS({g.Cadena(A.R.GetUserString((UserStringHandle)MetadataTokens.Handle((int)i.I)))})", W.Sys("String")); return;
                case "add": case "add.ovf": case "add.ovf.un": Bin("+"); return;
                case "sub": case "sub.ovf": case "sub.ovf.un": Bin("-"); return;
                case "mul": case "mul.ovf": case "mul.ovf.un": Bin("*"); return;
                case "div": Bin("/"); return; case "div.un": Bin("/", true); return; case "rem": Bin("%"); return; case "rem.un": Bin("%", true); return;
                case "and": Bin("&"); return; case "or": Bin("|"); return; case "xor": Bin("^"); return; case "shl": Des("<<", false); return; case "shr": Des(">>", false); return; case "shr.un": Des(">>", true); return;
                case "neg": { var a = Pop(); Push(a.K, "-" + a.V); return; } case "not": { var a = Pop(); Push(a.K, "~" + a.V); return; }
                case "conv.i1": case "conv.ovf.i1": case "conv.ovf.i1.un": ConvN("i4", "int8_t"); return; case "conv.i2": case "conv.ovf.i2": case "conv.ovf.i2.un": ConvN("i4", "int16_t"); return;
                case "conv.i4": case "conv.ovf.i4": case "conv.ovf.i4.un": ConvN("i4", "int32_t"); return; case "conv.i8": case "conv.ovf.i8": ConvN("i8", "int64_t"); return; case "conv.ovf.i8.un": ConvN("i8", "int64_t", true); return;
                case "conv.u1": case "conv.ovf.u1": case "conv.ovf.u1.un": ConvN("i4", "uint8_t"); return; case "conv.u2": case "conv.ovf.u2": case "conv.ovf.u2.un": ConvN("i4", "uint16_t"); return;
                case "conv.u4": case "conv.ovf.u4": case "conv.ovf.u4.un": ConvN("i4", "uint32_t"); return; case "conv.u8": case "conv.ovf.u8.un": ConvN("i8", "uint64_t", true); return; case "conv.ovf.u8": ConvN("i8", "uint64_t"); return;
                case "conv.i": case "conv.ovf.i": ConvN("ni", "intptr_t"); return; case "conv.u": case "conv.ovf.u": case "conv.ovf.u.un": case "conv.ovf.i.un": ConvN("ni", "uintptr_t", true); return;
                case "conv.r4": ConvN("f4", "float"); return; case "conv.r8": ConvN("f8", "double"); return; case "conv.r.un": ConvN("f8", "double", true); return;
                case "ceq": Push("i4", Cmp("==", false)); return; case "cgt": Push("i4", Cmp(">", false)); return; case "cgt.un": Push("i4", Cmp(">", true)); return; case "clt": Push("i4", Cmp("<", false)); return; case "clt.un": Push("i4", Cmp("<", true)); return;
                case "br": case "br.s": P(Salta(i.Off, v)); muerto = true; return;
                case "leave": case "leave.s": st = new(); Sale(i.Off, v); muerto = true; return;
                case "brtrue": case "brtrue.s": case "brfalse": case "brfalse.s": { var a = Pop(); Enlaza(v); P($"if({(n[2] == 'f' ? "!" : "")}{a.V}) goto {Destino(i.Off, v)};"); return; }
                case "ret": if (g.CT(m.Ret) == "void") P("return;"); else P($"return {Conv(Pop(), m.Ret)};"); muerto = true; return;
                case "switch": { var a = Pop(); var b = new StringBuilder($"switch((uint32_t){a.V}){{"); for (int k = 0; k < i.Sw!.Length; k++) { Enlaza(i.Sw[k]); b.Append($" case {k}: goto {Destino(i.Off, i.Sw[k])};"); } P(b + " }"); return; }
                case "throw": { var e = Pop(); P($"il_lanza({e.V});"); muerto = true; return; }
                case "rethrow": { int q = -1, len = int.MaxValue; foreach (var r in R) if (En(i.Off, r.HandlerOffset, r.HandlerLength) && r.HandlerLength < len) { len = r.HandlerLength; q = grupos.IndexOf((r.TryOffset, r.TryLength)); } P($"il_lanza(L.ex[{q}]);"); muerto = true; return; }
                case "endfinally": { int q = -1, len = int.MaxValue; for (int k = 0; k < R.Length; k++) if (En(i.Off, R[k].HandlerOffset, R[k].HandlerLength) && R[k].HandlerLength < len) { len = R[k].HandlerLength; q = k; } P($"goto E{q};"); muerto = true; return; }
                case "endfilter": { var a = Pop(); int q = Array.FindIndex(R, r => r.Kind == ExceptionRegionKind.Filter && i.Off >= r.FilterOffset && i.Off < r.HandlerOffset); int gr = grupos.IndexOf((R[q].TryOffset, R[q].TryLength)); P($"if({a.V}){{ {Var(0, "o")}=L.ex[{gr}]; goto I{R[q].HandlerOffset:x}; }} goto N{q};"); muerto = true; return; }
                case "call": { var c = W.ResolveMethod(A, (int)i.I, m.Owner.Args, m.Args); var k = con; con = null; Llama(c, false, k); return; }
                case "callvirt": { var c = W.ResolveMethod(A, (int)i.I, m.Owner.Args, m.Args); var k = con; con = null; Llama(c, true, k); return; }
                case "newobj": Nuevo(W.ResolveMethod(A, (int)i.I, m.Owner.Args, m.Args), null); return;
                case "ldftn": { var c = W.ResolveMethod(A, (int)i.I, m.Owner.Args, m.Args); g.Llega(c); if (c.Owner.IsVT && !c.D.Static) c.Unbox = true; var e = Push("ni", "(intptr_t)&" + g.Sym(c) + (c.Owner.IsVT && !c.D.Static ? "_ub" : "")); e.Fn = c; return; }
                case "ldvirtftn": { var c = W.ResolveMethod(A, (int)i.I, m.Owner.Args, m.Args); var a = Pop(); P($"NC({a.V});"); E e; if (!c.D.Virtual) { g.Llega(c); e = Push("ni", "(intptr_t)&" + g.Sym(c)); } else { g.LlamaVirtual(c); if (c.IfId >= 0) { int q = tmp++; P($"static IfC c{q};"); e = Push("ni", $"(intptr_t)il_if({a.V},{c.IfId},&c{q})"); } else e = Push("ni", $"(intptr_t)il_vt({a.V})[{g.Slot(c)}]"); } e.Fn = c; return; }
                case "ldfld": { var f = W.ResolveField(A, (int)i.I, m.Owner.Args, m.Args); if (f.D.Static) { Pop(); Push(g.KD(f.Type), St(f), f.Type); return; } var a = Pop(); var c = Campo(a, f); Push(g.KD(f.Type), c, f.Type); return; }
                case "ldflda": { var f = W.ResolveField(A, (int)i.I, m.Owner.Args, m.Args); var a = Pop(); Push("ni", "(intptr_t)&" + Campo(a, f)); return; }
                case "stfld": { var f = W.ResolveField(A, (int)i.I, m.Owner.Args, m.Args); var e = Pop(); var a = Pop(); P($"{Campo(a, f)}={Conv(e, f.Type)};"); return; }
                case "ldsfld": { var f = W.ResolveField(A, (int)i.I, m.Owner.Args, m.Args); if (f.D.Rva > 0) { Push(g.KD(f.Type), $"*({g.CT(f.Type)}*){g.Rva(f)}.d", f.Type); return; } Push(g.KD(f.Type), St(f), f.Type); return; }
                case "ldsflda": { var f = W.ResolveField(A, (int)i.I, m.Owner.Args, m.Args); if (f.D.Rva > 0) { Push("ni", $"(intptr_t){g.Rva(f)}.d"); return; } Push("ni", "(intptr_t)&" + St(f)); return; }
                case "stsfld": { var f = W.ResolveField(A, (int)i.I, m.Owner.Args, m.Args); var e = Pop(); P($"{St(f)}={Conv(e, f.Type)};"); return; }
                case "ldobj": { var t = Ty(i.I); LdInd(g.CT(t), g.KD(t)); return; } case "stobj": { var t = Ty(i.I); var x = Pop(); var a = Pop(); P($"NC({a.V}); *({g.CT(t)}*){a.V}={Conv(x, t)};"); return; }
                case "cpobj": { var t = Ty(i.I); var x = Pop(); var a = Pop(); P($"*({g.CT(t)}*){a.V}=*({g.CT(t)}*){x.V};"); return; }
                case "initobj": { var t = Ty(i.I); var a = Pop(); P($"*({g.CT(t)}*){a.V}={{}};"); return; } case "sizeof": Push("i4", $"(int32_t)sizeof({g.CT(Ty(i.I))})"); return;
                case "ldind.i1": LdInd("int8_t", "i4"); return; case "ldind.u1": LdInd("uint8_t", "i4"); return; case "ldind.i2": LdInd("int16_t", "i4"); return; case "ldind.u2": LdInd("uint16_t", "i4"); return; case "ldind.i4": case "ldind.u4": LdInd("int32_t", "i4"); return; case "ldind.i8": LdInd("int64_t", "i8"); return; case "ldind.i": LdInd("intptr_t", "ni"); return; case "ldind.r4": LdInd("float", "f4"); return; case "ldind.r8": LdInd("double", "f8"); return; case "ldind.ref": LdInd("Obj*", "o"); return;
                case "stind.i1": StInd("int8_t"); return; case "stind.i2": StInd("int16_t"); return; case "stind.i4": StInd("int32_t"); return; case "stind.i8": StInd("int64_t"); return; case "stind.i": StInd("intptr_t"); return; case "stind.r4": StInd("float"); return; case "stind.r8": StInd("double"); return; case "stind.ref": StInd("Obj*"); return;
                case "newarr": { var t = W.Arr(Ty(i.I)); g.CT(t.El!); g.Crea(t); var c = Pop(); Push("o", $"il_newarr({g.KL(t)},{c.V})", t); return; }
                case "ldlen": { var a = Pop(); P($"NC({a.V});"); Push("ni", $"((Arr*){a.V})->len"); return; }
                case "ldelema": { var t = Ty(i.I); var x = Pop(); var a = Pop(); P($"AC({a.V},{x.V});"); Push("ni", $"(intptr_t)&AD({a.V},{g.CT(t)})[{x.V}]"); return; }
                case "ldelem": { var t = Ty(i.I); LdEl(g.CT(t), g.KD(t)); return; } case "stelem": { var t = Ty(i.I); StEl(g.CT(t), t); return; }
                case "ldelem.i1": LdEl("int8_t", "i4"); return; case "ldelem.u1": LdEl("uint8_t", "i4"); return; case "ldelem.i2": LdEl("int16_t", "i4"); return; case "ldelem.u2": LdEl("uint16_t", "i4"); return; case "ldelem.i4": case "ldelem.u4": LdEl("int32_t", "i4"); return; case "ldelem.i8": LdEl("int64_t", "i8"); return; case "ldelem.i": LdEl("intptr_t", "ni"); return; case "ldelem.r4": LdEl("float", "f4"); return; case "ldelem.r8": LdEl("double", "f8"); return; case "ldelem.ref": LdEl("Obj*", "o"); return;
                case "stelem.i1": StEl("int8_t"); return; case "stelem.i2": StEl("int16_t"); return; case "stelem.i4": StEl("int32_t"); return; case "stelem.i8": StEl("int64_t"); return; case "stelem.i": StEl("intptr_t"); return; case "stelem.r4": StEl("float"); return; case "stelem.r8": StEl("double"); return; case "stelem.ref": StEl("Obj*"); return;
                case "box": { var t = Ty(i.I); Caja(Pop(), t); return; }
                case "unbox": { var t = Ty(i.I); var a = Pop(); P($"NC({a.V});"); Push("ni", $"(intptr_t)({a.V}+1)"); return; }
                case "unbox.any": { var t = Ty(i.I); if (t.IsRef) goto case "castclass"; var a = Pop(); if (t.Def!.FullName == "System.Nullable`1") { string c = g.CT(t); var ct = W.Inst(t, W.Full(t.Def).Methods.First(x => x.Name == ".ctor"), []); g.Llega(ct); var e = new E { K = g.KD(t), V = Var(st.Count, g.KD(t)), Ty = t }; P($"{{ {c} t={{}}; if({a.V}) {g.Sym(ct)}((intptr_t)&t,*({g.CT(t.Args[0])}*)({a.V}+1)); {e.V}=t; }}"); st.Add(e); return; } P($"UB({a.V},{g.KL(t)});"); Push(g.KD(t), $"*({g.CT(t)}*)({a.V}+1)", t); return; }
                case "castclass": { var t = Ty(i.I); var a = Pop(); g.casts.Add(t); Push("o", $"il_cast({a.V},{g.KL(t)})", t); return; }
                case "isinst": { var t = Ty(i.I); var a = Pop(); g.casts.Add(t); Push("o", $"il_isinst({a.V},{g.KL(t)})", t); return; }
                case "ldtoken": {
                    var h = MetadataTokens.EntityHandle((int)i.I); bool campo = h.Kind == HandleKind.FieldDefinition || h.Kind == HandleKind.MemberReference && A.R.GetMemberReference((MemberReferenceHandle)h).GetKind() == MemberReferenceKind.Field;
                    if (campo) { var f = W.ResolveField(A, (int)i.I, m.Owner.Args, m.Args); var t = W.Sys("RuntimeFieldHandle"); Push(g.KD(t), f.D.Rva > 0 ? $"{g.CT(t)}{{(intptr_t)&{g.Rva(f)}}}" : $"{g.CT(t)}{{0}}", t); }
                    else if (h.Kind is HandleKind.MethodDefinition or HandleKind.MemberReference or HandleKind.MethodSpecification) { var t = W.Sys("RuntimeMethodHandle"); Push(g.KD(t), $"{g.CT(t)}{{0}}", t); }
                    else { var x = Ty(i.I); g.casts.Add(x); if (x.Kind == K.Def && x.Def!.FullName is "System.Collections.Generic.Dictionary`2" or "System.Collections.Generic.List`1") g.Json(x); var t = W.Sys("RuntimeTypeHandle"); Push(g.KD(t), $"{g.CT(t)}{{(intptr_t){g.KL(x)}}}", t); } return; }
                case "localloc": { var a = Pop(); Push("ni", $"IL_ALLOCA({a.V})"); return; }
                case "cpblk": { var c = Pop(); var s = Pop(); var d = Pop(); P($"memmove((void*){d.V},(void*){s.V},{c.V});"); return; } case "initblk": { var c = Pop(); var s = Pop(); var d = Pop(); P($"memset((void*){d.V},{s.V},{c.V});"); return; }
            }
            if (n[0] == 'b')
            {
                bool un = n.Contains(".un"); string op = n[..3] switch { "beq" => "==", "bne" => "!=", "bge" => ">=", "bgt" => ">", "ble" => "<=", "blt" => "<", _ => throw new Exception("op " + n) }; var c = Cmp(op, un); Enlaza(v); P($"if({c}) goto {Destino(i.Off, v)};"); return;
            }
            throw new Exception("instruccion " + n);
        }
    }
    public int Cadena(string s) { if (!strId.TryGetValue(s, out int i)) { strId[s] = i = strs.Count; strs.Add(s); } return i; }
    public string Rva(FI f)
    {
        string n = "R_" + Names.San(f.D.Name)[..Math.Min(30, f.D.Name.Length)] + "_" + Names.Hash(f.Owner.Name + f.D.Name).ToString("x8"); if (!rvas.ContainsKey(n)) { int sz = Tam(f.Type); var r = W.Asms.Values.First(a => a.Defs.ContainsValue(f.Owner.Def!)).PE.GetSectionData(f.D.Rva).GetReader(); rvas[n] = (r.ReadBytes(sz), sz); } return n;
    }
    int Tam(T t) { t = U(t); if (t.Kind == K.Def && W.Full(t.Def!).Size > 0) return t.Def.Size; return CT(t) switch { "uint8_t" or "int8_t" => 1, "uint16_t" or "int16_t" => 2, "int32_t" or "uint32_t" or "float" => 4, _ => 8 }; }
}
