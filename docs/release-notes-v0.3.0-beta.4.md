# openOfficeTab 0.3.0-beta.4

## 简体中文

- 文档较多时自动压缩标签，空间不足后继续换行，默认最多 4 行，可在管理中心和设置引导选择 2–6 行或单行滚动。
- 新建、文档列表和设置按钮位于最后一行末尾；其余行使用完整宽度。到达行数上限后仍可滚动并打开文档列表。
- 多行和紧凑标签仍可拖动单个标签的右边缘调宽，优先保留手动宽度；窄标签悬停显示完整名称，支持中键及右键关闭。
- 设置引导、管理中心与原生宽度弹窗支持换行偏好；单行溢出时，文档列表按钮提示可用滚轮浏览。

- Office 临时停放标签控件时保留已核实的窗格绑定，按真实窗口宽度重新计算行数；仍通过 Office 自有窗格预留空间。

这是预发布版本，不替换 0.2.3 稳定版。升级前请保存并退出 Office 和管理中心。现有混合 Office 标签组仍为实验功能。诊断由用户导出、审阅后自行添加到 GitHub Issue，不自动上传文档或日志。

验证环境与实际覆盖见 [验证记录](validation-v0.3.0-beta.4.md)。

## English

- Crowded tabs compress and wrap into additional rows. The default limit is four rows; choose two to six rows or single-row scrolling in the management center and setup guide.
- New, document list and settings controls follow the final row. Other rows use the full width. Scrolling and the document list remain available beyond the configured limit.
- Compact and wrapped tabs retain individual right-edge resizing, with manual widths prioritized. Hover for the full name; middle-click and context-menu closing remain available.
- Wrapping preferences are available in the guide, center and native width dialog. The document-list tooltip explains mouse-wheel scrolling when a single row overflows.

- Retain verified pane bindings while Office temporarily parks tab controls, and calculate row counts from the real window width. Space remains reserved through Office's own task pane.

This prerelease does not replace stable 0.2.3. Save and close Office and the management center before upgrading. Mixed Office groups remain experimental. Diagnostics are exported, reviewed and attached to GitHub Issues by the user; documents and logs are not uploaded automatically.

See the [validation record](validation-v0.3.0-beta.4.md) for environments and coverage.
