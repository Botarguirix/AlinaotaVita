// Escribe los archivos C++.
using System.Reflection;
using System.Text;
namespace Traductor;
public sealed partial class Gen
{
    void Escribe(string n, string s) { var p = Path.Combine(salida, n); if (File.Exists(p) && File.ReadAllText(p) == s) return; File.WriteAllText(p, s); }
    static string Q(string s) => "\"" + s.Replace("\\", "\\\\").Replace("\"", "\\\"") + "\"";
    const int NF = 48;
    public void Emitir()
    {
        Directory.CreateDirectory(salida); actual = null;
        foreach (var t in casts.ToArray()) Clase(t); foreach (var t in listaClases.ToArray()) if (t.Args.Length > 0) foreach (var x in t.Args) Clase(x);
        for (int i = 0; i < listaClases.Count; i++) { var t = listaClases[i]; if (t.Kind == K.Def && !t.Open && !EstaAbierto(t)) CTseguro(t); }
        // --- tipos.h
        var h = new StringBuilder("// GENERADO: no editar. Derivado del juego: no publicar.\n#pragma once\n#include \"il.h\"\n"); var hecho = new HashSet<T>();
        void Struct(T t)
        {
            if (t.Kind != K.Def || EsPrim(t) || t.Open || EstaAbierto(t) || !hecho.Add(t)) return; var b = t.IsVT ? null : W.Base(t); if (b != null) Struct(b); var fs = W.Fields(t).Where(f => !f.D.Static).ToArray(); if (t.Def!.IsEnum) return;
            foreach (var f in fs) if (f.Type.IsVT) Struct(f.Type);
            h.Append("struct ").Append(CN(t)); if (!t.IsVT) h.Append(" : ").Append(b == null ? "Obj" : CN(b)); h.Append(" { "); var d = t.Def;
            if (d.Explicit) { h.Append("union { "); foreach (var f in fs) h.Append(f.D.Offset > 0 ? $"struct {{ char p{f.D.Index}[{f.D.Offset}]; {CT(f.Type)} {f.C}; }} __attribute__((packed)); " : $"{CT(f.Type)} {f.C}; "); if (d.Size > 0) h.Append($"char pad_[{d.Size}]; "); if (fs.Length == 0 && d.Size == 0) h.Append("char v_; "); h.Append("}; "); }
            else if (d.Size > 0 && t.IsVT) { h.Append("union { struct { "); foreach (var f in fs) h.Append($"{CT(f.Type)} {f.C}; "); h.Append($"}}; char pad_[{d.Size}]; }}; "); }
            else { foreach (var f in fs) h.Append($"{CT(f.Type)} {f.C}; "); if (fs.Length == 0 && t.IsVT) h.Append("char v_; "); }
            h.Append("}; // ").Append(t.Name.Length > 160 ? t.Name[..160] : t.Name).Append('\n');
        }
        for (int n = -1; n != usados.Count;) { n = usados.Count; foreach (var t in usados.ToArray()) Struct(t); }
        var sth = new StringBuilder(); var stc = new StringBuilder("#include \"decl.h\"\n"); var raices = new StringBuilder();
        foreach (var t in statics.Concat(conCctor).Distinct().ToArray())
        {
            var fs = W.Fields(t).Where(f => f.D.Static && !f.D.Literal && f.D.Rva == 0).ToArray(); foreach (var f in fs) if (f.Type.IsVT) { CT(f.Type); Struct(f.Type); }
            if (statics.Contains(t)) { sth.Append($"struct S{CN(t)} {{ {string.Concat(fs.Select(f => $"{CT(f.Type)} {f.C}; "))}{(fs.Length == 0 ? "char v_;" : "")} }}; extern S{CN(t)} s_{CN(t)};\n"); stc.Append($"S{CN(t)} s_{CN(t)};\n"); if (fs.Any(f => ConRefs(f.Type))) raices.Append($"{{&s_{CN(t)},sizeof s_{CN(t)}}},\n"); }
            if (conCctor.Contains(t)) { sth.Append($"extern uint8_t b_{CN(t)}; void cc_{CN(t)}();\n"); stc.Append($"uint8_t b_{CN(t)}; void cc_{CN(t)}(){{ b_{CN(t)}=1; {Sym(W.Inst(t, t.Def!.Cctor!, []))}(); }}\n"); }
        }
        for (int n = -1; n != usados.Count;) { n = usados.Count; foreach (var t in usados.ToArray()) Struct(t); }
        Escribe("tipos.h", h.ToString());
        // --- decl.h
        var dc = new StringBuilder("// GENERADO\n#pragma once\n#include \"tipos.h\"\n#include \"nativas.h\"\n").Append(sth);
        foreach (var t in listaClases) dc.Append($"extern Klass K_{CN(t)};\n"); foreach (var (n, (d, sz)) in rvas) dc.Append($"struct {n}_t {{ intptr_t n; uint8_t d[{Math.Max(sz, 1)}] __attribute__((aligned(8))); }}; extern const {n}_t {n};\n");
        foreach (var m in metodos) { dc.Append(Firma(m)).Append(";\n"); if (m.Unbox) dc.Append(Firma(m, Sym(m) + "_ub", true)).Append(";\n"); }
        Escribe("decl.h", dc.ToString()); Escribe("nativas.h", "// GENERADO: funciones que debe dar el motor\n#pragma once\n#include \"tipos.h\"\n" + string.Join("\n", nativas.Values) + "\n");
        // --- nombres fijos para el motor
        var nm0 = new StringBuilder("// GENERADO\n#pragma once\n#include \"decl.h\"\n"); foreach (var m in ifSet) if (m.Args.Length == 0 && m.Owner.Args.Length == 0) nm0.Append($"#define IF_{m.Owner.Def!.Name}_{m.D.Name} {m.IfId}\n");
        foreach (var g0 in metodos.Where(m => m.Owner.Kind == K.Def && m.Owner.Args.Length == 0 && m.Args.Length == 0 && m.Owner.Name.StartsWith("UnityEngine.") && !m.Owner.Name.Contains('/')).GroupBy(m => m.Owner.Def!.Name + "_" + m.D.Name.TrimStart('.'))) if (g0.Count() == 1) nm0.Append($"#define MU_{g0.Key.Replace('`', '_').Replace('.', '_').Replace('<', '_').Replace('>', '_').Replace('|', '_')} {Sym(g0.First())}\n");
        Escribe("nombres_motor.h", nm0.ToString());
        // --- metodos
        var fsb = Enumerable.Range(0, NF).Select(_ => new StringBuilder("// GENERADO: no editar. Derivado del juego: no publicar.\n#include \"decl.h\"\n")).ToArray();
        foreach (var m in metodos)
        {
            var sb = fsb[Names.Hash(m.Owner.Kind == K.Def ? m.Owner.Def!.FullName.Split('/')[0] : "arr") % NF]; sb.Append("// ").Append(m.Name.Length > 200 ? m.Name[..200] : m.Name).Append('\n').Append(cuerpos[Sym(m)]);
            if (m.Unbox) sb.Append(Firma(m, Sym(m) + "_ub", true)).Append($"{{ return {Sym(m)}((intptr_t)(a0+1){string.Concat(m.Params.Select((_, i) => ",a" + (i + 1)))}); }}\n");
        }
        for (int i = 0; i < NF; i++) Escribe($"cod{i:00}.cpp", fsb[i].ToString());
        // --- clases
        int id = 1; foreach (var t in listaClases) t.Id = id++; var kc = new StringBuilder("#include \"decl.h\"\n"); var tabla = new StringBuilder(); var ifPor = tablaIf.GroupBy(x => x.Key.Item1).ToDictionary(x => x.Key, x => x.OrderBy(y => y.Key.Item2.IfId).ToArray()); int nvt = 0;
        var listaIf = casts.Where(c => c.Kind == K.Def && !EstaAbierto(c) && (c.Def!.IsInterface || c.Args.Length > 0) || c.IsArray).ToArray(); var arrDe = listaClases.Where(x => x.Kind == K.SZArray).ToDictionary(x => x.El!);
        string Mt(M m) => m.Reached ? "(void*)" + Sym(m) + (m.Unbox && m.Owner.IsVT ? "_ub" : "") : "0";
        foreach (var t in listaClases)
        {
            string c = CN(t); bool ab = EstaAbierto(t) || t.Open; string vt = "0", ift = "0", sup = "0", rf = "0", ge = "0", en = "0", cs = "0", ms = "0"; int ni = 0, ns = 0, nr = 0, ng = 0, ne = 0, nc = 0, nm = 0; string size = "0", el = "0", fl = "0"; string cc = "0", ct0 = "0", fin = "0";
            if (!ab)
            {
                if (t.Inst) { var v = VT(t); if (v.Count > 0) { kc.Append($"static void* const vt_{c}[]={{{string.Join(",", v.Select(Mt))}}};\n"); vt = "vt_" + c; nvt += v.Count; } if (ifPor.TryGetValue(t, out var it)) { kc.Append($"static const IfE if_{c}[]={{{string.Join(",", it.Select(x => $"{{{x.Key.Item2.IfId},{Mt(x.Value)}}}"))}}};\n"); ift = "if_" + c; ni = it.Length; } }
                if (t.Inst || t.IsVT) { var ss = listaIf.Where(x => x != t && W.Assignable(t, x)).Select(x => x.Id).OrderBy(x => x).ToArray(); if (ss.Length > 0) { kc.Append($"static const uint16_t su_{c}[]={{{string.Join(",", ss)}}};\n"); sup = "su_" + c; ns = ss.Length; } }
                if (t.Kind == K.Def) { bool pr = EsPrim(t) || t.Def!.IsEnum; string ty = CT(t); if (t.IsVT) { size = $"sizeof(Obj)+sizeof({(ty == "void" ? "char" : ty)})"; el = $"sizeof({(ty == "void" ? "char" : ty)})"; } else { size = $"sizeof({c})"; el = "sizeof(Obj*)"; }
                    if (!pr) { var l = new List<string>(); Refs(t, c, "", l); if (l.Count > 0) { kc.Append($"static const uint16_t rf_{c}[]={{{string.Join(",", l)}}};\n"); rf = "rf_" + c; nr = l.Count; } } }
                else { size = "sizeof(Arr)"; el = "sizeof(Obj*)"; }
                if (conCctor.Contains(t)) cc = "cc_" + c; var fz = t.Inst && !t.IsVT && t.Kind == K.Def ? VT(t).FirstOrDefault(x => x.D.Name == "Finalize") : null; if (fz != null && fz.Reached && fz.Owner.Name != "System.Object") fin = "(void*)" + Sym(fz);
                if (t.Kind == K.Def && W.Full(t.Def!).Methods.FirstOrDefault(x => x.Name == ".ctor" && x.Params.Length == 0) is { } c0 && W.Inst(t, c0, []).Reached) ct0 = "(void*)" + Sym(W.Inst(t, c0, []));
                if (ctorJson.TryGetValue(t, out var cj)) { kc.Append($"static void jn_{c}(Obj*o){{ {Sym(cj)}(o{string.Concat(cj.Params.Select(x => $",il_def<{CT(x)}>()"))}); }}\n"); ct0 = "(void*)jn_" + c; }
                if (t.Kind == K.Def && t.Def!.IsEnum) { var ls = W.Full(t.Def).Fields.Where(f => f.Literal).ToArray(); if (ls.Length > 0) { kc.Append($"static const EnE en_{c}[]={{{string.Join(",", ls.Select(f => $"{{{Q(f.Name)},{(f.Const is ulong u ? (long)u : Convert.ToInt64(f.Const))}LL}}"))}}};\n"); en = "en_" + c; ne = ls.Length; } }
                if (serie.TryGetValue(t, out var se) && se.Count > 0) { kc.Append($"static const CampoS cs_{c}[]={{{string.Join(",", se.Select(x => $"{{{Q(x.f.D.Name)},{Q(x.t)},{Kp(x.f.Type)},{Kp(Elem(x.f.Type))},(uint32_t)({(x.f.Owner.IsVT ? "" : "")}offsetof({CN(x.f.Owner)},{x.f.C}))}}"))}}};\n"); cs = "cs_" + c; nc = se.Count; }
                if (guiones.Contains(t)) { var l = new List<string>(); var vis = new HashSet<string>(); for (T? b = t; b != null; b = W.Base(b)) foreach (var m in W.Full(b.Def!).Methods) if (!m.Static && m.GenericCount == 0 && EsMsj(m.Name) && !m.Abstract && vis.Add(m.Name)) l.Add($"{{{Q(m.Name)},(void*){Sym(W.Inst(b, m, []))},{m.Params.Length + (m.Ret.Name.EndsWith("IEnumerator") ? 16 : 0)}}}"); if (l.Count > 0) { kc.Append($"static const MsgE ms_{c}[]={{{string.Join(",", l)}}};\n"); ms = "ms_" + c; nm = l.Count; } }
            }
            if (t.Args.Length > 0) { kc.Append($"static Klass* const ga_{c}[]={{{string.Join(",", t.Args.Select(x => "&K_" + CN(x)))}}};\n"); ge = "ga_" + c; ng = t.Args.Length; }
            var fg = new List<string>(); if (t.IsVT) fg.Add("KF_VT"); if (t.Kind == K.Def && t.Def!.IsEnum) { fg.Add("KF_ENUM"); if (t.Def.Flags) fg.Add("KF_FLAGS"); } if (t.IsArray) fg.Add("KF_ARR"); if (t.Kind == K.Def && t.Def!.IsInterface) fg.Add("KF_IF"); if (t.Kind == K.Def && t.Args.Length > 0 && t.Def!.GVariance.Any(x => x != 0)) fg.Add("KF_VAR"); if (t.Kind == K.Def && (t.Def!.Attr & TypeAttributes.Abstract) != 0) fg.Add("KF_ABS"); if (EsPrim(t) && !t.Def!.IsEnum) fg.Add("KF_PRIM"); if (t.Kind == K.Def && EsUnityObj(t)) fg.Add("KF_UOBJ"); if (ctorJson.ContainsKey(t)) fg.Add("KF_JCTOR"); if (ab) fg.Add("KF_OPEN"); if (fg.Count > 0) fl = string.Join("|", fg);
            string ns0 = t.Kind == K.Def ? t.Def!.Ns : "", nn = t.Kind == K.Def ? t.Def!.Name : t.Name; string full = t.Name.Contains('!') ? t.Name[(t.Name.IndexOf('!') + 1)..] : t.Name; string elK = t.IsArray ? "&K_" + CN(t.El!) : t.Kind == K.Def && t.Def!.IsEnum && !ab ? KpF(U(t)) : "0"; var bb = W.Base(t);
            kc.Append($"Klass K_{c}={{{Q(ns0)},{Q(nn)},{Q(full)},{(bb == null || ab ? "0" : "&K_" + CN(bb))},{elK},{(arrDe.TryGetValue(t, out var ar) ? "&K_" + CN(ar) : "0")},{fl},{t.Id},{t.Rank},(uint32_t)({size}),(uint32_t)({el}),{vt},{ift},{ni},{sup},{ns},{rf},{nr},{ge},{ng},{en},{ne},{cs},{nc},{ms},{nm},{(cc == "0" ? "0" : cc)},{ct0},{fin},0}};\n"); tabla.Append($"&K_{c},");
        }
        stc.Append("const RaizE il_raices[]={").Append(raices).Append("{0,0}};\n"); foreach (var (n, (d, sz)) in rvas) stc.Append($"const {n}_t {n}={{{sz},{{{string.Join(",", d)}}}}};\n");
        // textos
        var bl = new StringBuilder("static const uint16_t txt[]={"); var of = new StringBuilder("static const uint32_t ofs[]={"); int pos = 0; foreach (var s in strs) { of.Append(pos).Append(','); foreach (char x in s) bl.Append((int)x).Append(','); pos += s.Length; } of.Append(pos);
        stc.Append(bl).Append("0};\n").Append(of).Append($"}};\nObj* il_str[{strs.Count + 1}]; const int il_nstr={strs.Count}; void il_textos(){{ for(int i=0;i<il_nstr;i++) il_str[i]=il_cadena_fija(txt+ofs[i],ofs[i+1]-ofs[i]); }}\n");
        kc.Append($"Klass* const il_clases[]={{{tabla}0}}; const int il_nclases={listaClases.Count};\n"); kc.Append("extern const IfC il_dics[]={" + string.Concat(dicPon.Select(x => $"{{&K_{CN(x.Key)},(void*){Sym(x.Value)}}},")) + "{0,0}};\n"); string k0(string n) => "&K_" + CN(W.Sys(n)); string ka(string n) => "&K_" + CN(W.Arr(W.Sys(n)));
        kc.Append($"Klass *const KObject={k0("Object")},*const KString={k0("String")},*const KRtType={k0("RuntimeType")},*const KNre={k0("NullReferenceException")},*const KIore={k0("IndexOutOfRangeException")},*const KIce={k0("InvalidCastException")},*const KDbz={k0("DivideByZeroException")},*const KNie={k0("NotImplementedException")},*const KArg={k0("ArgumentException")},*const KInt32={k0("Int32")},*const KUtf8=&K_{CN(W.Find("System.Text.UTF8Encoding"))},*const KDelArr={ka("Delegate")},*const KObjArr={ka("Object")},*const KStrArr={ka("String")},*const KByteArr={ka("Byte")},*const KCharArr={ka("Char")};\n");
        int trozo = 0; Escribe("clases.cpp", kc.ToString()); Escribe("datos.cpp", stc.ToString()); _ = trozo;
        // --- informes
        var inf = new StringBuilder(); inf.AppendLine($"metodos {metodos.Count}  clases {listaClases.Count}  creadas {insts.Count}  textos {strs.Count}  huecos {nvt}  interfaces {ifSet.Count}  nativas {nativas.Count} (hechas {nativas.Keys.Count(hechas.Contains)})  avisos {avisos.Count}");
        foreach (var x in metodos.GroupBy(m => m.D.Owner.A.Name).OrderByDescending(x => x.Count())) inf.AppendLine($"  {x.Key}: {x.Count()} metodos, {x.Sum(m => cuerpos[Sym(m)].Length) / 1024} KB de C++");
        Console.Write(inf); inf.AppendLine("--- por tipo"); foreach (var x in metodos.GroupBy(m => m.D.Owner.FullName).OrderByDescending(x => x.Sum(m => cuerpos[Sym(m)].Length)).Take(150)) inf.AppendLine($"  {x.Key}: {x.Count()} {x.Sum(m => cuerpos[Sym(m)].Length) / 1024}KB");
        inf.AppendLine("--- avisos"); foreach (var x in avisos) inf.AppendLine(x); inf.AppendLine("--- nativas y quien las pide"); foreach (var m in metodos) if (m.C != "" && nativas.ContainsKey(NomSeguro(m))) { inf.Append((hechas.Contains(NomNativa(m)) ? "OK " : "-- ") + NomNativa(m)); M? q = m; for (int i = 0; i < 5 && porque.TryGetValue(q, out q); i++) inf.Append(" <- " + (q.Name.Length > 90 ? q.Name[..90] : q.Name)); inf.AppendLine(); }
        File.WriteAllText(Path.Combine(salida, "informe.txt"), inf.ToString());
        var cad = new StringBuilder(); var visto = new HashSet<string>(); foreach (var m in metodos) if (visto.Add(m.D.Owner.FullName)) { cad.Append(m.D.Owner.FullName + " :: " + m.D.Name); M? q = m; for (int i = 0; i < 9 && porque.TryGetValue(q, out q); i++) cad.Append(" <- " + q.D.Owner.Name + "." + q.D.Name); cad.AppendLine(); }
        File.WriteAllText(Path.Combine(salida, "porque.txt"), cad.ToString());
        var sj = new StringBuilder(); foreach (var (t, l) in serie) { sj.Append(t.Name).Append('|').Append(t.Def!.A.Name).Append('|').Append(guiones.Contains(t) ? "G" : "S").Append('\n'); foreach (var (f, s) in l) sj.Append("  ").Append(f.D.Name).Append(' ').Append(s).Append('\n'); } File.WriteAllText(Path.Combine(salida, "serie.txt"), sj.ToString());
    }
    string NomSeguro(M m) { try { return m.ArrayFn == null ? NomNativa(m) : ""; } catch { return ""; } }
    void CTseguro(T t) { if (t.Def!.IsInterface) { Usa(t); return; } Usa(t); foreach (var f in W.Fields(t)) if (!f.D.Static && f.Type.IsVT) CT(f.Type); }
    string Kp(T? t) => t == null || t.IsPtr || !clases.Contains(t) ? "0" : "&K_" + CN(t); string KpF(T t) => clases.Contains(t) ? "&K_" + CN(t) : "0";
    T? Elem(T t) => t.IsArray ? t.El : t.Kind == K.Def && t.Args.Length == 1 ? t.Args[0] : null;
    void Refs(T t, string c, string pre, List<string> l) { if (!t.IsVT && W.Base(t) is { } b) Refs(b, c, pre, l); foreach (var f in W.Fields(t)) { if (f.D.Static) continue; string p = pre + f.C; if (f.Type.IsRef) l.Add($"offsetof({c},{p})"); else if (f.Type.IsVT && !EsPrim(f.Type) && ConRefs(f.Type)) Refs(f.Type, c, p + ".", l); } }
}
