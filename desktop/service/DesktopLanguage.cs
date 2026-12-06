using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using System.Web.Script.Serialization;

namespace OpenOfficeTab.Desktop {
 internal static class DesktopLanguage {
  [DllImport("kernel32.dll")] static extern ushort GetUserDefaultUILanguage();
  static readonly Dictionary<string,string> English=Load("openOfficetab.DesktopMessages");
  static readonly Dictionary<string,string> French=Load("openOfficetab.DesktopMessagesFrench");
  static readonly Dictionary<string,string> Chinese=Reverse();
  static Dictionary<string,string> Load(string name){using(var stream=typeof(DesktopLanguage).Assembly.GetManifestResourceStream(name))using(var reader=new StreamReader(stream))return new JavaScriptSerializer().Deserialize<Dictionary<string,string>>(reader.ReadToEnd());}
  static Dictionary<string,string> Reverse(){var result=new Dictionary<string,string>(StringComparer.Ordinal);foreach(var pair in English)result[pair.Value]=pair.Key;return result;}
  internal static string Resolve(int mode,string systemLocale){
   if(mode==1)return "zh-CN";
   if(mode==2)return "en";
   if(mode==3)return "fr-FR";
   var primary=(systemLocale??"").Split('-')[0];
   if(primary.Equals("zh",StringComparison.OrdinalIgnoreCase))return "zh-CN";
   return primary.Equals("fr",StringComparison.OrdinalIgnoreCase)?"fr-FR":"en";
  }
  internal static object Read(string root){
   int mode=StateStore.Number(new StateStore(root).Section("openOfficetab"),"language",0);
   if(mode<0||mode>3)mode=0;
   int primary=GetUserDefaultUILanguage()&0x3ff;
   string systemLocale=primary==4?"zh-CN":primary==12?"fr-FR":"en";
   return new {mode=mode,locale=Resolve(mode,systemLocale),systemLocale=systemLocale};
  }
  internal static string Text(string source,string locale){
   string chinese,translated;
   if(Chinese.TryGetValue(source,out chinese))source=chinese;
   if(locale=="zh-CN")return source;
   if(locale=="fr-FR"&&French.TryGetValue(source,out translated))return translated;
   return English.TryGetValue(source,out translated)?translated:source;
  }
  internal static string Error(string source,string locale,int hr){if(!English.ContainsKey(source)&&!Chinese.ContainsKey(source))source="操作未完成，请重试或导出诊断与日志。";return Text(source,locale)+" (0x"+unchecked((uint)hr).ToString("X8")+")";}
 }
}
