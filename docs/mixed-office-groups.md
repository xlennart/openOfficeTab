# 混合 Office 标签组 / Mixed Office groups

[简体中文](#简体中文) · [English](#english)

## 简体中文

混合 Office 标签组从 0.3.3 起作为正式功能。Word、Excel、PowerPoint 的原生编辑窗口可以加入同一临时标签组。标签栏继续使用各宿主窗口内的现有控件，切换后显示目标 Office 的功能区和文档。

### 创建并使用

在管理中心 **外观与交互 → 布局与行为** 中开启 **自动加入混合 Office 标签组**，或在设置引导中选择 **跨应用混合组** 并应用。两个不同的 Office 应用打开普通文档后，会自动建立一个混合组。之后打开的文档会自动加入，原有手动组保留。手动退出的文档在本次打开期间留在组外，仍可手动加回。关闭开关后停止自动加入，已形成的组继续保留到退出或关闭文档。

1. 安装 openOfficeTab 后，打开你想加入同一组的 Word、Excel 或 PowerPoint 文档。
2. 在 **openOfficeTab 功能区 → 标签与窗口 → 混合 Office 标签组…**，或标签栏“…”菜单中选择同名命令，再选择另一个文档。第三个文档可以继续加入；选择已有组中的文档会合并整个源组。管理中心 **概览 → 混合 Office 标签组** 也可选择已打开的应用并打开分组选择器。也可将标签拖到另一个 Office 的窗口内标签栏。
3. 点击带应用图标的标签，检查对应应用的功能区、文档内容和实际键盘输入。图标取自本机已安装的 Office，放在统一底色和尺寸内；提取失败时使用居中字母。可以拖动标签调整组内顺序，调整某个标签宽度后检查另两端同步。
4. 关闭单个标签时，保存提示由文档所属的 Office 处理；检查取消关闭是否保留内容。混合组的窗口关闭按钮只关闭当前文档，不沿用旧的“关闭本组”记忆。
5. 在标签右键菜单选择“退出混合标签组”，或通过“恢复窗口排列与任务栏”退出并恢复。同组仅剩一个成员时自动解组。手动调整过且已不匹配插件最后应用位置的窗口不会被强行移回旧位置。
6. 点击当前窗口的最小化按钮，应整组最小化；从任务栏恢复后仍仅呈现当前文档。再检查最大化、还原、移动和关闭当前文档，确认其余成员仍可切换且未丢失。

### 命令位置

| 位置 | 命令 |
| --- | --- |
| 标签栏“…” | 管理中心、混合组、最近关闭、标签设置子菜单、恢复标签栏与窗口。显示、外观、语言及关闭习惯集中在“标签设置”，保留原有功能。 |
| Office 的 openOfficeTab 功能区 | 新建、打开、重命名文件、保存、普通组与混合组、独立窗口、诊断及恢复。 |
| 管理中心 | 应用启停、混合组入口、完整外观与交互设置、维护诊断、语言及更新。 |
| 标签右键 | 对该文档执行切换、保存、关闭、重命名或退出混合组；混合组的远端标签需先切换到所属应用后重命名。 |

### 当前边界

- 使用同一次 Windows 登录、相同权限级别的三种 Office 普通编辑窗口；各端均需加载 openOfficeTab。同组只呈现当前成员的窗口和任务栏入口；后台成员保留 Office 的可见属性，通过可恢复的合成遮蔽隐藏。
- 混合组仅在当前运行期间存在，不保存工作区、文件路径或组配置。各应用仍负责自己的文档、COM 对象和保存流程。
- 暂不支持混合组批量保存或批量关闭、跨应用重命名、跨应用公式引用、受保护视图及幻灯片放映窗口。
- Excel 正在编辑公式或 Office 正在显示模态提示时，暂停混合切换和布局协调。后台窗口在空闲轮询时跟随前台成员位置；连续拖动、跨显示器和 DPI 变化的观感仍需实机验收。
- 单架构编译、隔离通信测试和命令驱动的加入/切换均不能代替双架构 Office 与人工拖动验收。

### 实现约束

现有 Automation 接口保留 DISPID 1–49；50 为 `ShowOfficeGroups()`，51 为 `RenameCurrent()`。其中 48 为 `JoinOfficeGroup(viewId, targetHwnd)`，49 为 `LeaveOfficeGroup(viewId)`。`GetState().mixedTabs` 提供当前混合组的显示顺序与宿主类型。远端标签编号保留在有符号 32 位整数范围内。v4 共享账本使用独立命名空间，并跟踪当前自动组、成员的加入和退出状态。更新前请退出全部 Office。

使用本项目自有的 Windows 登录及完整性级别隔离共享内存与零等待互斥，不传递 COM 指针、凭据或文档路径。共享数据包含有界标题、成员身份和单个待处理命令，仅授权本次登录与 SYSTEM 访问。成员身份绑定进程启动、会话随机身份、文档视图及窗口寿命标记。

各宿主 STA 消费自己的命令并只调整自己的窗口。真正的前台成员提供组的位置；旧的同应用布局协调不再管理混合成员。通信争用稍后重试；协议错误、事务中断或成员消失时退出混合协调，保留原生窗口和恢复入口。关闭请求异步执行，不将入队成功报告为关闭完成。合并已有组时迁移整个源组；单标签宽度进入共享账本。选中端失去心跳时恢复其他成员的呈现与任务栏入口。

外部分析报告只作为机制参考；没有引入 Groupy 二进制、专有源码、全局注入、未公开 DWM 接口或跨进程窗口重挂。报告中的静态推断与未完成交互验证不构成本项目验证证据。

## English

Mixed Office groups are a stable feature as of 0.3.3. Native Word, Excel and PowerPoint editing windows can share a temporary tab group. Tabs remain inside each Office window using the existing control; selecting a tab brings up the target application's real Ribbon and document.

### Create and use a group

Enable **Automatically join mixed Office group** under **Appearance → Layout & behavior** in the management center, or select **Mixed Office group** in the setup guide and apply it. Opening standard documents in two different Office apps creates the group. Further documents can then join it automatically. Existing manual groups stay intact. A document you remove stays outside until reopened or added back manually. Turning off the setting stops new automatic joins and keeps existing groups for the current session.

1. Install openOfficeTab and open the Word, Excel, or PowerPoint documents you want to group.
2. Choose **openOfficeTab Ribbon → Tabs and windows → Mixed Office group…**, or the same command in the tab bar's **…** menu, then select another document. Add the third document the same way; merging existing groups retains all source members. In the management center, **Overview → Mixed Office group**, select an already-open application and open the document chooser. Dropping a tab onto another Office window's internal tab bar also joins them.
3. Select the application-icon tabs. Check the actual Ribbon, document content and keyboard input. Icons come from the locally installed Office executable, in equal-size badges with centered letter fallback. Drag tabs to reorder; resize one tab and check the width in the other two hosts.
4. Close one tab and check the owning Office application's save/cancel behavior. The window close button closes only the current mixed-group document; existing close-group preferences do not expand across applications.
5. Choose **Leave mixed group** from a tab's context menu, or **Restore window layout and taskbar** to detach and restore. A group dissolves when only one member remains. Restoration respects subsequent manual placement changes.
6. Minimize the current window: the entire group should minimize. Restoring from the taskbar should present only the current document. Also check maximize, restore, move and closing the current document; surviving members should remain available.

### Command locations

| Location | Commands |
| --- | --- |
| Tab bar **…** | Management center, mixed groups, recently closed, Tab settings submenu, and recovery. Display, appearance, language and close preferences remain in Tab settings. |
| Office openOfficeTab Ribbon | New, open, rename, save, same-app and mixed groups, independent windows, diagnostics and recovery. |
| Management center | Enable/disable hosts, mixed-group entry, full appearance/interaction settings, diagnostics, language and updates. |
| Tab context menu | Actions on that document: activate, save, close, rename or leave a mixed group. Switch a remote mixed tab to its owning application before renaming it. |

### Current limits

- Normal editing windows in the same Windows logon and at the same integrity level; all participating applications must load openOfficeTab. The group presents the selected window and taskbar entry; background members retain Office visibility and use reversible compositor concealment.
- Groups are temporary. No workspace, paths or group configuration are persisted. Documents and COM objects remain owned by their original applications.
- No mixed-group bulk save/close, cross-application rename, formula references, Protected View or slide-show support. Newly created documents can be added manually.
- Formula editing and Office modal prompts suspend mixed switching and layout. Idle polling aligns background windows with the foreground member. Continuous dragging, monitor changes and DPI behavior require desktop acceptance.
- Builds, isolated IPC tests and command-driven joins/switches do not establish dual-architecture Office or human drag acceptance.

### Implementation constraints

Automation DISPIDs 1–49 are retained; 50 is `ShowOfficeGroups()` and 51 is `RenameCurrent()`. DISPID 48 is `JoinOfficeGroup(viewId, targetHwnd)` and 49 is `LeaveOfficeGroup(viewId)`. `GetState().mixedTabs` exposes the current mixed group's display order and host types. Remote tab identifiers stay within the signed 32-bit argument contract. The v4 ledger has a separate namespace and tracks the automatic group, join eligibility, and opt-outs. Exit all Office applications before updating.

A logon- and integrity-scoped shared-memory ledger uses a zero-wait mutex. It carries bounded titles, lifetime-bound member identities and one pending command per member, with access limited to the logon SID and SYSTEM. It carries no credentials, document paths or COM pointers. Identities include process start, randomized session ownership, view identity and a native window lifetime marker.

Each owning STA executes its own commands and adjusts only its own windows. The actual foreground member supplies the group slot; the original same-application coordinator excludes mixed members. Contention retries later. Invalid protocols, abandoned transactions and vanished members disable mixed coordination while preserving native windows and recovery. Enqueuing a close request is not reported as completed closure. Merges retain the entire source group, per-tab widths use the shared ledger, and a stale selected endpoint reveals surviving members and restores their taskbar entries.

The external analysis informed architectural choices only. No proprietary Groupy code, binaries, global injection, undocumented DWM APIs or cross-process reparenting were imported. Its static inferences and incomplete interaction tests are not evidence for this implementation.
