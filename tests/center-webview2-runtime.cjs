const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const {chromium}=require(process.argv[2]);
const port=Number(process.argv[3]),jobRoot=process.argv[4],jobId=process.argv[5],version=process.argv[6];
const report={jobId,startedUtc:new Date().toISOString(),status:'running',driver:'playwright-webview2-cdp',checks:[]};
const result=path.join(jobRoot,'ui-result.json');
const save=()=>fs.writeFileSync(result,JSON.stringify(report,null,2));
async function until(query,timeout=30000){const end=Date.now()+timeout;while(Date.now()<end){const value=await query();if(value)return value;await new Promise(r=>setTimeout(r,100));}throw Error('Timed out waiting for this job condition');}
let page,browser;
(async()=>{
 browser=await chromium.connectOverCDP('http://127.0.0.1:'+port);
 page=await until(()=>browser.contexts().flatMap(context=>context.pages()).find(candidate=>{try{return new URL(candidate.url()).hostname==='tauri.localhost';}catch{return false;}}));
 await page.locator('#oot-design[data-language-ready="true"]').waitFor();
 const idle=()=>page.waitForFunction(()=>document.querySelector('#oot-design').getAttribute('aria-busy')==='false');
 const state=()=>page.evaluate(()=>window.__TAURI__.core.invoke('service',{action:'state',request:{}}));
 const settingsTab=section=>page.locator('#oot-settings-tab-'+section);
 const openSettings=section=>settingsTab(section).click();
 const catalogDir=path.join(__dirname,'../desktop/src');
 const languages=JSON.parse(fs.readFileSync(path.join(catalogDir,'languages.json'),'utf8'));
 const picker=page.locator('#oot-language');
 assert.deepEqual((await picker.locator('option').allTextContents()).slice(1),languages.map(({name})=>name));
 report.additionalLanguages=[];
 for(const [index,{tag,catalog}] of languages.entries()){
  if(index<3)continue;
  await idle();await picker.selectOption(String(index+1));
  await page.waitForFunction(locale=>document.documentElement.lang===locale,tag);await idle();
  assert.equal((await state()).language.mode,index+1);
  const messages=JSON.parse(fs.readFileSync(path.join(catalogDir,catalog),'utf8'));
  assert.equal(await page.locator('#oot-caption').textContent(),messages['管理中心']);
  report.additionalLanguages.push(tag);
 }
 for(const size of ['default','minimum']){
  if(size==='minimum'){
   report.phase='native-minimum-resize';save();
   fs.writeFileSync(path.join(jobRoot,'resize-request.json'),JSON.stringify({jobId,width:420,height:480}));
   await until(()=>{const file=path.join(jobRoot,'resize-result.json');return fs.existsSync(file)&&JSON.parse(fs.readFileSync(file)).jobId===jobId;});
   await page.waitForFunction(()=>innerWidth>=416&&innerWidth<=422&&innerHeight>=476&&innerHeight<=482);
  }
  const labels={
   en:{mode:'2',center:'Management center ',channel:['Stable','Beta'],sponsor:'Sponsor on Afdian',mixed:'Choose documents to group…',noOffice:/Open a document in the selected Office application/},
   'zh-CN':{mode:'1',center:'管理中心 ',channel:['正式版','Beta 版'],sponsor:'爱发电赞助',mixed:'选择文档分组…',noOffice:/请先打开所选 Office 应用的文档/},
   'fr-FR':{mode:'3',center:'Centre de gestion ',channel:['Stable','Bêta'],sponsor:'Soutenir sur Afdian',mixed:'Choisir les documents à regrouper…',noOffice:/document.*Office/i}
  };
  for(const [language,copy] of Object.entries(labels)){
   report.phase=size+'-'+language;save();
   await idle();await page.locator('#oot-language').selectOption(copy.mode);
   await page.waitForFunction(expected=>document.documentElement.lang===expected,language);await idle();
   assert.equal(await page.locator('#oot-update-description').textContent(),copy.center+version);
   const channel=page.locator('#oot-update-channel');
   assert.deepEqual(await channel.locator('option').allTextContents(),copy.channel);
   const saved=[];
   for(const choice of ['beta','stable']){
    await channel.selectOption(choice);await idle();const snapshot=await state();
    assert.equal(snapshot.preferences.updateChannel,choice,'UI choice must reach shared persisted preferences');
    assert.equal(snapshot.version,version);saved.push(choice);
   }
   await channel.scrollIntoViewIfNeeded();
   const geometry=await page.evaluate(()=>{
    const rect=selector=>{const b=document.querySelector(selector).getBoundingClientRect();return {x:b.x,y:b.y,width:b.width,height:b.height};};
    const channel=document.querySelector('#oot-update-channel'),box=channel.getBoundingClientRect();
    return {width:innerWidth,height:innerHeight,scrollWidth:document.documentElement.scrollWidth,content:rect('#oot-page-updates>.o-page-scroll'),channel:rect('#oot-update-channel'),label:rect('label[for="oot-update-channel"]'),close:rect('#review-close'),channelReceivesPointer:document.elementFromPoint(box.x+box.width/2,box.y+box.height/2)===channel};
   });
   report.lastGeometry=geometry;save();
   assert(geometry.scrollWidth<=geometry.width+1,'No horizontal page overflow');
   for(const control of [geometry.channel,geometry.label,geometry.close])assert(control.width>0&&control.height>0&&control.x>=-1&&control.y>=-1&&control.x+control.width<=geometry.width+1&&control.y+control.height<=geometry.height+1,'Required control must fit the actual native viewport');
   assert(geometry.channelReceivesPointer,'The fixed footer must not intercept channel input');
   const tip=await page.locator('#oot-update-channel').locator('..').locator('[title]').getAttribute('title');
   assert.equal(/\p{Script=Han}/u.test(tip),language==='zh-CN');
   const sponsor=page.locator('a[href="https://afdian.com/a/xlennart?utm_source=copylink&utm_medium=link"]');
   assert.equal(await sponsor.count(),1);assert.equal((await sponsor.innerText()).trim(),copy.sponsor);
   await sponsor.scrollIntoViewIfNeeded();
   const sponsorGeometry=await sponsor.evaluate(element=>{const b=element.getBoundingClientRect();return {x:b.x,y:b.y,width:b.width,height:b.height,viewportWidth:innerWidth,viewportHeight:innerHeight,hit:element.contains(document.elementFromPoint(b.x+b.width/2,b.y+b.height/2))};});
   assert(sponsorGeometry.hit&&sponsorGeometry.x>=0&&sponsorGeometry.x+sponsorGeometry.width<=sponsorGeometry.viewportWidth+1&&sponsorGeometry.y>=0&&sponsorGeometry.y+sponsorGeometry.height<=sponsorGeometry.viewportHeight+1,'Sponsor button must fit and receive pointer input');
   for(const selector of ['#review-minimize','#review-maximize','#review-close']){
    const button=page.locator(selector);assert((await button.getAttribute('aria-label')).length>0);
    await page.mouse.move(200,150);
    await page.waitForFunction(key=>!document.querySelector(key).matches(':hover'),selector,{timeout:3000});
    const normal=await button.evaluate(el=>getComputedStyle(el).backgroundColor);
    await button.hover();
    await page.waitForFunction(({key,normal})=>{
     const control=document.querySelector(key);
     return control.matches(':hover')&&getComputedStyle(control).backgroundColor!==normal;
    },{key:selector,normal},{timeout:3000});
   }
   report.sponsorChecks??=[];report.sponsorChecks.push({size,language,geometry:sponsorGeometry,passed:true});
   await page.screenshot({path:path.join(jobRoot,`${size}-${language}.png`)});
   report.checks.push({size,language,saved,geometry,passed:true});save();
   await page.locator('.o-nav [data-route="overview"]').click();await idle();
   for(const action of ['export','import']){
    const control=page.locator('#oot-settings-transfer #oot-'+action+'-settings');
    await control.evaluate(el=>el.scrollIntoView({block:'center'}));
    assert(await control.evaluate(el=>{
     const box=el.getBoundingClientRect();
     return box.left>=0&&box.right<=innerWidth+1&&box.top>=0&&box.bottom<=innerHeight+1&&el.contains(document.elementFromPoint(box.x+box.width/2,box.y+box.height/2));
    }),action+' settings must be reachable in Overview');
   }
   await page.locator('#oot-mixed-host').selectOption('PowerPoint');
   assert.equal(await page.locator('#oot-mixed-open').innerText(),copy.mixed);
   await page.locator('#oot-mixed-open').click();await idle();
   assert((await page.locator('[data-toast]').allTextContents()).some(text=>copy.noOffice.test(text)));
   await page.locator('#oot-mixed-open').scrollIntoViewIfNeeded();
   const mixedGeometry=await page.locator('#oot-mixed-open').evaluate(element=>{const b=element.getBoundingClientRect();return {left:b.left,right:b.right,top:b.top,bottom:b.bottom,width:innerWidth,height:innerHeight,hit:element.contains(document.elementFromPoint(b.x+b.width/2,b.y+b.height/2)),overflow:document.documentElement.scrollWidth>innerWidth+1};});
   assert(mixedGeometry.hit&&!mixedGeometry.overflow&&mixedGeometry.left>=0&&mixedGeometry.right<=mixedGeometry.width+1&&mixedGeometry.bottom<=mixedGeometry.height+1,'Mixed group entry must fit and receive input');
   await page.screenshot({path:path.join(jobRoot,`mixed-${size}-${language}.png`)});
   report.mixedChecks??=[];report.mixedChecks.push({size,language,geometry:mixedGeometry,noOfficeMessage:true});save();
   await page.locator('.o-nav [data-route="appearance"]').click();await idle();
   await openSettings('style');
   assert.equal(await page.locator('#oot-settings-tabs [role="tab"]').count(),3);
   assert.equal(await page.locator('#oot-page-appearance :is(#oot-document-host,#oot-import-settings,#oot-export-settings)').count(),0);
   const tabGeometry=await page.locator('#oot-settings-tabs').evaluate(tabs=>{
    const rail=tabs.getBoundingClientRect();
    const card=document.querySelector('#oot-settings-panel-style .o-setting-card').getBoundingClientRect();
    const widths=[...tabs.querySelectorAll('[role="tab"]')].map(tab=>tab.getBoundingClientRect().width);
    return {left:Math.abs(rail.left-card.left),right:Math.abs(rail.right-card.right),widthSpread:Math.max(...widths)-Math.min(...widths)};
   });
   assert(tabGeometry.left<=1&&tabGeometry.right<=1&&tabGeometry.widthSpread<=1,
    'All three settings tabs must be equal and the rail must span the settings cards');
   assert(!(await settingsTab('style').evaluate(tab=>getComputedStyle(tab).boxShadow)).includes('inset'),
    'The selected settings tab must have no inset accent line');
   assert.equal(await page.locator('.o-nav [aria-current="page"]').evaluate(tab=>getComputedStyle(tab,'::before').content),'none');
   await settingsTab('style').press('ArrowRight');
   assert.equal(await settingsTab('layout').getAttribute('aria-selected'),'true');
   assert(await settingsTab('layout').evaluate(el=>document.activeElement===el));
   assert.equal(await page.locator('[data-settings-panel]:visible').count(),1);
   await page.locator('#oot-max-rows').scrollIntoViewIfNeeded();
   const overflowGeometry=await page.locator('#oot-max-rows').evaluate(el=>{const r=el.getBoundingClientRect();return {left:r.left,right:r.right,top:r.top,bottom:r.bottom,width:innerWidth,height:innerHeight,overflow:document.documentElement.scrollWidth>innerWidth+1};});
   assert(!overflowGeometry.overflow&&overflowGeometry.left>=0&&overflowGeometry.right<=overflowGeometry.width+1&&overflowGeometry.top>=0&&overflowGeometry.bottom<=overflowGeometry.height+1);
   await page.screenshot({path:path.join(jobRoot,`overflow-${size}-${language}.png`)});
   report.overflowGeometry??=[];report.overflowGeometry.push({size,language,...overflowGeometry});save();
   await openSettings('style');
   await page.locator('#oot-page-appearance button[data-theme="light"]').click();
   await page.locator('#oot-page-appearance button[data-style="panel"]').click();
   await page.locator('#oot-panel-color').selectOption('white');
   assert.equal(await page.locator('#oot-sample').evaluate(element=>getComputedStyle(element).backgroundColor),'rgb(255, 255, 255)');
   assert.equal(await page.locator('#oot-file-tabs [aria-selected="true"]').evaluate(element=>getComputedStyle(element).backgroundColor),'rgb(237, 237, 237)');
   for(const [section,selector] of [['style','#oot-panel-color'],['shortcuts','#oot-shortcut-toggle'],['shortcuts','#oot-shortcut-toggle-clear']]){
    await openSettings(section);
    const control=page.locator(selector);
    await control.evaluate(el=>el.scrollIntoView({block:'center'}));
    const fits=await control.evaluate(el=>{
     const box=el.getBoundingClientRect();
     return box.left>=0&&box.right<=innerWidth+1&&box.top>=0&&box.bottom<=innerHeight+1&&el.contains(document.elementFromPoint((box.left+box.right)/2,(box.top+box.bottom)/2));
    });
    assert(fits,selector+' must fit and receive pointer input');
   }
   assert(await page.locator('#oot-settings-preview').isHidden());
   await openSettings('layout');
   const footerGeometry=await page.locator('#oot-settings-scroll').evaluate(scroll=>{
    const footer=scroll.nextElementSibling;
    const apply=footer.querySelector('#oot-apply-appearance');
    const bottom=()=>footer.getBoundingClientRect().bottom;
    const before=bottom();
    scroll.scrollTop=scroll.scrollHeight;
    const after=bottom();
    const last=scroll.querySelector('[data-settings-panel]:not([hidden]) #oot-frame-close');
    const hit=element=>{
     const box=element.getBoundingClientRect();
     return element.contains(document.elementFromPoint(box.x+box.width/2,box.y+box.height/2));
    };
    return {before,after,height:innerHeight,scrollBottom:scroll.getBoundingClientRect().bottom,
     footerTop:footer.getBoundingClientRect().top,lastBottom:last.getBoundingClientRect().bottom,
     atEnd:scroll.scrollTop>0&&scroll.scrollTop+scroll.clientHeight>=scroll.scrollHeight-1,
     lastHit:hit(last),applyHit:hit(apply)};
   });
   assert(Math.abs(footerGeometry.before-footerGeometry.height)<=1&&Math.abs(footerGeometry.after-footerGeometry.height)<=1,
    'Settings footer must stay flush with the bottom before and after scrolling');
   assert(Math.abs(footerGeometry.scrollBottom-footerGeometry.footerTop)<=1&&footerGeometry.lastBottom<=footerGeometry.scrollBottom&&footerGeometry.atEnd&&footerGeometry.lastHit&&footerGeometry.applyHit,
    'Last setting and Apply must remain independently clickable at the end of the list');
   await page.locator('#oot-cancel-appearance').click();
   await page.locator('.o-nav [data-route="updates"]').click();await idle();
  }
 }
 await page.locator('.o-nav [data-route="overview"]').click();await idle();
 await page.locator('#oot-page-overview [data-route="guide"]').click();
 await page.locator('[data-guide-mode][value="separate"]').check();
 assert.equal(await page.locator('[data-guide-window]:visible').count(),4);
 await page.locator('[data-guide-mode][value="application"]').check();
 assert.equal(await page.locator('[data-guide-window]:visible').count(),3);
 await page.locator('[data-guide-mode][value="mixed"]').check();
 assert.equal(await page.locator('[data-guide-window]:visible').count(),1);
 await page.locator('[data-guide-tab]').nth(2).click();
 assert((await page.locator('[data-guide-name]').textContent()).startsWith('Excel'));
 await page.locator('[data-guide-next]').click();
 const originalAppearance=(await state()).appearance;
 await page.locator('[data-guide-setting="barStyle"]').selectOption('0');
 await page.locator('[data-guide-setting="grayPanel"]').selectOption('1');
 await page.locator('[data-guide-setting="themeMode"]').selectOption('1');
 assert.equal(await page.locator('[data-guide-sample]').evaluate(el=>getComputedStyle(el).backgroundColor),'rgb(237, 235, 233)');
 await page.locator('[data-guide-setting="wrapTabs"]').selectOption('0');
 assert(await page.locator('[data-guide-setting="maxTabRows"]').isDisabled());
 await page.locator('[data-guide-setting="wrapTabs"]').selectOption('1');
 await page.locator('[data-guide-setting="maxTabRows"]').selectOption('6');
 for(let i=0;i<2;i++)await page.locator('[data-guide-next]').click();
 assert(await page.locator('[data-guide-summary]').isVisible());
 await page.screenshot({path:path.join(jobRoot,'guide-minimum.png')});
 await page.locator('[data-guide-exit]').click();
 assert.deepEqual((await state()).appearance,originalAppearance,'Cancelling the guide must preserve settings');
 await page.locator('.o-nav [data-route="appearance"]').click();await idle();
 await openSettings('layout');
 await page.locator('#oot-overflow-mode').selectOption('wrap');
 await page.locator('#oot-max-rows').selectOption('3');
 await page.locator('#oot-apply-appearance').click();await idle();
 assert.equal((await state()).appearance.maxTabRows,3);
 await page.locator('#oot-overflow-mode').selectOption('scroll');
 assert(await page.locator('#oot-max-rows').isDisabled());
 await page.locator('#oot-apply-appearance').click();await idle();
 assert.equal((await state()).appearance.wrapTabs,false);
 const appearance=(await state()).appearance;
 await openSettings('style');
 await page.locator('#oot-bold-active').setChecked(!appearance.boldActiveTab);
 await page.locator('#oot-accent-hover').setChecked(!appearance.accentHover);
 assert.equal(await page.locator('#oot-sample').getAttribute('data-accent-hover'),String(!appearance.accentHover));
 await page.locator('#oot-center-theme').selectOption('2');
 await page.locator('button[data-style="panel"]').click();
 await page.locator('button[data-theme="light"]').click();
 const sample=page.locator('#oot-sample');
 const colors=()=>sample.evaluate(el=>[getComputedStyle(el).backgroundColor,getComputedStyle(el.querySelector('[aria-selected=true]')).backgroundColor]);
 await page.locator('#oot-panel-color').selectOption('white');
 assert.deepEqual(await colors(),['rgb(255, 255, 255)','rgb(237, 237, 237)']);
 await page.locator('#oot-panel-color').selectOption('gray');
 assert.deepEqual(await colors(),['rgb(237, 235, 233)','rgb(255, 255, 255)']);
 // Reset in the form before assigning distinct keys, even with pre-existing shortcut settings.
 await openSettings('shortcuts');
 for(const action of ['next','previous','toggle'])await page.locator('#oot-shortcut-'+action+'-clear').click();
 const nextShortcut=page.locator('#oot-shortcut-next'),previousShortcut=page.locator('#oot-shortcut-previous');
 await nextShortcut.click();await nextShortcut.press('Control+ArrowRight');
 await previousShortcut.click();await previousShortcut.press('Control+ArrowRight');
 assert.equal(await previousShortcut.getAttribute('aria-pressed'),'true','Duplicate shortcut must leave the recorder open');
 assert(await page.locator('#oot-page-appearance .o-toast.is-error').isVisible());
 await previousShortcut.press('Control+Shift+ArrowLeft');
 const toggleShortcut=page.locator('#oot-shortcut-toggle');
 await toggleShortcut.click();await toggleShortcut.press('Control+Alt+Shift+F7');
 await page.locator('#oot-apply-appearance').click();await idle();
 const custom=await state();
 assert.equal(custom.appearance.boldActiveTab,!appearance.boldActiveTab);
 assert.equal(custom.appearance.accentHover,!appearance.accentHover);
 assert.deepEqual([custom.appearance.shortcutNext,custom.appearance.shortcutPrevious,custom.appearance.shortcutToggle],[0x127,0x525,7]);
 assert.equal(custom.appearance.grayPanel,true);
 assert.equal(custom.appearance.barStyle,0);
 assert.equal(custom.appearance.centerThemeMode,2);
 assert.equal(await page.locator('#oot-design').getAttribute('data-center-theme'),custom.systemThemes.officeDark?'dark':'light');
 report.newAppearanceSettingsPassed=true;
 report.overflowSettingsPassed=true;
 const feedback=page.locator('a[href="https://github.com/xlennart/openOfficeTab/issues/new/choose"]');
 assert.equal(await feedback.count(),3);
 report.guidePreviewPassed=true;
 await page.locator('#oot-language').selectOption('0');await idle();const automatic=await state();
 assert.equal(automatic.language.mode,0);assert.equal(await page.evaluate(()=>document.documentElement.lang),automatic.language.locale);
 report.autoLanguagePassed=true;
 const closed=new Promise(resolve=>page.once('close',resolve));
 await page.locator('#review-close').click().catch(error=>{if(!page.isClosed())throw error;});await closed;
 report.windowClosed=true;report.status='ui_passed';
})().catch(async error=>{report.status='failed';report.error=String(error);report.stack=error.stack;if(page&&!page.isClosed()){report.failureViewport=await page.evaluate(()=>({width:innerWidth,height:innerHeight})).catch(()=>null);await page.screenshot({path:path.join(jobRoot,'failure.png')}).catch(()=>{});}process.exitCode=1;}).finally(()=>{report.finishedUtc=new Date().toISOString();save();process.exit(process.exitCode||0);});
