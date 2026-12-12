import messages from './messages.json' with {type:'json'};
import french from './messages.fr.json' with {type:'json'};
import russian from './messages.ru.json' with {type:'json'};
import german from './messages.de.json' with {type:'json'};
import japanese from './messages.ja.json' with {type:'json'};
import korean from './messages.ko.json' with {type:'json'};
import spanish from './messages.es.json' with {type:'json'};
import traditionalChinese from './messages.zh-TW.json' with {type:'json'};
import brazilianPortuguese from './messages.pt-BR.json' with {type:'json'};
import languages from './languages.json' with {type:'json'};

let locale='zh-CN';
const catalogs=new Map(Object.entries({en:messages,'fr-FR':french,'ru-RU':russian,'de-DE':german,'ja-JP':japanese,'ko-KR':korean,'es-ES':spanish,'zh-TW':traditionalChinese,'pt-BR':brazilianPortuguese}));
const reverse=new Map(Object.entries(messages).map(([zh,en])=>[en,zh]));
for(const catalog of catalogs.values())for(const [zh,translated] of Object.entries(catalog)){
 if(!reverse.has(translated))reverse.set(translated,zh);
}
export function languageMode(tag){
 if(tag==='auto')return 0;
 const index=languages.findIndex(language=>language.tag===tag);
 return index<0?undefined:index+1;
}
export function resolveLanguage(mode,systemLocale='en'){
 const selected=languages[mode-1]?.tag;
 if(selected)return selected;
 const [primary,scriptOrRegion,region]=String(systemLocale).toLowerCase().split('-');
 if(primary==='zh'){
  if(scriptOrRegion==='hant')return 'zh-TW';
  if(scriptOrRegion==='hans')return 'zh-CN';
  return ['tw','hk','mo'].includes(region??scriptOrRegion)?'zh-TW':'zh-CN';
 }
 return languages.find(({tag})=>tag.split('-')[0]===primary)?.tag??'en';
}
export function setLocale(value){locale=languageMode(value)>0?value:'en';}
export function addLanguageOptions(select){
 languages.forEach(({name},index)=>select.add(new Option(name,String(index+1))));
}
export function currentLocale(){return locale;}
export function t(key,values={}){
 const source=Object.hasOwn(messages,key)?key:reverse.get(key)??key;
 const catalog=catalogs.get(locale);
 const value=locale==='zh-CN'?source:catalog&&Object.hasOwn(catalog,source)?catalog[source]:Object.hasOwn(messages,source)?messages[source]:source;
 return value.replace(/\{([a-zA-Z]+)\}/g,(match,name)=>Object.hasOwn(values,name)?String(values[name]):match);
}
export function errorText(error){
 const text=String(error),code=text.match(/\s*\(0x[0-9a-f]{8}\)$/i)?.[0]||'';
 const source=text.slice(0,text.length-code.length);
 const known=Object.hasOwn(messages,source)||reverse.has(source);
 return t(known?source:'操作未完成，请重试或导出诊断与日志。')+code;
}
export function bindStaticTranslations(root){
 const bindings=[];
 const walker=document.createTreeWalker(root,NodeFilter.SHOW_TEXT);
 while(walker.nextNode()){
  const node=walker.currentNode,key=node.textContent.trim();
  if(Object.hasOwn(messages,key)){
   const text=node.textContent,index=text.indexOf(key);
   bindings.push(()=>{node.textContent=text.slice(0,index)+t(key)+text.slice(index+key.length);});
  }
 }
 for(const element of [root,...root.querySelectorAll('*')])for(const attribute of ['alt','title','aria-label']){
  const key=element.getAttribute(attribute);if(Object.hasOwn(messages,key))bindings.push(()=>element.setAttribute(attribute,t(key)));
 }
 return ()=>{bindings.forEach(apply=>apply());document.documentElement.lang=locale;document.title=t('openOfficeTab 管理中心');};
}
