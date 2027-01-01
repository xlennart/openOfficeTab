# openOfficeTab

[English](README.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md) · [Français](README.fr.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · **日本語** · [한국어](README.ko.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md)

**Word、Excel、PowerPoint にブラウザーのようなドキュメントタブを追加します。**

無料のオープンソースソフトウェア（MIT）。64 ビット版 Windows 上の 32 ビット版と 64 ビット版のデスクトップ Office に対応しています。管理センターは 64 ビット版です。

[ダウンロード v0.4.0](https://github.com/xlennart/openOfficeTab/releases/tag/v0.4.0) · [CNB](https://cnb.cool/xlennart/openofficetab/-/releases/tag/v0.4.0) · [リリースノート](docs/release-notes-v0.4.0.md)

折りたたみ・固定・再表示ができるタブグループを追加し、管理センターを再設計しました。

0.3.2 では、タブバーを左右に配置でき、幅の調整や折りたたみに対応しました。設定を有効にすると、ウィンドウの端にマウスを移動したときに一時的に表示されます。管理センターでタブの設定をまとめて変更し、JSON でエクスポートやインポートができます。Word の対応する表示モードでは、タブバーの背景色が作業領域に合うように調整されます。

## インストールと更新

**WinGet（Windows パッケージ マネージャー）：** openOfficeTab のパッケージ ID は `xlennart.openOfficeTab` です。インストールや更新の前にドキュメントを保存し、Word、Excel、PowerPoint を終了してください。WinGet のソースでパッケージが利用可能になったら、以下の該当するコマンドを実行してください。WinGet への公開は GitHub Releases より遅れる場合があります。パッケージや最新版が見つからない場合は、以下の手動インストールを利用してください。

```powershell
winget install --id xlennart.openOfficeTab -e
winget upgrade --id xlennart.openOfficeTab -e
```

**手動インストール：**

1. ファイルを保存し、Word、Excel、PowerPoint と openOfficeTab 管理センターを終了します。
2. `openOfficetab-0.4.0-setup-x64.exe` を実行し、利用する Office アプリを選びます。ZIP 版を使う場合は、すべてのファイルを展開してから `Install.cmd` を実行します。
3. Office でドキュメントを開き直すと、リボンの下にタブバーが表示されます。アドインは Office のビット数に合わせてインストールされます。
4. アンインストールするには、管理センターを使うか、ZIP 版に同梱の `Uninstall.cmd` を実行します。既定では設定とログが保持されます。

ダウンロードしたファイルの SHA-256 を、リリースの `SHA256SUMS.txt` と照合できます。

```powershell
Get-FileHash .\openOfficetab-0.4.0-setup-x64.exe -Algorithm SHA256
```

## 基本操作

- タブをクリックしてドキュメントを切り替え、ドラッグして並べ替え、中クリックで閉じます。タブバーの **＋** で新規作成できます。
- タブを右クリックし、**グループ内をファイル名順に並べ替え** を選ぶと、現在のグループだけが並べ替わります。ファイル名末尾の数字は 1、2、10 のように並びます。
- タブが増えると自動で折り返します。タブの右端をドラッグすると幅を調整できます。管理センターでは、1 行スクロール、独立パネルの配色、ショートカットキーを設定できます。
- リボンやタブメニューから、ドキュメントを別ウィンドウに移動できます。Word、Excel、PowerPoint のドキュメントを手動で同じグループに追加できます。グループは現在のセッション内で有効です。
- 通常形式と Strict 形式の PPTX は開いたまま名前を変更できます。他の対応形式ではファイルを開き直すため、元に戻す履歴が失われる場合があります。

## 表示言語

管理センターの言語メニューから **日本語** または **Windows の設定に従う** を選択できます。インストーラー、更新ウィンドウ、Office アドインで同じ設定が使われます。実際のファイル名、パス、ドキュメントの内容は元の言語で表示されます。

簡体字中国語、英語、フランス語以外では、文字の欠け、不自然な改行、訳文の誤りが残っている場合があります。言語と該当するページやメニューをお知らせください。可能であればスクリーンショットも添えてください。

[問題を報告](https://github.com/xlennart/openOfficeTab/issues/new?template=bug_report.yml) · [インストールガイド (English)](docs/installation.en.md) · [MIT](LICENSE)
