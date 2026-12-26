import {t} from './localization.js';

export function bindGuide(panel, applyAppearance, exit) {
  const find = selector => panel.querySelector(selector);
  const all = selector => [...panel.querySelectorAll(selector)];
  const next = find('[data-guide-next]');
  const back = find('[data-guide-back]');
  const samples = [
    {app:'Word', name:'项目计划.docx', ribbon:'布局'},
    {app:'Word', name:'会议纪要.docx', ribbon:'布局'},
    {app:'Excel', name:'年度预算.xlsx', ribbon:'公式'},
    {app:'PowerPoint', name:'项目汇报.pptx', ribbon:'幻灯片放映'}
  ];
  const modes = {separate:'各窗口独立',application:'按应用分组',mixed:'跨应用混合组'};
  const defaults = {themeMode:0,barStyle:1,grayPanel:false,position:1,wrapTabs:true,maxTabRows:4,autoHide:false,group:true,autoMixedGroup:false,frameCloseAction:0};
  let step = 0;
  let draft = {...defaults};
  let baseline = {...defaults};
  let grouping = 'application';
  let selected = 0;
  let saving = false;
  let systemThemes = {};

  function renderPreview() {
    const preview = find('[data-guide-sample]');
    const single = find('[data-guide-single]').checked;
    const sample = samples[selected];
    const mixed = grouping === 'mixed' && !single;
    const docs = single ? [sample] : samples;
    const tabs = mixed ? docs : docs.filter(doc => doc.app === sample.app);
    const dark=draft.themeMode===2||(draft.themeMode===3&&systemThemes.windowsDark)||(draft.themeMode===0&&systemThemes.officeDark);
    preview.dataset.theme = dark?'dark':'light';
    preview.dataset.style = draft.barStyle === 1 ? 'open' : 'panel';
    preview.dataset.grayPanel = String(draft.grayPanel);
    preview.dataset.officeGray = String(draft.themeMode===0&&Boolean(systemThemes.officeDarkGray));
    preview.dataset.position = ['left','top','right','bottom'][draft.position] || 'top';
    preview.dataset.wrap = String(draft.wrapTabs);
    preview.style.setProperty('--p-rows',draft.maxTabRows);
    preview.dataset.app = sample.app;
    find('[data-guide-name]').textContent = sample.app + ' · ' + t(sample.name);
    find('[data-guide-ribbon]').textContent = t(sample.ribbon);
    const bar = find('[data-guide-tabs]');
    bar.hidden = draft.autoHide && tabs.length === 1;
    all('[data-guide-tab]').forEach((button,index) => {
      const doc = samples[index];
      button.hidden = !tabs.includes(doc);
      button.textContent = mixed ? doc.app + ' · ' + t(doc.name) : t(doc.name);
      button.setAttribute('aria-pressed',String(index === selected));
    });
    all('[data-guide-window]').forEach((button,index) => {
      const doc = samples[index];
      const independent = grouping === 'separate';
      button.hidden = mixed ? index !== 0 : !docs.includes(doc) || (!independent && !single && index === 1);
      button.textContent = mixed ? t('混合 Office 标签组') : independent ? t(doc.name) : doc.app;
      button.setAttribute('aria-pressed',String(mixed || (independent ? doc === sample : doc.app === sample.app)));
    });
  }

  function render() {
    all('[data-guide-step]').forEach(section => section.hidden = Number(section.dataset.guideStep) !== step);
    all('[data-guide-indicator]').forEach((item,index) => {
      if(index === step) item.setAttribute('aria-current','step');
      else item.removeAttribute('aria-current');
    });
    all('[data-guide-mode]').forEach(control => control.checked = control.value === grouping);
    all('[data-guide-setting]').forEach(control => {
      const setting=control.dataset.guideSetting;
      const value = draft[setting];
      if(control.type === 'checkbox') control.checked = value;
      else control.value = typeof value==='boolean' ? String(Number(value)) : String(value);
      if(setting === 'maxTabRows') control.disabled = !draft.wrapTabs;
      if(setting === 'grayPanel') control.disabled = draft.barStyle!==0;
    });
    all('[data-guide-close]').forEach(node => node.hidden = grouping === 'separate');
    find('[data-guide-mixed-note]').hidden = grouping !== 'mixed';
    find('[data-guide-summary]').textContent = t(modes[grouping]);
    const labels = all('[data-guide-setting]:not(:disabled) option:checked').map(option => option.textContent);
    if(grouping === 'separate') labels.pop();
    if(draft.autoHide) labels.push(t('单标签时自动隐藏'));
    find('[data-guide-summary-options]').textContent = labels.join(' · ');
    back.hidden = step === 0;
    next.textContent = t(step === 3 ? '应用设置' : '下一步');
    renderPreview();
  }

  find('[data-guide-exit]').onclick = () => {if(!saving) exit();};
  back.onclick = () => {step--;render();};
  next.onclick = async () => {
    if(saving) return;
    if(step < 3){step++;render();return;}
    const changes = Object.fromEntries(Object.entries(draft).filter(([key,value]) => value !== baseline[key]));
    saving = true;
    try {
      if(Object.keys(changes).length && !await applyAppearance(changes)) return;
      exit();
    } finally {
      saving = false;
    }
  };
  all('[data-guide-mode]').forEach(control => control.onchange = () => {
    grouping = control.value;
    draft.group = grouping !== 'separate';
    draft.autoMixedGroup = grouping === 'mixed';
    render();
  });
  all('[data-guide-setting]').forEach(control => control.onchange = () => {
    const setting=control.dataset.guideSetting;
    draft[setting] = control.type === 'checkbox' ? control.checked : typeof defaults[setting]==='boolean' ? control.value === '1' : Number(control.value);
    render();
  });
  find('[data-guide-single]').onchange = renderPreview;
  all('[data-guide-tab]').forEach((control,index) => control.onclick = () => {selected = index;renderPreview();});
  all('[data-guide-window]').forEach((control,index) => control.onclick = () => {
    if(control.getAttribute('aria-pressed') === 'true') return;
    selected = index;
    renderPreview();
  });

  return {
    open(appearance, themes) {
      step = 0;
      systemThemes = themes??{};
      baseline = Object.fromEntries(Object.entries(defaults).map(([key,value]) => [key,appearance?.[key] ?? value]));
      draft = {...baseline};
      grouping = baseline.autoMixedGroup ? 'mixed' : baseline.group ? 'application' : 'separate';
      selected = 0;
      find('[data-guide-single]').checked = false;
      render();
    },
    refreshLanguage:render
  };
}
