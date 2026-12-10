#pragma once
#include <windows.h>
#include <string>
#include <string_view>

// 0 follows the Windows display language; 1 is Simplified Chinese; 2 English; 3 French.
// Other Windows UI languages fall back to English.
namespace i18n {
inline bool valid(int mode){return mode>=0&&mode<=3;}
inline int resolve(int mode,LANGID system=GetUserDefaultUILanguage()){
    if(mode>=1&&mode<=3)return mode;
    switch(PRIMARYLANGID(system)){case LANG_CHINESE:return 1;case LANG_FRENCH:return 3;default:return 2;}
}
inline const wchar_t* locale(int language){
    switch(resolve(language)){case 1:return L"zh-CN";case 3:return L"fr-FR";default:return L"en";}
}
struct Entry {const wchar_t* zh;const wchar_t* en;const wchar_t* fr;};
inline constexpr Entry entries[]={
    {L"混合 Office 标签组（实验）…",L"Mixed Office group (experimental)…",L"Groupe Office mixte (expérimental) …"},
    {L"退出混合标签组",L"Leave mixed group",L"Quitter le groupe mixte"},
    {L"请先打开另一个 Office 文档",L"Open another Office document first",L"Ouvrez d’abord un autre document Office"},
    {L"混合标签组暂不支持批量保存或关闭。请逐个处理文档。",L"Mixed groups do not support bulk save or close yet. Handle each document individually.",L"Les groupes mixtes ne prennent pas encore en charge l’enregistrement ou la fermeture en lot. Traitez chaque document individuellement."},
    {L"默认宽度（80–360）",L"Default width (80–360)",L"Largeur par défaut (80–360)"},{L"宽度模式",L"Width mode",L"Mode de largeur"},
    {L"更多操作",L"More actions",L"Autres actions"},
    {L"批量关闭",L"Close multiple tabs",L"Fermer plusieurs onglets"},
    {L"关闭当前标签",L"Close current tab",L"Fermer l’onglet actuel"},
    {L"锁定标签",L"Lock tab",L"Verrouiller l’onglet"},
    {L"移动标签",L"Move tab",L"Déplacer l’onglet"},
    {L"重命名文件…",L"Rename file…",L"Renommer le fichier …"},
    {L"重命名文件",L"Rename file",L"Renommer le fichier"},
    {L"新文件名",L"New file name",L"Nouveau nom de fichier"},
    {L"重命名",L"Rename",L"Renommer"},
    {L"新文件名（不含扩展名）：",L"New file name (without extension):",L"Nouveau nom de fichier (sans extension) :"},
    {L"保存当前编辑，再关闭文档并用新名称重新打开。Office 撤销历史将重置。",L"Saves edits, then closes and reopens the document. Office undo history resets.",L"Enregistre les modifications, puis ferme et réouvre le document. L’historique d’annulation d’Office est réinitialisé."},
    {L"以新名称保存当前编辑，演示文稿会保持打开。",L"Saves your edits under the new name and keeps the presentation open.",L"Enregistre vos modifications sous le nouveau nom et laisse la présentation ouverte."},
    {L"已切换到新文件，原文件仍保留在原路径。",L"Office switched to the new file. The original file remains at its original path.",L"Office est passé au nouveau fichier. Le fichier d’origine reste à son emplacement d’origine."},
    {L"文件名无效。请勿使用保留名称、路径字符或末尾的空格和句点。",L"Invalid file name. Avoid reserved names, path characters, and trailing spaces or periods.",L"Nom de fichier non valide. Évitez les noms réservés, les caractères de chemin ainsi que les espaces ou points en fin de nom."},
    {L"文档路径已改变，请关闭对话框后重试。",L"The document path has changed. Close this dialog and try again.",L"Le chemin du document a changé. Fermez cette boîte de dialogue et réessayez."},
    {L"未完成重命名。请检查同名文件、文件格式或 Office 提示；多窗口文档和仅修改大小写暂不支持。",L"Rename was not completed. Check for an existing file, the file format, or Office prompts. Multiple document windows and case-only changes are unsupported.",L"Le renommage n’a pas abouti. Vérifiez s’il existe déjà un fichier du même nom, le format du fichier ou les invites d’Office. Les documents ouverts dans plusieurs fenêtres et les changements portant uniquement sur la casse ne sont pas pris en charge."},
    {L"文件已重命名。请从新路径手动打开文档。",L"The file was renamed. Open the document manually from its new path.",L"Le fichier a été renommé. Ouvrez le document manuellement depuis son nouvel emplacement."},
    {L"永久免费原生文档标签 · Word / Excel / PowerPoint",L"Free native document tabs · Word / Excel / PowerPoint",L"Onglets de documents natifs gratuits · Word / Excel / PowerPoint"},
    {L"标签栏颜色",L"Tab bar color",L"Couleur de la barre d’onglets"},
    {L"输入颜色（#RRGGBB），或使用调色板。",L"Enter #RRGGBB or choose a palette color.",L"Saisissez un code #RRGGBB ou choisissez une couleur dans la palette."},
    {L"调色板…",L"Palette…",L"Palette …"},
    {L"恢复默认",L"Reset",L"Réinitialiser"},
    {L"深色模式和系统高对比度优先于自定义颜色。",L"Dark mode and high contrast override custom colors.",L"Le mode sombre et le contraste élevé sont prioritaires sur les couleurs personnalisées."},
    {L"确定",L"OK",L"OK"},{L"取消",L"Cancel",L"Annuler"},
    {L"请输入 6 位十六进制颜色，例如 #F0F0F0。",L"Enter a six-digit hexadecimal color, such as #F0F0F0.",L"Saisissez une couleur hexadécimale à six chiffres, par exemple #F0F0F0."},
    {L"标签宽度",L"Tab width",L"Largeur des onglets"},
    {L"标签过多时自动换行",L"Wrap overflowing tabs to multiple rows",L"Répartir les onglets excédentaires sur plusieurs lignes"},
    {L"文档列表",L"Document list",L"Liste des documents"},
    {L"文档列表\n在标签栏滚动鼠标滚轮，可查看其他文档标签。",L"Document list\nScroll the mouse wheel over the tab bar to reveal more document tabs.",L"Liste des documents\nFaites défiler la molette de la souris sur la barre d’onglets pour afficher d’autres onglets de documents."},
    {L"固定宽度",L"Fixed width",L"Largeur fixe"},
    {L"按标题长度（上述宽度为上限）",L"Fit title (up to the width above)",L"Adapter au titre (jusqu’à la largeur ci-dessus)"},
    {L"空间不足时压缩（上述宽度为上限）",L"Shrink to fit (up to the width above)",L"Réduire pour tout afficher (jusqu’à la largeur ci-dessus)"},
    {L"请输入 80 到 360 之间的整数。",L"Enter a whole number from 80 to 360.",L"Saisissez un nombre entier compris entre 80 et 360."},
    {L"标签组 ",L"Group ",L"Groupe "},{L"（",L" (",L" ("},{L" 个窗口）",L" windows)",L" fenêtres)"},
    {L"新建标签组窗口",L"New tab group window",L"Nouvelle fenêtre de groupe d’onglets"},
    {L"独立窗口（隐藏标签栏）",L"Independent window (hide tabs)",L"Fenêtre indépendante (masquer les onglets)"},
    {L"加入默认标签组",L"Join the default tab group",L"Rejoindre le groupe d’onglets par défaut"},
    {L"Office 尚未提供标签窗格工厂。请保存后重开 Office，或在安装器中检查和修复注册。\n",L"Office has not provided the tab pane factory. Save and restart Office, or check and repair registration in the installer.\n",L"Office n’a pas fourni la fabrique du volet d’onglets. Enregistrez votre travail et redémarrez Office, ou vérifiez et réparez l’enregistrement dans le programme d’installation.\n"},
    {L"标签栏当前被隐藏，可使用“恢复标签栏与窗口”。\n",L"The tab bar is hidden. Use Recover tabs and windows.\n",L"La barre d’onglets est masquée. Utilisez « Récupérer les onglets et les fenêtres ».\n"},
    {L"已启用单标签自动隐藏。\n",L"Auto-hide for a single tab is enabled.\n",L"Le masquage automatique lorsqu’il n’y a qu’un onglet est activé.\n"},
    {L"Office 调用最近被拒绝，可能正忙或有对话框；关闭对话框后重试。\n",L"Office recently rejected a call. It may be busy or showing a dialog; dismiss the dialog and retry.\n",L"Office a récemment rejeté un appel. Il est peut-être occupé ou affiche une boîte de dialogue ; fermez-la et réessayez.\n"},
    {L"当前没有普通编辑视图；受保护视图请通过 Office 原提示进入编辑。\n",L"No normal editing views are open. Use Office's own prompt to leave Protected View.\n",L"Aucune vue d’édition normale n’est ouverte. Utilisez l’invite d’Office pour quitter le mode protégé.\n"},
    {L"\n以下诊断不含文件名、路径、正文或账号：\n",L"\nThe following diagnostics exclude file names, paths, content, and accounts:\n",L"\nLes diagnostics suivants n’incluent ni noms de fichiers, ni chemins, ni contenu, ni comptes :\n"},
    {L"加载诊断",L"Loading diagnostics",L"Chargement des diagnostics"},
    {L"JSON 诊断文件\0*.json\0\0",L"JSON diagnostics\0*.json\0\0",L"Diagnostics JSON\0*.json\0\0"},
    {L"已导出脱敏诊断，不包含文档名称、路径、正文、账号或原始日志。",L"Sanitized diagnostics exported. They exclude document names, paths, content, accounts, and raw logs.",L"Diagnostics nettoyés exportés. Ils n’incluent ni noms de documents, ni chemins, ni contenu, ni comptes, ni journaux bruts."},
    {L"诊断文件写入失败，请选择可写目录。",L"Could not write the diagnostics file. Choose a writable folder.",L"Impossible d’écrire le fichier de diagnostics. Choisissez un dossier accessible en écriture."},
    {L"导出诊断",L"Export diagnostics",L"Exporter les diagnostics"},
    {L"文件已移动、删除或当前无法访问。最近关闭记录仍然保留，可从菜单清空。",L"The file has moved, was deleted, or is unavailable. Its recently closed entry is kept; you can clear it from the menu.",L"Le fichier a été déplacé ou supprimé, ou n’est pas accessible. Son entrée dans les fichiers récemment fermés est conservée ; vous pouvez la supprimer depuis le menu."},
    {L"重新打开文档",L"Reopen document",L"Réouvrir le document"},
    {L"暂无最近关闭的文件",L"No recently closed files",L"Aucun fichier récemment fermé"},
    {L"清空最近关闭记录",L"Clear recently closed files",L"Effacer les fichiers récemment fermés"},
    {L"切换到此文档",L"Switch to this document",L"Passer à ce document"},
    {L"在独立窗口中显示",L"Show in an independent window",L"Afficher dans une fenêtre indépendante"},
    {L"移到新标签组窗口",L"Move to a new tab group window",L"Déplacer vers une nouvelle fenêtre de groupe d’onglets"},
    {L"移动到标签组…",L"Move to tab group…",L"Déplacer vers un groupe d’onglets …"},
    {L"新建为独立窗口",L"New independent document",L"Nouveau document indépendant"},
    {L"保存",L"Save",L"Enregistrer"},{L"另存为…",L"Save As…",L"Enregistrer sous …"},
    {L"保存本组全部标签",L"Save all tabs in this group",L"Enregistrer tous les onglets de ce groupe"},
    {L"关闭",L"Close",L"Fermer"},{L"关闭其他标签",L"Close other tabs",L"Fermer les autres onglets"},
    {L"关闭左侧标签",L"Close tabs to the left",L"Fermer les onglets à gauche"},{L"关闭右侧标签",L"Close tabs to the right",L"Fermer les onglets à droite"},
    {L"关闭全部标签",L"Close all tabs",L"Fermer tous les onglets"},
    {L"锁定标签（防止从标签栏关闭）",L"Lock tab (prevent closing from the tab bar)",L"Verrouiller l’onglet (empêche la fermeture depuis la barre d’onglets)"},
    {L"打开所在文件夹",L"Open containing folder",L"Ouvrir le dossier contenant"},
    {L"最近关闭…",L"Recently closed…",L"Fichiers récemment fermés …"},
    {L"重置此文件的标签设置",L"Reset this file's tab settings",L"Réinitialiser les paramètres d’onglet de ce fichier"},
    {L"显示标签栏",L"Show tab bar",L"Afficher la barre d’onglets"},{L"单任务栏模式",L"Single-taskbar mode",L"Mode barre des tâches unique"},
    {L"单标签时自动隐藏",L"Auto-hide when only one tab is open",L"Masquer automatiquement s’il n’y a qu’un onglet"},
    {L"双击标签关闭",L"Double-click a tab to close",L"Double-cliquer sur un onglet pour le fermer"},
    {L"标签置于顶部",L"Tabs at top",L"Onglets en haut"},{L"标签置于底部",L"Tabs at bottom",L"Onglets en bas"},
    {L"恢复窗口排列与任务栏",L"Restore window arrangement and taskbar entries",L"Restaurer la disposition des fenêtres et les boutons de la barre des tâches"},
    {L"默认标签宽度…",L"Default tab width…",L"Largeur d’onglet par défaut …"},
    {L"清除本应用已记住的文件设置",L"Clear remembered file settings for this application",L"Effacer les paramètres de fichiers mémorisés pour cette application"},
    {L"加载诊断…",L"Loading diagnostics…",L"Chargement des diagnostics …"},{L"导出脱敏诊断…",L"Export sanitized diagnostics…",L"Exporter les diagnostics nettoyés …"},
    {L"恢复标签栏与窗口",L"Recover tabs and windows",L"Récupérer les onglets et les fenêtres"},
    {L"打开文档…",L"Open document…",L"Ouvrir un document …"},{L"打开日志与设置文件夹",L"Open logs and settings folder",L"Ouvrir le dossier des journaux et des paramètres"},
    {L"关于 openOfficeTab",L"About openOfficeTab",L"À propos d’openOfficeTab"},
    {L"融入应用背景（浅灰开口标签）",L"Blend with application (open-edge tabs)",L"Intégré à l’application (onglets intégrés)"},
    {L"独立标签栏（白色圆角面板）",L"Separate tab bar (rounded panel)",L"Barre d’onglets séparée (onglets séparés)"},
    {L"独立标签栏（灰色背景）",L"Separate tab bar (gray background)",L"Barre d’onglets séparée (fond gris)"},
    {L"强调线：顶部",L"Accent line: top",L"Ligne d’accent : en haut"},{L"强调线：底部",L"Accent line: bottom",L"Ligne d’accent : en bas"},
    {L"强调线：无",L"Accent line: none",L"Ligne d’accent : aucune"},{L"标签栏颜色…",L"Tab bar color…",L"Couleur de la barre d’onglets …"},
    {L"恢复默认颜色",L"Restore default color",L"Rétablir la couleur par défaut"},
    {L"跟随 Office / 系统（默认）",L"Follow Office / Windows (default)",L"Suivre Office / Windows (par défaut)"},
    {L"始终浅色",L"Always light",L"Toujours clair"},{L"始终深色",L"Always dark",L"Toujours sombre"},
    {L"仅跟随系统",L"Follow Windows only",L"Suivre Windows uniquement"},{L"明暗主题",L"Theme",L"Thème"},
    {L"每次询问",L"Ask every time",L"Demander à chaque fois"},{L"只关闭当前文档",L"Close the current document",L"Fermer uniquement le document actuel"},
    {L"关闭本组全部文档",L"Close all documents in this group",L"Fermer tous les documents de ce groupe"},
    {L"点击窗口关闭按钮时",L"When clicking the window close button",L"Lors d’un clic sur le bouton de fermeture de la fenêtre"},
    {L"标签外观",L"Tab appearance",L"Apparence des onglets"},
    {L"openOfficeTab 0.3.1-beta.2\n永久免费 · MIT 开源\nWord / Excel / PowerPoint\n\n浏览器圆角标签 · 原生 Office 文档与保存流程\n拖动排序，中键关闭，右键更多操作。\n\n标签锁定仅防止标签栏误关，不替代 Office 文档保护。",L"openOfficeTab 0.3.1-beta.2\nFree and open source · MIT\nWord / Excel / PowerPoint\n\nBrowser-style tabs with Office's native documents and save flow.\nDrag to reorder, middle-click to close, right-click for more.\n\nTab locking prevents accidental tab-bar closes; it is not document protection.",L"openOfficeTab 0.3.1-beta.2\nGratuit et open source · MIT\nWord / Excel / PowerPoint\n\nDes onglets façon navigateur, avec les documents et l’enregistrement natifs d’Office.\nGlissez pour réorganiser, cliquez avec le bouton central pour fermer, clic droit pour plus d’options.\n\nLe verrouillage d’un onglet empêche seulement les fermetures accidentelles depuis la barre d’onglets ; ce n’est pas une protection du document."},
    {L"文档标签",L"Document tabs",L"Onglets de documents"},
    {L"openOfficeTab · + 新建 · ▾ 文档列表 · ⋯ 设置\n拖动排序，中键关闭，右键更多操作",L"openOfficeTab · + New · ▾ Document list · ⋯ Settings\nDrag to reorder, middle-click to close, right-click for more",L"openOfficeTab · + Nouveau · ▾ Liste des documents · ⋯ Paramètres\nGlissez pour réorganiser, clic central pour fermer, clic droit pour plus d’options"},
    {L"openOfficeTab 标签栏",L"openOfficeTab tab bar",L"Barre d’onglets openOfficeTab"},
    {L"关闭文档窗口",L"Close document window",L"Fermer la fenêtre du document"},
    {L"此窗口所在的标签组有 ",L"This tab group contains ",L"Ce groupe d’onglets contient "},{L" 个文档。",L" documents.",L" documents."},
    {L"关闭当前文档，还是关闭本组全部文档？",L"Close this document or the whole group?",L"Fermer ce document ou tout le groupe ?"},
    {L"未保存的更改仍由 Office 询问；取消保存会停止后续关闭。",L"Office will ask to save changes. Cancel stops remaining closes.",L"Office demandera d’enregistrer les modifications. Annuler interrompt les fermetures restantes."},
    {L"记住我的选择（可在标签设置中更改）",L"Remember my choice (change it in Tab settings)",L"Mémoriser mon choix (modifiable dans les paramètres des onglets)"},
    {L"关闭当前",L"Close current",L"Fermer le document"},{L"关闭本组全部",L"Close group",L"Fermer le groupe"},
    {L"新建文档",L"New document",L"Nouveau document"},{L"打开文档",L"Open document",L"Ouvrir un document"},
    {L"标签与窗口",L"Tabs and windows",L"Onglets et fenêtres"},{L"显示 / 隐藏标签栏",L"Show / hide tab bar",L"Afficher / masquer la barre d’onglets"},
    {L"独立窗口显示",L"Independent window",L"Fenêtre indépendante"},{L"加入 / 移动到标签组",L"Join / move to tab group",L"Rejoindre / déplacer vers un groupe"},
    {L"恢复窗口排列",L"Restore window arrangement",L"Restaurer la disposition des fenêtres"},{L"设置与恢复",L"Settings and recovery",L"Paramètres et récupération"},
    {L"标签设置",L"Tab settings",L"Paramètres des onglets"},{L"刷新标签",L"Refresh tabs",L"Actualiser les onglets"},{L"管理中心",L"Management center",L"Centre de gestion"},
    {L"导出脱敏诊断",L"Export sanitized diagnostics",L"Exporter les diagnostics nettoyés"},
    {L"语言 / Language",L"Language / 语言",L"Langue / Language"},{L"跟随系统（默认）",L"Follow Windows (default)",L"Suivre Windows (par défaut)"}
};
inline const wchar_t* text(int language,const wchar_t* key){
    int mode=resolve(language);
    if(mode==1)return key;
    for(const auto& entry:entries)if(std::wstring_view(entry.zh)==key)return mode==3?entry.fr:entry.en;
    return key;
}
inline std::wstring groupLabel(int language,unsigned id,size_t count){
    return std::wstring(text(language,L"标签组 "))+std::to_wstring(id)+text(language,L"（")+std::to_wstring(count)+text(language,L" 个窗口）");
}
inline std::wstring closeSummary(int language,size_t count){
    return std::wstring(text(language,L"此窗口所在的标签组有 "))+std::to_wstring(count)+text(language,L" 个文档。");
}
struct RibbonLabel {const wchar_t* id;const wchar_t* key;};
inline constexpr RibbonLabel ribbonLabels[]={
    {L"ootDocs",L"文档标签"},{L"ootNew",L"新建文档"},{L"ootNewIndependent",L"新建为独立窗口"},
    {L"ootOpen",L"打开文档"},{L"ootRename",L"重命名文件…"},{L"ootSave",L"保存本组全部标签"},{L"ootRecent",L"最近关闭…"},
    {L"ootWindows",L"标签与窗口"},{L"ootShow",L"显示 / 隐藏标签栏"},{L"ootGroup",L"单任务栏模式"},
    {L"ootDetach",L"独立窗口显示"},{L"ootJoin",L"加入 / 移动到标签组"},{L"ootRestore",L"恢复窗口排列"},
    {L"ootMixed",L"混合 Office 标签组（实验）…"},
    {L"ootOptions",L"设置与恢复"},{L"ootCenter",L"管理中心"},{L"ootWidth",L"标签宽度"},{L"ootSettings",L"标签设置"},
    {L"ootRefresh",L"刷新标签"},{L"ootDiagnose",L"加载诊断"},{L"ootExport",L"导出脱敏诊断"},{L"ootRecover",L"恢复标签栏与窗口"}
};
inline const wchar_t* ribbonLabel(int language,const std::wstring& id){
    for(const auto& entry:ribbonLabels)if(id==entry.id)return text(language,entry.key);
    return L"openOfficeTab";
}
}
