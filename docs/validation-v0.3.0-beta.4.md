# 0.3.0-beta.4 验证记录 / Validation record

2026-12-01：已在 GitHub 与 CNB 同步公开为预发布版，正式 latest 保持 0.2.3。 / Published on GitHub and CNB as a prerelease; stable latest remains 0.2.3.

## 载荷 / Payloads

| File | SHA-256 |
| --- | --- |
| Unified EXE | `56e6106132e676cb6199b8cbc50653e182666255803e187bf4f53d55b2bf7d59` |
| ZIP | `3a07ad1bb0ed08b0f67ec74bec472cc1db1275a62e22103c114a315925f9b691` |
| x64 DLL | `625466EAE924E08BA23CE297BEE7D61B305FBA59B218F966D5B6A362F5E64107` |
| x86 DLL | `F50648022A01EBE668A758B6A172B88EA2FB1776270A29E82B6B7EF7C408EB9A` |

EXE 5,094,912 bytes; ZIP 3,014,330 bytes. The Beta manifest binds the EXE version, size and hash using RSA-SHA256. / Beta 清单以 RSA-SHA256 绑定安装器版本、大小与哈希。

## 离线 / Offline

- 最终源码两架构完整原生回归通过；覆盖 2–6 行分配、手动宽度优先、生产绘图与命中、临时 OLE 停放的绑定保留及窗格销毁隐藏。两架构 DLL 导出与 COM ABI、功能区契约检查通过。
- Both complete native suites passed, including two-to-six-row allocation, manual-width priority, production rendering/hit tests, retained bindings during temporary OLE parking and hiding detached displays on pane destruction. Both DLL export/COM ABI and Ribbon contract probes passed.
- 共享服务 81 项、PowerShell 服务 52 项及诊断时间线、中英文词条检查通过。最终 EXE/ZIP 双载荷、内嵌自校验、路径与许可、哈希和签名通过；已知本机凭据与更新私钥值扫描通过，不记录敏感值。
- The 81 shared-service checks, 52 PowerShell checks, diagnostic timeline and bilingual catalog checks passed. Final EXE/ZIP dual-payload self-verification, paths, licenses, hashes and signature passed. Known local credential/private-key value scans passed without logging secrets.

## 实机 / Runtime

- 宿主机最终 x64 DLL 在 Word、Excel、PowerPoint 各打开 16 份独立已保存副本，核对三行与四行的真实预留高度、末行标签切换、220 DIP 手动宽度和独立进程退出，均通过。任务：Word `1be8b41c933b4d8c92ce7084f3f4c871`，Excel `aee45932e8c1458bb43ae98f542f17e0`，PowerPoint `91f720227e8f44cda0ffc3991d945694`。
- The final x64 DLL passed three/four reserved rows, final-row switching, a 220-DIP manual preference and independent process exit with sixteen saved copies in each Office host. Job identities are listed above.
- Windows 11 企业版 10.0.26300、Office 16.0.20527.20196 x64：最终统一安装、加载、三宿主生命周期、保存及退出后内容、中英/自动语言、混合组及普通/Strict PPTX 改名通过。首轮混合组还原失败保留；同 DLL 专项复测通过，不宣称已确认间歇状态的唯一根因。
- Windows 11 Enterprise 10.0.26300 with Office 16.0.20527.20196 x64: final installation/load, three-host lifecycle, saving/post-exit content, Chinese/English/automatic language, mixed groups and regular/Strict PPTX rename passed. The first mixed restore failure remains; a same-DLL focused retest passed without establishing its unique intermittent cause.
- 最终管理中心任务 `d5f92b3661ec40f5bd66c82bf93fa399` 通过双语、自动语言、默认/最小尺寸、设置引导取消和确认、行数与单行滚动偏好、通道及退出检查；双语更新窗、修复、保留设置卸载、重装与真实注册通过。设置已恢复。
- Final center job `d5f92b3661ec40f5bd66c82bf93fa399` passed bilingual/automatic language, default/minimum sizes, guide cancel/apply, row-limit/scrolling preferences, channels and exit. Bilingual update windows, repair, settings-preserving uninstall/reinstall and real registration passed; preferences were restored.
- VMware Windows 11 企业版评估版 LTSC 10.0.26100、Office 16.0.20625.20142 x86：同 EXE/DLL 的 `v030b4-20261201-05` 已通过安装、三宿主生命周期、保存、语言、功能区与三/四行检查，混合组还原阶段失败；`v030b4-20261201-06` 专项 14 阶段全部通过，覆盖三宿主多行、混合组、改名、中心入口和安装维护。两轮联合取证，逐件长度和哈希核对通过；失败不改写为通过。临时目录清理及正常关机已完成，并独立确认关闭。
- VMware Windows 11 Enterprise Evaluation LTSC 10.0.26100 with Office 16.0.20625.20142 x86: same-EXE/DLL job `v030b4-20261201-05` passed installation, three-host lifecycle, saving, language, Ribbon and three/four-row checks before failing mixed restore. All fourteen focused stages in `v030b4-20261201-06` passed, including multirow tabs, mixed groups, rename, center entry and maintenance. Evidence combines the two runs with per-file size/hash verification; original failures remain. Temporary job cleanup and normal shutdown completed, with power-off independently confirmed.
- 用户在最终 x64 DLL 上亲自确认 40 份 Excel 测试副本的四行、末行切换与手动调宽均正常；这是用户报告的人工验收，区别于自动化结果。
- The user personally confirmed four rows, final-row switching and manual resizing with forty Excel copies on the final x64 DLL. This is user-reported manual acceptance, separate from automation.

## 失败与边界 / Failures and limits

- 保留开发候选的全部失败：把临时停放容器当作正式窗格的原型已撤回，没有发布；最终实现只接入已核实祖先链并保留受寿命钩子保护的原绑定。旧 DLL 的测试结果不改绑到最终载荷。
- Failed development candidates remain recorded. The prototype that adopted a parking host as a pane was withdrawn and was never published. The final implementation adopts only verified ancestry and retains an existing lifetime-tracked binding. Earlier DLL results are not rebound to final payloads.
- 宿主物理鼠标驱动因同组窗口或非试件遮挡未通过，40 文档自动压力轮的后台停放、最小化及退出等待失败均保留，不计为通过；异步消息驱动也保留失败。最终多行切换采用有超时的同步原生窗口消息，刷新真实绘制命中区域；它证明标签消息路径，不冒充物理点击或跨行拖动。手动调宽还通过两架构生产绘图指针回归；实机宽度设置通过命令核对。
- Host physical mouse attempts failed the fixture/non-fixture occlusion guard. Forty-document automated stress failures involving background parking, minimized state and exit waiting remain failed, as do asynchronous-message attempts. Final multirow switching uses bounded synchronous native messages after populating production hit rectangles. It proves the tab message path, not physical clicks or cross-row dragging. Both native production-renderer pointer checks cover resizing; runtime width preferences use commands.
- 管理中心布局、语言与交互独立于 Office 实机矩阵。Office 账号界面截图仅在本机保存；未开启 Office 加载项 UI 错误报告，不以无弹窗声称完整兼容所有 Office 版本。
- Center layout/language/interaction acceptance is separate from Office runtime. Captures containing Office account UI stay local. Office add-in UI error reporting is not enabled; no dialog does not establish compatibility with every Office version.
- 未新增 OSS 对象或云反馈服务；本轮 Beta 不部署官网稳定版。issue #9 的报告者确认 Beta.3 无问题，已回复感谢并关闭；#8、#10 仍等待信息。
- No new OSS objects or cloud feedback services are introduced; this Beta does not deploy a stable website. Issue #9 was acknowledged and closed following the reporter's confirmation that Beta.3 works. Issues #8 and #10 still await information.

## 公开发行及后续检查 / Public release and follow-up checks

源码提交 `1573a0059867386942e6ad19107061c386f61a61`、标签 `v0.3.0-beta.4` 已同步两端，发行分支已快进合入 main。两个平台共八次匿名完整附件下载的大小与 SHA-256 全部匹配，两份 Beta 清单通过 RSA-SHA256 验签；两端正文与四附件在草稿阶段也已逐件核对。CNB 匿名 latest API 返回 401，不计作 API 成功；两端公开 latest 页面均仍指向 0.2.3。

Source commit `1573a0059867386942e6ad19107061c386f61a61` and tag `v0.3.0-beta.4` are synchronized across both platforms, with the branch fast-forwarded into main. All eight full anonymous asset downloads matched size/SHA-256 and both Beta manifests passed RSA-SHA256 verification. Draft notes and all four assets matched on both platforms. CNB's anonymous latest API returns 401 and is not counted as API success; both public latest pages remain on 0.2.3.

- [GitHub release](https://github.com/xlennart/openOfficeTab/releases/tag/v0.3.0-beta.4)
- [CNB release](https://cnb.cool/xlennart/openofficetab/-/releases/tag/v0.3.0-beta.4)

发布后的生产客户端通道核验遇到本机网络出口的 GitHub 匿名 API 额度耗尽（HTTP 403、remaining=0），Beta 发现暂退回稳定版 0.2.3；直接连接在本机不可达。这不是通道已通过的证据，自动发现依赖网络/API 可用性。匿名版本附件、签名均已验证，可从发行页直接下载；没有把凭据加入客户端，也没有更改系统代理。正式通道仍不被 Beta 升级。

The post-publication production-client check hit GitHub's anonymous API limit on the local network egress (HTTP 403, remaining=0); Beta discovery fell back to stable 0.2.3. Direct connectivity was unavailable locally. This is not a passed channel-discovery check: discovery depends on network/API availability. Anonymous versioned assets and signatures passed, and release-page downloads remain available. No credentials were added to the client and no system proxy was changed. Stable users are not upgraded to a Beta.

标签提交的 CI 在原生词条覆盖检查失败，原因是“文档列表”的短提示缺少英文词条；不是合并冲突。本机可复现。main 的后续提交补上 `Document list`，保持检查严格，未修改原标签或已发布附件。Beta.4 的英文界面中该短提示仍会回退中文，修订源码不冒充已发布载荷。后续 main 的 CI 结果见 [Actions](https://github.com/xlennart/openOfficeTab/actions)。

CI for the tagged commit failed native catalog coverage because the short document-list tooltip lacked an English entry; this was not a merge conflict and reproduced locally. A follow-up main commit adds `Document list`, preserving strict coverage checks and leaving the original tag/assets immutable. That short tooltip still falls back to Chinese in the published Beta.4 English UI; the source fix is not represented as part of the published payload. See [Actions](https://github.com/xlennart/openOfficeTab/actions) for subsequent main checks.
