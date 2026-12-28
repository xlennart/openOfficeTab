# openOfficeTab 0.4.0

## 简体中文

- 在另一张标签的中央停留，看到提示后松手即可创建或加入视觉标签组。拖到标签边缘可以继续调整顺序。分组支持顶部、底部和左右侧栏，也可在混合 Office 标签栏里将 Word、Excel、PowerPoint 文档放入同一视觉组。
- 点击组名折叠或展开。右键可直接在标签栏内重命名、改色、在组中新建文档或解散分组。重新打开已保存的同一文件时会恢复分组。可将常用组固定到 openOfficeTab 功能区的「固定的标签组」，也可选择「启动 Office 时打开」。
- 同一 Office 应用中的组可使用「将文档置于同一文件夹…」。默认复制并保留原文件。移动需要确认，适用于同一磁盘上的已保存、可写文件。遇到同名文件时停止，已有文件会保留。
- 管理中心的「外观与交互」按标签外观、布局与行为、快捷键分栏。设置导入和导出集中在「概览」。标签栏菜单可通过「标签设置 → 标签位置」选择停靠方向。
- 统一安装器包含 x86 和 x64 插件，并按实际 Office 位数选择载荷。

**实机测试环境**  
64 位 Office 16.0.20625.20142 在 Windows 11 Enterprise 26H2（26300.10251）宿主机上测试。32 位 Office 16.0.20625.20254 在 VMware 内的 Windows 11 Enterprise LTSC Evaluation（26100）上测试。两端均使用真实的 Word、Excel 和 PowerPoint。

如遇问题，请通过故障反馈模板提供复现步骤、Office 版本与位数，并附上通过管理中心「诊断与修复 → 导出诊断与日志」保存的报告。界面问题也可以附短视频。

## English

- Pause over the middle of another tab and release when prompted to create or join a visual group. Drop near a tab edge to reorder. Visual groups work on the top, bottom, and side tab bars. In a mixed Office tab bar, one visual group can include Word, Excel, and PowerPoint documents.
- Click the group name to collapse or expand it. Right-click to rename it in place, change its color, create a document in the group, or ungroup it. Reopening a saved file restores its group. Pin frequently used groups under **Pinned groups** on the openOfficeTab ribbon or enable **Open when Office starts**.
- For a group within one Office app, choose **Collect documents in one folder…**. **Copy files** is the default and keeps the originals. Moving requires confirmation and applies to saved, writable files on the same drive. A name conflict stops the operation and preserves the existing file.
- In the management center, appearance, layout and behavior, and shortcuts have separate tabs. Import and export settings from **Overview**. Choose a docking direction under **Tab settings → Tab position** in the tab bar menu.
- The unified installer includes both x86 and x64 add-ins and selects the payload that matches Office.

**Runtime test environments**  
64-bit Office 16.0.20625.20142 ran on a Windows 11 Enterprise 26H2 host (26300.10251). 32-bit Office 16.0.20625.20254 ran on Windows 11 Enterprise LTSC Evaluation (26100) in VMware. Both environments used the desktop versions of Word, Excel, and PowerPoint.

When reporting a problem, use the bug report template and include the reproduction steps, Office version and bitness, and the report from **Diagnostics & repair → Export diagnostics and logs** in the management center. For interface issues, a short recording can help.
