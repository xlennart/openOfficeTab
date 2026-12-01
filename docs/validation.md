# 验证记录

当前 Beta.4 最终载荷的分层检查及实际状态见[版本化验证记录](validation-v0.3.0-beta.4.md)。下列开发记录保留历史身份，不改绑为最终发行证据。 / See the [versioned Beta.4 record](validation-v0.3.0-beta.4.md) for final-payload checks and current status. Development records below retain their historical identities.

## 开发中：两行标签 / In development: two-row tabs · 2026-11-30

- 默认超过单行容量时换成两行，按原有顺序排列；三个操作控件跟在最后一行末尾，第一行使用全部可用宽度，并按两行可用空间分配标签。Office 自有窗格负责预留高度，插件不覆盖正文。选择单行/换行的正式控件、设置引导和单行滚动提示留待本轮外观验收后接入，尚未发布。 / Overflow wraps to two rows by default without reordering. The action controls follow the final row; the first row uses its full width, with tabs allocated by each row's available space. Office reserves pane height rather than overlaying document content. The preference UI, setup guide and single-row scroll hint await this visual review; this is unreleased.
- 初始换行实现的 x86/x64 完整原生回归通过，最终控件位置与首行空间分配修订另通过双架构布局及生产绘图命中检查，两种 DLL 构建通过。覆盖两行容量、96/120/144/192/288 DPI、明暗、两种样式、上下停靠、手动宽度恢复和配置差量同步。首轮编译类型错误、异步收高测试预期错误均保留于本机日志，修正后分别重测。 / Both full native suites passed for the initial wrapping implementation, followed by focused layout/production-renderer checks for final control placement and first-row allocation, plus successful builds. Coverage includes row capacity, the listed DPIs, themes, styles, docking, manual widths and delta synchronization. Initial compile and asynchronous-height test failures remain in local logs and were retested after correction.
- 当前手动调宽修订的开发 DLL SHA-256：x64 `9B0864E84945D442DD3F02483EFB168B42C8685FCAC6E404AC3FEEEB1B36C311`；x86 `06D021EE596D90E83FC0803B59A9E372FC3701B95AEA017D3921D408F9E1C0A2`。窄标签恢复边缘拖动，按实际渲染宽度计算拖动起点；布局优先保留手动宽度并调整分行。两架构新增生产绘图指针回归验证从窄标签拖宽后，实际命中宽度增大且未切换/关闭文档；纯布局验证手动优先和极限容量退让。 / Current development DLL hashes cover the manual-resize revision. Narrow tabs retain their resize edge, starting from the actual rendered width. Layout prioritizes manual widths and adjusts row breaks. Both architectures passed production-renderer pointer checks that a compact tab really grows without switching/closing, plus layout checks for manual priority and constrained capacity.
- 初始换行载荷 x64 `24A9C4E8CBEC9A846E810A35CBFBCB64264F3C85B1ECDD48BC7985C270373A08` 在宿主 Word 16.0.20527.20196、200% 缩放下打开 30 份编号副本，900 DIP 窗口内每行 15 个标签，真实点击第二行第 30 个及第一行第 2 个均切换到对应文档。实际预留 128 物理像素（64 DIP）；扩至 1400 DIP 后恢复 80 像素（Office 的单行最小高度）。后台窗格在收高后存在异步过渡，稳定观察时 30 个窗格均与预留矩形一致。此载荷的三个按钮还在第一行，不能作为最终按钮位置证据。 / The initial wrapping payload was exercised in host Word at 200% with 30 numbered copies. A 900-DIP window displayed 15 tabs per row; physical clicks switched to documents 30 and 2. Reserved height was 128 pixels (64 DIP), returning to Office's 80-pixel minimum at 1400 DIP. Background panes settled asynchronously; all 30 later matched their reserved rectangles. Its controls were still in the first row and do not prove final placement.
- 释放首行空间的中间载荷 x64 `EEEDACD5BD6A74D2A4A8D0D721DC78FEF9807D9AB69F8A64664250BB57246A80` 已核对实际加载，900 DIP 窗口显示 16+14 个标签，第一行铺满，三个控件在第二行末尾；活动窗格 1774×128 物理像素、192 DPI，与 Office 预留矩形一致。之后观察到最大化时活动窗格恢复 3840×80、预留匹配。更早的末行按钮载荷 `3D9169F734ABB7753250ED202CABD19395D16471265D8A174481021CB32D5A1D` 曾实测点击末行文档列表并显示全部 30 项；释放首行区域的点选与用户同时操作，未计为独立点击通过。 / The intermediate first-row-space payload was verified loaded and displayed 16+14 tabs at 900 DIP, with controls at the second-row end. The active pane measured 1774×128 pixels at 192 DPI and matched Office's reservation; a later maximized observation measured 3840×80 with a match. An earlier final-row-control payload opened all 30 list entries. A first-row click overlapped user input and was not counted as an independent click pass.
- 当前手动调宽载荷经 Office COM 入口串行打开 30 份副本并核对模块路径/哈希，`UserControl=true` 后释放测试客户端引用。实际界面及状态观察到第 11 份文档手动宽度为 193 DIP、两行重新分配、总标签仍为 30；30 个窗格均为 1774×128、192 DPI，预留矩形一致。该实机调宽由用户试用产生，区别于离线生产绘图指针回归，不声称是无人值守拖动验收。 / The current payload opened 30 copies sequentially through Office COM with verified module path/hash; client references were released with UserControl=true. Live UI/state showed document 11 at a manual width of 193 DIP with rows redistributed and all 30 tabs retained. All panes measured 1774×128 at 192 DPI and matched the reserved rectangles. This manual runtime observation came from user interaction, distinct from the offline production-renderer pointer regression.
- 保留本轮 Windows/Shell/DDE 批量启动失败：Word 报告 `0xc0000005`、错误模块 unknown，后续启动失败的报告未加载本插件；单文档受控调试还记录 `OFFICE_MODULE_VERSION_MISMATCH`。未确认唯一根因，不把 COM 入口复测通过写成常规启动问题已解决。调试仅在本机记录异常地址和模块名，未采集内存转储、未上传报告、未改变 Office 安全策略。 / Windows/Shell/DDE startup failures are retained: Word reported 0xc0000005 in an unknown module, with the add-in absent in a later failed-start report; controlled single-document debugging also recorded OFFICE_MODULE_VERSION_MISMATCH. The root cause remains unconfirmed, and the COM retest does not resolve or pass the ordinary-startup path. Diagnostics stayed local and recorded exception addresses/module names without memory dumps, uploads or Office security-policy changes.
- 本轮暂不作为发行验收：x86 Office 及 Excel / PowerPoint 的两行实机矩阵尚未执行，跨行拖放和保存关闭矩阵仍待后续；离线检查不替代上述实机覆盖。 / This is not release acceptance: the x86 Office and Excel / PowerPoint two-row runtime matrices, cross-row physical dragging and save/close matrix remain outstanding.

## 开发中：密集标签压缩 / In development: dense tabs · 2026-11-30

- 尚未发布，未改变 0.3.0-beta.3 的公开附件。自动压缩的渲染下限从 80 改为 32 DIP，手动配置范围仍为 80–360；窄标签不保留隐藏的关闭或调宽热区。 / Unreleased; published 0.3.0-beta.3 assets are unchanged. Shrink-to-fit rendering can reach 32 DIP while stored manual widths remain 80–360; narrow tabs have no hidden close or resize target.
- x64 / x86 原生离线回归与 DLL 构建通过。新增用例覆盖 30 个标签、混合组、明暗及两种外观、手动宽度恢复、旧滚动位置重置和 96/120/144/192/288 DPI 的像素分配。日志保留于本机 `build/dense-tabs-native-{x64,x86}.log` 和 `build/dense-tabs-focused-{x64,x86}.log`。 / Both native suites and DLL builds passed. Added cases cover 30 tabs, mixed groups, light/dark and both styles, manual-width restoration, stale-scroll reset and pixel allocation at the listed DPIs. Local logs are retained at those paths.
- 开发 DLL SHA-256：x64 `C42FDF8936017FCA8FE81AB11F82713D0929D81653D65AE9853B9985CA7C82D6`；x86 `4AF272E14FA93645D95CCFB62E7BAAA1A328C5B5EC6AC114E579D120B1BF4E1C`。 / Development DLL SHA-256 values are listed separately for each architecture.
- 宿主机 Word 16.0.20527.20196 x64 已核对实际加载上述 DLL，并打开 30 份独立测试副本。真实窗口截图确认 30 个标签同时显示，computer-use 点击第二个标签后标题和选中状态一致。首轮按计算坐标发送窗口消息的检查在第二个目标不匹配，保留为失败，不算 30 次点击全部通过。用户试用窗口保留打开。 / Host Word loaded the matching DLL and opened 30 disposable copies. Actual window capture showed all 30 tabs; computer-use clicking the second tab matched its title and selection. The initial calculated window-message driver mismatched its second target; this failure is retained and does not count as 30 successful clicks. The trial remains open for user review.
- 本轮没有完成 x86 Office 或 Excel / PowerPoint 的 30 文档实测，也没有发布新的安装器；离线绘图及分配检查不能替代这些验收。 / Thirty-document runtime coverage in x86 Office and Excel / PowerPoint, and a new installer release, remain outstanding. Offline rendering/allocation checks do not replace that acceptance.

0.3.0-beta.3 的功能区图标修订、自动化清理及最终双架构结果见[本版记录](validation-v0.3.0-beta.3.md)。 / See the [0.3.0-beta.3 record](validation-v0.3.0-beta.3.md) for Ribbon icons, automation cleanup and final dual-architecture results.

尚未发布的功能区图标兼容性修订及覆盖边界见[专项记录](ribbon-compatibility.md)。 / See the [Ribbon compatibility record](ribbon-compatibility.md) for the unpublished candidate and its test limits.

0.3.0-beta.2 的设置引导、安装修订及双架构证据见[验证记录](validation-v0.3.0-beta.2.md)。 / See the [0.3.0-beta.2 record](validation-v0.3.0-beta.2.md) for setup-guide, installation and dual-architecture checks.

0.3.0-beta.1 混合 Office 组、双架构与管理中心验证见[本版记录](validation-v0.3.0-beta.1.md)，展示见 [Beta 截图](beta-0.3.0-gallery.md)。 / See the [0.3.0-beta.1 record](validation-v0.3.0-beta.1.md) and [beta gallery](beta-0.3.0-gallery.md).

0.2.3 正式版载荷、双架构实机及限制见[本版记录](validation-v0.2.3.md)。 / See the [0.2.3 record](validation-v0.2.3.md) for payloads, dual-architecture runtime and limits.

0.2.3-beta.3 诊断候选及仅宿主机 x64 实测见 [本版记录](validation-v0.2.3-beta.3.md)；x86 本轮仅编译。 / See the [beta.3 record](validation-v0.2.3-beta.3.md) for integrated diagnostics and host x64 tests; x86 was compile-only.

0.2.3-beta.2 的候选焦点修复与最终双架构验证见 [本版验证记录](validation-v0.2.3-beta.2.md)；32 位复用入口见 [虚拟机流程](office-x86-runtime.md)。 / See the [0.2.3-beta.2 validation record](validation-v0.2.3-beta.2.md) for the candidate focus fix and final dual-architecture evidence, and the [VM workflow](office-x86-runtime.md) for repeatable x86 tests.

0.2.3-beta.1 的诊断增强与更新通道历史见 [此前记录](validation-v0.2.3-beta.1.md)。 / The previous logging/channel baseline remains in the [beta.1 record](validation-v0.2.3-beta.1.md).

0.2.2 的双架构离线、宿主机 x64 与 VMware x86 实测及覆盖边界见 [验证记录](validation-v0.2.2.md)。 / See the [0.2.2 validation record](validation-v0.2.2.md) for offline checks, host x64 and VMware x86 runtime tests and remaining limits.

## 0.2.1：管理中心中英文与布局 · 2026-10-29

- 最终管理中心 SHA-256：`EB9A7BD5D6F1F87CD3A4912CEBB828B266FE923B8D8E19C7F80A40536C5D763C`；原生 DLL：`83F80D55AD7BA2D6DEA6DB4C0D8F7DC908E8BBFAC63ED72E5D879E3D81FCD1B1`。原生源码仅同步版本标识，未新增窗口协调逻辑。原 0.2.0 发行附件保持原样。
- 前端构建验证中英文词条覆盖、模板参数、静态与动态界面文案，以及英文 README / 安装说明；本地服务通过 20 项 C#、29 项 PowerShell 检查及诊断时间线集成检查，含共享语言偏好、保留其他设置、拒绝非法值不写入、错误本地化。
- 同一构建前端在浏览器中检查五个页面 × 中英两种语言 × 920×700、760×620、620×540、420×480 四种尺寸，共 40 组；未检出文字横向溢出、窗口按钮或底部主要操作越界。语言入口移到管理侧栏或安装内容区，长文案换行，底部操作保持可见。检查包含模拟的加载状态、语言切换、英文卸载确认与失败提示。
- 最终载荷通过八组原生回归、Tauri 打包与内嵌 DLL 校验、ZIP 安全路径与私有资产排除检查，并验证更新清单 RSA 签名及安装器哈希。真实静默安装通过；Word、Excel、PowerPoint 通过正常文件打开启动，核对 0.2.1、已加载 DLL 哈希、标签可见性及预留布局。三宿主中英/自动语言同步、实际 Ribbon 回调和窗格/文档稳定性通过，原语言偏好已恢复。
- 首次安装被旧 Office 空进程拦截，未算通过；核实零文档、PID 与启动时间后清理旧残留，再完成安装。上述浏览器布局检查使用隔离模拟服务，不能替代实际安装或 Office 验收。候选窗口的桌面自动化曾因旧安装标识拒绝绑定，额外未完成场景不计通过。卸载、大文件间歇问题及所有保存/关闭组合本次未全量重跑；相关 issue 继续保持打开。

## 0.2.0 · 2026-10-28

发布采用使用者实际试用的载荷，不纳入之后未编译验证的 Excel 激活补偿实验。

- 最终 DLL SHA-256：`990617DD85C0747A76581641728B4271F36BE867B8EA3716A0D01D5336E8A703`；管理中心 SHA-256：`61EF9C1DDC33716859695BB572D352941AC692E322C5751C008B7774AD28A15D`。真实注册文件、管理中心和打包源按哈希核对，静默安装返回成功。
- 最终源码通过八组原生回归，含日志缓冲、轮转、容量、丢弃计数恢复及 Office 构建号解析；本地服务通过 20 项 C#、11 项 PowerShell 检查及诊断时间线集成检查。真实 Office 日志已导出核查，包含拖动与选择事件，未检出合成文档名、路径等禁止字段。
- 加入日志前的同功能候选 `C1A403D208553697F3E48FFB890A060E2BE8BF25980854FFD4686CD982435923`：Word 17 次原生窗口/活动文档/可见 UIA 编辑文本及真实 NetUI 内容检查通过；Excel 六轮真实公式跨簿引用、取消保值和 22 次功能区内容检查通过；Word/Excel/PowerPoint 各 12 轮新建检查分别完成 48 次实际功能区内容核对。这些记录不表述为最终日志载荷完整重跑了所有运行场景。
- 生成并保留可复用的合成样本：Excel 51.0/61.2 MiB，分别约 300/360 万个单元格；Word 29.5/44.2 MiB，含大量表格和图片。Word 生成器的分节/分页设计数量不等于实际渲染页数。
- 使用者亲自试用上述大文件，反馈 Excel 基本正常。Word 拖动过程中和起止阶段卡顿；对同一 Word 实例临时断开插件后，使用者反馈仍然一样卡。随后恢复了插件和原加载设置，保留两份打开的文档。本次仅记录“停用后仍存在”，不据此排除全部插件交互或认定唯一根因。
- 大文件自动化拖动探测曾误命中缩放边缘或无法确认真实标题栏目标，其运行未记为通过；图标 COM 探测中止，也不作通过证据。未完成的两个辅助脚本已移入忽略的本地实验归档，不进入发行包或正式测试入口。
- #4/#5 暂未在本机再次观察到所述错位，仍保留间歇性触发和对方原始现场的验证边界；不关闭 issue，新增日志供后续诊断。x86、其他 Office 构建、保护视图和所有关闭/保存提示组合未完整重新验收。


## 本地候选 · 2026-10-27（未发布）

调查 [#4](https://github.com/xlennart/openOfficeTab/issues/4) 的具体方向是“目标标签已选中，文件内容仍是上一份”。最先发现的漏重绘能够造成另一种陈旧高亮，不能单独解释该报告。此次同时处理原生窗口与 Office 活动对象分离、同尺寸协调过早返回，以及活动窗口查询失败被当作空状态成功提交的路径；没有把 issue 中自报的 `0.1.0` 当作已证明的实际加载载荷。

- 历史修复追溯：`95e23fe`（0.1.4）按点击来源窗口协调布局；`4dfea59`（0.1.6）增加原生激活及 PowerPoint 活动对象恢复；`501ab7a`（0.1.8）为避免 Word 功能区内容停放在隐藏容器中，取消激活事件内同步初始化。此次保留事件内只排队及功能区内容就绪门禁，不恢复旧的同步初始化实现。
- 选择绘制、文档列表勾选和标签栏快捷键按所属原生文档窗口取当前视图；组缓存继续承担任务栏与窗口协调职责。切换明确抬升目标窗口并复核线程内激活；同尺寸的显式切换/还原也执行核对。Word 的协调恢复在功能区内容就绪时核对活动对象，原生 `WM_ACTIVATE` 回调只安排刷新及重绘。
- 活动窗口读取在提交新快照及移除旧视图前完成；拒绝、空值或未映射窗口保留此前快照并计入刷新失败。`GetState` 增加上次查询是否成功及活动对象是否匹配原生窗口的事实；该接口原本含句柄、标题，仍不作为公开脱敏诊断导出。
- x64 候选 DLL SHA-256：`51C158FCD92F04477B4AC69C3ABD38D84A6C689FE4AE74300B232DF6EAB701E1`。构建、7 组 `/W4 /WX` 原生回归、公开示例检查及词条/19 个动态 Ribbon 标签检查通过。
- 新增 `tests/active-selection-test.cpp`：在离屏原生窗口及模拟 Office 对象中，覆盖“COM 指向 B、原生仍显示 A”、同尺寸还原、两次重入恢复旧窗口、禁用模态窗口、活动查询失败时不提交移除，以及原生激活回调不调用 COM。还通过生产 GDI 绘制的强调线像素核对高亮位置，不能仅以缓存编号相同代替显示验证。
- 本机 Word `16.0.20430.20182` 在独立进程实际加载上述同一哈希。最终 `tests/word-selection-runtime.ps1 -Cycles 4` 完成 17 次内容核对：初始状态、12 次标签切换、“＋”新建并写入第四种独有文本、新建后切回、同组最小化还原、原生窗口激活。逐次核对活动文档文本、窗口对应文档文本、前台 HWND、可见 UI Automation 编辑区文本、选择状态和实际可见 NetUI 功能区内容。结果位于忽略的 `artifacts/word-selection-358c5f00d6e94d3f8998a3b9c5a14d5b/result.json`。
- 普通标签和“＋”使用定向原生鼠标消息；原生激活检查不是实际 Alt-Tab 键盘输入。未使用电脑操控或截图，亦不将 UIA 文本检查称为人工视觉、鼠标手感或逐帧像素验收。实际标签绘制的像素检查属于前述离线 GDI 回归。
- 最终运行确认候选 Word 进程已退出，原有无文档/无窗口/无受保护视图的后台 Word 保留，原 COM 注册、设置与文件历史恢复。仅关闭核对过专属目录、原生窗口和独有文本的自有测试文档；没有关闭或保存使用者文件。
- 诊断期间扩展的一轮新建文档另存为自动化超时；自有新文档、文本及窗口已创建且原生消息仍可响应，但另存为调用责任未确认，不记作通过，不宣称保存路径已经验收。核对身份后仅停止该测试辅助 PowerShell，随后正常关闭自有文件并恢复环境。最终运行不调用另存为，仍实际检查新建文档的可见独有文本及功能区。
- issue 使用者的 Microsoft 365 `16.0.20527.20088`、其实际 DLL 身份及原始操作序列尚未取得，不能声称已复现对方现场或排除全部触发条件。本次未重新实测 Excel 公式输入、PowerPoint 运行时或 x86，也未发布、替换原安装或关闭 issue。

## 0.1.9 · 2026-10-23

修复 Excel 通过标签跨工作簿选取公式引用（#2），详见 [调查记录](excel-reference-investigation.md)。使用者已授权测试通过后直接发布并简短回复 issue。

正式 x64 DLL SHA-256：`28BF21F666903D76797FEE08E821E157961059AE75D167AD913D28294D10615D`。下列六轮运行使用的已加载 DLL、安装目录载荷和发布打包源为同一哈希，不以仅版本字符串相同代替载荷验证。

- 在独立 Excel 实例和三个唯一目录中的自有空白文件上执行真实键盘 / 鼠标输入：在结果工作簿输入“＝”，点击来源标签和 A1，再输入“＋”并选取另一工作簿的 A1。核对生成的公式同时包含两个正确工作簿引用，结果依次为 `3`、`-1.5`、`99`、`24.25`、`3`、`-1.5`。
- 取消回归在结果单元格原值为 `321` 时开始输入外部公式，选择两个引用后按 Esc，确认原值保留。
- 提交 / 取消后，向已验证的标签控件定向发送三次普通点击消息并核对实际活动文档；随后通过标签“＋”消息新建第四个空白工作簿、检查内容树，再仅关闭自有新建文档。普通点击和“＋”属于消息级检查，不表述为人工鼠标手感验收。
- 共完成 22 次实际可见 NetUI 功能区内容检查。单任务栏模式开启；没有关闭、改写或保存使用者文件。测试成功后仅保存并关闭自有文件。
- 最终源码通过六组 `/W4 /WX` 原生回归、公开示例检查及原生词条 / 19 个动态 Ribbon 标签覆盖检查。持久化测试按生产代码的非阻塞写入契约，对写入暂时失败作有上限的重试，仍核对完整最近关闭顺序、容量及双进程写入结果；此前的即刻写入断言失败不记作通过，单次失败原因未另行确认。
- EXE 嵌入 DLL、ZIP 内 DLL 与上述正式载荷一致；ZIP 仅含安装必需文件和中英文说明。双语安装器布局与脚本翻译检查通过；本机通过安装脚本注册相同哈希的 DLL，未将启动安装器 UI 等同于实机验证。校验值随 `SHA256SUMS.txt` 发布。
- 诊断阶段的定向网格鼠标 / 按键消息实验不作为通过证据：它们不足以模拟 Excel 的真实输入状态；其中一次旧版关闭实验出现 `EXCEL.EXE` 访问冲突，另一次临时诊断 XLL 实验出现 `ntdll.dll` 异常，责任与根因均未确认。探针仅位于忽略目录，不进入源码、安装包或正式验收。上述最终载荷回归未出现异常退出。
- 检查脚本修正了跨进程 `SendMessage` 在 200% 缩放下的坐标转换；常规标签处理检查明确采用物理 DPI 上下文，避免将发送到控件外的坐标误判为产品切换失败。
- 本次实时运行验证范围为本机 Excel / x64 / 200% 缩放及上述三个文件交互；没有因此宣称所有公式类型、受保护视图、跨进程引用、其他 Office 版本或 Word / PowerPoint 的所有运行路径均重新验收。既有 PowerPoint 卸载 / 退出边界继续保留。

## 0.1.8 · 2026-10-19

修复“标签栏＋新建后功能区及标题栏空白”的重入风险，详见 [调查记录](new-document-ribbon-investigation.md)。使用者已授权直接发布。

以下实机功能检查使用版本标识仍为 0.1.7 的修复 DLL，SHA-256 为 `D38AA493A97B4AED7E1F4FDFBBFF102EF341D5E428FEC92B61D89B25B6600688`。发布构建随后仅更新版本号及说明，不将前一载荷的实机结果表述为发布载荷的重新实测。

0.1.8 发布 DLL SHA-256：`F7998A62A95698A21FDEA4865C2E9A74F8EF160C39F4AE08FBF3F88F474FEDD6`。最终重建后六组原生回归、公开示例检查、词条与功能区翻译覆盖、双语安装器布局、EXE 嵌入 DLL 校验通过；ZIP 文件清单、载荷哈希、中英文安装说明版本与 `SHA256SUMS.txt` 均再次核对。

- 六组原生测试在正常权限下通过；新增对隐藏临时容器内 NetUI 内容的检测，以及激活事件不重入、新建请求排队与保留目标组的测试。
- Word、Excel 分别在独立实例中通过 12 轮实际标签栏“＋”消息触发的新建和双向切换，各完成 48 次功能区内容检查；单任务栏开启，检查实际 DLL 哈希，保留所有使用者文件。
- Word 另以三个已打开的空白副本为基础，完成 12 轮“新建第四个标签”与切换，共 72 次功能区内容检查。两种 Word 场景合计 24 轮，均未出现内容树停放在隐藏容器的状态。
- 此次功能区检查进一步要求可见外框中存在尺寸匹配的可见 NetUI 内容，不能再仅因外框可见就判定通过。该检查覆盖承载自定义标题栏的内容树，不等于逐个点击窗口按钮验收。
- PowerPoint 在同一 DLL 下完成 12 轮标签栏“＋”新建和双向切换，48 次功能区内容检查通过。为排除原生未保存提示对这项新建回归的干扰，仅将确认无内容的测试新文稿保存到自有测试目录，再通过插件关闭标签；这不是未保存关闭及取消分支的验收。
- 测试收尾曾在断开加载项后直接关闭自有 PowerPoint 文稿时发生一次 `ppcore.dll` 访问冲突；已保留本机事件记录，根因尚未确认，不以出错模块名称单独认定责任组件。后续通过插件关闭已保存测试标签的 12 轮没有出现新的崩溃记录，不能据此宣称所有卸载 / 退出路径均已验证。
- 使用者保存并退出后，重新打开三款中文空白示例，分别核对进程实际 DLL 哈希均为本节记录值、Office / 插件中文界面、可见 NetUI 功能区内容及标签占位匹配。使用者真实文件中的偶发复现与视觉验收仍待体验。
- 未使用电脑操控或自动截图；故障窗口资料仅存本机忽略目录，不随仓库上传。

## 0.1.7 · 2026-10-18

最终 x64 DLL：`7B811428C81A0E88F7E3FF912D61364496E05E487D373CC0C5E5D9FB75DA8057`。使用者已授权直接发布。

- 六组 `/W4 /WX` 原生测试通过；新增语言回归覆盖中文 / 英文 / 其他 Windows UI 语言回退、手动覆盖、词条完整性、19 个动态功能区标签、保留既有 API 编号、语言保存 / 重读、陈旧写入合并和功能区缓存失效。不修改用户配置或测试文档。
- `check-localization.py` 检查原生中文 UI 词条均有英文翻译，以及 Ribbon XML 的标签回调完整性；安装器检查分别模拟 en-US、zh-CN、de-DE 的 UI Culture，验证默认与手动选择、按钮 / 说明文字尺寸及脚本语言输出。测试仅在进程内切换文化，不修改 Windows 语言，不运行安装 / 卸载操作。
- 三宿主在正常文件关联打开公开空白示例后，均核对实际进程加载同一 DLL 哈希、版本 0.1.7、标签可见和布局匹配。安装前确认三款 Office 均未运行。
- 三宿主实测英文、中文、跟随系统三种模式；从不同宿主切换后，其他实例通过空闲同步更新。实际加载项 `GetLabel` 回调分别返回正确的中英文新建 / 保存本组 / 设置文字；文档标题、文档窗口及标签控件 HWND 均未改变，结束恢复原语言设置。结果留在忽略的 `artifacts/language-runtime-v017.json`。
- 原生 Office 保存提示与 Windows 公共对话框保留各自语言，文档标题和路径不翻译。未使用电脑操控或截取新的 Office 界面；真实菜单和功能区的完整视觉观感、不同 Office 版本 / DPI 和其他加载项组合仍由后续体验验证。没有把回调返回值当作所有画面均已验收。

## 0.1.6 · 2026-10-17

最终 x64 DLL：`8A7358A042CCC805C907AD3675D48486FB3010DE71403CD76555E21D6C795018`。注册和安装校验不等于运行中的 Office 已换载荷；各宿主的窗口验证脚本均通过 HWND 对应进程核对实际 DLL 哈希。

- 五组原生测试通过（`/W4 /WX`）：布局、外观、窗口状态与遮蔽、持久化、窗口关闭选择。覆盖每宿主 120 次模态移动 / 尺寸消息、稳定尺寸不再自行请求刷新、取消后恢复、预先存在的透明度与色键还原、独立 / 跨组边界、失去结束通知的恢复以及卸载恢复。
- 窗口同步改为合并通知后的空闲处理，Office 布局 / 模态移动期间不枚举文档及同步兄弟窗口；开始移动前临时遮蔽后台，最终对齐后再恢复。对标研究依据与限制见 [调查记录](window-coordination-investigation.md)。没有使用全局更新锁或长期强制置顶。
- 最小化意图同时从系统命令和 SIZE_MINIMIZED 接入；后台文档激活的普通尺寸通知不能覆盖已排队的最小化。PowerPoint 在后台几何调整后另行核对并恢复活动 DocumentWindow。
- 运行验证检查遮蔽是否早于首个移动、每次尺寸变化中 alpha 是否保持 0、WS_VISIBLE 是否保留、取消后原外观及位置是否恢复；最大化 / 最小化 / 还原必须逐个检查两个 HWND 的实际状态，并增加直接最小化及延迟检查，避免仅检查显示属性就记为通过。结果保存在本机忽略目录的 `window-mask-Word.json`、`window-mask-Excel.json`、`window-mask-PowerPoint.json`。
- 最终同一哈希的 Word、Excel、PowerPoint 均通过：各 120 次移动中遮蔽检查、取消恢复、双窗口实际最大化 / 最小化 / 还原、直接最小化后延迟确认没有弹回、标签切换和功能区可见。原生验证后保留每款两个公开示例标签，使用者体验后确认基本可用并批准发布。
- 本轮早期清理脚本曾将 COM 集合经 PowerShell 管道转成静态数组，导致未真正退出旧实例；已改为分支内直接赋值并正常释放插件后退出自有测试实例。只显示版本号的早期结果不作为新载荷的验收；从未强杀 Office，发现非示例或编辑内容即保留。
- 单任务栏默认值、按键合并与跨实例同步、主题选择和窗口关闭选择已有原生测试；多屏 DPI、放映、其他加载项共存及各种主题组合尚需专项验证。原生消息序列通过不能代替这些场景的完整验收。
- 模拟宿主验证取消关闭不会继续关闭余下成员；主动取消是正常分支。本版保留原生关闭选择窗口，无 WinUI / .NET 界面运行时依赖。
- 没有使用电脑操控或自动截取 Office 界面，README 保留原先经使用者审阅的截图。

## 0.1.5 · 2026-10-15

- 最终 x64 DLL `FE4293A6C268EAABBBCE5FF2F22202F5F641A08D6CFF3F3849337954D87EAA53` 已按桌面用户安装；Word、Excel、PowerPoint 的实际加载哈希与构建一致。安装仅关闭核对为唯一、已保存、无正文的自有公开示例，未强杀 Office。
- 四组原生测试通过：宽度布局；六种外观和输入；窗口 / OLE 所有权；持久化。新增两进程各 60 次竞争写入、陈旧设置按键合并、历史 20 条上限、取消关闭 / 隐藏视图排除、首次保存继承。测试脚本也修正了负数原生退出码的失败传播。
- 三宿主均实测：已保存示例关闭后重开恢复宽度 222 DIP 与独立窗口；已经打开时重开不产生副本；重新加入标签组后关闭重开保留分组默认；单文件重置生效；修改默认宽度保留手动覆盖。
- 三宿主首次保存与另存为各实测一次：176 DIP 宽度与独立窗口选择随新路径继承，确认保存后的空白副本关闭重开正常。保存仅写入忽略的本机测试目录，不更改公开示例。
- 三宿主运行中通过空闲计时器同步颜色、默认宽度和强调线，1.8 秒后读取一致；控件句柄未变化。结束恢复原设置与 `#F0F0F0`。
- 三宿主最终载荷均确认自有接缝窗口可见、厚 6 物理像素（200% 缩放 = 3 DIP）、原生命中返回 HTTRANSPARENT，功能区可见，占位布局匹配；独立面板样式隐藏补绘区域。
- 融合样式外框现保留 8 DIP 两侧留边、上下圆角与底部细线；离屏像素测试验证左右顶部圆角、留边、开口及三种强调线。首轮仅补绘接缝仍被使用者反馈明显，因此补齐外框并重新安装；最终协调感仍待使用者肉眼确认。
- 没有使用电脑操控或自动截取 Office 界面。原生菜单鼠标操作、取消按钮、真实拖动、多显示器 / 其他缩放、功能区折叠 / 未识别布局回退、高对比度、云 URL、原生整应用退出时的历史完整性尚未全面实测。原生取消关闭已有模拟宿主验证，未自动点击保存提示。README 仍保留使用者已审阅的旧版截图。

## 0.1.4 · 2026-10-13

- 三宿主已核对桌面安装注册与实际载荷；最终 DLL 为 `18A1C43F8EBEC0C3E3950948D5211B176EA5D5F054E52E5FCCA9888494F5ACAB`。
- 原生测试覆盖当前屏幕矩形、还原矩形差异、默认尺寸跟随、点击来源、独立 / 跨组边界、模态禁用保护、恢复与手动布局保留；OLE 激活不接管宿主工具栏，创建 / 销毁测试通过。
- Word 完成 8 次原生新建、12 次窄窗口与最大化窗口之间的双向标签切换、28 次功能区可见性检查；Excel 与 PowerPoint 各完成 4 次新建、12 次切换、18 次功能区检查，均通过且占位布局稳定。
- 三宿主实际加载 `#F0F0F0`，颜色无效输入被拒绝且控件句柄保留；设置文件持久化检查通过。离屏绘制覆盖自定义颜色、两种样式、颜色解析与明暗文字。
- 三张新版公开截图由使用者截取并指定和原图一起使用；内容为无私人信息的空白示例和插件功能区，原始图片直接加入 README。
- 没有使用电脑操控或自动截取 Office 界面。窄窗口检查使用原生窗口位置接口；真实 Windows 边缘吸附、拖动手感、调色板与颜色对话框取消仍待人工检查。连续新建通过不能保证所有历史偶发场景都已覆盖。
- Excel 曾有旧版空后台实例；只在工作簿、受保护视图和窗口数都为零时正常退出，不强杀进程。最终示例使用单独实例加载新版；旧实例不等于新版功能验收。

## 0.1.3 · 2026-10-11

- x64 编译与安装器载荷校验通过；桌面用户注册路径、实际 DLL 与本地构建哈希一致。
- 离屏检查直接运行生产绘制与输入代码，通过六种外观组合、三宿主强调色、深色背景、上下开口、单标签调宽及取消和宽度边界；没有打开或操控 Office 窗口。
- Word、PowerPoint 通过普通文件关联加载 0.1.3，标签可见且稳定布局匹配。分别检查六种外观的设置状态、控件句柄不变、单标签宽度接口与无效参数拒绝，结束后恢复默认浅灰融合与顶部强调线。
- Excel 现有窗口仍加载 0.1.2，保留原文件和进程；0.1.3 的 Excel 宿主内交互需保存退出并重新打开后验证。
- 新版实际观感、真实鼠标拖动和 Esc 焦点恢复仍待使用者检查；离屏输入和 API 检查不等于完整 UI 验收。
- 保留公开图片均为使用者已审阅的旧款独立标签栏，没有公开新增截图。

最终 DLL SHA-256：`BD435D28A9F5F9EE55B5AB48E290E6A8A0DC1BC739693BB9093B4F5E069972A1`。

## 0.1.1

日期：2026-10-10。环境：Windows 11、Office Home 2024 x64，16.0.20430.20146，200% 缩放。

## 已有实机证据

| 检查 | Word | Excel | PowerPoint |
| :--- | :---: | :---: | :---: |
| 普通桌面文件关联启动后自动加载 | 通过 | 通过 | 通过 |
| 标签栏可见，匹配占位布局 | 通过 | 通过 | 通过 |
| 新建后新增标签，状态稳定 | 通过 | 通过 | 通过 |
| 新建时保留原渲染窗口 | 通过 | 通过 | 通过 |
| 独立窗口保留未保存文档与原窗口 | 通过 | 通过 | 通过 |
| 保存全部、关闭其他排除独立窗口 | 通过 | 通过 | 通过 |
| 加回标签组、空组恢复、关闭清理 | 通过 | 通过 | 通过 |

新建检查的一次本机测量如下。它们是观察数据，不是性能承诺；也不能单独证明肉眼无闪烁。

| 应用 | 新建命令返回 | 两个标签与布局就绪 |
| :--- | ---: | ---: |
| Word | 108 ms | 208 ms |
| Excel | 258 ms | 474 ms |
| PowerPoint | 3 ms | 385 ms |

使用者反馈新建闪动已基本消失，保留内侧圆角样式，并提供已审阅的三个应用截图。首次公开发布的 EXE 额外验证了嵌入 DLL、安装脚本及卸载脚本的完整性；EXE 的按钮交互尚未作为独立 UI 自动化验收，底层 PowerShell 安装路径已实机验证。

## 构建身份

0.1.1 交付 DLL 的 SHA-256：

```text
7E5E7D981499FBDFAD4C18AA954F885E0DE45CA493B32700428296FFF9D98D97
```

新建与独立窗口检查使用同一源码的前一个构建，随后仅将 Ribbon“保存全部”标签文字改为“保存全部标签”。最后 DLL 在普通桌面上下文重新核验了三款 Office 的加载与显示。不同工具链或重新构建产生的哈希可能不同。

## 验证边界

- 这是本机一次环境下的功能证据，不是长期耐久或全版本兼容认证。
- 未验证 x86、ARM64 和其他 Office 版本，也未完成完整无障碍体验。
- 更广的人工场景清单保留在 `manual-test-plan.csv`，尚未执行的项目明确标记。
- 日志和完整诊断快照仅留作本地检查，不作为公开仓库附件。
