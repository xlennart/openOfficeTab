# 32 位 Office 虚拟机回归 / x86 Office VM regression

## 简体中文

### 固定入口

`scripts/test-office-x86-vm.ps1` 是宿主机入口，`tests/vm/office-runtime-job.ps1` 是客机串行执行器。默认使用项目约定的 VMware 虚拟机；`VMX`、`Vmrun` 和 `CredentialPath` 可显式覆盖。凭据独立保存在桌面用户的 `%USERPROFILE%\AppData\Local\openOfficetab.Development\office-x86.credential.xml`，由当前用户的 Windows DPAPI 加密，目录仅允许该用户和 SYSTEM 访问，不随构建目录清理，不进入 Git、日志、请求清单或发行包。

本机凭据尚未初始化时，只需在真实桌面用户的 PowerShell 中执行一次：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/set-office-vm-credential.ps1
```

用户在系统凭据提示中输入测试虚拟机账号。调用本流程时不提供明文密码参数，不得自动从历史聊天恢复密码。已有加密记录可通过 `-FromCredentialFile` 导入；另一个 Windows 用户或机器需要重新初始化。VMware 的 `vmrun` 接口仍需要在短暂的子进程参数中接收凭据；流程不保存或回显该完整命令行，错误输出会脱敏。

### 每轮执行

先完成两架构构建、管理中心和统一包，使用唯一 jobId。预检可以与随后 Run 使用同一个 jobId；一旦有运行结果，重测必须使用新 jobId。

```powershell
$job = 'release-x86-' + [DateTime]::UtcNow.ToString('yyyyMMddTHHmmss')
$delivery = 'delivery/release-candidate'
& ./scripts/test-office-host-preflight.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/test-office-x86-vm.ps1 -Action Preflight -JobId $job
# 在 PowerShell 中调用脚本可向 -Stages 传入数组 / Call from PowerShell to pass a stage array.
& ./scripts/test-office-x86-vm.ps1 -Action Run -JobId $job -Stages 'tab-customization-Word','lifecycle-Word' -DeliveryDirectory $delivery
```

预检核对 VMware Tools、已解锁的交互桌面、session、DPI、现有 Office/管理中心进程及睡眠策略。开机遇到 Windows 更新时保存启动画面并停止测试，等待更新自然完成；已获授权时可从本机 DPAPI 记录定向登录或解锁固定测试虚拟机；不得启用明文自动登录，成功后重新预检。Tools 成功、API 能连接或旧结果文件均不算 Office 验收。不能强制重置虚拟机。

Run 默认使用 `focused` 并要求填写 `-Stages`。上例只执行 Word 标签外观与生命周期，加上统一安装、实际 Office 位数、载荷哈希和注册检查。可选阶段包括 `tab-customization-<应用>`、`lifecycle-<应用>`、`dense-<应用>`（应用为 Word、Excel、PowerPoint），以及 `automation-cleanup`、`save`、`language`、`ribbon-icons`、`mixed-office`、`mixed-office-automatic`、`powerpoint-live-rename`、`center-entry-and-exit`、`repair`、`maintenance`。`maintenance` 同时检查修复、保留设置卸载和重装。重大架构调整时，使用 `-Suite full` 并省略 `-Stages`。

Run 自动执行宿主 Office 进程预检。客机就绪后串行执行短任务，以本轮操作标识写检查点，回传带中文标记的证据，按长度和 SHA-256 核验后才上传候选包。任务由固定执行器持有互斥锁，唤醒请求在 finally 中释放。

完整套件另串行运行 `tests/mixed-office-runtime.ps1 -Architecture x86` 与 `tests/powerpoint-live-rename-runtime.ps1 -Architecture x86`，分别检查三宿主混合组、共享宽度、整组窗口行为，以及普通/Strict PPTX 的原生重命名弹窗、原窗口保留、退出后内容和格式。对应脚本随 QA 包传入；阶段未运行或被预检阻塞时，不计为通过。

专项复测使用 `-Suite mixed-office`，仅在统一 EXE 与 DLL 哈希相同时联合复用已通过的常规生命周期证据，原失败轮保留。`-Action Inspect -JobId <当前任务>` 只回收运行中客机的原生/UIA 状态，不启动已关机虚拟机；输出仍属于私有证据。

两次连续传输错误、心跳停止（默认 90 秒，可通过 `-HeartbeatTimeoutSeconds` 调整）或超过任务时限会结束等待。宿主机记录 `interruption.json` 并尝试截图，保留最近一次真实报告与已通过的检查点。此状态表示当前任务不可继续等候，无需自动重置客机。连接恢复后先用原 `JobId` 执行 `-Action Collect`。没有终态时，修复环境后以新 `JobId` 执行 `-Action Run -ResumeFromJobId <原任务>`，继续使用同一候选目录。宿主机轮询时在 `resume-checkpoint.json` 保存已收到的阶段，客机硬停后仍可复用。续跑只接受同一虚拟机、EXE、ZIP、两种 DLL、实际 Office/Windows 环境及阶段输入的通过记录。报告将跳过的原通过项记为 `reused`，保留原运行 ID 和进程证据；终态回收仍按证据索引验文件大小和哈希。旧报告没有检查点时，使用具体专项补测并在发版核对时引用原证据。

如果前台自动输入明确失败，补测可加 `-OfficeFocusWaitSeconds 90`。等脚本打印混合组阶段后查看来宾画面，只点本轮测试文档。执行器仅接受已核对的 Office 窗口和 PID，并继续实际分组断言。已通过的阶段不因锁屏、驱动遮挡或传输中断而重跑。锁屏或未知进程在上传前阻塞。

文件名排序专项用 `-Suite group-sort`，可用 `-SortHosts` 指定需补测的宿主。实际操作标签右键菜单，检查扩展名前的数字顺序、当前文档、另一组顺序和 Office 进程退出。`-ProbeWordWorkspace` 只在固定来宾的 Word 试件中记录导航窗格几何与透明效果取样，并恢复临时设置。专项结果仍绑定实际载荷哈希。

使用 `-Suite word-appearance` 单独复测 Word 的融合和灰色独立标签。专项记录点击按下、切换成功后的屏幕取色。`-WordOfficeTheme black` 在客机启动 Word 前暂将 Windows 应用配色切为深色、Office 主题切为跟随系统，测试收尾恢复两项原设置。

管理中心受影响时，由宿主机验证相关 UI 和窗口尺寸。客机入口检查排除 Tauri 的隐藏调整窗口，不冒充完整界面回归；COM/原生消息测试不证明人工鼠标拖动手感，未保存取消事件也不代表每个保存对话框按钮。

### 结果、复测和收尾

本机证据位于 `artifacts/runtime-vm/<jobId>/`。`request.json` 绑定版本及输入哈希；`result.json` 列出每阶段结果、PID、启动时间和退出码；`evidence-index.json` 为非空结果文件列出长度与 SHA-256。宿主机逐文件取回并验证，不依赖容易失败的客机打包，也不尝试下载空文件。

```powershell
# 取回中断任务已完成的结果，不重新执行测试
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/test-office-x86-vm.ps1 -Action Collect -JobId $job

# 仅恢复该轮明确拥有且未编辑的公开测试文件，原失败结果不改为通过
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/test-office-x86-vm.ps1 -Action RecoverFixtures -JobId $job

# 对已经收集且没有 Office/管理中心残留的任务清理临时副本
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/test-office-x86-vm.ps1 -Action Cleanup -JobId $job

# 仅正常关机；存在 Office/管理中心进程时拒绝
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/test-office-x86-vm.ps1 -Action Shutdown -JobId $job
```

Run 通过后自动取回证据、清理本轮客机目录并正常关机；使用 `-KeepVMRunning` 可暂留客机供连续任务使用。失败时保留现场，先 Collect，再检查本轮所有权明确的进程和文件；不能把关闭窗口等同于进程退出，也不能为维护而结束未知进程。保留固定执行器和本机受保护凭据，只删除本轮临时目录。

### 已固化的故障处理

| 现象 | 处理 |
| --- | --- |
| 构建清理后找不到旧凭据 | 使用用户开发目录的持久加密记录，预检先验证；不在 `build/credentials` 寻找长期入口。 |
| Windows 更新或登录界面 | 阻塞 GUI 测试；等待更新；按授权定向登录后重新 Preflight，不盲发按键。 |
| ZIP 没有保留空目录 | 执行器解压后明确创建 `package/artifacts`。 |
| VMware 拒绝覆盖已有文件 | 固定执行器先核对归属和哈希；任务输入仅替换本轮路径，下载使用唯一临时文件再原子替换。 |
| 文件不存在返回非零退出码 | 将明确的不存在视为预检状态，区分真实传输失败；同一接口失败最多两次。 |
| 保存测试文件正常锁定 | Office 退出后再核对哈希和 XML；PID 必须同时匹配启动时间。 |
| 重复读取到旧结果 | 唯一 jobId、请求/结果身份匹配、输入与证据哈希；不覆盖已有运行证据。 |

## English

### Stable entry points

Use `scripts/test-office-x86-vm.ps1` on the host and `tests/vm/office-runtime-job.ps1` as the fixed serial guest executor. The default targets the project's VMware x86 Office VM; `VMX`, `Vmrun` and `CredentialPath` can be overridden. Credentials live outside the repository/build tree at `%USERPROFILE%\AppData\Local\openOfficetab.Development\office-x86.credential.xml`, protected by the desktop user's DPAPI and an ACL for that user and SYSTEM. They never enter logs, manifests, Git or release packages.

Run `scripts/set-office-vm-credential.ps1` once from the real desktop user's PowerShell and enter the VM account in the credential prompt. An existing encrypted record can be imported with `-FromCredentialFile`. Do not pass plaintext passwords to these scripts or automatically recover them from chat history. Another user/machine must initialize its own record. VMware's `vmrun` interface still receives credentials in a short-lived child-process argument; the workflow never saves/echoes that complete command line and redacts errors.

### Run and coverage

Build/package both Office architectures first. Use the commands above with a unique jobId; Preflight and its following Run may share an ID, but retests need a fresh one after runtime evidence exists.

Preflight checks VMware Tools, the unlocked interactive desktop, session, DPI, existing Office/center processes and sleep policy. A Windows-update screen blocks testing until completion; when authorized, use the local DPAPI record for targeted login/unlock of the fixed test VM, then rerun Preflight. Never enable plaintext automatic login. Tools connectivity and old result files are not Office acceptance. Never force-reset the VM.

Run defaults to `focused` and requires `-Stages`. The example runs Word tab customization and lifecycle, along with unified installation, actual Office architecture, payload hash and registration checks. Use `tab-customization-<app>`, `lifecycle-<app>` or `dense-<app>` with Word, Excel or PowerPoint. Other stages are `automation-cleanup`, `save`, `language`, `ribbon-icons`, `mixed-office`, `mixed-office-automatic`, `powerpoint-live-rename`, `center-entry-and-exit`, `repair` and `maintenance`. Maintenance includes repair, settings-preserving uninstall and reinstall. For major architecture changes use `-Suite full` and omit `-Stages`.

Run automatically checks for residual host Office processes. After guest readiness, a short serial probe writes a checkpoint bound to its operation ID and returns evidence with a Chinese marker. File lengths and SHA-256 values must match before candidate upload. A mutex serializes guest jobs and finally releases each job's wake request.

The full suite also runs `tests/mixed-office-runtime.ps1 -Architecture x86` and `tests/powerpoint-live-rename-runtime.ps1 -Architecture x86`. They check three-host mixed groups, shared widths and group window behavior, plus native regular/Strict PPTX rename dialogs, retained editing windows, and post-exit content/format. Both scripts travel in the QA overlay. Unrun or preflight-blocked stages do not count as passed.

Use `-Suite mixed-office` for focused retests only with identical unified EXE/DLL hashes and matching passed lifecycle evidence; retain original failed runs. `-Action Inspect -JobId <current-job>` collects native/UIA state from a running guest without starting a stopped VM. Its output remains private evidence.

Two consecutive transfer errors, a stopped heartbeat (90 seconds by default, adjustable with `-HeartbeatTimeoutSeconds`), or the job deadline end the wait. The host writes `interruption.json` and attempts a screenshot while retaining the last real report and passed checkpoints. It leaves the guest available for recovery. Once transport is restored, run `-Action Collect` with the original `JobId` first. If it has no terminal result, resolve the blocker, then use `-Action Run -ResumeFromJobId <previous-job>` with a new job ID and the same candidate directory. The host records already received stages in `resume-checkpoint.json` so they remain available if the guest stops. Reuse matches the VM, EXE, ZIP, both DLLs, Office/Windows environment and stage inputs. Reports mark prior passes as `reused` with the original job and process evidence. Terminal collection still verifies length and hashes against the evidence index. For older reports without a checkpoint, run the relevant focused suite and cite the earlier evidence in the release record.

After an explicit foreground-driver failure, use `-OfficeFocusWaitSeconds 90` for a targeted fallback. Once the runner reports the mixed-group stage, inspect the guest and click only its owned test document. The test confirms the exact Office frame and PID before continuing the actual grouping assertions. Resolve locked desktops and unknown processes before any payload upload.

Use `-Suite group-sort` for focused file-name sorting and `-SortHosts` to select hosts for a retest. The test selects the tab context-menu command and verifies numeric suffix order, the active document, the order in another group, and Office process exit. `-ProbeWordWorkspace` records navigation pane geometry and transparency samples with the guest's Word fixtures and restores temporary settings. Results remain bound to the loaded payload hash.

Use `-Suite word-appearance` to retest blended and gray separate tabs in Word. The test samples the screen while the tab is pressed and after the switch. `-WordOfficeTheme black` temporarily sets the guest’s Windows app mode to dark and Office to follow the system, then restores both preferences after the test.

When the management center is affected, verify the relevant UI and window sizes on the host. Guest center entry checks exclude Tauri's hidden resize window. API/native-message tests do not establish physical drag smoothness or every save-dialog button.

### Evidence and cleanup

Evidence is stored at `artifacts/runtime-vm/<jobId>/`. Requests bind release and input identities; results retain stage outcomes, PIDs, start times and exit codes. The nonempty-file evidence index supplies lengths and SHA-256 values verified after download. Collection avoids guest archive creation and empty-file transfers.

Use Collect to retrieve completed interrupted work without rerunning it. RecoverFixtures closes only this job's unique, saved public fixtures and preserves the failed result. On success, Run collects and verifies evidence, removes only its guest run directory and requests normal shutdown; `-KeepVMRunning` leaves the VM available. Failure retains the scene. Collect first, inspect owned processes/files, then Cleanup and Shutdown when safe. Window closure and process exit are separate checks. Never terminate unknown processes. Preserve the fixed executor and protected credential record.

The reusable workflow explicitly creates output directories after extraction, handles VMware's no-overwrite behavior and negative existence status, uses atomic host downloads, rejects stale job identities, and binds process checks to both PID and start time. Retry the same failing interface at most twice, preserve the failure, and choose a supported driver or report a real blocker.
