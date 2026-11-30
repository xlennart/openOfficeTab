# Office 自动化清理修订 / Office automation cleanup

2026-11-30 的 Beta.3 验收发现重复 RCW 别名会令释放前的 `IsComObject` 检查抛异常；已将检查一并纳入异常保护，并扩展重复引用回归。原失败记录保留，最终结果见[Beta.3 记录](validation-v0.3.0-beta.3.md)。 / Beta.3 acceptance on 2026-11-30 exposed `IsComObject` throwing for an already-released RCW alias. The guard now covers the check as well as release, with duplicate-reference regression coverage. Original failures remain; see the [Beta.3 record](validation-v0.3.0-beta.3.md) for final results.

2026-11-29。本次修订仅影响开发测试与客机恢复脚本，插件 DLL、管理中心及已发布的 0.3.0-beta.2 附件保持原字节，不需要用户重新安装。

2026-11-29. These changes affect development tests and guest recovery only. The add-in DLLs, center and published 0.3.0-beta.2 artifacts retain their original bytes; users do not need to reinstall.

## 修订 / Changes

- Word 显式保存策略使用共享 `Invoke-OotOfficeQuit`，以 by-reference 参数调用 Quit，修正 `Quit(0)` 在 Windows PowerShell 的绑定错误。先关闭确认归属的文档，再请求应用退出。
- Word's explicit save policy goes through the shared `Invoke-OotOfficeQuit` by-reference call, correcting Windows PowerShell's `Quit(0)` binding failure. Close verified owned documents before requesting application exit.
- 成功及失败路径释放 COM 引用；观察者仅释放本次取得的引用，不使调用者的共享 RCW 失效。COM 集合直接赋值，不经过会自动枚举的 switch 输出管道。
- Release COM references on both success and failure. Observers release only acquired references without invalidating shared caller RCWs. Assign COM collections directly rather than through switch output that enumerates them.
- 创建自动化实例后尽早记录 PID/启动时间。清理核对身份、唯一实例及文档/窗口/受保护视图计数，未知内容保留；进程退出单独记录，自动清理不强制结束 Office。
- Record PID/start time immediately after automation creation. Cleanup verifies identity, unique instance and document/window/protected-view counts, preserves unknown content and records process exit separately. Automatic cleanup never force-terminates Office.

## 实测 / Runtime evidence

| 检查 / Check | 结果 / Result |
| --- | --- |
| Host x64 Office 16.0.20527.20196: injected failure in Word/Excel/PowerPoint, wrong-start-time guard, unsaved-document preservation and owned Word Quit | Passed: `automation-cleanup-1e4bb21f07c1418fb1c34c58c36bcdcb` |
| Host x64 mixed-group actions and three process exits | Passed: `mixed-office-efd9fbabd4a44a2f97b7951af947fc56` |
| Host x64 regular/Strict PPTX rename and exit | Passed: `ppt-live-rename-25061683e6af41f0a22f3d0e6ccf8c34` |
| VMware Windows 11 LTSC 26100, Office x86: same four cleanup cases | Passed: stage `automation-cleanup` of `ghost-cleanup-20261129-03` |
| Same VM job: mixed-group functional assertion | Failed: member list was not synchronized; the suite did not pass |
| Same failed mixed-group stage: cleanup of Word/Excel/PowerPoint | All three exited; independent cleanup records passed |
| Offline VM runner protocol and PowerShell syntax | Passed |

最终 x64/x86 DLL 分别保持 `58ADE813963906E0907ADAFEBF02EE94E9BE71D4DC68412BDCDD54856B426CE9`、`FACA12F349FF743AB5E4DAD08794053A9782ECD00390334C9570A08F0316D690`。本轮验证清理修复，不将该 x86 混合组功能失败改写为通过，也不宣称已经解决所有历史残留实例。

DLL hashes remain as shown above, for x64 and x86 respectively. This run validates cleanup; it does not relabel the x86 mixed-group functional failure as passed or establish that every historical residual instance is resolved.

中间回归的失败证据保留：包括自然退出与 ROT 查询竞态、共享引用误释放，以及带文档直接 Quit 的延后退出。一件宿主自有试件无法正常退出或另存；向用户说明风险并取得其处理授权后结束，未计入正常退出通过。最终代码已通过上述对应回归。客机两轮目录按唯一 jobId 清理，虚拟机正常关机。

Intermediate failures remain recorded: natural-exit/ROT races, shared-reference invalidation and deferred application Quit with an open document. One owned host trial could neither quit nor save a recovery copy; it was ended after explaining the risk and receiving the user's authorization, and is not counted as a normal-exit pass. Final code passed the corresponding regressions above. Guest directories were cleaned by their unique job IDs and the VM shut down normally.
