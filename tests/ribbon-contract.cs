using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Web.Script.Serialization;
using System.Xml;
using System.Xml.Linq;

internal static class RibbonContract {
    [DllImport("kernel32", CharSet=CharSet.Unicode)] static extern IntPtr LoadLibrary(string path);
    [DllImport("kernel32")] static extern IntPtr GetProcAddress(IntPtr module, string name);
    [UnmanagedFunctionPointer(CallingConvention.StdCall)] delegate int GetClass(ref Guid clsid, ref Guid iid, out IntPtr result);
    [UnmanagedFunctionPointer(CallingConvention.StdCall)] delegate int Create(IntPtr self, IntPtr outer, ref Guid iid, out IntPtr result);
    [UnmanagedFunctionPointer(CallingConvention.StdCall)] delegate int CustomUi(IntPtr self, IntPtr id, out IntPtr result);
    [UnmanagedFunctionPointer(CallingConvention.StdCall)] delegate int GetIds(IntPtr self, ref Guid iid, IntPtr names, uint count, uint locale, out int id);
    static T Slot<T>(IntPtr instance, int index) {
        return (T)(object)Marshal.GetDelegateForFunctionPointer(Marshal.ReadIntPtr(Marshal.ReadIntPtr(instance), index * IntPtr.Size), typeof(T));
    }
    static void Require(bool condition, string reason) { if (!condition) throw new InvalidDataException(reason); }
    static int Resolve(IntPtr dispatch, string name) {
        IntPtr text=Marshal.StringToCoTaskMemUni(name), names=Marshal.AllocCoTaskMem(IntPtr.Size);
        try { Marshal.WriteIntPtr(names,text); Guid empty=Guid.Empty; int id;
            Marshal.ThrowExceptionForHR(Slot<GetIds>(dispatch,5)(dispatch,ref empty,names,1,0,out id)); return id;
        } finally { Marshal.FreeCoTaskMem(names); Marshal.FreeCoTaskMem(text); }
    }
    [STAThread] static void Main(string[] args) {
        string dll=Path.GetFullPath(args[0]), output=Path.GetFullPath(args[1]); Directory.CreateDirectory(output);
        IntPtr module=LoadLibrary(dll); Require(module!=IntPtr.Zero,"Candidate DLL did not load.");
        var get=(GetClass)Marshal.GetDelegateForFunctionPointer(GetProcAddress(module,"DllGetClassObject"),typeof(GetClass));
        Guid clsid=new Guid("65F17021-3B6B-4C5E-B54B-512806431710"), factoryId=new Guid("00000001-0000-0000-C000-000000000046"), ribbonId=new Guid("000C0396-0000-0000-C000-000000000046"), dispatchId=new Guid("00020400-0000-0000-C000-000000000046");
        IntPtr factory, ribbon=IntPtr.Zero, dispatch=IntPtr.Zero;
        Marshal.ThrowExceptionForHR(get(ref clsid,ref factoryId,out factory));
        var expected=new Dictionary<string,int> {
            {"ootNew",6},{"ootNewIndependent",20},{"ootOpen",15},{"ootRename",51},{"ootSave",13},{"ootRecent",41},
            {"ootShow",8},{"ootGroup",7},{"ootMixed",50},{"ootDetach",19},{"ootJoin",29},{"ootRestore",9},
            {"ootCenter",47},{"ootWidth",28},{"ootSettings",10},{"ootRefresh",1},{"ootDiagnose",26},{"ootExport",27},{"ootRecover",25},
            {"ootPinnedGroups",53}
        };
        var results=new List<object>();
        try {
            Marshal.ThrowExceptionForHR(Slot<Create>(factory,3)(factory,IntPtr.Zero,ref ribbonId,out ribbon));
            Marshal.ThrowExceptionForHR(Marshal.QueryInterface(ribbon,ref dispatchId,out dispatch));
            foreach(var host in new[]{"Word","Excel","PowerPoint"}) {
                string ribbonName=host=="Word"?"Microsoft.Word.Document":host=="Excel"?"Microsoft.Excel.Workbook":"Microsoft.PowerPoint.Presentation";
                IntPtr id=Marshal.StringToBSTR(ribbonName), value=IntPtr.Zero;
                try {
                    Marshal.ThrowExceptionForHR(Slot<CustomUi>(ribbon,7)(ribbon,id,out value));
                    string xml=Marshal.PtrToStringBSTR(value);
                    var settings=new XmlReaderSettings { DtdProcessing=DtdProcessing.Prohibit, XmlResolver=null };
                    XDocument doc; using(var reader=XmlReader.Create(new StringReader(xml),settings)) doc=XDocument.Load(reader);
                    XNamespace ns="http://schemas.microsoft.com/office/2009/07/customui";
                    Require(doc.Root.Name==ns+"customUI","Wrong Custom UI namespace/root.");
                    Require(Resolve(dispatch,(string)doc.Root.Attribute("onLoad"))==46,"onLoad contract changed.");
                    var elements=doc.Descendants().ToArray();
                    Require(elements.All(e=>e.Name.Namespace==ns),"Foreign UI element namespace.");
                    string[] identifiers=elements.Attributes("id").Select(a=>a.Value).ToArray();
                    Require(identifiers.Length==identifiers.Distinct(StringComparer.Ordinal).Count(),"Duplicate control ID.");
                    Require(elements.Count(e=>e.Name.LocalName=="group")==4,"Unexpected group count.");
                    Require(elements.Single(e=>(string)e.Attribute("id")=="ootPinnedGroups").Parent.Attribute("id").Value=="ootVisualGroups","Pinned groups must be in the visual groups section.");
                    var buttons=elements.Where(e=>e.Name==ns+"button").ToArray();
                    Require(buttons.Length==expected.Count,"A command was added or removed without auditing its contract.");
                    foreach(var element in elements.Where(e=>e.Name==ns+"button"||e.Name==ns+"group")) {
                        Require(Resolve(dispatch,(string)element.Attribute("getLabel"))==45,"Missing label callback.");
                        if(element.Name==ns+"button") {
                            string control=(string)element.Attribute("id");
                            Require(expected.ContainsKey(control)&&Resolve(dispatch,(string)element.Attribute("onAction"))==expected[control],"Unresolved or changed command: "+control);
                            Require(element.Attributes().Count(a=>a.Name.LocalName=="imageMso"||a.Name.LocalName=="image"||a.Name.LocalName=="getImage")==1,"Missing or conflicting image source: "+control);
                            if(element.Attribute("getImage")!=null) Require(Resolve(dispatch,(string)element.Attribute("getImage"))==52,"Unresolved picture callback.");
                        }
                    }
                    var images=elements.Attributes("imageMso").Select(a=>a.Value).Distinct(StringComparer.Ordinal).OrderBy(s=>s,StringComparer.Ordinal).ToArray();
                    Require(images.All(s=>!String.IsNullOrWhiteSpace(s)),"Empty image identifier.");
                    File.WriteAllText(Path.Combine(output,host+".xml"),xml);
                    results.Add(new { host=host, buttons=buttons.Length, groups=4, images=images, callbacksResolved=true });
                } finally { Marshal.FreeBSTR(value); Marshal.FreeBSTR(id); }
            }
        } finally { if(dispatch!=IntPtr.Zero)Marshal.Release(dispatch);if(ribbon!=IntPtr.Zero)Marshal.Release(ribbon);Marshal.Release(factory); }
        File.WriteAllText(Path.Combine(output,"contract.json"),new JavaScriptSerializer().Serialize(new { status="passed",bits=IntPtr.Size*8,results=results }));
        Console.WriteLine(output);
    }
}
