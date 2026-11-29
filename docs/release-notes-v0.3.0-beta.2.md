# openOfficeTab 0.3.0-beta.2

## 简体中文

- 新装完成后可打开设置引导，从管理中心「概览」也可再次进入。引导预览独立窗口、按应用分组和实验混合组，可调整标签位置、外观和关闭习惯。混合组成员仍由你手动选择。
- 管理中心和安装失败页面的「到 GitHub 反馈」打开仓库的 Issue 模板。可先把脱敏诊断导出到本机，检查后自行决定是否添加到反馈。
- 移除了可能触发功能区启动错误的分组图标引用，保留对应命令（#9）。安装器报告失败环节，可选的快捷方式及后台更新设置失败时提供警告（#10）。
- 统一安装包包含 x86、x64 Office 载荷，按 Office 位数选择。Beta 通道用户可升级，正式通道仍使用正式版。
- 验证环境为宿主 Windows 11 的 Office 16.0.20527.20196 x64，以及 VMware 中 Windows 11 LTSC build 26100 的 x86 Office。其他 Office 构建和显示环境仍需用户反馈。#10 请安装后复测，必要时导出脱敏诊断并附到原 Issue。

## English

- Open the setup guide after a fresh installation or from **Overview** in the management center. Preview separate windows, same-app groups, and experimental mixed groups. Choose tab position, appearance, and closing behavior. Select mixed group members in Office.
- **Give feedback on GitHub** opens the repository’s Issue templates from the management center and the setup failure page. Export redacted diagnostics to a local file and review it before choosing whether to attach it.
- Removed an incompatible icon reference from grouping commands to address a ribbon startup error (#9). Setup identifies the failed stage and warns when optional shortcuts or background update configuration fail (#10).
- The unified package includes x86 and x64 Office payloads and selects the Office architecture. Beta-channel users can upgrade. The stable channel continues to offer the stable release.
- Validation uses host Windows 11 with Office 16.0.20527.20196 x64 and x86 Office in VMware on Windows 11 LTSC build 26100. Other Office builds and displays need user feedback. For #10, retest setup and attach exported redacted diagnostics to the original Issue if needed.
