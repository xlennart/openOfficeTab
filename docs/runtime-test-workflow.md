# 真实运行测试 / Runtime testing

32 位虚拟机统一入口、凭据初始化、阻塞处理和收尾命令见 [可复用虚拟机流程](office-x86-runtime.md)。 / See the [reusable VM workflow](office-x86-runtime.md) for the x86 runner, protected credentials, blockers and cleanup commands.

VMware Tools、桌面桥接、可选 SSH 与各层界面驱动的职责和实测边界见[组合验证方法](vm-verification-methods.md)。 / See [combined verification methods](vm-verification-methods.md) for VMware Tools, desktop bridging, optional SSH, UI drivers and their observed limits.

## 简体中文

1. 发布候选只构建一次。记录提交、EXE、ZIP 和两个 DLL 的 SHA-256。CI、x64 宿主机和 x86 客机可以并行。先跑各自的桌面、位数和进程预检，客机通过后再传安装载荷。
2. 两端用最终候选覆盖安装与加载、三宿主的生命周期和保存、布局与功能变更、管理中心及维护。复验先看当前报告中的阶段结果；已通过与未运行的项目分别记录。人工验收保留给实际界面和输入，不等待不相关的后台 CI 才开始。
3. 测试断言失败时核对该用例和产品证据。锁屏、未知 Office 进程和明确的前台驱动阻塞单独记为 `blocked`。客机传输失联先尝试 `Collect` 取回已完成的同一任务。只允许在当轮任务的身份与证据匹配时恢复，不能把没有收到的结果记为通过。
4. 补测使用新 `jobId`。`-ResumeFromJobId` 会在 EXE、ZIP、双 DLL、Office/Windows 环境、阶段脚本和试件相同的情况下复用独立通过项。安装、注册、管理中心退出以及相互依赖的语言/维护步骤按套件重新执行。驱动修订只使受影响阶段重跑。原失败与复用来源留在报告。
5. 发布清单核对每个必测项的最终结果及来源，之后公开两平台的同一版本，并独立核验附件与签名。官网上线、WinGet 审核和 issue 回复不参与 Office 测试的重跑判定。

管理中心两端使用同一 x64 EXE，完整界面矩阵在宿主机执行；客机重点验证 x86 Office、载荷选择、维护及管理中心入口。仅出现客机特有问题时补做对应界面测试。

两种独立标签栏配色及自定义快捷键由 `tests/tab-customization-runtime.ps1` 检查。固定 x86 执行器按 Word、Excel、PowerPoint 分别运行。宿主机配置好候选 DLL 后，先退出所有 Office 应用，再用 `-Architecture x64 -HostName Word` 等参数启动对应测试。脚本核对实际 DLL 哈希，屏幕取样只覆盖自有标签窗格，向已验证前台窗口发送键盘输入，并分别核对设置恢复和进程退出。

管理中心提供独立的真实 WebView2 测试入口：

```powershell
npm ci --prefix tests/webview2
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests/center-webview2-runtime.ps1
```

它使用已安装且与候选哈希一致的 EXE，在本机回环端口临时启用 CDP，并隔离 WebView2 配置目录。生产配置不启用调试端口。测试通过实际控件切换正式版/Beta、核对共享配置，验证中英文及自动语言，并把真实原生客户区缩至 420×480，检查控件边界、水平溢出和底栏遮挡。保存截图、阶段与异常；通过后点击窗口关闭并独立等待自有进程退出。Playwright 只负责管理中心网页内容，不能替代 Office COM、真实拖动、原生对话框或进程退出验收。

每轮使用唯一 `jobId`，结果位于 `artifacts/runtime-tests/<jobId>/result.json`。预检绑定 EXE/DLL 哈希、Office 位数、PID/启动时间、交互会话、已解锁桌面、DPI及睡眠策略。唤醒请求由本轮执行器持有，覆盖整个任务并在 `finally` 释放；偏好、语言和自有窗口同样在收尾恢复。失败与复测分别保留，不覆盖先前证据。锁屏、已有未知进程等前置问题记为 `blocked`，驱动和断言失败记为 `failed`。

CDP 是否可用取决于实际 WebView2 运行时；客机 156.0.4314.50 未暴露临时调试端口，本轮改用 `tests/center-native-channel-runtime.ps1`，由 UIA 发现并读取控件，通过限定自有窗口的键盘操作核对持久配置；输入前先确认命中和前台身份。`-LayoutOnly` 只做布局与显示值检查，不能计为输入通过。窗口选择须核对 PID、标题及尺寸，不能把 Tauri 隐藏调整窗口当作主窗口。

客机通过固定交互执行器串行运行测试入口；可临时投放受信任 Node 和锁定的 `playwright-core`，无需安装浏览器、开启 SSH 或更改安全策略。任务结束清理临时运行时与配置副本，保留测试文件和必要证据。重复的接口失败最多尝试两次，再根据已采集能力切换驱动；不盲发全局按键。相同 DLL 哈希的有效 Office 通过证据可以复用，前端变化重点重测最终 EXE 的相关界面和两端维护。

## English

1. Build one release candidate and record its commit and SHA-256 digests for the EXE, ZIP and two DLLs. CI, the x64 host and the x86 guest can run in parallel. Check the desktop, architecture and processes before transferring the guest payloads.
2. Use that candidate on both systems for installation and loading, lifecycle and saves in the three Office apps, layout and feature changes, the management center and maintenance. Record skipped work separately. Reserve manual review for actual UI and input, and start it while unrelated CI jobs run.
3. Investigate assertions against their product evidence. Record locked desktops, unknown Office processes and explicit foreground-driver failures as `blocked`. If guest transport drops, try `Collect` for the same job before ordering a retest. Missing results remain unverified.
4. Retest with a new `jobId`. `-ResumeFromJobId` reuses independent passed stages when the EXE, ZIP, both DLLs, Office/Windows environment, stage scripts and fixtures match. Installation, registration, center exit and stateful language/maintenance sequences run again when included in the suite. A driver change invalidates the stages that use it. Reports preserve original failures and reused evidence provenance.
5. Match each required stage to its final evidence before publishing, then verify public assets and signatures. Website deployment, WinGet review and issue replies have their own results and do not trigger another Office run.

Both machines use the same x64 management-center EXE. Run the full UI matrix on the host; focus guest testing on x86 Office, payload selection, maintenance and the management-center entry point. Add targeted guest UI tests for guest-specific problems.

Use `tests/tab-customization-runtime.ps1` for the two separate-panel palettes and configurable shortcuts. The fixed x86 runner tests Word, Excel, and PowerPoint separately. On the host, configure Office to load the candidate DLL, exit all Office apps, then run the test with arguments such as `-Architecture x64 -HostName Word`. The script checks the loaded module hash, samples pixels in the owned tab pane, sends keyboard input only to the verified foreground window, and checks preference restoration and process exit separately.

Use the commands above for the installed management center. The test enables CDP on a temporary loopback port and isolates its WebView2 profile; shipping configuration keeps debugging off. It changes channels through actual controls, checks persisted preferences, tests English/Chinese and automatic language, resizes the native client area to 420×480, and checks boundaries, horizontal overflow and footer interception. Screenshots and failures are retained. Window closure and owned-process exit are separate checks. Playwright covers web content; Office COM, real dragging, native dialogs and process lifetime retain their own tests.

Each run has a unique `jobId` and a `result.json` under the path above. Preflight records EXE/DLL hashes, Office architecture, PID/start time, session, unlocked desktop, DPI and sleep policy. The executor holds a wake request for the whole job and releases it in `finally`, restores preferences and language, and closes only owned windows. Failed runs and retests keep separate evidence. Missing prerequisites and explicitly identified input-driver blockers are `blocked`. Assertions and undiagnosed timeouts require investigation.

CDP availability depends on the actual WebView2 runtime. Guest runtime 156.0.4314.50 did not expose the temporary debugging endpoint; use `tests/center-native-channel-runtime.ps1` as the native fallback. UIA discovers and reads controls; scoped keyboard input verifies preference changes only after hit-testing and foreground checks. `-LayoutOnly` checks geometry and displayed values and does not count as input acceptance. Select the window by PID, title and size, rather than the hidden Tauri resize window.

Run guest jobs serially in one fixed interactive executor. A trusted temporary Node runtime and the locked test library suffice; no additional browser, SSH service or security-policy changes are required. Clean temporary copies after testing. Stop repeating an unsupported interface after two attempts and choose a driver using the collected evidence. Reuse valid Office evidence only when its DLL hash still matches; frontend changes focus on the final EXE and maintenance on both systems.

Driver basis: [Playwright WebView2 documentation](https://playwright.dev/dotnet/docs/webview2).

## 自动化进程清理 / Automation process cleanup

本次修订的双架构结果及边界见[清理验证记录](office-automation-cleanup-validation.md)。 / See the [cleanup validation record](office-automation-cleanup-validation.md) for dual-architecture results and limits.

测试脚本使用 `tests/common.ps1` 的共享清理入口。Word 需要明确保存策略时通过 `Invoke-OotOfficeQuit` 传入 by-reference 参数，不直接调用 `Quit(0)`。失败路径同样释放 COM 引用；释放引用与应用退出分别验收。混合组与重命名测试在创建自动化实例后立即记录 PID、启动时间，并保存独立清理结果。

Use the shared helpers in `tests/common.ps1`. When Word needs an explicit save policy, `Invoke-OotOfficeQuit` supplies its by-reference argument; do not call `Quit(0)` directly. Release COM references on failure as well as success, and verify application exit independently. Mixed-group and rename tests record PID/start time immediately after automation creation and save separate cleanup results.

终结清理可能收到同一 RCW 的多个别名。`IsComObject` 检查和释放操作都应在 `InvalidComObjectException` 保护内；已释放的别名不应中断后续清理。异常清理回归会覆盖重复引用。混合组命令回归先将自有窗口放入物理工作区，并按 HWND 确认前台；这不计作真实鼠标点击或拖动验收。

Terminal cleanup may receive aliases of the same RCW. Protect both `IsComObject` and release with the `InvalidComObjectException` handler so a disconnected alias cannot interrupt cleanup. The failure-cleanup regression covers duplicate references. Mixed-group command checks place owned frames inside the physical work area and verify foreground by HWND; this does not count as physical click or drag acceptance.

正常文件打开可能带出 Word 的旧自动恢复文档。文档数量保护失败时先保留现场；仅在当前进程身份、作业试件路径及精确测试内容均有证据时备份并正常关闭恢复试件，不因标题“已自动恢复”就认定没有用户内容。复测另用新 jobId。

A normal file launch can also restore an older Word recovery document. Preserve the scene if the document-count guard fails. Back up and normally close a recovered trial only with evidence for the current process identity, job fixture path and exact test content; an “AutoRecovered” title alone does not establish ownership or absence of user data. Retest with a fresh jobId.

`Stop-OotOwnedEmptyOffice` 仅处理匹配 PID、启动时间、宿主、唯一实例且无窗口、文档或受保护视图的本轮试件。观察期间只释放本次取得的 COM 引用，避免使调用者的共享 RCW 失效。未知内容保留为 `preserved`，检查失败记录为 `failed`，不强制结束 Office。客机恢复未保存试件还需原 jobId、进程身份与精确测试标记相符。

`Stop-OotOwnedEmptyOffice` only handles this run's matching PID/start time and host, with one instance and no windows, documents or protected views. Observers release only their acquired COM references, preserving a caller's shared RCW. Unknown content is `preserved`, inspection failures are `failed`, and Office is never force-terminated by this helper. Guest recovery of unsaved fixtures additionally requires the original job, process identity and exact marker.

`tests/office-automation-cleanup-runtime.ps1` 在真实 Office 注入客户端异常，验证三宿主空进程退出、错误启动时间保护，以及未保存 Word 文档的保留和随后自有试件的正常关闭。它随固定 x86 QA 包传入客机。相关修订仅影响开发验证，不修改插件 DLL 或已发布安装包。

`tests/office-automation-cleanup-runtime.ps1` injects client failures in real Office and checks three-host empty-process exit, mismatched-start-time protection, and preservation followed by owned cleanup of an unsaved Word fixture. It travels in the fixed x86 QA package. These changes affect development validation, not the add-in DLL or published installers.

## Dense tab regression / 密集标签回归

Run `tests/dense-tabs-process-runtime.ps1` per Office host and architecture. The child creates unique saved fixture copies, checks three/four reserved rows, switches a final-row tab and verifies manual width. The parent checks Office exit after the automation client releases all references. Sixteen files form the normal matrix; `-DocumentCount 40` is a focused compression stress check. Never reuse a failed result as a pass.

分别按宿主和位数运行 `tests/dense-tabs-process-runtime.ps1`。子进程创建唯一目录中的已保存副本，检查三行、四行预留空间、末行标签切换及手动宽度；父进程等待自动化客户端释放引用后独立核对 Office 退出。常规矩阵使用 16 份，`-DocumentCount 40` 用于专项压缩压力测试；失败证据保留。

The default input driver sends bounded synchronous messages to the identified fixture tab HWND and populates native hit rectangles even if the window is occluded. It does not prove physical mouse input or foreground acceptance. The default message driver restores the PID-verified fixture and checks plugin selection without requiring foreground. Optional `-PhysicalInput` first establishes foreground through PID- and fixture-root-checked caption input, reuses an already-owned foreground, and withholds clicks when hit testing finds another root. Keep driver failures and runtime behavior distinct. Guest operation IDs additionally prevent stale preflight/recovery reports within one job from satisfying a new operation.

默认驱动向已识别的试件标签 HWND 发送有超时保护的同步消息，并在被遮挡时刷新原生命中区域；这不证明物理鼠标和前台验收。默认消息驱动恢复核实 PID 的试件并核对插件选择，不要求取得前台。可选 `-PhysicalInput` 通过核对 PID 和试件根窗口的标题栏输入建立前台，已有自有前台直接复用，在命中其他根窗口时停止点击。驱动失败和产品行为分别记录。客机 operationId 还用于防止同一 job 内旧预检或恢复回执冒充本次操作结果。
