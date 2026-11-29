# 0.3.0-beta.2 验证记录 / Validation record

## 载荷 / Payloads

| 文件 / File | SHA-256 |
| --- | --- |
| Unified EXE | 3e9686c942dee1c81c84a0e2b117e4efc5269f557241fec391383cbf669e4fdf |
| ZIP | ee8bbe23da3b928970ed522f18f2c2b6253f8e346afdb075859d58413fa2a082 |
| x64 DLL | 58ADE813963906E0907ADAFEBF02EE94E9BE71D4DC68412BDCDD54856B426CE9 |
| x86 DLL | FACA12F349FF743AB5E4DAD08794053A9782ECD00390334C9570A08F0316D690 |

## 已完成 / Completed

- x64 冷启动：宿主 Office 16.0.20527.20196 的 Word、Excel、PowerPoint 均加载候选 DLL，显示一个文档标签，退出进程。三款应用查询旧 WindowArrangeAll 图标均返回无效参数。候选 Ribbon 保留原动作，去掉此图标引用。
- Host x64 cold starts loaded the candidate in Word, Excel and PowerPoint 16.0.20527.20196, exposed a document tab, and exited. Each host rejected the old WindowArrangeAll image ID. The candidate Ribbon preserves actions and omits that reference.
- VMware x86 首轮 `v030b2-20261127-run01` 的 18 阶段通过，覆盖统一安装、三宿主生命周期、保存、语言、混合组、PPTX 重命名及维护。该轮 EXE 为撤去反馈服务前的开发构建，DLL 与最终版相同。最终 EXE 的专项结果单列。
- VMware x86 job `v030b2-20261127-run01` passed 18 stages for installation, three-host lifecycle/save/language, mixed groups, PPTX rename and maintenance. Its EXE precedes removal of the feedback service. Native DLLs match the final payload. Final-EXE checks are recorded separately.
- 离线共享服务 81 项 C#、38 项 PowerShell 检查及中英文词表覆盖通过。双架构 DLL 的载入、导出和 COM ABI 通过。最终 EXE 和 ZIP 双载荷、自校验及签名元数据打包检查通过。
- Offline checks passed 81 C# and 38 PowerShell assertions and bilingual catalog coverage. Both native DLLs passed load/export/COM ABI checks. Final EXE/ZIP payload and packaging checks passed.
- 已撤回应用内自动提交与附件上传。反馈入口仅打开 GitHub 模板。临时空 D1 数据库已删除，未部署反馈 Worker。发行材料通过本机已知凭据及更新私钥敏感值检查。
- Automatic feedback submission and uploads were removed. Feedback links open GitHub templates. The temporary empty D1 database was deleted and no feedback Worker was deployed. Release materials passed checks for known local credentials and update private-key values.

## 最终安装器实机核验 / Final-installer runtime checks

- 宿主机 x64 Office 三宿主生命周期、保存、混合组及普通/Strict PPTX 重命名通过，复用与最终版相同 DLL 哈希的证据。高 DPI 原生驱动两次坐标失败保留，改用控件物理矩形后通过，不把原失败改写为成功。
- Host x64 Word/Excel/PowerPoint lifecycle, saving, mixed groups and regular/Strict PPTX rename passed with the final DLL hashes. Two high-DPI coordinate-driver failures remain recorded; a physical-control-rectangle driver passed the rerun.
- 最终 EXE 在宿主机通过安装、管理中心、修复、保留设置卸载、重装和注册。管理中心实机 job `7749531e52934c1f9214db641fb7d17f` 覆盖中英文、跟随系统、默认及最小窗口、引导预览与退出、反馈链接和更新通道；测试进程退出，偏好恢复。引导设置持久化和非法值拒绝另由共享服务检查覆盖。
- The final EXE passed host installation, center, repair, settings-preserving uninstall, reinstall and registration. Center job `7749531e52934c1f9214db641fb7d17f` passed Chinese/English/Follow Windows, default/minimum sizes, guide preview/exit, feedback links and update-channel checks. Its process exited and preferences were restored. Shared-service checks separately cover guide preference persistence and invalid-value rejection.
- 最终 EXE 的 VMware x86 job `v030b2-maintenance-20261129` 九阶段通过：统一安装、注册、三应用混合组、PPTX 重命名、管理中心启动退出、修复、卸载、重装、最终注册。Windows 11 LTSC 10.0.26100、Office 16.0 x86；已逐件核对证据长度和哈希，清理回执通过并正常关机。
- Final-EXE VMware job `v030b2-maintenance-20261129` passed nine stages: unified install, registration, three-app mixed group, PPTX rename, center entry/exit, repair, uninstall, reinstall and final registration. Environment: Windows 11 LTSC 10.0.26100 and Office 16.0 x86. Collected evidence lengths/hashes and cleanup passed; the VM shut down normally.
- 最后一次 EXE 重建仅修复维护脚本对无关 PowerShell 命令行非法路径的处理；两种 DLL 未变。完整 Office 回归与最终 EXE 专项证据联合使用，不冒充最终 EXE 重跑了整套矩阵。WebView2 的隐藏入口选择器失败也保留，修正驱动后复测通过。
- The last EXE rebuild fixes maintenance-script handling of invalid paths in unrelated PowerShell command lines; both DLLs are unchanged. Full native regression and final-EXE focused evidence are combined, rather than claimed as a repeated full matrix. The hidden-entry WebView2 selector failure is retained with a passed corrected-driver run.

## 覆盖边界 / Limits

混合组需要用户选择文档加入，成员关系仅限本次会话。Office 位置设置在下次启动时应用。#10 的报告未带出失败环节，本版提供针对性诊断及可选集成容错，仍需报告者复测。

Mixed-group members are selected by the user for the current session. Dock position applies on the next Office launch. Issue #10 did not identify its failing stage. This version adds stage diagnostics and optional-integration tolerance, with reporter retesting still needed.

## 发行状态 / Release status

2026-11-29：GitHub 与 CNB 已公开 `v0.3.0-beta.2`，均为 prerelease、非 latest，源码提交为 `34106fc8962a0bebeeb4bd00b333d8e54a971083`。主分支与标签已同步两端。

2026-11-29: GitHub and CNB publish `v0.3.0-beta.2` as a prerelease without changing latest, from source commit `34106fc8962a0bebeeb4bd00b333d8e54a971083`. Both main and the tag are synchronized.

- [GitHub release](https://github.com/xlennart/openOfficeTab/releases/tag/v0.3.0-beta.2)
- [CNB release](https://cnb.cool/xlennart/openofficetab/-/releases/tag/v0.3.0-beta.2)

两端 EXE、ZIP、SHA256SUMS.txt、Beta 更新清单共八次匿名下载均核对大小和 SHA-256 通过；两份更新清单 RSA-SHA256 验签通过，签名内容绑定本版安装器。EXE 为 5,057,024 字节，ZIP 为 2,971,812 字节。

All eight anonymous artifact downloads (EXE, ZIP, SHA256SUMS.txt and Beta manifest on each platform) matched local sizes and SHA-256 values. Both update manifests passed RSA-SHA256 verification and identify this installer. EXE: 5,057,024 bytes. ZIP: 2,971,812 bytes.

GitHub 与 CNB 的公开 latest 页面均指向 `v0.2.3`，官网稳定版内容未改。CNB 匿名 latest API 返回 401；稳定版以公开页面重定向与独立认证查询交叉确认，不把该 API 写成匿名成功。

Both public latest pages still point to `v0.2.3`; stable website content is unchanged. CNB's anonymous latest API returns 401. Its stable version is confirmed through the public-page redirect and a separate authenticated query; the API is not claimed as anonymous success.

按本轮“不要产生可能的费用”要求，不新增 OSS 对象、云端反馈服务或数据库。客户端反馈仅打开 GitHub 模板，不自动上传诊断。本机凭据和更新私钥敏感值扫描通过；治理资产保留本机，不进入公开仓库及发行包。

Under this run's no-potential-cost instruction, no new OSS objects, cloud feedback service or database are retained. Feedback only opens GitHub templates and never uploads diagnostics automatically. Checks for known local credential and private-key values passed. Governance assets stay local and are excluded from the public repository and release packages.
