const navigationKeys = new Map([
 [0x09,'Tab'], [0x21,'上一页键'], [0x22,'下一页键'], [0x23,'End'], [0x24,'Home'],
 [0x25,'←'], [0x26,'↑'], [0x27,'→'], [0x28,'↓']
]);

export function captureShortcut(event) {
 if(event.isComposing||event.metaKey||event.getModifierState('AltGraph'))return 0;
 const modifiers=(event.ctrlKey?1:0)|(event.altKey?2:0)|(event.shiftKey?4:0);
 if(!(modifiers&3))return 0;
 // WebView2 supplies the Windows virtual key for these non-OEM keys.
 const key=event.keyCode;
 if(modifiers===7&&key>=0x71&&key<=0x7b)return key-0x6f;
 if(event.altKey&&(key===0x09||key===0x73))return 0;
 if((key>=0x41&&key<=0x5a)||(key>=0x30&&key<=0x39)||(key>=0x70&&key<=0x7b)||navigationKeys.has(key))
  return (modifiers<<8)|key;
 return 0;
}

export function shortcutLabel(shortcut, translate) {
 if(!shortcut)return translate('未设置');
 const legacy=shortcut>=2&&shortcut<=12;
 const modifiers=legacy?7:shortcut>>8;
 const key=legacy?shortcut+0x6f:shortcut&0xff;
 const parts=[];
 if(modifiers&1)parts.push('Ctrl');
 if(modifiers&2)parts.push('Alt');
 if(modifiers&4)parts.push(translate('Shift'));
 parts.push(key>=0x70&&key<=0x7b?'F'+(key-0x6f):navigationKeys.has(key)?translate(navigationKeys.get(key)):String.fromCharCode(key));
 return parts.join('+');
}
