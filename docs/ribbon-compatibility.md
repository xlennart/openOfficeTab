# 功能区图标兼容性 / Ribbon icon compatibility

后续 Beta.3 的最终载荷和发布验收单独记录于[本版验证](validation-v0.3.0-beta.3.md)；下文保留改版号前的开发候选身份。 / Final Beta.3 payloads and release acceptance are recorded [separately](validation-v0.3.0-beta.3.md); the development candidate below retains its pre-version-update identity.

## 本轮候选修订 · 2026-11-30

Issue #9 在 Beta.2 后仍报告 `ResetToDefault` 是未知 Office 控件 ID。早先三个分组相关按钮为规避 `WindowArrangeAll` 错误改成了纯文字；本轮恢复其图标，并将四个按钮改用插件本地绘制的透明图片，经标准 `getImage` 回调返回。其他按钮保留现有 Office 图标。未删除按钮，也未改变分组、顺序、动作或已有 DISPID 1–51；新增图片回调 `GetImage` 使用 52。

| 按钮 / Command | 图片来源 / Picture source |
| --- | --- |
| 单任务栏模式 / Single taskbar mode | 本地重叠窗口图标 / Bundled overlapping windows |
| 混合 Office 标签组 / Mixed Office tab group | 本地三色窗口图标 / Bundled three-color windows |
| 恢复窗口排列 / Restore window layout | 本地窗口恢复图标 / Bundled window layout |
| 恢复标签栏与窗口 / Recover tab bar and windows | 本地恢复图标，移除无效 `ResetToDefault` / Bundled recovery icon, replacing invalid `ResetToDefault` |

两架构 DLL 已构建；完整原生回归及 XML/回调契约检查通过。原生测试验证四张图片的 COM 类型、实际位图句柄和 32×32 尺寸，并在尚未连接 Office 时调用图片回调。结构检查覆盖三宿主 XML、3 个分组、19 个按钮、标签和加载回调、命令编号及每个按钮恰好一种图片来源；它不等于完整 Office XSD 或全部 Office 版本验证。

宿主机 x64 Word、Excel、PowerPoint（16.0.20527.20196）冷启动加载同一候选 DLL，通过实际模块哈希、功能区选中、四个标签回调及截图核对，四个图标正常显示；各试件正常退出，原注册已恢复。当前结果没有开启“显示加载项用户界面错误”，不能将无弹窗当作所有 Ribbon 错误均不存在。首轮因截图前台身份不符中止，复测结果单独保留。

| DLL | SHA-256 |
| --- | --- |
| x64 | `809A50724EA1549523A5477703D759734C326EC2520D1A3F1D2704D6E6AE8FA2` |
| x86 | `A5AFD7B5389DEE12FB062D049E413EA2C02314C38BB592BEC7F6F099EFA77E6B` |

本地证据：`artifacts/ribbon-audit/x64-runtime-02/result.json` 和三宿主截图；这些原图含本机 Office 账号界面，不上传公开仓库。x86 本轮完成编译和原生回归，尚未进行虚拟机 Office 桌面验收。候选未发布，不替换 Beta.2 附件；后续发布前仍须完成 x86 实测，并由报告者复测现场环境。

## English

Issue #9 still reports the unknown Office control ID `ResetToDefault` after Beta.2. Three grouping commands previously became text-only to avoid the `WindowArrangeAll` error. This candidate restores their icons and supplies transparent local pictures for all four affected commands through the standard `getImage` callback. Other commands retain their existing Office images. No button, group, order, action or existing DISPID 1–51 changes; the new picture callback `GetImage` is 52.

Both DLL architectures build and pass the full native regression suite and XML/callback contract checks. The native test checks the four pictures' COM type, bitmap handles and 32×32 dimensions, including callbacks before Office connection. The structural probe checks all three host XML documents, 3 groups, 19 buttons, labels, load callback, stable command IDs and exactly one image source per button. It is not full Office XSD validation or proof for every Office build.

Host x64 Word, Excel and PowerPoint 16.0.20527.20196 load the exact candidate DLL hash shown above. The custom tab, label callbacks and actual screenshots show all four restored icons. All test processes exit normally and the installed registration is restored. “Show add-in user interface errors” was not enabled; absence of a dialog does not prove that every Ribbon error is absent. The initial foreground-dependent screenshot failure remains separate from the successful repeat.

Evidence stays under the local artifact path above. Screenshots include the local Office account UI and must not be uploaded publicly. x86 has build and native regression coverage in this task, with VMware Office desktop acceptance still pending. This candidate is unpublished and does not replace Beta.2 assets. Complete x86 runtime checks before a release and retain reporter retesting for the affected environment.

## 开发检查 / Developer checks

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/test-native.ps1 -Architecture x64
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/test-native.ps1 -Architecture x86
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests/ribbon-contract-test.ps1 -Architecture x64
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests/ribbon-contract-test.ps1 -Architecture x86
# Close Office first. Uses temporary registration and unchanged public fixture copies.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests/ribbon-icons-runtime.ps1 -Architecture x64
```

运行原生 IPC 回归须使用正常用户令牌；受限开发沙箱中的 IPC 断言失败应作为驱动限制保留，不能当作插件功能失败或通过。图片对象的跨进程读取失败也不能直接判为图标 ID 缺失；以实际宿主绘制和进程内图片回调验证区分。

Native IPC regression needs a normal user token. Preserve sandbox IPC failures as driver limitations, rather than plugin pass/fail evidence. An out-of-process picture retrieval failure alone does not establish a missing image ID; distinguish it with actual host rendering and in-process callback tests.
