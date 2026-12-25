// Traductor de IL (.NET) a C++. Uso: traductor <Managed> <clases.txt> <sustituciones.txt> <carpeta runtime> <salida>
using System.Reflection;
using System.Reflection.Metadata;
using System.Text;
using System.Text.RegularExpressions;
namespace Traductor;

public static class Programa
{
    public static int Main(string[] a)
    {
        var t0 = DateTime.Now; var g = new Gen(new World(a[0]), a[2], a[3], a[4]); g.Raices(File.ReadAllLines(a[1])); g.Bucle(); g.Emitir();
        Console.WriteLine($"tiempo {(DateTime.Now - t0).TotalSeconds:0.0} s"); return 0;
    }
}

public sealed partial class Gen
{
    public readonly World W; readonly string rt, salida; readonly List<(Regex tipo, Regex met, string modo)> sust = new(); readonly HashSet<string> hechas = new();
    readonly Queue<M> cola = new(); public readonly List<M> metodos = new(); readonly List<T> insts = new(); readonly HashSet<T> usados = new(); public readonly HashSet<T> casts = new();
    readonly Dictionary<T, List<int>> slots = new(); readonly HashSet<(T, int)> slotSet = new(); readonly Dictionary<TDef, List<M>> ifDecl = new(); readonly List<M> gvm = new(); readonly HashSet<M> ifSet = new();
    readonly Dictionary<string, string> cuerpos = new(); public readonly List<string> strs = new(); readonly Dictionary<string, int> strId = new(); public readonly SortedDictionary<string, string> nativas = new(); int nIf = 1;
    public readonly HashSet<T> conCctor = new(), statics = new(); public readonly Dictionary<string, (byte[] d, int n)> rvas = new(); readonly Dictionary<M, M> porque = new(); M? actual;
    public readonly List<string> avisos = new(); readonly List<string[]> raicesExtra = new();

    public Gen(World w, string sustFile, string rtDir, string outDir)
    {
        W = w; rt = rtDir; salida = outDir;
        foreach (var l0 in File.ReadAllLines(sustFile))
        {
            var l = l0.Split('#')[0].Trim(); if (l == "") continue; var p = l.Split((char[]?)null, StringSplitOptions.RemoveEmptyEntries); var q = p[0].Split("::"); if (p[1] == "raiz") { raicesExtra.Add(q); continue; }
            Regex R(string s) => new("^" + Regex.Escape(s).Replace("\\*", ".*") + "$", RegexOptions.Compiled); sust.Add((R(q[0]), R(q[1]), p[1]));
        }
        if (Directory.Exists(rt)) foreach (var f in Directory.GetFiles(rt, "*.cpp", SearchOption.AllDirectories)) foreach (Match m in Regex.Matches(File.ReadAllText(f), @"\bNAT\(.*?,\s*(N_\w+)")) hechas.Add(m.Groups[1].Value);
        if (Directory.Exists(rt)) foreach (var f in Directory.GetFiles(rt, "*.cpp", SearchOption.AllDirectories)) foreach (Match m in Regex.Matches(File.ReadAllText(f), @"\b(?:clase|nuevoO)\(""([\w.]+)""\)")) delMotor.Add(m.Groups[1].Value);
    }

    // ---------- tipos en C++
    public T U(T t) => W.Under(t);
    public string CT(T t)
    {
        t = U(t);
        if (t.IsPtr) return "intptr_t"; if (t.IsRef) return "Obj*";
        switch (t.Name)
        {
            case "System.Void": return "void"; case "System.Boolean": case "System.Byte": return "uint8_t"; case "System.SByte": return "int8_t"; case "System.Char": case "System.UInt16": return "uint16_t"; case "System.Int16": return "int16_t";
            case "System.Int32": return "int32_t"; case "System.UInt32": return "uint32_t"; case "System.Int64": return "int64_t"; case "System.UInt64": return "uint64_t"; case "System.IntPtr": return "intptr_t"; case "System.UIntPtr": return "uintptr_t"; case "System.Single": return "float"; case "System.Double": return "double";
        }
        if (t.Open) throw new Exception("tipo abierto " + t); Usa(t); return CN(t);
    }
    public string KD(T t)
    {
        switch (CT(t)) { case "uint8_t": case "int8_t": case "uint16_t": case "int16_t": case "int32_t": case "uint32_t": return "i4"; case "int64_t": case "uint64_t": return "i8"; case "intptr_t": case "uintptr_t": return "ni"; case "float": return "f4"; case "double": return "f8"; case "Obj*": return "o"; default: return CT(t); }
    }
    public static string KC(string k) => k switch { "i4" => "int32_t", "i8" => "int64_t", "ni" => "intptr_t", "f4" => "float", "f8" => "double", "o" => "Obj*", _ => k };
    public bool EsPrim(T t) { t = U(t); return t.Kind == K.Def && t.Def!.A.Name == "mscorlib" && t.Name is "System.Boolean" or "System.Byte" or "System.SByte" or "System.Char" or "System.UInt16" or "System.Int16" or "System.Int32" or "System.UInt32" or "System.Int64" or "System.UInt64" or "System.IntPtr" or "System.UIntPtr" or "System.Single" or "System.Double"; }
    readonly Dictionary<string, T> cn = new();
    public string CN(T t)
    {
        if (t.C != "") return t.C; string s = Names.San(t.Name.Replace("[]", "_A")); if (t.Args.Length > 0 || t.IsArray || s.Length > 70) s = (s.Length > 48 ? s[..48] : s) + "_" + ((uint)Names.Hash64(t.Name)).ToString("x8");
        if (cn.TryGetValue(s, out var o) && o != t) s += "_" + Names.Hash("x" + t.Name).ToString("x"); cn[s] = t; return t.C = "T_" + s;
    }
    public void Usa(T t)
    {
        if (!usados.Add(t) || t.Kind != K.Def) return; if (EsPrim(t)) return;
        if (W.Base(t) is { } b) Usa(b); foreach (var f in W.Fields(t)) if (!f.D.Static && f.Type.IsVT) CT(f.Type);
    }
    public string KL(T t) { Clase(t); return "&K_" + CN(t); }
    readonly HashSet<T> clases = new(); public readonly List<T> listaClases = new();
    public void Clase(T t) { if (t.IsPtr) { t = W.Sys("IntPtr"); } if (!clases.Add(t)) return; if (t.Open) { } listaClases.Add(t); if (t.Kind == K.Def && !t.Open && !EstaAbierto(t)) Usa(t); if (t.IsArray) Clase(t.El!); if (W.Base(t) is { } b) Clase(b); }
    public static bool EstaAbierto(T t) => t.Kind == K.Def && t.Def!.GenericCount != t.Args.Length;

    // ---------- alcance
    public void Llega(M m) { if (m.Reached) return; m.Reached = true; if (actual != null) porque[m] = actual; if (m.Owner.Open || m.Args.Any(x => x.Open)) throw new Exception("metodo abierto " + m); cola.Enqueue(m); }
    public void Crea(T t)
    {
        if (t.Inst || t.Open || EstaAbierto(t)) return; t.Inst = true; Clase(t); insts.Add(t);
        if (t.Kind == K.Def && !t.IsVT && VT(t).FirstOrDefault(x => x.D.Name == "Finalize") is { } fz && fz.Owner != W.Sys("Object")) Llega(fz);
        if (t.IsVT) { }
        for (T? b = t; b != null; b = W.Base(b)) if (slots.TryGetValue(b, out var l)) foreach (var s in l.ToArray()) Impl(t, VT(t)[s]);
        foreach (var i in W.AllIfaces(t).Select(x => x.Def!).Distinct()) if (ifDecl.TryGetValue(i, out var l)) foreach (var d in l.ToArray()) IfImpl(t, d);
        foreach (var d in gvm.ToArray()) GvImpl(t, d);
    }
    void Impl(T t, M m) { if (m.D.Abstract || m.D.GenericCount > 0) return; if (m.Owner.IsVT) m.Unbox = true; Llega(m); }
    public readonly Dictionary<(T, M), M> tablaIf = new();
    void IfImpl(T t, M decl) { var i = W.AllIfaces(t).FirstOrDefault(x => x == decl.Owner) ?? W.AllIfaces(t).FirstOrDefault(x => W.IfMatch(x, decl.Owner)) ?? (t.Kind == K.SZArray && W.Assignable(t, decl.Owner) ? W.AllIfaces(t).FirstOrDefault(x => x.Def == decl.Owner.Def) : null); if (i == null) return; var m = ResuelveIf(t, W.Inst(i, decl.D, decl.Args)); if (m == null) { if (t.Kind != K.Def || (t.Def!.Attr & TypeAttributes.Abstract) == 0) avisos.Add($"sin implementacion {t} {decl}"); return; } if (m.Owner.IsVT) m.Unbox = true; tablaIf[(t, decl)] = m; Llega(m); }
    void GvImpl(T t, M decl) { for (T? b = t; b != null; b = W.Base(b)) if (b == decl.Owner) { var v = VT(t)[Slot(decl)]; if (v.D.Abstract) return; var m = W.Inst(v.Owner, v.D, decl.Args); if (m.Owner.IsVT) m.Unbox = true; tablaIf[(t, decl)] = m; Llega(m); return; } }
    public M? ResuelveIf(T t, M decl)
    {
        if (t.Kind == K.SZArray && decl.Owner.Args.Length == 1)
        {
            string pre = decl.Owner.Def!.Name switch { "IEnumerable`1" => "IEnumerable_", "ICollection`1" => "ICollection_", "IList`1" => "", "IReadOnlyList`1" => "IReadOnlyList_", "IReadOnlyCollection`1" => "IReadOnlyCollection_", _ => "?" };
            var am = W.Full(W.Sys("Array").Def!).Methods.First(x => x.Name == "InternalArray__" + pre + decl.D.Name); return W.Inst(W.Sys("Array"), am, am.GenericCount > 0 ? [t.El!] : []);
        }
        for (T? c0 = t; c0 != null; c0 = W.Base(c0))
        {
            if (c0.Kind != K.Def || !W.Full(c0.Def!).Ifaces.Any(i => { var s = W.Sub(i, c0.Args, []); return s == decl.Owner || W.AllIfaces(s).Contains(decl.Owner); })) continue;
            for (T? c = c0; c != null; c = W.Base(c))
            {
                M? f = null; foreach (var im in W.Full(c.Def!).Impls) if (im.decl == decl.D && W.Sub(im.owner, c.Args, []) == decl.Owner) f = W.Inst(c, im.body, []);
                var dp = decl.D.Params.Select(p => W.Sub(p, decl.Owner.Args, [])).ToArray(); var dr = W.Sub(decl.D.Ret, decl.Owner.Args, []);
                if (f == null) foreach (var md in c.Def!.Methods) if (md.Virtual && md.Name == decl.D.Name && md.GenericCount == decl.D.GenericCount && md.Params.Length == dp.Length && W.Sub(md.Ret, c.Args, []) == dr && md.Params.Select(p => W.Sub(p, c.Args, [])).SequenceEqual(dp)) { f = W.Inst(c, md, []); break; }
                if (f == null) continue; int s = VT(c).FindIndex(x => x == f); if (s >= 0) f = VT(t)[s]; if (f.D.Abstract) return null; return W.Inst(f.Owner, f.D, decl.Args);
            }
        }
        return null;
    }
    public List<M> VT(T t)
    {
        if (t.VT != null) return t.VT; var l = W.Base(t) is { } b ? new List<M>(VT(b)) : new List<M>(); if (t.Kind != K.Def) return t.VT = l; var d = W.Full(t.Def!);
        foreach (var md in d.Methods)
        {
            if (!md.Virtual || md.Static) continue; var m = W.Inst(t, md, []); int k = -1;
            if (!md.NewSlot) for (int i = l.Count - 1; i >= 0; i--) if (l[i].D.Name == md.Name && l[i].D.GenericCount == md.GenericCount && l[i].Ret == m.Ret && l[i].Params.SequenceEqual(m.Params)) { k = i; break; }
            if (k >= 0) l[k] = m; else l.Add(m);
        }
        foreach (var im in d.Impls) { var ow = W.Sub(im.owner, t.Args, []); if (ow.Def!.IsInterface) continue; int s = VT(ow).FindIndex(x => x.D == im.decl); if (s >= 0) l[s] = W.Inst(t, im.body, []); }
        return t.VT = l;
    }
    public int Slot(M m) { if (m.Slot >= 0) return m.Slot; int s = VT(m.Owner).FindIndex(x => x.D == m.D && x.Owner == m.Owner); if (s < 0) throw new Exception("sin hueco " + m); return m.Slot = s; }
    public void LlamaVirtual(M m)
    {
        if (m.Owner.Def!.IsInterface || m.D.GenericCount > 0)
        {
            if (!ifSet.Add(m)) return; m.IfId = nIf++;
            if (m.Owner.Def.IsInterface) { if (!ifDecl.TryGetValue(m.Owner.Def, out var l)) ifDecl[m.Owner.Def] = l = new(); l.Add(m); foreach (var t in insts.ToArray()) if (W.AllIfaces(t).Any(x => x.Def == m.Owner.Def)) IfImpl(t, m); }
            else { gvm.Add(m); foreach (var t in insts.ToArray()) GvImpl(t, m); }
            return;
        }
        int s = Slot(m); T ow = m.Owner; while (W.Base(ow) is { } b && VT(b).Count > s) ow = b; // clase que introdujo el hueco
        if (!slotSet.Add((m.Owner, s))) return; if (!slots.TryGetValue(m.Owner, out var ls)) slots[m.Owner] = ls = new(); ls.Add(s);
        foreach (var t in insts.ToArray()) for (T? c = t; c != null; c = W.Base(c)) if (c == m.Owner) { Impl(t, VT(t)[s]); break; }
    }
    public string Modo(M m) { string tn = m.Owner.Kind == K.Def ? m.Owner.Def!.FullName : m.Owner.Name; foreach (var (a, b, c) in sust) if (a.IsMatch(tn) && b.IsMatch(m.D.Name)) return c; return ""; }

    // Los metodos Estado_Suceso los busca por su nombre la maquina de estados del juego.
    public static bool EsMsj(string n) => mensajes.Contains(n) || System.Text.RegularExpressions.Regex.IsMatch(n, "^[A-Za-z0-9]+_(Enter|Exit|Finally|Update|LateUpdate|FixedUpdate|OnCollisionEnter)$");
    static readonly string[] mensajes = "Awake Start Update LateUpdate FixedUpdate OnEnable OnDisable OnDestroy OnApplicationQuit OnApplicationPause OnApplicationFocus OnRectTransformDimensionsChange OnBeforeTransformParentChanged OnTransformParentChanged OnTransformChildrenChanged OnCanvasGroupChanged OnCanvasHierarchyChanged OnDidApplyAnimationProperties OnParticleSystemStopped OnMouseDown OnMouseEnter OnMouseExit OnMouseUp OnTriggerEnter2D OnTriggerExit2D OnBecameVisible OnBecameInvisible OnBeforeSerialize OnAfterDeserialize PlaySFX OnScrollbarDragStart OnScrollbarDragEnd".Split(' ');
    public readonly List<T> guiones = new(); public readonly Dictionary<T, List<(FI f, string t)>> serie = new();
    public void Raices(string[] lineas)
    {
        foreach (var l in lineas)
        {
            var p = l.Split('|'); if (p[0] is "?" or "IngameDebugConsole.Runtime" or "Unity.InputSystem" or "Unity.Postprocessing.Runtime" or "UnityEngine.TestRunner") continue;
            var t = W.FindOrNull(p[1], p[0]); if (t == null) { avisos.Add("clase de escena sin tipo: " + l); continue; } Guion(t);
        }
        foreach (var n in "NullReferenceException IndexOutOfRangeException InvalidCastException DivideByZeroException NotImplementedException ArgumentException OutOfMemoryException".Split(' ')) { var t = W.Sys(n); Crea(t); Ctor(t, "String"); }
        foreach (var n in delMotor) { var t = n.StartsWith("UnityEngine.") && !n.StartsWith("UnityEngine.InputSystem") ? TrataTipo(n) : W.Find(n); if (t != null) { Crea(t); if (t.IsVT) Crea(W.Arr(t)); } }
        foreach (var n in "String Object RuntimeType Int32 Single Boolean Double Int64".Split(' ')) Crea(W.Sys(n)); foreach (var n in "GameObject Transform RectTransform Component Behaviour MonoBehaviour ScriptableObject Renderer SpriteRenderer MeshRenderer LineRenderer TrailRenderer ParticleSystemRenderer ParticleSystem Animator Animation AudioSource AudioClip AudioListener Camera Canvas CanvasGroup CanvasRenderer Sprite Texture Texture2D RenderTexture Material Shader Mesh MeshFilter Font TextAsset AnimationClip RuntimeAnimatorController AnimatorOverrideController U2D.SpriteAtlas Playables.PlayableDirector Audio.AudioMixer Audio.AudioMixerGroup Audio.AudioMixerSnapshot BoxCollider2D CircleCollider2D Collider2D Coroutine Light".Split(' ')) { var t = TrataTipo("UnityEngine." + n); if (t != null) Crea(t); }
        foreach (var n in new[] { "Delegate", "Object", "String", "Byte", "Char", "UInt16", "Int32", "Single" }) Crea(W.Arr(W.Sys(n))); Crea(W.Find("System.Text.UTF8Encoding")); Crea(W.Find("System.Globalization.CultureInfo")); LlamaVirtual(W.Inst(W.Sys("Object"), W.Full(W.Sys("Object").Def!).Methods.First(m => m.Name == "ToString"), []));
        foreach (var z in raicesExtra) { var t = W.Find(z[0]); foreach (var m in W.Full(t.Def!).Methods.Where(y => y.Name == z[1]).ToArray()) Llega(W.Inst(t, m, [])); } // las llama el motor, no el juego
        var ie = W.Find("System.Collections.IEnumerator"); foreach (var m in W.Full(ie.Def!).Methods) if (m.Name is "MoveNext" or "get_Current") LlamaVirtual(W.Inst(ie, m, []));
        var sc = W.FindOrNull("UnityEngine.ISerializationCallbackReceiver", "UnityEngine.CoreModule")!; foreach (var m in W.Full(sc.Def!).Methods) LlamaVirtual(W.Inst(sc, m, []));
        Guion(W.Find("UnityEngine.EventSystems.StandaloneInputModule"));
        foreach (var x in new[] { "UnityEngine.Canvas::SendWillRenderCanvases", "UnityEngine.SetupCoroutine::InvokeMoveNext", "UnityEngine.SceneManagement.SceneManager::Internal_SceneLoaded", "UnityEngine.RectTransform::SendReapplyDrivenProperties", "UnityEngine.U2D.SpriteAtlasManager::RequestAtlas" }) { var q = x.Split("::"); var t = W.FindOrNull(q[0], q[0].Contains("Canvas") ? "UnityEngine.UIModule" : "UnityEngine.CoreModule"); var m = t == null ? null : W.Full(t.Def!).Methods.FirstOrDefault(y => y.Name == q[1]); if (m == null) avisos.Add("raiz ausente " + x); else Llega(W.Inst(t!, m, [])); }
    }
    T? TrataTipo(string n) { foreach (var a in W.Asms) if (a.Key.StartsWith("UnityEngine") && a.Value.Types.ContainsKey(n)) return W.Of(W.Def(a.Value, a.Value.Types[n])); avisos.Add("sin tipo " + n); return null; }
    public void Ctor(T t, params string[] ps) { var m = W.Full(t.Def!).Methods.FirstOrDefault(x => x.Name == ".ctor" && x.Params.Length == ps.Length && x.Params.Zip(ps).All(z => z.First.Name.EndsWith(z.Second))); if (m != null) Llega(W.Inst(t, m, [])); }
    void Guion(T t)
    {
        Crea(t); guiones.Add(t); Ctor(t); Serie(t);
        for (T? b = t; b != null; b = W.Base(b)) foreach (var m in W.Full(b.Def!).Methods) if (!m.Static && m.GenericCount == 0 && EsMsj(m.Name) && !m.Abstract) { if (m.Virtual) LlamaVirtual(W.Inst(b, m, [])); Llega(W.Inst(b, m, [])); }
    }
    public bool EsUnityObj(T t) { for (T? b = t; b != null; b = W.Base(b)) if (b.Name == "UnityEngine.Object") return true; return false; }
    static readonly HashSet<string> simples = "System.Boolean System.Byte System.SByte System.Char System.Int16 System.UInt16 System.Int32 System.UInt32 System.Int64 System.UInt64 System.Single System.Double System.String".Split(' ').ToHashSet();
    static readonly HashSet<string> unityVT = "UnityEngine.Vector2 UnityEngine.Vector3 UnityEngine.Vector4 UnityEngine.Rect UnityEngine.Quaternion UnityEngine.Matrix4x4 UnityEngine.Color UnityEngine.Color32 UnityEngine.LayerMask UnityEngine.Vector2Int UnityEngine.Vector3Int UnityEngine.RectInt UnityEngine.Bounds UnityEngine.BoundsInt UnityEngine.AnimationCurve UnityEngine.Gradient UnityEngine.RectOffset UnityEngine.GUIStyle UnityEngine.PropertyName UnityEngine.Hash128".Split(' ').ToHashSet();
    // Reglas de Unity: que campos van en el archivo y como. Devuelve null si el campo no se guarda.
    string? TipoSerie(T t, bool lista = false)
    {
        var u = U(t); if (simples.Contains(u.Name)) return u.Name[7..]; if (unityVT.Contains(t.Name)) return t.Name; if (t.Kind == K.Def && t.Def!.IsInterface) return null; if (t.IsRef && t.Kind == K.Def && EsUnityObj(t)) return "PPtr";
        if (!lista) { T? e = t.Kind == K.SZArray ? t.El : t.Kind == K.Def && t.Def!.FullName == "System.Collections.Generic.List`1" ? t.Args[0] : null; if (e != null) { var s = TipoSerie(e, true); if (s == null) return null; Crea(t); if (t.Kind == K.Def) { Ctor(t); Crea(W.Arr(e)); } return "[" + s; } }
        if (t.Kind != K.Def || t.Def!.IsDelegate || t.IsArray || !t.Def.Serializable || (t.Def.Attr & TypeAttributes.Abstract) != 0 || t.Def.A.Name is "mscorlib" or "System" or "System.Core") return null;
        if (t.Args.Length > 0 && t.Def.FullName == "System.Collections.Generic.Dictionary`2") return null; Crea(t); if (!t.IsVT) Ctor(t); Serie(t); return "{" + t.Name;
    }
    public void Serie(T t)
    {
        if (serie.ContainsKey(t)) return; var l = new List<(FI, string)>(); serie[t] = l; var ch = new List<T>(); for (T? b = t; b != null; b = W.Base(b)) ch.Insert(0, b);
        foreach (var b in ch) { if (b.Name is "System.Object" or "UnityEngine.Object" or "System.ValueType" or "UnityEngine.MonoBehaviour" or "UnityEngine.ScriptableObject" or "UnityEngine.Behaviour" or "UnityEngine.Component") continue;
            foreach (var f in W.Fields(b)) { if (f.D.Static || f.D.Literal || f.D.NotSerialized || f.D.Attrs.Contains("readonly")) continue; if (!f.D.Public && !f.D.Attrs.Contains("UnityEngine.SerializeField")) continue; var s = TipoSerie(f.Type); if (f.D.Attrs.Contains("UnityEngine.SerializeReference")) s = "ref"; if (s != null) { l.Add((f, s)); Clase(f.Type); if (Elem(f.Type) is { } el) { Clase(el); if (f.Type.IsRef) Crea(W.Arr(el)); } } } }
    }
    // Clases guardadas en JSON: sin constructor vacio se usa el primero publico con valores por defecto (como Newtonsoft)
    public readonly Dictionary<T, M> ctorJson = new(); readonly HashSet<T> jsonV = new();
    public readonly Dictionary<T, M> dicPon = new(); // diccionarios de JSON: metodo set_Item
    readonly HashSet<string> delMotor = new();
    public void Json(T t)
    {
        if (t.Kind == K.Def && t.Def!.FullName == "System.Collections.Generic.Dictionary`2") { if (dicPon.ContainsKey(t)) return; Crea(t); Ctor(t); var si = W.Inst(t, W.Full(t.Def).Methods.First(x => x.Name == "set_Item" && x.Params.Length == 2), []); dicPon[t] = si; Llega(si); Json(t.Args[1]); return; }
        if (t.IsArray) { Crea(t); Json(t.El!); return; } if (t.Kind == K.Def && t.Args.Length == 1 && t.IsRef) { Crea(t); Ctor(t); Crea(W.Arr(t.Args[0])); Json(t.Args[0]); return; }
        if (t.Kind != K.Def || EsPrim(t) || t.Name == "System.String" || t.IsVT || t.Def!.A.Name == "mscorlib" || !jsonV.Add(t)) return; Crea(t); Serie(t); var ms = W.Full(t.Def).Methods.Where(x => x.Name == ".ctor").ToArray();
        if (ms.Any(x => x.Params.Length == 0)) Ctor(t); else { var m = W.Inst(t, ms[0], []); Llega(m); ctorJson[t] = m; }
        foreach (var (f, _) in serie[t].ToArray()) Json(f.Type);
    }
    public void Bucle()
    {
        var err = new Dictionary<string, int>();
        while (cola.TryDequeue(out var m))
        {
            metodos.Add(m); actual = m; if (metodos.Count > 120000) { avisos.Add("demasiados metodos"); break; }
            try { cuerpos[Sym(m)] = Cuerpo(m); } catch (Exception e) { avisos.Add($"FALLO {m}: {e.Message} {(e is NullReferenceException or KeyNotFoundException or InvalidOperationException ? e.StackTrace?.Split('\n').FirstOrDefault(x => x.Contains("Traductor")) : "")}"); cuerpos[Sym(m)] = Firma(m) + $"{{ il_falta(\"{Names.San(m.Name)}\"); }}\n"; }
        }
    }
    readonly Dictionary<string, M> syms = new();
    public string Sym(M m)
    {
        if (m.C != "") return m.C; string s = Names.San((m.Owner.Kind == K.Def ? m.Owner.Def!.Name : "Arr") + "_" + m.D.Name); if (s.Length > 60) s = s[..60]; s = "m_" + s + "_" + ((uint)Names.Hash64(m.Name + "->" + m.Ret.Name + m.Owner.Def?.A.Name)).ToString("x8");
        if (syms.TryGetValue(s, out var o) && o != m) s += "b"; syms[s] = m; return m.C = s;
    }
    public string NomNativa(M m)
    {
        string t = Names.San(m.Owner.Kind == K.Def ? m.Owner.Def!.FullName : "Array"); string s = $"N_{t}__{Names.San(m.D.Name)}_{m.Params.Length}";
        if (W.Full(m.D.Owner).Methods.Count(x => x.Name == m.D.Name && x.Params.Length == m.Params.Length) > 1) s += "_" + string.Join("_", m.D.Params.Select(p => Names.San((p.El ?? p).Def?.Name ?? "x") + (p.IsPtr ? "p" : p.IsArray ? "A" : "")));
        if (m.Args.Length > 0 || m.Owner.Args.Length > 0) s += "_g" + Names.Hash(m.Name).ToString("x"); return s;
    }
    public string Firma(M m, string? nom = null, bool ub = false)
    {
        var p = new List<string>(); if (!m.D.Static) p.Add((m.Owner.IsVT && !ub ? "intptr_t" : "Obj*") + " a0"); int k = p.Count; foreach (var x in m.Params) p.Add(CT(x) + " a" + k++); return $"{CT(m.Ret)} {nom ?? Sym(m)}({string.Join(", ", p)})";
    }
}
