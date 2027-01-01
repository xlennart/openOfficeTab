# openOfficeTab

[English](README.md) · [简体中文](README.zh-CN.md) · **繁體中文** · [Français](README.fr.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md)

**為 Word、Excel 和 PowerPoint 加上瀏覽器式文件標籤。**

免費、MIT 開放原始碼。適用於 64 位元 Windows 上的 32 位元及 64 位元桌面版 Office。管理中心為 64 位元。

[下載 v0.4.0](https://github.com/xlennart/openOfficeTab/releases/tag/v0.4.0) · [CNB](https://cnb.cool/xlennart/openofficetab/-/releases/tag/v0.4.0) · [發行說明](docs/release-notes-v0.4.0.md)

新增可摺疊、釘選及重新開啟的視覺標籤群組，並重新整理管理中心。

0.3.2 支援將標籤列停駐在左側或右側，可拖曳調整寬度並收合。啟用邊緣喚出後，將滑鼠移到視窗邊緣可暫時展開側欄。管理中心可集中管理標籤選項，也能透過 JSON 匯出及匯入設定。在支援的 Word 顯示模式下，標籤列會配合工作區底色。

## 安裝與更新

**WinGet（Windows 套件管理員）：** openOfficeTab 的套件 ID 為 `xlennart.openOfficeTab`。安裝或更新前請儲存文件並關閉 Word、Excel、PowerPoint。待 WinGet 來源同步後，即可執行相應指令。WinGet 版本可能晚於 GitHub Releases；若暫時找不到套件或最新版，請使用下方的手動安裝方式。

```powershell
winget install --id xlennart.openOfficeTab -e
winget upgrade --id xlennart.openOfficeTab -e
```

**手動安裝：**

1. 儲存文件，關閉 Word、Excel、PowerPoint 與 openOfficeTab 管理中心。
2. 執行 `openOfficetab-0.4.0-setup-x64.exe`，選擇要安裝的 Office 元件。若下載 ZIP，請完整解壓縮後執行 `Install.cmd`。
3. 重新開啟 Office 文件。標籤列會出現在功能區下方。安裝器會依 Office 的位元版本選擇增益集。
4. 如要移除，請使用管理中心的解除安裝功能，或執行 ZIP 中的 `Uninstall.cmd`。預設會保留設定與記錄。

請將安裝檔的 SHA-256 與發行頁面的 `SHA256SUMS.txt` 比對。

```powershell
Get-FileHash .\openOfficetab-0.4.0-setup-x64.exe -Algorithm SHA256
```

## 使用方式

- 點選標籤切換文件，拖曳標籤可重新排列，按滑鼠中鍵可關閉標籤。使用標籤列右側的 **＋** 建立文件，或開啟文件清單。
- 在標籤上按右鍵，選擇 **按檔名排序此群組**。排序僅影響目前群組，檔名末尾的數字依 1、2、10 的順序排列。
- 標籤過多時會自動換行。拖曳標籤右緣可調整寬度。在管理中心可設定單列捲動、獨立標籤列配色及快捷鍵。
- 功能區和標籤列的選單可將文件移到獨立視窗。可手動將 Word、Excel 和 PowerPoint 文件加入同一群組，群組只在目前工作階段有效。
- 重新命名一般或 Strict PPTX 時，簡報可保持開啟。其他支援的格式可能需要關閉再開啟，也可能重設復原記錄。

## 介面語言

在管理中心的語言選單選擇 **繁體中文**，或選擇 **跟隨系統（預設）**。安裝器、更新視窗與 Office 增益集共用語言設定。視窗使用者的真實檔名、路徑與文件內容會保留原文。

中、英、法以外的介面可能出現文字截斷、換行或翻譯問題。請回報語言和受影響的頁面或選單，方便時可附上螢幕擷取畫面。

[回報問題](https://github.com/xlennart/openOfficeTab/issues/new?template=bug_report.yml) · [安裝手冊 (English)](docs/installation.en.md) · [MIT](LICENSE)
