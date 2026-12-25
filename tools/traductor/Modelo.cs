// Modelo de tipos: lee los ensamblados .NET y crea tipos y metodos ya concretados (sin genericos abiertos).
using System.Collections.Immutable;
using System.Reflection;
using System.Reflection.Metadata;
using System.Reflection.Metadata.Ecma335;
using System.Reflection.PortableExecutable;
using System.Text;

namespace Traductor;

public enum K { Def, SZArray, MdArray, Ptr, ByRef, GVar, GMVar, FnPtr }

public sealed class Asm
{
    public string Name = ""; public PEReader PE = null!; public MetadataReader R = null!;
    public Dictionary<string, TypeDefinitionHandle> Types = new();
    public Dictionary<TypeDefinitionHandle, TDef> Defs = new();
    public Dictionary<int, object> Cache = new();
}

public sealed class FDef { public string Name = ""; public T Type = null!; public bool Static, Literal, Public, NotSerialized; public int Offset = -1; public int Rva; public FieldDefinitionHandle H; public HashSet<string> Attrs = new(); public object? Const; public int Index; }

public sealed class MDef
{
    public TDef Owner = null!; public MethodDefinitionHandle H; public string Name = ""; public T Ret = null!; public T[] Params = [];
    public bool Static, Virtual, Abstract, NewSlot, Native, Final; public int GenericCount; public int Rva; public string Key = "";
    public string SigText => Name + (GenericCount > 0 ? "`" + GenericCount : "") + "(" + string.Join(",", Params.Select(p => p.Name)) + ")" + Ret.Name;
    public MethodBodyBlock Body => Owner.A.PE.GetMethodBody(Rva);
}

public sealed class TDef
{
    public Asm A = null!; public TypeDefinitionHandle H; public string FullName = ""; public string Ns = "", Name = ""; public int GenericCount;
    public TypeAttributes Attr; public bool IsValueType, IsEnum, IsInterface, IsDelegate, BeforeFieldInit, Serializable, Flags;
    public T? BaseT; public T[] Ifaces = []; public List<FDef> Fields = new(); public List<MDef> Methods = new(); public MDef? Cctor;
    public List<(T owner, MDef decl, MDef body)> Impls = new(); public int Size, Pack; public bool Explicit; public int[] GVariance = [];
    public bool Loaded;
}

/// Tipo concreto (interno: misma identidad = misma referencia).
public sealed class T
{
    public K Kind; public TDef? Def; public T[] Args = []; public T? El; public int Rank, Num; public string Name = ""; public string C = "";
    public bool IsVT => Kind == K.Def && Def!.IsValueType;
    public bool IsRef => Kind is K.SZArray or K.MdArray || Kind == K.Def && !Def!.IsValueType;
    public bool IsArray => Kind is K.SZArray or K.MdArray;
    public bool IsPtr => Kind is K.Ptr or K.ByRef or K.FnPtr;
    public bool Open; public int Depth;
    public override string ToString() => Name;
    // datos de emision
    public bool Inst, Emitted, Used; public T[]? AllIf; public List<M>? VT; public T? BaseCache; public bool BaseDone; public int Id; public FI[]? FCache;
}

public sealed class FI { public FDef D = null!; public T Owner = null!; public T Type = null!; public string C = ""; }

/// Metodo concreto.
public sealed class M
{
    public MDef D = null!; public T Owner = null!; public T[] Args = []; public T Ret = null!; public T[] Params = []; public string Name = ""; public string C = "";
    public int Slot = -1; public int IfId = -1; public bool Reached, Unbox, VCalled; public T? ArrayFn;
    public override string ToString() => Name;
}

public sealed class World : ISignatureTypeProvider<T, TDef?>
{
    readonly string dir; public Dictionary<string, Asm> Asms = new(); readonly Dictionary<string, T> intern = new(); readonly Dictionary<string, M> minstr = new();
    public World(string d) { dir = d; Load("mscorlib"); }
    public Asm Load(string name)
    {
        if (name == "netstandard") name = "mscorlib";
        if (Asms.TryGetValue(name, out var a)) return a;
        var pe = new PEReader(ImmutableArray.Create(File.ReadAllBytes(Path.Combine(dir, name + ".dll"))));
        a = new Asm { Name = name, PE = pe, R = pe.GetMetadataReader() }; Asms[name] = a;
        foreach (var h in a.R.TypeDefinitions) a.Types[DefName(a, h)] = h;
        return a;
    }
    static string DefName(Asm a, TypeDefinitionHandle h)
    {
        var t = a.R.GetTypeDefinition(h); var n = a.R.GetString(t.Name); var d = t.GetDeclaringType();
        if (!d.IsNil) return DefName(a, d) + "/" + n;
        var ns = a.R.GetString(t.Namespace); return ns == "" ? n : ns + "." + n;
    }
    public TDef Def(Asm a, TypeDefinitionHandle h)
    {
        if (a.Defs.TryGetValue(h, out var d)) return d;
        var t = a.R.GetTypeDefinition(h);
        d = new TDef { A = a, H = h, FullName = DefName(a, h), Ns = a.R.GetString(t.Namespace), Name = a.R.GetString(t.Name), GenericCount = t.GetGenericParameters().Count, Attr = t.Attributes };
        a.Defs[h] = d; d.IsInterface = (t.Attributes & TypeAttributes.Interface) != 0; d.BeforeFieldInit = (t.Attributes & TypeAttributes.BeforeFieldInit) != 0;
        d.Serializable = (t.Attributes & TypeAttributes.Serializable) != 0; foreach (var ch in t.GetCustomAttributes()) if (AttrName(a, ch) == "System.FlagsAttribute") d.Flags = true; d.Explicit = (t.Attributes & TypeAttributes.LayoutMask) == TypeAttributes.ExplicitLayout;
        var ly = t.GetLayout(); if (!ly.IsDefault) { d.Size = ly.Size; d.Pack = ly.PackingSize; }
        d.GVariance = t.GetGenericParameters().Select(g => (int)(a.R.GetGenericParameter(g).Attributes & GenericParameterAttributes.VarianceMask)).ToArray();
        if (!t.BaseType.IsNil)
        {
            string bn = BaseName(a, t.BaseType);
            d.IsEnum = bn == "System.Enum"; d.IsValueType = d.IsEnum || bn == "System.ValueType" && d.FullName != "System.Enum"; d.IsDelegate = bn == "System.MulticastDelegate";
        }
        return d;
    }
    static string BaseName(Asm a, EntityHandle h)
    {
        if (h.Kind == HandleKind.TypeReference) { var r = a.R.GetTypeReference((TypeReferenceHandle)h); return a.R.GetString(r.Namespace) + "." + a.R.GetString(r.Name); }
        if (h.Kind == HandleKind.TypeDefinition) return DefName(a, (TypeDefinitionHandle)h);
        return "";
    }
    public TDef Full(TDef d)
    {
        if (d.Loaded) return d; d.Loaded = true; var a = d.A; var t = a.R.GetTypeDefinition(d.H);
        if (!t.BaseType.IsNil) d.BaseT = TypeOf(a, t.BaseType);
        d.Ifaces = t.GetInterfaceImplementations().Select(i => TypeOf(a, a.R.GetInterfaceImplementation(i).Interface)).ToArray();
        foreach (var fh in t.GetFields())
        {
            var f = a.R.GetFieldDefinition(fh);
            var fd = new FDef { Name = a.R.GetString(f.Name), H = fh, Static = (f.Attributes & FieldAttributes.Static) != 0, Literal = (f.Attributes & FieldAttributes.Literal) != 0, Public = (f.Attributes & FieldAttributes.FieldAccessMask) == FieldAttributes.Public, NotSerialized = (f.Attributes & FieldAttributes.NotSerialized) != 0, Type = f.DecodeSignature(this, d), Offset = f.GetOffset(), Rva = f.GetRelativeVirtualAddress(), Index = d.Fields.Count };
            if ((f.Attributes & FieldAttributes.InitOnly) != 0) fd.Attrs.Add("readonly");
            foreach (var ch in f.GetCustomAttributes()) fd.Attrs.Add(AttrName(a, ch));
            if (fd.Literal) { var c = a.R.GetConstant(f.GetDefaultValue()); fd.Const = a.R.GetBlobReader(c.Value).ReadConstant(c.TypeCode); }
            d.Fields.Add(fd);
        }
        var map = new Dictionary<MethodDefinitionHandle, MDef>();
        foreach (var mh in t.GetMethods())
        {
            var m = a.R.GetMethodDefinition(mh); var s = m.DecodeSignature(this, d);
            var md = new MDef { Owner = d, H = mh, Name = a.R.GetString(m.Name), Static = (m.Attributes & MethodAttributes.Static) != 0, Virtual = (m.Attributes & MethodAttributes.Virtual) != 0, Abstract = (m.Attributes & MethodAttributes.Abstract) != 0, NewSlot = (m.Attributes & MethodAttributes.NewSlot) != 0, Final = (m.Attributes & MethodAttributes.Final) != 0, GenericCount = s.GenericParameterCount, Ret = s.ReturnType, Params = s.ParameterTypes.ToArray(), Rva = m.RelativeVirtualAddress };
            md.Native = md.Rva == 0 && !md.Abstract; md.Key = a.Name + ":" + MetadataTokens.GetToken(mh);
            d.Methods.Add(md); map[mh] = md; if (md.Name == ".cctor") d.Cctor = md;
        }
        foreach (var ih in t.GetMethodImplementations())
        {
            var i = a.R.GetMethodImplementation(ih); if (i.MethodBody.Kind != HandleKind.MethodDefinition || !map.TryGetValue((MethodDefinitionHandle)i.MethodBody, out var body)) continue;
            var (ow, dm) = MethodOf(a, i.MethodDeclaration); d.Impls.Add((ow, dm, body));
        }
        return d;
    }
    public string AttrName(Asm a, CustomAttributeHandle h)
    {
        var c = a.R.GetCustomAttribute(h).Constructor;
        if (c.Kind == HandleKind.MemberReference) return BaseName(a, a.R.GetMemberReference((MemberReferenceHandle)c).Parent);
        return DefName(a, a.R.GetMethodDefinition((MethodDefinitionHandle)c).GetDeclaringType());
    }

    // ---- creacion de tipos internos
    T Intern(string key, Func<T> f) { if (intern.TryGetValue(key, out var t)) return t; t = f(); t.Name = key; intern[key] = t; return t; }
    public T Of(TDef d, params T[] args)
    {
        string k = d.FullName + (args.Length > 0 ? "<" + string.Join(",", args.Select(x => x.Name)) + ">" : "");
        if (d.A.Name != "mscorlib" && Asms["mscorlib"].Types.ContainsKey(d.FullName)) k = d.A.Name + "!" + k;
        else if (d.FullName.StartsWith('<')) k = d.A.Name + "!" + k;
        return Intern(k, () => new T { Kind = K.Def, Def = d, Args = args, Open = args.Any(x => x.Open), Depth = args.Length == 0 ? 0 : 1 + args.Max(x => x.Depth) });
    }
    public T Arr(T e) => Intern(e.Name + "[]", () => new T { Kind = K.SZArray, El = e, Open = e.Open, Depth = e.Depth, Rank = 1 });
    public T MdArr(T e, int r) => Intern(e.Name + "[" + new string(',', r - 1) + (r == 1 ? "*" : "") + "]", () => new T { Kind = K.MdArray, El = e, Open = e.Open, Depth = e.Depth, Rank = r });
    public T PtrTo(T e) => Intern(e.Name + "*", () => new T { Kind = K.Ptr, El = e, Open = e.Open, Depth = e.Depth });
    public T RefTo(T e) => Intern(e.Name + "&", () => new T { Kind = K.ByRef, El = e, Open = e.Open, Depth = e.Depth });
    public T Var(int i) => Intern("!" + i, () => new T { Kind = K.GVar, Num = i, Open = true });
    public T MVar(int i) => Intern("!!" + i, () => new T { Kind = K.GMVar, Num = i, Open = true });
    public T Fn => Intern("fnptr", () => new T { Kind = K.FnPtr });
    public T Sub(T t, T[] ta, T[] ma)
    {
        if (!t.Open) return t;
        switch (t.Kind)
        {
            case K.GVar: return t.Num < ta.Length ? ta[t.Num] : t;
            case K.GMVar: return t.Num < ma.Length ? ma[t.Num] : t;
            case K.SZArray: return Arr(Sub(t.El!, ta, ma));
            case K.MdArray: return MdArr(Sub(t.El!, ta, ma), t.Rank);
            case K.Ptr: return PtrTo(Sub(t.El!, ta, ma));
            case K.ByRef: return RefTo(Sub(t.El!, ta, ma));
            case K.Def: return Of(t.Def!, t.Args.Select(x => Sub(x, ta, ma)).ToArray());
        }
        return t;
    }
    public T Find(string full) => FindOrNull(full) ?? throw new Exception("no existe el tipo " + full);
    public T? FindOrNull(string full, string? asm = null)
    {
        if (asm != null) { var a = Load(asm); return a.Types.TryGetValue(full, out var h0) ? Of(Def(a, h0)) : null; }
        foreach (var a in Asms.Values.ToArray()) if (a.Types.TryGetValue(full, out var h)) return Of(Def(a, h));
        return null;
    }
    public T TypeOf(Asm a, EntityHandle h)
    {
        int tok = MetadataTokens.GetToken(h); if (a.Cache.TryGetValue(tok, out var o)) return (T)o;
        T t = h.Kind switch
        {
            HandleKind.TypeDefinition => OfOpen(Def(a, (TypeDefinitionHandle)h)),
            HandleKind.TypeReference => OfOpen(RefDef(a, (TypeReferenceHandle)h)),
            HandleKind.TypeSpecification => a.R.GetTypeSpecification((TypeSpecificationHandle)h).DecodeSignature(this, null),
            _ => throw new Exception("TypeOf " + h.Kind)
        };
        a.Cache[tok] = t; return t;
    }
    // un typedef generico usado sin argumentos (typeof(List<>)) se deja sin concretar
    T OfOpen(TDef d) => Of(d);
    public TDef RefDef(Asm a, TypeReferenceHandle h)
    {
        var r = a.R.GetTypeReference(h); string n = a.R.GetString(r.Name), ns = a.R.GetString(r.Namespace); if (ns != "") n = ns + "." + n;
        if (r.ResolutionScope.Kind == HandleKind.TypeReference)
        {
            var o = RefDef(a, (TypeReferenceHandle)r.ResolutionScope); var fn = o.FullName + "/" + n; return Def(o.A, o.A.Types[fn]);
        }
        if (r.ResolutionScope.Kind == HandleKind.AssemblyReference) return InAsm(a.R.GetString(a.R.GetAssemblyReference((AssemblyReferenceHandle)r.ResolutionScope).Name), n);
        return Def(a, a.Types[n]);
    }
    TDef InAsm(string asm, string n, int depth = 0)
    {
        var b = Load(asm); if (b.Types.TryGetValue(n, out var h)) return Def(b, h);
        foreach (var eh in b.R.ExportedTypes)
        {
            var e = b.R.GetExportedType(eh); string en = b.R.GetString(e.Name), ens = b.R.GetString(e.Namespace); if (ens != "") en = ens + "." + en;
            if (en == n && e.Implementation.Kind == HandleKind.AssemblyReference && depth < 5) return InAsm(b.R.GetString(b.R.GetAssemblyReference((AssemblyReferenceHandle)e.Implementation).Name), n, depth + 1);
        }
        foreach (var c in new[] { "mscorlib", "System", "System.Core" }) { b = Load(c); if (b.Types.TryGetValue(n, out h)) return Def(b, h); }
        throw new Exception($"no encuentro {n} en {asm}");
    }

    // ---- ISignatureTypeProvider
    static readonly Dictionary<PrimitiveTypeCode, string> prim = new() { [PrimitiveTypeCode.Void] = "Void", [PrimitiveTypeCode.Boolean] = "Boolean", [PrimitiveTypeCode.Char] = "Char", [PrimitiveTypeCode.SByte] = "SByte", [PrimitiveTypeCode.Byte] = "Byte", [PrimitiveTypeCode.Int16] = "Int16", [PrimitiveTypeCode.UInt16] = "UInt16", [PrimitiveTypeCode.Int32] = "Int32", [PrimitiveTypeCode.UInt32] = "UInt32", [PrimitiveTypeCode.Int64] = "Int64", [PrimitiveTypeCode.UInt64] = "UInt64", [PrimitiveTypeCode.Single] = "Single", [PrimitiveTypeCode.Double] = "Double", [PrimitiveTypeCode.String] = "String", [PrimitiveTypeCode.TypedReference] = "TypedReference", [PrimitiveTypeCode.IntPtr] = "IntPtr", [PrimitiveTypeCode.UIntPtr] = "UIntPtr", [PrimitiveTypeCode.Object] = "Object" };
    readonly Dictionary<string, T> sys = new();
    public T Sys(string n) { if (!sys.TryGetValue(n, out var t)) { var a = Asms["mscorlib"]; sys[n] = t = Of(Def(a, a.Types["System." + n])); } return t; }
    public T GetPrimitiveType(PrimitiveTypeCode c) => Sys(prim[c]);
    public T GetTypeFromDefinition(MetadataReader r, TypeDefinitionHandle h, byte k) => OfOpen(Def(AsmOf(r), h));
    public T GetTypeFromReference(MetadataReader r, TypeReferenceHandle h, byte k) => TypeOf(AsmOf(r), h);
    public T GetTypeFromSpecification(MetadataReader r, TDef? c, TypeSpecificationHandle h, byte k) => TypeOf(AsmOf(r), h);
    Asm AsmOf(MetadataReader r) => Asms.Values.First(x => x.R == r);
    public T GetSZArrayType(T e) => Arr(e);
    public T GetArrayType(T e, ArrayShape s) => MdArr(e, s.Rank);
    public T GetByReferenceType(T e) => RefTo(e);
    public T GetPointerType(T e) => PtrTo(e);
    public T GetPinnedType(T e) => e;
    public T GetModifiedType(T m, T u, bool r) => u;
    public T GetGenericInstantiation(T g, ImmutableArray<T> a) => Of(g.Def!, a.ToArray());
    public T GetGenericTypeParameter(TDef? c, int i) => Var(i);
    public T GetGenericMethodParameter(TDef? c, int i) => MVar(i);
    public T GetFunctionPointerType(MethodSignature<T> s) => Fn;

    // ---- miembros
    public (T owner, MDef m) MethodOf(Asm a, EntityHandle h)
    {
        if (h.Kind == HandleKind.MethodDefinition)
        {
            var mh = (MethodDefinitionHandle)h; var d = Full(Def(a, a.R.GetMethodDefinition(mh).GetDeclaringType()));
            return (Of(d, Enumerable.Range(0, d.GenericCount).Select(Var).ToArray()), d.Methods.First(x => x.H == mh));
        }
        if (h.Kind == HandleKind.MemberReference)
        {
            var r = a.R.GetMemberReference((MemberReferenceHandle)h); var ow = TypeOf(a, r.Parent); var n = a.R.GetString(r.Name); var s = r.DecodeMethodSignature(this, null);
            if (ow.Kind != K.Def) return (ow, ArrayMethod(ow, n, s));
            for (var d = ow; d != null;)
            {
                Full(d.Def!);
                foreach (var m in d.Def!.Methods) if (m.Name == n && m.GenericCount == s.GenericParameterCount && m.Params.Length == s.ParameterTypes.Length && m.Ret == s.ReturnType && m.Params.SequenceEqual(s.ParameterTypes)) return (d, m);
                d = d.Def!.BaseT is { } b ? Sub(b, d.Args, []) : null;
            }
            throw new Exception($"metodo {ow}::{n}({string.Join(",", s.ParameterTypes)}) no encontrado");
        }
        throw new Exception("MethodOf " + h.Kind);
    }
    readonly Dictionary<string, MDef> arrM = new();
    MDef ArrayMethod(T arr, string n, MethodSignature<T> s)
    {
        string k = n + s.ParameterTypes.Length + arr.Rank;
        if (!arrM.TryGetValue(k, out var m)) arrM[k] = m = new MDef { Owner = Sys("Array").Def!, Name = n, Native = true, Ret = s.ReturnType, Params = s.ParameterTypes.ToArray(), Key = "arr:" + k };
        return m;
    }
    public M Inst(T owner, MDef d, T[] margs)
    {
        string k = owner.Name + "::" + d.Key + (margs.Length > 0 ? "<" + string.Join(",", margs.Select(x => x.Name)) + ">" : "");
        if (minstr.TryGetValue(k, out var m)) return m;
        m = new M { D = d, Owner = owner, Args = margs, Ret = Sub(d.Ret, owner.Args, margs), Params = d.Params.Select(p => Sub(p, owner.Args, margs)).ToArray() };
        if (owner.Kind != K.Def) m.ArrayFn = owner;
        m.Name = owner.Name + "::" + d.Name + (margs.Length > 0 ? "<" + string.Join(",", margs.Select(x => x.Name)) + ">" : "") + "(" + string.Join(",", m.Params.Select(p => p.Name)) + ")";
        return minstr[k] = m;
    }
    public M ResolveMethod(Asm a, int token, T[] ta, T[] ma)
    {
        var h = (EntityHandle)MetadataTokens.Handle(token); T[] margs = [];
        if (h.Kind == HandleKind.MethodSpecification)
        {
            var ms = a.R.GetMethodSpecification((MethodSpecificationHandle)h); margs = ms.DecodeSignature(this, null).Select(x => Sub(x, ta, ma)).ToArray(); h = ms.Method;
        }
        int tok = MetadataTokens.GetToken(h); (T, MDef) r; if (a.Cache.TryGetValue(tok, out var o)) r = ((T, MDef))o; else a.Cache[tok] = r = MethodOf(a, h);
        return Inst(Sub(r.Item1, ta, ma), r.Item2, margs);
    }
    public T ResolveType(Asm a, int token, T[] ta, T[] ma) => Sub(TypeOf(a, (EntityHandle)MetadataTokens.Handle(token)), ta, ma);
    public FI ResolveField(Asm a, int token, T[] ta, T[] ma)
    {
        var h = (EntityHandle)MetadataTokens.Handle(token);
        if (h.Kind == HandleKind.FieldDefinition)
        {
            var d = Full(Def(a, a.R.GetFieldDefinition((FieldDefinitionHandle)h).GetDeclaringType())); var fd = d.Fields.First(x => x.H == (FieldDefinitionHandle)h);
            return Fields(Of(d, d.GenericCount == 0 ? [] : ta)).First(x => x.D == fd);
        }
        var r = a.R.GetMemberReference((MemberReferenceHandle)h); var n = a.R.GetString(r.Name);
        for (T? t = Sub(TypeOf(a, r.Parent), ta, ma); t != null; t = Base(t)) { var f = Fields(t).FirstOrDefault(x => x.D.Name == n); if (f != null) return f; }
        throw new Exception("campo " + n);
    }
    public FI[] Fields(T t) => t.FCache ??= Full(t.Def!).Fields.Select(f => new FI { D = f, Owner = t, Type = Sub(f.Type, t.Args, []), C = "f" + f.Index + "_" + Names.San(f.Name) }).ToArray();
    public T? Base(T t)
    {
        if (t.BaseDone) return t.BaseCache; t.BaseDone = true;
        if (t.IsArray) return t.BaseCache = Sys("Array"); if (t.Kind != K.Def) return null;
        return t.BaseCache = Full(t.Def!).BaseT is { } b ? Sub(b, t.Args, []) : null;
    }
    public T[] AllIfaces(T t)
    {
        if (t.AllIf != null) return t.AllIf; var l = new List<T>(); void Add(T i) { if (l.Contains(i)) return; l.Add(i); foreach (var j in Full(i.Def!).Ifaces) Add(Sub(j, i.Args, [])); }
        if (Base(t) is { } b) foreach (var i in AllIfaces(b)) Add(i);
        if (t.Kind == K.Def) foreach (var i in Full(t.Def!).Ifaces) Add(Sub(i, t.Args, []));
        if (t.Kind == K.SZArray) foreach (var n in new[] { "IList`1", "IReadOnlyList`1" }) { var a = Asms["mscorlib"]; Add(Of(Def(a, a.Types["System.Collections.Generic." + n]), t.El!)); }
        return t.AllIf = l.ToArray();
    }
    public T Under(T t) => t.Kind == K.Def && t.Def!.IsEnum ? Full(t.Def).Fields.First(f => !f.Static).Type : t;
    public bool Assignable(T from, T to)
    {
        if (from == to || to == Sys("Object") && from.Kind == K.Def | from.IsArray) return true;
        if (to.IsArray)
        {
            if (!from.IsArray || from.Kind != to.Kind || from.Rank != to.Rank) return false; var a = from.El!; var b = to.El!;
            if (a.IsRef && b.IsRef) return Assignable(a, b); return Reduced(a) == Reduced(b);
        }
        if (to.Kind != K.Def) return false;
        if (to.Def!.IsInterface) { foreach (var i in AllIfaces(from).Append(from)) if (IfMatch(i, to)) return true; if (from.Kind == K.SZArray && to.Args.Length == 1 && from.El!.IsRef && to.Args[0].IsRef && AllIfaces(from).Any(i => i.Def == to.Def) && Assignable(from.El, to.Args[0])) return true; return false; }
        for (var t = from; t != null; t = Base(t)) if (t == to || to.Args.Length > 0 && IfMatch(t, to)) return true;
        return false;
    }
    T Reduced(T t) { t = Under(t); return t.Name switch { "System.Byte" => Sys("SByte"), "System.UInt16" => Sys("Int16"), "System.UInt32" => Sys("Int32"), "System.UInt64" => Sys("Int64"), _ => t }; }
    public bool IfMatch(T i, T to)
    {
        if (i == to) return true; if (i.Def != to.Def || i.Args.Length == 0) return false;
        for (int k = 0; k < i.Args.Length; k++)
        {
            if (i.Args[k] == to.Args[k]) continue; int v = i.Def!.GVariance[k]; if (v == 0 || !i.Args[k].IsRef || !to.Args[k].IsRef) return false;
            if (v == 1 ? !Assignable(i.Args[k], to.Args[k]) : !Assignable(to.Args[k], i.Args[k])) return false;
        }
        return true;
    }
}

public static class Names
{
    public static string San(string s) { var b = new StringBuilder(); foreach (char c in s) b.Append(char.IsAsciiLetterOrDigit(c) ? c : '_'); return b.ToString(); }
    public static uint Hash(string s) { uint h = 2166136261; foreach (char c in s) h = (h ^ c) * 16777619; return h; }
    public static ulong Hash64(string s) { ulong h = 14695981039346656037; foreach (char c in s) h = (h ^ c) * 1099511628211; return h; }
}
