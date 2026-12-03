# openOfficeTab 0.3.0

## 简体中文

- 文档多时自动压缩并换行，默认最多 4 行，可选 2–6 行或单行滚动；三个操作按钮位于末行，仍可拖动单个标签右缘调宽。
- 新增首次设置引导，预览分组方式、外观、位置和关闭习惯；升级保留已有设置。
- Word、Excel、PowerPoint 可手动组成窗口内混合标签组（实验），同步宽度与整组最小化、最大化、还原和移动。分组仅在当前会话有效；不把不同应用的文档对象合并。
- 精简标签栏菜单，完整偏好集中到“标签设置”；功能区和管理中心提供混合组入口。保留功能区命令并使用本地图标。
- 普通及 Strict PPTX 重命名保持文稿打开；其他支持格式仍需关闭重开，可能重置撤销历史。
- 纳入安装阶段提示、脱敏诊断导出、GitHub 反馈入口、自动化退出清理修订，以及 Beta.4 后补的英文“文档列表”提示。
- 统一 EXE/ZIP 包含 x86 和 x64 Office 插件，按实际 Office 位数选择。正式通道与 0.3.0 Beta 均可升级至本版，无需改换通道。

32 位 Office 在 VMware 的 Windows 11 企业版评估版 LTSC 26100（64 位）、Microsoft 365 Apps 16.0.20625.20142（32 位）上测试；64 位 Office 在宿主机 Windows 11 企业版 26300、Microsoft 365 Apps 16.0.20625.20142 上测试。实际最终载荷结果、失败复测与未覆盖范围见[验证记录](https://github.com/xlennart/openOfficeTab/blob/main/docs/validation-v0.3.0.md)。这不代表覆盖所有 Office 版本，也不宣称所有间歇性后台进程或窗口问题已彻底解决。

环境号更正：已发布安装包及签名说明中的宿主 Office 16.0.20527.20196 是旧基线；最终记录为 16.0.20625.20142 x64，发行文件保持原字节。

升级前保存并退出全部 Office 和管理中心。问题请使用 GitHub 故障模板，提供复现步骤、Office 版本与位数；可先审阅导出的脱敏诊断，再自行添加到公开 Issue。程序不自动上传日志。

## English

- Dense tabs compress and wrap automatically: up to four rows by default, configurable from two to six, or single-row scrolling. The three action controls stay on the final row; individual tabs remain resizable by their right edge.
- A setup guide previews grouping, appearance, placement and closing preferences. Upgrades preserve existing settings.
- Manually combine Word, Excel and PowerPoint documents into an in-window mixed Office group (experimental), sharing widths and group minimize/maximize/restore/move behavior. Groups last for the current session; document objects remain owned by their applications.
- Streamlined tab-bar menus put full preferences under **Tab settings**. The Ribbon and management center offer mixed-group entries; existing Ribbon commands retain local icons.
- Renaming regular and Strict PPTX files keeps the presentation open. Other supported formats may close and reopen, resetting undo history.
- Includes installation-stage messages, redacted diagnostic export, GitHub feedback links, automation shutdown/cleanup improvements, and the English document-list tooltip fixed after Beta.4.
- One EXE/ZIP contains x86 and x64 Office add-ins, selected by actual Office bitness. Stable clients and 0.3.0 Beta clients can upgrade without changing channels.

32-bit Office was tested in VMware on Windows 11 Enterprise Evaluation LTSC build 26100 (64-bit), Microsoft 365 Apps 16.0.20625.20142 (32-bit). Host testing uses Windows 11 Enterprise build 26300 and Microsoft 365 Apps 16.0.20625.20142 (64-bit). See the [validation record](https://github.com/xlennart/openOfficeTab/blob/main/docs/validation-v0.3.0.md) for final-payload results, failed/retested runs and coverage limits. This does not cover every Office version or establish that all intermittent background-process or window issues are resolved.

Environment correction: the host Office 16.0.20527.20196 in packaged/signed notes was an older baseline. Final records show 16.0.20625.20142 x64; published files remain unchanged.

Save and exit all Office applications and the center before upgrading. Use the GitHub bug template with reproduction steps and Office version/bitness. Review exported redacted diagnostics before attaching them to a public issue; logs are never uploaded automatically.
