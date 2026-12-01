# 开发说明

## 构建与打包

环境：Windows、Visual Studio Build Tools（C++ 与 Windows SDK）、PowerShell、Node.js 和 Rust/MSVC。首个发布版本使用 MSVC 14.44 与 Windows SDK 10.0.26100；默认 x64。

```powershell
pwsh -File scripts/build.ps1 -Architecture x64
pwsh -File scripts/package.ps1
```

0.2.0 使用 `scripts/build-desktop.ps1` 构建 Tauri/WebView2 管理中心、本地 .NET Framework 服务并嵌入原生 DLL 与脚本。`package.ps1 -SkipBuild` 复用已验收程序，生成 EXE、ZIP、SHA256SUMS.txt 与 RSA 签名更新元数据；通过 `--verify` 和 `tests/desktop-package-test.ps1` 核对载荷。发布资产位于 `delivery/`，不进入 Git，更新私钥只保存在忽略的本地目录。

安装程序不需要管理员权限。PowerShell 安装脚本通过当前用户 COM 注册与三个 Office 的 Addins 项启用加载；DLL 使用版本与内容校验值命名目录，已有相同 DLL 会校验并复用。由 Codex 打包环境运行时，`desktop-context.ps1` 通过桌面用户的 WMI 进程提供程序执行，避免私有 HKCU/AppData 视图；它校验调用用户身份并等待结果。

## 模块

| 路径 | 职责 |
| :--- | :--- |
| `src/addin.cpp` | COM 类工厂、加载项生命周期、Ribbon、注册、诊断 API |
| `src/session.cpp` | 三宿主适配、事件和增量刷新、窗格生命周期、文档命令、窗口协调 |
| `src/window-coordinator.cpp` | 同组窗口消息观察、延迟协调、临时遮蔽及原生关闭选择 |
| `src/theme.cpp`、`src/theme.h` | Office / Windows 主题解析与调色板 |
| `tests/frame-close-test.cpp` | 关闭选择、记忆和原生关闭分流回归 |
| `src/tabs.cpp`、`src/tabs.h` | ActiveX 占位、原生标签栏绘制与输入 |
| `src/model.h`、`src/com.h` | 状态模型、COM 接口与辅助对象 |
| `src/features.cpp`、`src/layout.h` | 诊断、宽度设置、组移动和纯宽度计算 |
| `scripts/` | 构建、安装、卸载、打包和桌面上下文桥接 |
| `desktop/` | Tauri 管理中心与共享设置、日志、安全更新的 .NET Framework 服务 |
| `installer/Setup.cs` | 保留的旧版 WinForms 引导程序，0.2.0 打包不再使用 |
| `tests/fixtures/` | 清除个人元数据与绝对路径的空白 Office 示例 |
| `tests/appearance-test.cpp` | 无 Office、无可见窗口的生产 GDI 绘制与标签边缘输入回归 |
| `src/window-layout.h`、`tests/window-state-test.cpp` | 实际屏幕矩形、恢复保护、窗格归属及 OLE 界面所有权 / 控件销毁回归 |

每个 Office 编辑窗口拥有自己的 CTP 占位与标签渲染窗口。插件只调整自有控件对应的窗格标题框；文档仍由 Office 管理。新建使用排队后的 `FileNewDefault`；Word 窗口激活事件仅安排延后刷新，在功能区内容尚未归位时延后创建窗格和协调根窗口，周期刷新补齐遗漏事件。所有 Office COM 访问都保持在宿主 STA 内。原因与测试边界见 [新建功能区调查](new-document-ribbon-investigation.md)。

OLE 占位声明 `OLEMISC_NOUIACTIVATE`，不请求替换 Office 的菜单或工具栏；独立原生标签子窗口仍处理键盘输入。窗格压缩验证自身 OLE 祖先、宿主根窗口与窄条高度；不按通用类名隐藏其他 Office 工具栏。窗口消息回调在控件析构前解绑，避免最后一次 Release 后的 DestroyWindow 消息再次释放对象。

接口约定参考微软的 [OnUIActivate 说明](https://learn.microsoft.com/en-us/windows/win32/api/oleidl/nf-oleidl-ioleinplacesite-onuiactivate) 与 [WINDOWPLACEMENT 坐标说明](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-windowplacement)。前者会要求容器让出原有文档界面，后者区分工作区还原坐标与屏幕坐标。

同组标签切换使用点击来源的当前屏幕矩形，区分 WINDOWPLACEMENT 的还原矩形；最大化仍使用原生放置状态。只有目标仍保持插件应用的布局时才恢复原布局，保护后续手动调整。单任务栏设置保持可选，三宿主的标签尺寸跟随不依赖此设置。

## 验证

```powershell
python tests/check-fixtures.py
powershell -NoProfile -File tests/desktop-install-runtime.ps1 -OpenFixtures
powershell -NoProfile -File tests/new-document-runtime.ps1
powershell -NoProfile -File tests/independent-window-runtime.ps1
```

先安装插件，再在普通桌面 PowerShell 环境运行 Office 测试。运行测试期间请不要操作示例窗口。新建与独立窗口脚本要求该实例只有一个指定示例文件，否则停止，以保留其他文档。它们仅关闭自己创建的测试文档；失败时保留需要检查的窗口。测试输出放在 `artifacts/`，可能包含文档标题、窗口句柄及本机路径，不应直接公开上传。

测试脚本只从运行对象表附着已有示例；不会为了找不到文件的情况创建新的 Office 自动化实例。

CI 检查示例文件、编译源码、原生绘制 / 输入 / 窗口状态回归及安装包载荷，不包含 Office UI 或实机测试。[office-events.csv](office-events.csv) 是开发期核对的三宿主事件声明；[manual-test-plan.csv](manual-test-plan.csv) 是更广的人工测试计划，标注“未执行”的项不能视作通过。

Excel 跨工作簿公式引用回归：`powershell -NoProfile -File tests/excel-reference-runtime.ps1`。默认要求 Excel 没有既有进程，创建独立实例及三个唯一目录中的自有空白文件；仅对该进程发送真实输入，前台或命中点属于其他进程时立即停止。`-FixtureDirectory` 仅允许复用 `artifacts/excel-reference-fixtures/` 或本地诊断目录 `artifacts/formula-fixtures/` 下的三个指定测试文件。测试核对引用文本与计算结果，取消时保留原值，再检查普通切换、新建和可见 NetUI 内容；失败保留窗口，`-LeaveOpen` 成功后也保留供人工体验。不得在运行期间操作测试窗口。技术原因见 [公式引用调查](excel-reference-investigation.md)。

0.1.2 增加原生宽度单元测试（CI 也执行），以及三宿主生命周期回归：

```powershell
pwsh -File scripts/test-native.ps1
powershell -NoProfile -File tests/lifecycle-runtime.ps1 -HostName Word
powershell -NoProfile -File tests/lifecycle-runtime.ps1 -HostName Excel
powershell -NoProfile -File tests/lifecycle-runtime.ps1 -HostName PowerPoint
```

生命周期测试要求对应 Office 没有现有进程，再通过文件关联打开指定空白示例，并校验唯一文件、完整路径和已保存状态。测试生成的文字只写入自有临时文档，结束前仅丢弃这些测试编辑；失败保留窗口。不要在运行期间操作窗口。PowerPoint 的原生未保存提示先于 BeforeClose 事件出现，脚本的取消回归临时标记测试文稿为已保存，再恢复未保存状态；真实保存提示的按钮选择仍须人工验证。

PowerPoint 关闭请求在宿主消息循环内执行，关闭事件和后续枚举确认完成后才继续批量处理或退出。`Close` 对 PowerPoint 返回请求是否接受，不能直接作为关闭完成或用户取消的同步判断；用 `GetState` 的视图数及 `diagnostics.closePending` 等待完成。

`GetDiagnostics` 的状态快照和管理中心诊断使用字段白名单，不输出文档标题、路径、内容或账号。新的诊断导出包含结构化操作时间线及仅用于关联的数字窗口/标签编号，不包含旧版原始日志；详见 [诊断日志](diagnostic-logging.md)。`GetState` 是本地开发接口，仍包含标题与窗口布局信息，不能作为公开诊断上传。

0.1.4 的原生测试额外覆盖 OLE 界面所有权、控件销毁、窄条归属、当前矩形跟随与恢复保护。以下实机脚本只使用指定空白示例：

```powershell
powershell -NoProfile -File tests/word-window-runtime.ps1
powershell -NoProfile -File tests/ribbon-runtime.ps1 -HostName Excel
powershell -NoProfile -File tests/ribbon-runtime.ps1 -HostName PowerPoint
```

默认要求对应宿主没有既有进程。`ribbon-runtime.ps1 -UseExistingFixture` 只接受唯一、已保存、路径匹配的项目示例；两类脚本都保留最后两个空白窗口供人工检查，仅关闭自己刚创建且确认空白的中间文档，不退出整个应用。它们用原生窗口接口设置半屏尺寸，不模拟 Windows 边缘吸附或鼠标手感。

## 提交与发布

修改源码后执行相应构建及运行验证；仅文档、安装器或打包变更不必重复所有 Office 流程。发布前检查源码、图片和 ZIP 不含个人路径、账号、日志或未审阅的截图。

经授权发布时手动创建版本标签，将同一提交、版本以及相同字节的 EXE、ZIP、SHA256SUMS 和签名更新清单同步到 GitHub、CNB；发布后匿名下载核对哈希与签名。CI 仅生成构建产物，不自动发布。不得以不同字节覆盖已发布版本。版本号同步维护于源码、安装脚本、安装器、打包默认值和 README。

## 0.1.5 存储与同步

`src/storage.cpp` 提供带命名互斥的读改写、UTF-16 原子替换和文件偏好 / 最近关闭的 schema；`src/settings.cpp` 按加载基线合并变化键；`src/persistence.cpp` 负责确认关闭记录、重开、首次保存继承和延迟写入重试。测试可注入存储目录，不接触用户配置。`documents.ini` 含路径历史，只编码不加密，禁止提交到仓库或附在公共诊断中。

`GetRecentlyClosed` 开发接口返回本机路径，不能用于公开诊断。`GetDiagnostics` 只返回计数和设置写入状态。`ReopenClosed` 索引从 0 开始；菜单捕获路径快照，避免列表并发更新后选错文件。

原生测试新增两个隐藏子进程竞争写入、陈旧设置增量合并、取消关闭 / 隐藏视图排除、重开偏好和首次保存继承。功能区边缘补绘只在验证自有占位和完整 Ribbon 后启用，3 DIP、高对比度关闭，命中穿透，卸载销毁。

0.1.5 实机回归：依次运行 `persistence-runtime.ps1 -HostName Word|Excel|PowerPoint`（每次填一个宿主名），再运行 `first-save-runtime.ps1` 的同名宿主检查，最后运行 `settings-sync-runtime.ps1`。只接受唯一已保存的公开空白示例；保存测试仅写入 `artifacts/` 中唯一命名的空白副本，不退出含私人文档的宿主。实机回归不会由 CI 执行。

## 0.1.6 窗口协调与主题

窗口消息回调只记录意图，几何同步在宿主空闲时合并执行；移动和尺寸循环期间暂停完整 COM 枚举，避免布局重入。操作开始前对同组后台窗口临时应用可恢复的透明遮蔽，结束后先同步几何及层级，再恢复原有分层属性。文档顶层窗口不做 SetParent，也不重新打开文件。

新增开发接口 `SetThemeMode`（DISPID 42）和 `SetFrameCloseAction`（DISPID 43），保留既有接口编号。单任务栏、主题和关闭偏好按键增量合并并跨实例同步。原生测试由 `scripts/test-native.ps1` 统一运行；实机消息回归见 `tests/window-mask-runtime.ps1`，只接受指定空白示例，输出留在忽略的 `artifacts/`。运行边界及人工验收见 [验证记录](validation.md)。

## 0.1.7 中英文界面

`src/localization.h` 集中维护中英文 UI 词条。设置 `language` 的取值为 0 跟随 Windows、1 简体中文、2 英文；缺省或损坏值回到 0。自动模式使用 [GetUserDefaultUILanguage](https://learn.microsoft.com/en-us/windows/win32/api/winnls/nf-winnls-getuserdefaultuilanguage)，中文主语言 ID 使用简体中文，其余回退英文。它不读取地区格式，也不改动 Office 或系统语言。

新增 `SetLanguage`（DISPID 44），既有编号保留；`GetLabel`（45）和 `RibbonLoaded`（46）服务 Ribbon 回调。语言更新通过 [IRibbonUI.Invalidate](https://learn.microsoft.com/en-us/office/vba/api/office.iribbonui.invalidate) 刷新已有功能区缓存，不重建文档窗格。语言同其他全局偏好按键合并并同步，临时失败下次空闲重试。文档名、路径、内容及原生 Office 保存流程不做翻译。

0.1.7 的旧 WinForms 安装器语言选择独立于插件设置；已发布的 0.2.0 Tauri 中心使用简体中文。0.2.1 使用 `desktop/src/messages.json` 共享前端与服务词表，并与原生插件共用 `language` 偏好。语言入口位于管理侧栏或安装内容区，JSON `language` 动作只合并该键；前端支持三模式与焦点同步，`--language auto|zh-CN|en` 可临时覆盖显示。`scripts/localization.ps1` 提供安装 / 卸载 / 诊断输出的选择，所选语言通过桌面桥接显式传递。Windows PowerShell 5.1 执行的含中文脚本使用 UTF-8 BOM。安装包附英文 `README.md` 与中文 `README.zh-CN.md`。

运行 `python tests/check-localization.py` 和 `scripts/test-native.ps1` 检查词条、动态标签和持久化。旧 WinForms 安装器的 `tests/installer-localization-test.ps1` 仅适用于旧版；0.2.0 使用 `tests/desktop-package-test.ps1` 检查 Tauri 载荷。`tests/language-runtime.ps1` 只附着三个唯一且已保存的公开空白示例，验证实际载荷、三模式同步、回调和窗口稳定性，最后恢复原设置；运行输出禁止直接公开上传。

## Dual-architecture Office delivery

功能区图片回调 `GetImage`（DISPID 52）保留原编号，四个兼容性敏感按钮使用本地透明图片；结构检查、实机入口及覆盖限制见[功能区兼容性记录](ribbon-compatibility.md)。 / `GetImage` (DISPID 52) preserves existing IDs and supplies local transparent pictures for four compatibility-sensitive commands. See the [Ribbon compatibility record](ribbon-compatibility.md) for checks and runtime limits.

See [English implementation and VM acceptance notes](office-x86.en.md) / [32 位 Office 制作与验收说明](office-x86.md). The unified x64 Windows center embeds both DLLs. Test x86 Office in the VMware desktop and x64 Office on the host; see the linked versioned evidence and coverage limits.

## 标签页右键重命名

右键菜单 `Session::menu` 在保存命令旁提供“重命名文件…”。`features.cpp` 调用 `rename-dialog.h` 的原生模态对话框，输入的是不含扩展名的名称。普通和 Strict PowerPoint `.pptx` 通过 `CREATE_NEW` 预留目标，再使用匹配原格式的 `SaveAs` 保持演示文稿打开。插件核对目标身份、格式和保存状态后，才按文件身份及保存时间清理旧路径。Word、Excel 和其他 PowerPoint 格式仍按原格式保存并关闭文档，通过 Windows 文件句柄原子改名，然后重新打开。

仅已保存、可写的单窗口本地或 UNC 文档可用。拒绝非法文件名、仅大小写变化及无法可靠识别格式的 PowerPoint `.pptx`。原子改名禁止覆盖目标，目标在保存或关闭期间出现时保留两份文件。对于需要重开的文档，`RenameTransition` 在普通窗口层级显示关闭前画面，Office 模态提示激活时撤下。捕获或 DWM 失败时跳过过渡，重命名继续执行。

`tests/rename-test.cpp` 检查文件名规则和扩展名保留。`tests/rename-session-test.cpp` 使用模拟 Office COM、真实 Win32 文件和 OPC 包，覆盖格式识别、保存或关闭取消、同名冲突、原路径被替换、重开失败和偏好继承。双架构测试入口及实机验收清单见 [重命名验证](rename-validation.md)。

## Multirow tab layout / 多行标签布局

`wrapTabs` defaults to true and `maxTabRows` to four (range two to six). `layout.h` partitions ordered tabs across rows, gives every non-final row the control-button space back, and prioritizes manual widths before compression. Persisted widths remain 80–360 DIP; automatic rendering may reach 32 DIP. The final row owns all three action controls. Reaching the row limit preserves scrolling and the document list.

`wrapTabs` 默认开启，`maxTabRows` 默认 4，范围 2–6。行分配保持标签顺序，非末行使用完整宽度，先保留手动宽度再压缩；持久宽度仍为 80–360 DIP，自动绘制可缩至 32 DIP。三个控件位于末行，超过行数上限后继续支持滚动与文档列表。

Only verified OLE ancestry may adopt a task-pane frame. A small direct `MsoWorkPane` can be Office's temporary parking host. An already tracked frame may survive that transition, but a new frame cannot be adopted from parking geometry alone. Destroying the frame hides the detached display until a valid binding returns. Row height uses the physical Office client width, not the transient parked OLE width.

仅依据已核实的 OLE 祖先链接入窗格。小型直接 `MsoWorkPane` 可能是 Office 临时停放容器；已跟踪的原窗格可以跨过这一状态，新窗格不能仅凭停放容器尺寸接入。窗格销毁时隐藏独立标签显示，直到有效绑定恢复。行高按 Office 物理客户区宽度计算，不能按临时 OLE 宽度计算。
