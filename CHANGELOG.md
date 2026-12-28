# 更新记录

## 0.4.0

### 可折叠标签组 / Collapsible tab groups

- **拖动成组。** 把标签拖到另一张标签中央，停留到出现提示后松手。拖到边缘仍可调整位置。 / **Drag to group.** Pause over the middle of another tab and release when prompted. Drop at the edge to reorder.
- **一键折叠，组内整理。** 点击组名折叠或展开，可在标签栏内重命名、改色、移动整个组，或在组中新建文档。四个停靠方向均支持。 / **Collapse and organize.** Click the group name to collapse or expand it. Rename in place, choose a color, move the group, or create a document inside it. All four tab bar positions are supported.
- **混合分组与重开。** 在混合 Office 标签栏中，同一个视觉组可包含 Word、Excel 和 PowerPoint 文档。保存过的文档重新打开时会恢复分组，也可固定到功能区，或选择启动 Office 时打开。 / **Mix and reopen.** One visual group can contain Word, Excel and PowerPoint documents in a mixed Office tab bar. Saved files return to their groups when reopened. Pin groups to the ribbon or open them when Office starts.
- **集中组内文件。** 同一 Office 应用的组可将已保存的文档集中到一个文件夹。默认复制并保留原件，也可确认后移动。 / **Collect group files.** Copy saved documents from a group in one Office app to one folder, keeping the originals by default. Moving requires confirmation.

### 其他改进 / Other improvements

- 重整管理中心的设置布局，在概览集中导入和导出，并将四个停靠方向归入「标签位置」。 / Reorganized the management center, moved settings import and export to Overview, and grouped the four docking directions under **Tab position**.
- [版本说明 / Release notes](docs/release-notes-v0.4.0.md) · [验证记录 / Validation](docs/validation-v0.4.0.md)

## 0.3.3

- 文档列表支持按文件名搜索和键盘切换，可在管理中心配置打开搜索的快捷键。 / Search tabs by file name, switch with the keyboard, and assign a search shortcut in the management center.
- 增高侧栏标签，并加宽收起侧栏的边缘触发区。 / Taller sidebar tabs and a wider edge reveal area for collapsed sidebars.
- 统一文档下拉、标签右键和更多菜单的圆角、阴影与图标，并调整子菜单箭头对齐。 / Consistent rounded panels, shadows, and icons for tab menus, with aligned submenu arrows.
- 混合 Office 标签组转为正式功能，可手动组合，也可设置打开文档时自动加入。 / Mixed Office groups are now a stable feature. Add documents manually or configure them to join automatically when opened.
- [版本说明 / Release notes](docs/release-notes-v0.3.3.md)

## 0.3.2

- 新增左右侧栏、拖动调宽、边缘唤出和收起快捷键。 / Added left and right tab bars, drag resizing, optional edge reveal, and a collapse shortcut.
- 管理中心集中管理标签设置并支持 JSON 导入和导出。 / Centralized tab settings and added JSON import and export.
- 改善 Word 标签栏取色、功能区阴影和边线。 / Improved Word workspace color matching, ribbon shadow placement, and the tab separator.
- [发布说明 / Release notes](docs/release-notes-v0.3.2.md)

## 0.3.2-beta.1

- 调整三款 Office 的活动标签强调线，并提供默认关闭的悬停效果。 / Updated the active-tab underline in all three Office apps and added optional hover emphasis.
- Word 的默认融合标签栏在可可靠取色时匹配工作区底色。 / The default blended tab bar in Word matches the workspace background when it can be sampled reliably.
- [发布说明 / Release notes](docs/release-notes-v0.3.2-beta.1.md)

## 0.3.1

- 界面支持十种语言，插件、安装器、管理中心和更新窗口共享语言设置。 / Ten interface languages share one preference across the add-in, installer, management center and updater.
- 自定义标签组合键、两套独立标签栏配色、管理中心主题和加粗活动标签进入正式版。 / Custom tab shortcuts, two separate-panel palettes, management center theme and bold active tabs are now stable.

## 0.3.1-beta.2

- 独立标签栏新增灰栏白签配色，并同步两处预览。 / Added a gray bar with a white active tab in separate-panel mode and updated both previews. [#13](https://github.com/xlennart/openOfficeTab/issues/13)
- 三项标签操作支持直接录入组合键，兼容原有键位。 / The three tab actions now accept custom key combinations and keep existing assignments. [#14](https://github.com/xlennart/openOfficeTab/issues/14)
- 改进法语界面文案。 / Refined French UI copy. [PR #18](https://github.com/xlennart/openOfficeTab/pull/18)
- [发布说明 / Release notes](docs/release-notes-v0.3.1-beta.2.md)

## 0.3.1-beta.1

- 新增法语、可配置标签快捷键、当前标签标题加粗与管理中心主题联动，修正独立面板预览配色。
- Adds French, configurable tab shortcuts, active-tab title weight, management-center theme synchronization, and matching separate-panel preview colors.
- [发布说明 / Release notes](docs/release-notes-v0.3.1-beta.1.md)

## 0.3.0 · 2026-12-03

- 发布 0.3.0 正式版，纳入 Beta 系列的窗口内混合组（实验）、设置引导、精简菜单、功能区本地图标及多行密集标签。
- 默认最多四行，可选2–6行或单行滚动，保留单标签手动宽度；修复 Beta.4 英文文档列表短提示。
- Stable 0.3.0 includes the Beta-series in-window mixed groups (experimental), setup guide, streamlined menus, local Ribbon icons and dense multirow tabs.
- Four rows by default, configurable from two to six or single-row scrolling, with manual per-tab widths retained. Includes the English document-list tooltip fixed after Beta.4.
- [发布说明 / Release notes](docs/release-notes-v0.3.0.md) · [验证 / Validation](docs/validation-v0.3.0.md)

## 0.3.0-beta.4 · 2026-12-01

- 兼容 Excel 重建窗格容器，重新请求多行高度。 / Handle rebuilt Excel pane containers and reapply multi-row height.
- 密集标签自动压缩与多行换行，默认最多 4 行，可选 2–6 行或单行滚动。
- 按钮移至末行，其余行用满宽度；保留单标签手动调宽优先级。
- 管理中心、设置引导和原生宽度窗口提供换行选择，单行溢出增加滚轮提示。
- Dense compression and automatic wrapping, with a default four-row limit, configurable from two to six or single-row scrolling.
- Final-row action controls, full-width upper rows, and prioritized per-tab manual resizing.
- Wrapping preferences in the center, setup guide and native width dialog; mouse-wheel hint for single-row overflow.


## 0.3.0-beta.3 · 2026-11-30

- 修订功能区无效图标引用，为单任务栏、混合组、恢复排列及恢复按钮提供本地图片，补回图标并保留原命令。
- Replace the incompatible Ribbon reference with local pictures for grouping and recovery commands, restoring icons while preserving actions.
- 增加功能区 XML、稳定命令编号及图片回调回归；改善开发自动化的退出和失败清理，不将其泛化为所有后台残留问题已解决。
- Add Ribbon XML, stable-command and picture-callback checks, and improve development automation shutdown/cleanup without claiming every background-process cause is resolved.
- 验证环境、覆盖边界及发行身份见[本版记录](docs/validation-v0.3.0-beta.3.md)。默认正式版仍为 0.2.3。
- See the [validation record](docs/validation-v0.3.0-beta.3.md) for environments, limits and release identity. Stable remains 0.2.3.

## 0.3.0-beta.2 · 2026-11-29

- 新装及管理中心提供设置引导。可以预览窗口分组、标签栏位置、外观和关闭习惯。
- A setup guide previews window grouping, tab placement, appearance and closing behavior.
- 移除引发部分 Office 功能区错误的图标引用。安装失败显示环节，提供脱敏诊断导出和 GitHub 反馈入口。
- Remove the incompatible ribbon icon reference. Setup failures identify the stage and offer redacted diagnostic export and a GitHub feedback link.

## 0.3.0-beta.1 · 2026-11-17

- 实验性窗口内混合 Word、Excel、PowerPoint 标签组，整组合并、共享单标签宽度及可恢复的单窗口/任务栏呈现。
- Experimental in-window mixed Word/Excel/PowerPoint groups, whole-group merges, shared tab widths and recoverable single-window/taskbar presentation.
- 整组最小化、还原、最大化及移动；关闭当前文档保留剩余组。混合组入口加入功能区和管理中心。
- Group minimize/restore/maximize/move, surviving membership after current-document close, and grouping entries in the Ribbon and management center.
- 本机 Office 应用图标统一对齐与底座，菜单线条抗锯齿，“…”集中常用入口并保留完整设置子菜单。
- Aligned local Office icons with consistent badges, antialiased menu strokes, and a compact menu retaining a full preferences submenu.
- 合入 @lmdbot 的 PR #6，普通/Strict PPTX 安全改名保持文稿打开；其他格式保留原有安全流程。
- Merge @lmdbot's PR #6: safe regular/Strict PPTX rename while keeping presentations open; other formats retain their existing safe flow.
- Beta 独立签名清单与双架构交付，不更改正式 latest，OSS 始终最后兜底。验证范围见 [本版记录](docs/validation-v0.3.0-beta.1.md)。
- Separate signed Beta feed and dual-architecture delivery; stable latest is unchanged and OSS remains last. See [version validation](docs/validation-v0.3.0-beta.1.md).

## 0.2.3 · 2026-11-12

- 统一明暗主题原生菜单、级联、宽度/颜色/关闭对话框及窗口按钮。
- Polish themed native menus, cascades, width/color/close dialogs and window controls.
- 新增本机文件重命名；保存后以不覆盖目标的方式改名并重开，明确撤销历史重置，遮罩不全局置顶。
- Add local-file renaming with save/close/reopen, no destination overwrite, an undo-reset warning and a non-topmost transition cover.
- 纳入 Beta 的焦点保护与内置点击/激活/模块指纹诊断，不宣称间歇故障彻底解决。
- Include Beta focus protection and built-in input/activation/module diagnostics without claiming all intermittent faults resolved.
- 管理中心加入爱发电按钮；OSS 最后兜底保留验签与哈希，发布凭据不入源码。
- Add the management-center Afdian button and final OSS fallback with signature/hash verification and external upload credentials.
- 调整贡献验证规范，记录作者亲自执行的检查，并允许维护者补充实机覆盖。
- Require personally executed author checks while allowing maintainer runtime validation.
- 已获项目所有者试用确认并授权正式发行，实际测试覆盖及限制见本版验证记录。
- The project owner tested the candidate and authorized stable publication; see the version validation record for actual coverage and limits.

## 0.2.3-beta.3 · 2026-11-04

- 将文档窗口点击命中、激活请求及默认处理前后状态取证集成到插件，沿用管理中心诊断导出，不需单独运行采集器。
- Integrate mouse-hit and activation-request observation plus before/after window state into the add-in's existing diagnostic export.
- 增加实际加载模块文件的 SHA-256、可读状态及进程身份；保持数值事件白名单、线程范围及有界缓冲，不记录文档内容或键盘输入。
- Add loaded-module file hashes, readability and process identity while preserving numeric event filtering, thread scope and bounded buffers; no document content or keyboard input is recorded.
- 本版用于继续定位 issue #5，尚未确认唯一根因或彻底修复；正式版保持 0.2.2。
- This diagnostic candidate continues issue #5 investigation; a unique cause or complete fix is not established. Stable remains 0.2.2.

## 0.2.3-beta.2 · 2026-10-31

- 修复后台标签窗格的 OLE UI 激活可能抢走活动文档焦点；拖动和 Excel 编辑期间不接受该焦点转移。
- Prevent background-pane OLE UI activation from taking document focus; suppress this focus transfer during native moves and Excel editing.
- 增加能在原代码上复现的焦点回归测试，并整理可复用的 32 位虚拟机串行测试流程。
- Add a regression that reproduces the original focus defect and a reusable serial x86 VM validation workflow.
- 仍为候选修复，issue #5 保持打开，需现场反馈验证；正式版仍为 0.2.2。
- This remains a candidate fix awaiting reporter validation; issue #5 stays open and stable remains 0.2.2.

## 0.2.3-beta.1 · 2026-10-30

- 增强操作链、窗口调用、布局任务与限频绘制/状态日志，保持脱敏与有界缓冲。
- Adds correlated window/layout traces and rate-limited paint/state samples, preserving redaction and bounded buffers.
- 正式版/Beta 更新通道持久化，支持 Beta 序号及同版本转正式版，切换不降级；正式 latest 保持 0.2.2。
- Adds persisted Stable/Beta channels and prerelease ordering; the matching stable version supersedes Beta. Channel changes never downgrade; stable latest remains 0.2.2.
- 诊断增强候选版本，issue #5 待现场反馈验证，不宣称彻底修复。
- Diagnostic candidate awaiting reporter verification; issue #5 is not confirmed fully resolved.

## 0.2.2 · 2026-10-30

- 统一 Windows x64 安装器同时携带 x86、x64 DLL，按实际 Office 程序位数选择；补齐安装、修复、诊断及 COM 注册视图处理。
- Unified Windows x64 setup includes both native payloads and selects by Office executable architecture. Installation, repair and diagnostics use the matching COM registry view.
- 增加双架构离线回归、DLL 导出及调用校验、包内两套载荷哈希检查；保留共享设置、停用宿主及签名更新协议。
- Add dual-architecture regression, DLL export/ABI and embedded-payload integrity checks while preserving settings, disabled hosts and signed updates.
- 新增独立更新窗口、版本与更新说明、确认后下载及 Office 退出后安装；修复确定/关闭按钮和自动、手动检查冲突。显示名统一为 openOfficeTab，并防止后台分组布局覆盖前台标签选择。
- Add a separate update window with version/release notes, confirmed downloads and installation after Office exits. Fix confirm/close actions and concurrent checks, standardize the display name as openOfficeTab, and prevent background layout from overriding a foreground selection.
- 修复跨位数进程模块检测和管理中心窗口标题竞态；卸载前等待自有后台服务结束。/ Fix cross-architecture module inspection and window-title ordering; wait for owned background service workers before uninstalling.
- 32 位 Office 在 VMware Windows 11 LTSC 26100 x64 / Microsoft 365 Apps 16.0.20527.20112 x86 中测试；问题请按模板附复现、Office 版本位数及脱敏日志。/ 32-bit Office tested in that VMware environment; report issues using the template with reproduction steps, Office version/architecture and redacted logs.

## 0.2.1 · 2026-10-29

- 安装器与管理中心补齐中英文：静态界面、动态状态、更新与错误提示、可访问名称和示例内容均使用同一词表；与原生插件共享持久化语言偏好，默认跟随 Windows 显示语言。
- Complete English and Chinese localization across setup and the management center, including runtime status, update/error messages, accessible names and sample content. Share the native add-in's saved language preference and follow the Windows display language by default.
- 同步修正英文使用说明的控件名称。原 0.2.0 附件保持原样。
- Correct English documentation labels. Published 0.2.0 assets remain unchanged.
- 调整语言入口位置，处理英文长文案换行和小窗口布局，保持窗口按钮与底部主要操作可见。
- Move the language control into the sidebar or setup content; wrap long labels and keep window controls and primary footer actions visible in smaller windows.

## 0.2.0 · 2026-10-28

- 新增桌面管理中心，整合安装、外观、诊断、修复与更新；功能区入口直接打开管理页。恢复原字号与紧凑窗口，统一功能区图标和主次布局。
- 更新检查自动探测并选择可用线路，验证签名与安装包哈希；下载失败可换线，安装保留设置且等待 Office 退出。
- 修复从 PowerShell 7 启动时继承错误模块路径导致静默安装失败的问题。
- 增加默认开启、有容量和保留期限制的结构化运行日志，关联 Office 事件、操作请求、窗口拖动、标签选择和错误码；管理中心可一键导出脱敏时间线作为 issue 附件，不采集正文、路径、账号或网络令牌。

- 修正标签选择过早跟随 Office 活动对象、但原生文档窗口尚未完成切换时的显示与激活路径（#4）；每个标签栏按其所属文档窗口绘制选择状态。
- 同尺寸窗口的显式切换与还原也核对激活状态；Word 保留延迟初始化功能区的规则，原生激活回调只排队刷新。
- 活动窗口查询失败时保留原快照；选择状态更新统一触发重绘，避免窗口协调先更新缓存后遗漏绘制。
- 新增活动对象、原生窗口和绘制选择相互不一致的离线回归，以及读取真实 Word 可见编辑区文本的运行回归。验证范围及未覆盖项见 `docs/validation.md`。

## 0.1.9 · 2026-10-23

- 修复 Excel 输入公式时，点击标签切换到其他工作簿无法正确选取单元格引用的问题（#2）。
- 进入 / 编辑 / 引用选取状态使用原生窗口激活，避免普通 COM 激活和额外焦点协调打断公式输入；标签点击不夺取鼠标捕获。
- 编辑期间延后完整枚举、窗格初始化和同组窗口布局协调，提交或取消后恢复；无法确认 Excel 就绪时保留已有标签。
- 增加真实输入回归，核对两个外部工作簿引用、计算结果、取消后原值、普通切换及后续新建时的实际功能区内容。

## 0.1.8 · 2026-10-19

- 修复标签栏“＋”新建时过早初始化窗格、协调窗口的路径，避免 Word 的功能区及自定义标题栏内容留在隐藏临时容器中。
- 新建请求进入消息队列，等待鼠标消息和忙碌布局结束，保留来源标签组与独立窗口意图。
- Word 激活事件仅安排刷新；在已知窗口的展开功能区内容未归位时延后创建窗格和挂接窗口协调，不强制展开折叠的功能区。
- 新增真实 NetUI 内容检测，覆盖外框可见但内容被停放在隐藏父窗口下的情况。功能修改版本通过 Word 24 轮、Excel / PowerPoint 各 12 轮新建及切换检查。
- 已知验证边界：PowerPoint 测试卸载收尾曾出现一次原因未明的 `ppcore.dll` 访问冲突；未将所有卸载 / 退出路径标为通过，详情见验证记录。

## 0.1.7 · 2026-10-18

- 插件界面支持简体中文和英文；新增“语言 / Language”设置，默认根据 Windows 显示语言自动选择，其他系统语言回退英文。
- 语言选择跨重启保留、跨实例同步；动态刷新功能区标签、菜单和提示，不重建文档窗格，不改动文档标题与路径。
- 安装器、卸载 / 诊断脚本支持中英文；安装包附双语说明。原生 Office 与 Windows 对话框保留各自语言。
- 修正卸载脚本只匹配早期版本目录的问题，使后续 hash 版本目录也可正常注销。
- 新增语言解析、词条完整性、功能区回调、设置合并、安装器语言及文字尺寸回归。

## 0.1.6 · 2026-10-17

- 单任务栏设置跨重启保留、跨实例同步，新配置默认启用；恢复窗口或标签栏不再关闭此设置。
- 主题默认跟随 Office / Windows，保留始终浅色、始终深色和仅跟随系统；调整深色融合栏的边缘和背景。
- 同组窗口协调移动、调整尺寸、最大化、最小化和还原；窗口关闭支持当前 / 本组全部 / 取消及记忆选择，保留 Office 保存提示。
- 修复持续拖动时尺寸未变化仍反复请求刷新的循环；窗口通知合并到空闲处理，拖动结束后同步最终尺寸，避免在宿主布局回调中调整其他窗口。
- 拖动前以临时分层透明遮蔽同组后台窗口；结束、取消、恢复或卸载时还原原有样式和透明度，保留 Office 文档的可见状态。窗口开始改变位置时也接入该流程。
- 保留自定义标题栏发出的最小化意图，避免后台文档激活覆盖；同组协调最小化后不再执行窗口前后重排。
- PowerPoint 标签切换同时激活对应 SDI 窗口，避免窗口尺寸已经一致时遗漏激活；明确选择标签后丢弃同组旧的延迟还原命令。
- PowerPoint 调整后台 SDI 窗口后重新核对活动 DocumentWindow，恢复发起操作的文档，避免仅恢复原生焦点而实际选中另一份文档。

## 0.1.5 · 2026-10-15

- 最近关闭菜单，按应用保留最近 20 个已保存文件；确认关闭才入列，重开已有文档直接切换，提供清空。
- 按文件记住手动标签宽度和独立窗口选择；首次保存 / 另存为继承当前设置，提供单文件和当前应用重置。
- 全局外观、颜色、默认宽度实时同步；按键合并、多进程互斥和原子替换避免覆盖其他实例设置。默认宽度不再清除单文件调整。
- 融合样式对已验证的 Ribbon 底缘补绘背景，保留原生命中与可访问性；未知布局、高对比度、底部停靠和独立面板回退原有显示。
- 增加持久化、多进程写入、取消关闭、隐藏视图和首次保存回归。文件历史留在本机，脱敏诊断不包含路径。

## 0.1.4 · 2026-10-13

- 三款 Office 的同组标签切换自动沿用点击所在窗口的当前尺寸和位置，处理分屏窗口与最大化窗口交替；独立窗口和其他组不跟随。
- 使用当前可见屏幕矩形，而非分屏前的还原矩形；保留原布局恢复，并尊重后续手动调整。
- 标签 OLE 占位不再请求接管 Office 菜单 / 工具栏，防止新建激活时影响功能区。
- 窗格压缩限定到自有窄条，拒绝大型 / 错误宿主的工具栏；修复控件析构时窗口消息引发的重复释放。
- 增加窗口尺寸、点击来源、控件激活和销毁回归检查。
- 融合样式默认底色改为 `#F0F0F0`；增加颜色输入、调色板与恢复默认，选择按用户保存。

## 0.1.3 · 2026-10-11

- 默认使用预览同款浅灰背景融合样式与朝内容区开口的选中标签；保留独立白色面板样式。
- 强调线可选顶部、底部、无；两种整体样式可与三种强调线自由组合，按用户保存。
- 拖动标签右边缘单独调宽（80–360 DIP），与拖动排序、关闭及拖出窗口区分；Esc 或丢失捕获取消调整。
- 外观切换和宽度调整只重绘控件，不重建窗格。
- 增加直接运行生产绘制与输入代码的离屏检查，覆盖六种组合、三宿主强调色、朝上下内容区开口与单标签调宽。

## 0.1.2 · 2026-10-11

- 关闭最后文档后退出应用，保留原生保存与取消流程；不影响其他独立文档及受保护视图。
- 新建独立窗口、多个会话标签组、拖出和跨栏合并、菜单选择目标组；保留原文件、窗口和未保存编辑。
- 保存全部及批量关闭限制在当前标签组内，取消关闭后停止后续处理。
- 标签宽度 80–360 DIP，支持固定、按标题长度和空间不足时压缩。
- 插件内加载诊断、脱敏导出、标签栏恢复；安装器增加离线加载诊断和注册修复。
- PowerPoint 原生关闭交给宿主消息循环完成，避免提前判定和跳过保存提示。
- 增加宽度单元验证和三宿主生命周期回归脚本。

## 0.1.1 · 2026-10-10

首次公开发布。

- Word、Excel、PowerPoint 原生文档标签；按应用显示蓝、绿、橙红强调色。
- 文档切换、拖动排序、新建、保存、右键批量管理与标签锁定。
- 右键将当前窗口移出标签组，并从 Ribbon 加回；保留未保存内容。
- 独立窗口排除保存全部与批量关闭，恢复原有任务栏行为。
- 减少新建期间的重复布局与显示，保留已有标签渲染窗口。
- 修正开发环境隔离造成的桌面安装不可见，校验并复用相同已安装 DLL。
- 提供 x64 EXE 安装器、ZIP 安装包和 SHA-256 校验值。

支持范围与已验证限制见 README 和 `docs/validation.md`。
