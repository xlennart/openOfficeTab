# openOfficeTab 0.4.0 验证记录 / Validation

## 环境 / Environments

| 场景 / Environment | Windows | Office |
| --- | --- | --- |
| 物理宿主 / Physical host | Windows 11 Enterprise 26H2 (26300.10251) | 16.0.20625.20142 (x64) |
| VMware 客机 / VMware guest | Windows 11 Enterprise LTSC Evaluation (26100) | 16.0.20625.20254 (x86) |

两端都运行桌面版 Word、Excel 和 PowerPoint，使用同一个统一安装器。Both environments ran desktop Word, Excel and PowerPoint using the same unified installer.

## 已验证 / Verified

- 双架构原生回归、COM 与 Ribbon 契约、管理服务、打包和内嵌载荷校验通过。Native regression, COM and Ribbon contracts, management services, packaging and payload checks passed for the dual-architecture build.
- x64 覆盖安装、加载、保存和退出，并验证从 0.3.3 覆盖升级后设置与分组数据逐字节一致。200% 缩放下验证 Word 四种停靠方向、拖动重排与停留成组、折叠展开、默认复制、重新打开固定组和混合 Office 分组。The x64 run covered installation, loading, saving and exiting, and byte-for-byte settings and group preservation during an upgrade from 0.3.3. At 200% scaling, the Word tests covered all four docking positions, reorder and dwell grouping, collapse and expand, copy by default, pinned-group reopening and mixed Office groups.
- x86 在 VMware 中完成 27 个阶段，覆盖三应用生命周期、保存、语言、功能区、大量标签、手动与自动混合组，以及管理中心的启动、修复、卸载和重装。The x86 VMware matrix completed 27 stages, covering all three apps, saving, language, Ribbon, dense tabs, both mixed-group modes, and Center startup, repair, uninstall and reinstall.
- 同一版管理中心在真实 WebView2 中验证中英文、默认和最小窗口尺寸、语言切换、更新确认和退出。The same management center EXE was checked in real WebView2 for Chinese and English, default and minimum window sizes, language changes, update confirmation and exit.
- 0.3.3 客户端验签器接受 0.4.0 稳定通道的签名更新清单。The 0.3.3 client verifier accepted the signed 0.4.0 stable-channel update manifest.

| 产物 / Artifact | SHA-256 |
| --- | --- |
| Setup EXE | `DBF641B44AEED42FCACA8932D21FE9A565994E21385AE82E7DA0135B66BD1B05` |
| ZIP | `865AF46C590A3D47859F112FE605AB47E00AE74EDD5D2CDFB2854933836048D0` |
| x64 Office DLL | `1AFD734DFB8154443E7E39522FE3EC32DBAA068C7E2819AADDF5DB688A12F9B2` |
| x86 Office DLL | `2B3AD2BDE24679594D6539A14D3D3F5B01D0E86655DB44DA36AF0802F03C243C` |

## 覆盖范围 / Scope

混合组用例早期遇到焦点或窗口位置等待问题，已用相同载荷完成专项复测。功能区测试期间 Office 的加载项 UI 错误报告处于关闭状态。测试环境限于上述 Office 版本和硬件。Early mixed-group tests encountered focus or window-position timing issues and passed on targeted reruns with the same payloads. Office add-in UI error reporting was disabled during Ribbon testing. Coverage is limited to the listed Office builds and test environments.
