# 0.3.0-beta.3 验证记录 / Validation record

2026-11-30：已在 GitHub 与 CNB 同步公开，均为预发布版，正式 latest 保持 0.2.3。 / Published on GitHub and CNB on 2026-11-30 as a prerelease; stable latest remains 0.2.3.

本轮修订范围是功能区图标兼容性及开发自动化清理，保留已有设置引导和混合组功能。下列结果绑定最终载荷；不使用 Beta.2 的不同 DLL 哈希声称本版实测通过。

This update changes Ribbon icon compatibility and development automation cleanup, retaining the setup guide and mixed groups. Results below bind the final payloads. Beta.2 evidence for different DLL hashes does not establish acceptance of this build.

## 最终载荷 / Final payloads

| File | SHA-256 |
| --- | --- |
| Unified EXE | `6d808efd36fbd40301af949becbd220aeb27555466e1deea11b9bc6caec92eaa` |
| ZIP | `effeaa6c80f8da352ebb79c9bf055746f4a6672197c937080000eb74889f8c26` |
| x64 DLL | `72B385EB2C808AC064827CB2FBFA95ED1C397B540C56D3CACA8D80EFA869882C` |
| x86 DLL | `1B7909731212938BE1EBFA842B8E599EC0587BB68472C7443222231DEF843186` |

## 已完成 / Completed

- 最终 EXE 与 ZIP 的双载荷、PE 架构、内嵌自校验、路径安全和私有治理资产排除通过；Beta 签名清单通过 RSA-SHA256 验签及安装器大小、哈希绑定。已知本机 OSS 凭据和更新私钥值扫描通过，未输出敏感值。
- Final EXE/ZIP payload, PE architecture, self-verification, safe-path and private-governance exclusion checks passed. The Beta manifest passed RSA-SHA256 verification and installer size/hash binding. Known local OSS credential/private-key value scanning passed without logging values.
- 版本调整前的两架构原生回归通过；最终 DLL 另通过两架构导出/COM ABI 及三宿主 XML、19 个按钮与稳定命令、标签、图片回调契约检查。中英文词条、示例文件、81 项共享服务及 38 项 PowerShell 检查通过。
- Both architecture native regressions passed before the version-only update. Final DLLs separately passed export/COM ABI and three-host XML/19-button/stable command, label and picture-callback contracts. Bilingual catalog, fixtures, 81 shared-service and 38 PowerShell checks passed.
- Windows 11 企业版 10.0.26300、Office 16.0.20527.20196 x64：最终安装器通过真实桌面安装和加载核验；Word、Excel、PowerPoint 生命周期、保存及退出后内容、中英/自动语言、图标、窗口内混合组、宽度同步、整组最小化/最大化/还原/移动/关闭与恢复，以及普通/Strict PPTX 重命名通过。两轮同 DLL 补测联合使用，原失败保留。
- Host Windows 11 Enterprise 10.0.26300, Office 16.0.20527.20196 x64: the final installer passed real-desktop installation/load checks, three-host lifecycle, saving/post-exit content, Chinese/English/automatic language, icons, in-window mixed grouping, shared widths, group minimize/maximize/restore/move/close/recovery and regular/Strict PPTX rename. Results combine same-DLL focused runs with original failures retained.
- 最终管理中心 job `6e35552485694b26847a20312e3f96db` 通过中英/自动、默认与最小尺寸、引导、反馈链接、更新通道和退出检查；更新弹窗双语、修复、保留设置卸载、重装及真实注册通过。测试进程退出，设置恢复。
- Final center job `6e35552485694b26847a20312e3f96db` passed Chinese/English/automatic language, default/minimum sizes, guide, feedback-link, channel and exit checks. Bilingual update windows, repair, settings-preserving uninstall/reinstall and real registration passed. Owned test processes exited and preferences were restored.
- 自动化重复 RCW 引用、异常清理、身份不符保护及未保存文档保留回归通过。首轮 Word 已正常退出，但客户端在重复释放前检查抛异常，仍记为失败；辅助函数修正后复测通过，不将其宣称为所有后台残留根因已解决。
- Duplicate-RCW, injected-failure cleanup, identity-mismatch protection and unsaved-document preservation regressions passed. The initial Word client failed while checking a disconnected alias after Word had already exited; it remains failed. The corrected helper passed retesting without implying all background-process causes are resolved.

## x86 与边界 / x86 and limits

- VMware Windows 11 企业版评估版 LTSC 10.0.26100、Office 16.0.20625.20142 x86：任务 `v030b3-20261130-02` 的完整 20 阶段通过，覆盖统一安装、注册、异常/重复引用清理、三宿主生命周期、保存、语言、功能区、混合组、普通/Strict PPTX 改名、中心入口与退出、修复、保留设置卸载及重装。证据逐件长度和 SHA-256 核对通过，首轮与本轮临时目录清理回执均通过。
- VMware Windows 11 Enterprise Evaluation LTSC 10.0.26100, Office 16.0.20625.20142 x86: job `v030b3-20261130-02` passed all 20 stages, covering unified installation, registration, failure/duplicate-reference cleanup, three-host lifecycle, saving, language, Ribbon, mixed groups, regular/Strict PPTX rename, center entry/exit, repair and settings-preserving uninstall/reinstall. Collected evidence lengths/SHA-256 values and both job cleanup receipts passed.
- 客机唤醒请求已释放，虚拟机正常关机并复核为关闭状态。 / The guest wake request was released; normal shutdown completed and the VM was independently confirmed powered off.
- 首轮 `v030b3-20261130-01` 被 Word 旧自动恢复测试文档触发数量保护，未计为通过。只读核验确认恢复文档完整内容恰为项目测试标记；按本轮唯一 PID/启动时间与试件集合核对、备份后正常关闭，未强制结束。未登录、驱动失败与复测分别保留。
- Initial job `v030b3-20261130-01` stopped at the document-count guard because Word restored an older test document; it is not counted as passed. Read-only checks established its entire content as the exact project marker. The current unique PID/start time and fixture set were verified, then the marker was backed up and normally closed without force termination. Login blocks, driver failures and retests remain separate.
- x86 Word、Excel 图标截图已人工核对；PowerPoint 的功能区加载、选中与回调通过，但 GDI 截图为黑屏，未计作图片视觉通过，不据此推断锁屏或图标故障。
- x86 Word/Excel icon captures were visually reviewed. PowerPoint Ribbon loading, selection and callbacks passed, but its GDI capture is black and is not counted as visual image acceptance or proof of locking/icon failure.
- 两次混合组物理鼠标定位驱动失败保留；最终按 HWND 确认前台并使用生产命令验证窗口行为，不冒充物理点击/拖动或全部 DPI 手感。图标截图不公开上传本机账号界面；未开启 Office 加载项 UI 错误报告，不能用无弹窗证明所有版本兼容。
- Two physical-pointer driver failures remain. The final mixed-group check verifies HWND foreground and production commands, without claiming physical click/drag or every-DPI usability. Screenshots containing local account UI stay private. Office add-in UI error reporting was not enabled; no dialog does not prove compatibility with every Office build.
- 本轮不新增 OSS 对象、云反馈服务或费用，Beta 不触发官网稳定版部署。issue #9 保持打开，等待报告者原环境复测。
- No new OSS objects, cloud feedback services or costs are introduced. This Beta does not deploy a new stable website. Issue #9 stays open for reporter retesting in the affected environment.

## 公开发行核验 / Public release verification

源码提交 `f8342dda868176cf8eb72782f6b6b21b400326a3`、标签 `v0.3.0-beta.3` 已同步两端，发行分支已合入 main。两端采用同字节 EXE、ZIP、SHA256SUMS.txt 和 Beta 签名清单；八次匿名附件下载全部核对大小及 SHA-256，两份清单均通过 RSA-SHA256 验签。EXE 5,063,168 字节，ZIP 2,977,758 字节。

Source commit `f8342dda868176cf8eb72782f6b6b21b400326a3` and tag `v0.3.0-beta.3` are synchronized across both platforms, with the release branch merged into main. Both platforms serve identical EXE, ZIP, checksums and signed Beta metadata. All eight anonymous artifact downloads matched size/SHA-256, and both manifests passed RSA-SHA256 verification. EXE: 5,063,168 bytes; ZIP: 2,977,758 bytes.

- [GitHub](https://github.com/xlennart/openOfficeTab/releases/tag/v0.3.0-beta.3)
- [CNB](https://cnb.cool/xlennart/openofficetab/-/releases/tag/v0.3.0-beta.3)

两端公开 latest 页面仍指向 `v0.2.3`。CNB 匿名 latest API 返回 401，未记作匿名 API 成功；公开下载与 latest 页面跳转已独立核验。 / Both public latest pages still resolve to `v0.2.3`. CNB's anonymous latest API returns 401 and is not recorded as API success; public downloads and the latest-page redirect were verified independently.

最终客户端实际读取公开源：Stable 返回 0.2.3，Beta 返回 0.3.0-beta.3；当前已安装 Beta.3 时两通道均不触发降级或重复安装。issue #9 已发布下载及复测说明，保持打开。 / The final client reads Stable 0.2.3 and Beta 0.3.0-beta.3 from public sources; neither channel requests a downgrade or duplicate installation over the installed Beta.3. Issue #9 received the download/retest notice and remains open.


2026-12-01 后续：#9 报告者确认“0.3.0-beta.3 没问题了”，维护者已感谢并按已解决关闭。以上“保持打开”描述保留当时发行状态。 / Follow-up on 2026-12-01: the reporter confirmed Beta.3 works; the maintainer acknowledged and closed #9 as completed. Earlier open-state statements retain the historical release status.
