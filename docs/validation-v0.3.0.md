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
- 宿主 Windows 11 企业版 10.0.26300、Office 16.0.20527.20196 x64：最终 EXE 的安装/真实注册、三宿主生命周期、保存和退出后内容、中英/自动语言、功能区加载、混合组和普通/Strict PPTX 改名通过。本轮未追加完整管理中心界面矩阵或 40 文档人工验收。
- On host Windows 11 Enterprise 10.0.26300 / Office 16.0.20527.20196 x64, the final EXE passed installation/real registration, three-host lifecycle, saving and post-exit content, Chinese/English/automatic language, Ribbon load, mixed groups and regular/Strict PPTX rename. The complete center UI matrix and 40-document manual acceptance were not repeated.
- VMware Windows 11 企业版评估版 LTSC 10.0.26100、Office 16.0.20625.20142 x86：任务 `v030stable-20261203-01` 已通过最终 EXE 安装、架构选择、清理、三宿主生命周期、保存和退出后内容、语言及功能区；密集标签阶段因前台保护中断，原失败保留。后续同 EXE/DLL 专项结果单独记录。
- VMware Windows 11 Enterprise Evaluation LTSC 10.0.26100 / Office 16.0.20625.20142 x86: job `v030stable-20261203-01` passed final-EXE installation, architecture selection, cleanup, three-host lifecycle, saving/post-exit content, language and Ribbon before dense-tab foreground protection stopped that run. Focused same-EXE/DLL results are recorded separately.
- 最终 ZIP 相比实机任务初始输入仅修订两份双语 README，逐项解压比较证明所有运行载荷完全相同；最终包重新通过载荷及哈希检查。
- Only the two localized README entries changed between the runtime ZIP input and final ZIP. Per-entry comparison verified identical runtime payloads; the final package passed payload/hash checks again.

## 边界 / Limits

- 默认密集标签专项使用定向同步窗口消息，不等同于物理鼠标点击或拖动；物理输入仍保留前台与遮挡保护。已启动任务安全收尾，原失败与复测不合并改写。
- Dense-tab automation targets owned HWNDs with synchronous messages. It does not prove physical clicking/dragging; actual mouse input retains foreground/occlusion protection. Already-started jobs finish safely; original failures remain separate.
- 功能区未启用全部 UI 错误报告；无错误弹窗不代表所有 Office 版本兼容。未重复完整管理中心视觉矩阵、其他 Office 构建或 ARM64；不宣称间歇性问题的根因或所有后台残留均已解决。
- Full Ribbon UI-error reporting was not enabled; no dialog does not establish compatibility with every Office version. The full center visual matrix, other Office builds and ARM64 were not repeated. No claim is made that every intermittent issue or background-process cause is resolved.

发行准备阶段尚未公开附件。仅在冻结提交 CI 通过及两端草稿一致后发布；匿名下载、OSS 备份和 latest 的实际结果在发布后补充于主分支本记录。

Assets are not public at this preparation stage. Publication requires green CI for the frozen commit and matching drafts. Anonymous downloads, OSS backup and actual latest results are added to this record on main after publication.
