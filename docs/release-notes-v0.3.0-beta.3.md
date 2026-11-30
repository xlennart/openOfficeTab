# openOfficeTab 0.3.0-beta.3

## 简体中文

- 修订 issue #9 报告的功能区图标兼容问题：替换无效 `ResetToDefault` 引用，补回单任务栏、混合组和恢复排列按钮的图标。四个按钮使用插件本地图片，功能、顺序与原有命令接口保持不变。
- 检查三款 Office 的功能区 XML、19 个按钮及命令、标签和图片回调，增加图片 COM 类型与位图资源回归。
- 保留 Beta.2 的设置引导、GitHub 反馈模板入口，以及窗口内混合 Word、Excel、PowerPoint 标签组。混合组仍为实验功能，需手动选择成员，仅在本次会话生效。
- 改善开发验证中的 Office 自动化退出与失败清理；这不代表所有用户环境的后台残留均已定位或解决。

这是预发布版。正式版仍为 **0.2.3**，正式通道不会自动升级至 Beta；已有 Beta 用户可通过“关于与更新 → 更新通道 → Beta 版”检查更新。

32 位 Office 在 VMware 的 Windows 11 LTSC 环境中验证，64 位 Office 在宿主机验证。实际 Office 版本、双架构载荷、测试结果及覆盖边界见[本版验证记录](https://github.com/xlennart/openOfficeTab/blob/main/docs/validation-v0.3.0-beta.3.md)。实机通过不等于所有 Office 构建兼容；issue #9 保持打开，等待报告者复测。

升级前保存文档并完全退出 Word、Excel、PowerPoint 和管理中心。若仍有问题，请通过 GitHub 故障模板提交复现步骤、Office 版本与位数及脱敏诊断；附件由你审阅后自行公开，应用不会自动上传日志。

## English

- Address the Ribbon icon compatibility issue reported in #9: replace the invalid `ResetToDefault` reference and restore icons for single-taskbar mode, mixed grouping and window-layout restoration. These four commands use local pictures supplied by the add-in. Actions, order and existing command interfaces remain unchanged.
- Check the Ribbon XML, 19 buttons and command, label and picture callbacks across all three Office hosts; add COM picture-type and bitmap-resource regression checks.
- Retain Beta.2's setup guide, GitHub feedback-template entry and in-window mixed Word/Excel/PowerPoint tab groups. Mixed grouping remains experimental, requires selecting members and lasts for the current session.
- Improve Office automation shutdown and failure cleanup in the development tests. This does not establish that every background-process report is diagnosed or resolved.

This is a prerelease. Stable remains **0.2.3** and stable-channel clients are not upgraded to Beta. Existing Beta users can check through **About and updates → Update channel → Beta**.

32-bit Office is tested in VMware on Windows 11 LTSC; 64-bit Office is tested on the host. See the [version validation record](https://github.com/xlennart/openOfficeTab/blob/main/docs/validation-v0.3.0-beta.3.md) for actual Office builds, payloads, results and limits. Runtime checks do not certify every Office build. Issue #9 remains open for reporter retesting.

Save documents and fully exit Word, Excel, PowerPoint and the management center before upgrading. If problems remain, use the GitHub bug template with reproduction steps, Office version/bitness and redacted diagnostics. Review attachments before publishing them yourself; the app never uploads logs automatically.
