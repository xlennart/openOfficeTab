using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Runtime.InteropServices;
using System.Web.Script.Serialization;

namespace OpenOfficeTab.Desktop {
 internal static class DesktopLanguage {
  [DllImport("kernel32.dll")] static extern ushort GetUserDefaultUILanguage();
  public sealed class Language {
   public string tag {get;set;}
   public string catalog {get;set;}
  }
  static readonly Language[] Languages=Load<Language[]>("languages.json");
  static readonly Dictionary<string,Lazy<Dictionary<string,string>>> Catalogs=CreateCatalogs();
  static readonly Dictionary<string,string> English=Catalogs["en"].Value;
  static readonly Dictionary<string,string> Chinese=Reverse();
  static T Load<T>(string name){
   using(var stream=typeof(DesktopLanguage).Assembly.GetManifestResourceStream("openOfficetab."+name))
   using(var reader=new StreamReader(stream))return new JavaScriptSerializer().Deserialize<T>(reader.ReadToEnd());
  }
  static Dictionary<string,Lazy<Dictionary<string,string>>> CreateCatalogs(){
   var result=new Dictionary<string,Lazy<Dictionary<string,string>>>(StringComparer.OrdinalIgnoreCase);
   foreach(var language in Languages)if(language.catalog!=null){
    var name=language.catalog;
    result.Add(language.tag,new Lazy<Dictionary<string,string>>(()=>Load<Dictionary<string,string>>(name)));
   }
   return result;
  }
  static Dictionary<string,string> Reverse(){var result=new Dictionary<string,string>(StringComparer.Ordinal);foreach(var pair in English)result[pair.Value]=pair.Key;return result;}
  internal static bool IsMode(long mode){return mode>=0&&mode<=Languages.Length;}
  internal static bool SupportsLocale(string locale){return String.Equals(locale,"zh-CN",StringComparison.OrdinalIgnoreCase)||(locale!=null&&Catalogs.ContainsKey(locale));}
  internal static string Resolve(int mode,string systemLocale){
   if(mode>0&&IsMode(mode))return Languages[mode-1].tag;
   var parts=(systemLocale??"").ToLowerInvariant().Split('-');
   if(parts[0]=="zh"){
    string second=parts.Length>1?parts[1]:"";
    if(second=="hant")return "zh-TW";
    if(second=="hans")return "zh-CN";
    string region=parts.Length>2?parts[2]:second;
    return region=="tw"||region=="hk"||region=="mo"?"zh-TW":"zh-CN";
   }
   foreach(var language in Languages)if(language.tag.Split('-')[0]==parts[0])return language.tag;
   return "en";
  }
  static string SystemLocale(){
   ushort language=GetUserDefaultUILanguage();
   if((language&0x3ff)==4){
    int sublanguage=language>>10;
    return sublanguage==1||sublanguage==3||sublanguage==5||language==0x7c04?"zh-TW":"zh-CN";
   }
   try{return CultureInfo.GetCultureInfo(language).Name;}
   catch(CultureNotFoundException){return "en";}
  }
  internal static object Read(string root){
   int mode=StateStore.Number(new StateStore(root).Section("openOfficetab"),"language",0);
   if(!IsMode(mode))mode=0;
   string systemLocale=SystemLocale();
   return new {mode=mode,locale=Resolve(mode,systemLocale),systemLocale=systemLocale};
  }
  internal static string Text(string source,string locale){
   string chinese,translated;
   if(Chinese.TryGetValue(source,out chinese))source=chinese;
   if(String.Equals(locale,"zh-CN",StringComparison.OrdinalIgnoreCase))return source;
   Lazy<Dictionary<string,string>> catalog;
   if(locale!=null&&Catalogs.TryGetValue(locale,out catalog)&&catalog.Value.TryGetValue(source,out translated))return translated;
   return English.TryGetValue(source,out translated)?translated:source;
  }
  internal static string Error(string source,string locale,int hr){if(!English.ContainsKey(source)&&!Chinese.ContainsKey(source))source="操作未完成，请重试或导出诊断与日志。";return Text(source,locale)+" (0x"+unchecked((uint)hr).ToString("X8")+")";}
 }
}
