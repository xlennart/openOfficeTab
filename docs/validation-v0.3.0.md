# 0.3.0 验证 / Validation

## 交付身份 / Release identity

| 文件 / File | 字节 / Bytes | SHA-256 |
| --- | ---: | --- |
| openOfficetab-0.3.0-setup-x64.exe | 5095424 | `70797cf425dba61fada77bb7558549cf50176cf4421451b863b074713773776b` |
| openOfficetab-0.3.0-win-x64.zip | 3014199 | `9ab492de6206637a0e8a0786b857116d1d53146faa8ab805a24d6a48f24ec1d6` |

- x64 DLL: `4dedaf729c69cfc6cbb5ef964da0917d352cc6d10143748ee5e22dd6c5a5c859`
- x86 DLL: `c425fe1c53bd84908bb8ae49e257103402f7850807760074ad52961d4e6b66a8`

## 验证策略 / Validation scope

- 0.3.0 与 Beta.4 核心实现一致，正式版更新版本标识并包含 Beta.4 发布后主分支补充的英文文档列表提示。用户于 2026-12-03 要求避免重复验证；沿用 [Beta.4](validation-v0.3.0-beta.4.md) 的功能验收，不把旧哈希证据改绑到本版。
- Core implementation matches Beta.4, with stable version identities and the English document-list tooltip added to main after Beta.4. On 2026-12-03 the user requested avoiding redundant tests. Beta.4 functional acceptance is reused without relabeling its hashes as this release.
- 本版已完成双架构编译、原生回归、功能区契约、双语词条、共享服务、最终 EXE/ZIP 双载荷和内嵌自校验、路径/许可、SHA-256 与 RSA 更新签名检查；已知本机凭据及私钥值扫描通过，不记录敏感值。沙箱令牌下 IPC 回归失败保留，真实用户令牌复测通过。
- This release passed both native builds/regressions, Ribbon contracts, bilingual catalogs, shared services, final EXE/ZIP embedded-payload checks, paths/licenses, SHA-256 and RSA update signatures. Known local credential/private-key value scans passed without logging values. The sandbox-token IPC failure is preserved; normal-user-token retesting passed.
- 宿主 Windows 11 企业版 10.0.26300、Office 16.0.20625.20142 x64：最终 EXE 的安装/真实注册、三宿主生命周期、保存和退出后内容、中英/自动语言、功能区加载、混合组和普通/Strict PPTX 改名通过。本轮未追加完整管理中心界面矩阵或 40 文档人工验收。
- On host Windows 11 Enterprise 10.0.26300 / Office 16.0.20625.20142 x64, the final EXE passed installation/real registration, three-host lifecycle, saving and post-exit content, Chinese/English/automatic language, Ribbon load, mixed groups and regular/Strict PPTX rename. The complete center UI matrix and 40-document manual acceptance were not repeated.
- VMware Windows 11 企业版评估版 LTSC 10.0.26100、Office 16.0.20625.20142 x86：任务 `v030stable-20261203-01` 已通过最终 EXE 安装、架构选择、清理、三宿主生命周期、保存和退出后内容、语言及功能区；密集标签阶段因前台保护中断，原失败保留。后续同 EXE/DLL 专项结果单独记录。
- VMware Windows 11 Enterprise Evaluation LTSC 10.0.26100 / Office 16.0.20625.20142 x86: job `v030stable-20261203-01` passed final-EXE installation, architecture selection, cleanup, three-host lifecycle, saving/post-exit content, language and Ribbon before dense-tab foreground protection stopped that run. Focused same-EXE/DLL results are recorded separately.
- 最终 ZIP 相比实机任务初始输入仅修订两份双语 README，逐项解压比较证明所有运行载荷完全相同；最终包重新通过载荷及哈希检查。
- Only the two localized README entries changed between the runtime ZIP input and final ZIP. Per-entry comparison verified identical runtime payloads; the final package passed payload/hash checks again.

## 边界 / Limits

- 默认密集标签专项使用定向同步窗口消息，不等同于物理鼠标点击或拖动；物理输入仍保留前台与遮挡保护。已启动任务安全收尾，原失败与复测不合并改写。
- Dense-tab automation targets owned HWNDs with synchronous messages. It does not prove physical clicking/dragging; actual mouse input retains foreground/occlusion protection. Already-started jobs finish safely; original failures remain separate.
- 功能区未启用全部 UI 错误报告；无错误弹窗不代表所有 Office 版本兼容。未重复完整管理中心视觉矩阵、其他 Office 构建或 ARM64；不宣称间歇性问题的根因或所有后台残留均已解决。
- Full Ribbon UI-error reporting was not enabled; no dialog does not establish compatibility with every Office version. The full center visual matrix, other Office builds and ARM64 were not repeated. No claim is made that every intermittent issue or background-process cause is resolved.

## 正式发行 / Publication

- 源码与标签：`a889fcd215c5c30ac54ec4e493d3c76cb8862d16` / `v0.3.0`，两端 main/tag 发行前逐一核对。冻结提交 [CI 47082691534](https://github.com/xlennart/openOfficeTab/actions/runs/47082691534) 全部成功后才公开。
- Source/tag: the SHA and tag above were verified on both remotes before publication. The frozen-source CI passed before assets became public.
- 宿主最终 DLL 的 Word/Excel/PowerPoint 各16文档专项通过三/四行、末行消息切换、220 DIP手动宽度和独立进程退出。初次前台保护失败不改写；改用定向消息后分别通过，非物理输入结论。
- The final host DLL passed three/four-row layout, final-row message switching, 220-DIP manual widths and independent exit in each Office app with sixteen documents. Initial foreground-protection failures remain; successful message-driver reruns do not prove physical input.
- VMware 同 EXE/DLL 专项 `v030stable-20261203-02` 的14阶段全部通过：安装/注册、清理、功能区、三宿主多行、混合组、改名、中心入口与退出、修复、保留设置卸载和重装。两轮证据逐件核对长度/哈希；原失败保留。02 临时客机目录清理通过，唤醒请求释放，正常关机并独立确认已关闭；01失败轮证据保留。
- All fourteen focused stages in VMware job 02 passed on the same EXE/DLL: installation/registration, cleanup, Ribbon, multirow tabs in three hosts, mixed groups, rename, center entry/exit, repair, settings-preserving uninstall and reinstall. Both jobs' evidence was verified per file. Job 02 temporary guest files were cleaned, wake requests released, and normal shutdown independently confirmed; failed job 01 remains preserved.
- [GitHub](https://github.com/xlennart/openOfficeTab/releases/tag/v0.3.0) 与 [CNB](https://cnb.cool/xlennart/openofficetab/-/releases/tag/v0.3.0) 均非草稿、非预发布，stable latest 的匿名公开页面指向0.3.0。两端八个附件完整匿名下载、长度、SHA-256及RSA更新签名通过。CNB匿名元数据API返回401，未当成匿名API通过。
- GitHub/CNB are public stable releases. Anonymous latest-page redirects identify 0.3.0; all eight complete asset downloads passed size/hash/signature checks. CNB's anonymous metadata API returned 401, separately from successful public pages/downloads.
- 经用户明确允许沿用现有Bucket少量按量费用，将相同四文件备份至 [OSS版本目录](https://openofficetab-xlennart.oss-cn-chengdu.aliyuncs.com/releases/v0.3.0/SHA256SUMS.txt)，逐件匿名校验后最后更新stable latest。没有新建Bucket或服务。客户端正式/Beta通道实查均返回0.3.0；OSS仍为最后兜底，签名和哈希检查未放宽。
- With explicit approval for small existing-bucket usage charges, the same four files were mirrored to OSS and anonymously verified before updating stable latest. No bucket/service was created. Live Stable and Beta client checks both returned 0.3.0; OSS remains last, with signature/hash requirements intact.

### 环境版本更正 / Environment correction

最终 Ribbon 实机记录证明宿主 Office 已更新至 **16.0.20625.20142 x64**。最初发行说明沿用了旧的16.0.20527.20196基线，在线说明现已更正；已发布EXE/ZIP及签名清单保持原字节，ZIP安装说明和签名说明中的旧环境号应以本记录为准。此更正不改变软件功能或验证结果。

Final Ribbon runtime records establish host Office **16.0.20625.20142 x64**. Initial notes reused the older 16.0.20527.20196 baseline; online notes are corrected. Published EXE/ZIP and signed manifests remain byte-for-byte unchanged; this record corrects the old environment number in packaged/signed notes. Software behavior and test outcomes are unchanged.
