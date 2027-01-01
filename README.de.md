# openOfficeTab

[English](README.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md) · [Français](README.fr.md) · [Русский](README.ru.md) · **Deutsch** · [日本語](README.ja.md) · [한국어](README.ko.md) · [Español](README.es.md) · [Português (Brasil)](README.pt-BR.md)

**Dokumente in Word, Excel und PowerPoint in Tabs verwalten – wie im Browser.**

Kostenlos und quelloffen (MIT). Für 32- und 64-Bit-Desktop-Office unter 64-Bit-Windows. Das Verwaltungscenter ist eine 64-Bit-Anwendung.

[Download v0.4.0](https://github.com/xlennart/openOfficeTab/releases/tag/v0.4.0) · [CNB](https://cnb.cool/xlennart/openofficetab/-/releases/tag/v0.4.0) · [Versionshinweise](docs/release-notes-v0.4.0.md)

Einklappbare Tabgruppen zum Anheften und Wiederöffnen sowie eine überarbeitete Verwaltungszentrale.

In 0.3.2 lässt sich die Tab-Leiste links oder rechts andocken, in der Breite anpassen und einklappen. Auf Wunsch blendet sie sich am Fensterrand vorübergehend ein. Im Verwaltungscenter lassen sich die Tab-Optionen zentral verwalten und Einstellungen als JSON exportieren und importieren. In Word passt sich die Farbe der Tab-Leiste in unterstützten Darstellungen an den Arbeitsbereich an.

## Installation und Updates

**WinGet (Windows-Paket-Manager):** Die Paket-ID von openOfficeTab lautet `xlennart.openOfficeTab`. Speichern Sie Ihre Dokumente und beenden Sie Word, Excel und PowerPoint vor der Installation oder Aktualisierung. Sobald das Paket in Ihrer WinGet-Quelle verfügbar ist, verwenden Sie den jeweiligen Befehl unten. WinGet-Versionen können später als GitHub Releases erscheinen; falls das Paket oder die neueste Version noch nicht verfügbar ist, verwenden Sie die manuelle Installation unten.

```powershell
winget install --id xlennart.openOfficeTab -e
winget upgrade --id xlennart.openOfficeTab -e
```

**Manuelle Installation:**

1. Speichern Sie Ihre Dateien und beenden Sie Word, Excel, PowerPoint und das openOfficeTab-Verwaltungscenter.
2. Führen Sie `openOfficetab-0.4.0-setup-x64.exe` aus und wählen Sie die Office-Komponenten aus. Beim ZIP-Paket entpacken Sie zuerst alle Dateien und starten dann `Install.cmd`.
3. Öffnen Sie wieder ein Office-Dokument. Die Tab-Leiste erscheint unter dem Menüband. Der Installer wählt die zur Office-Architektur passende DLL.
4. Verwenden Sie zur Deinstallation das Verwaltungscenter oder `Uninstall.cmd` aus dem ZIP-Paket. Einstellungen und Protokolle bleiben standardmäßig erhalten.

Vergleichen Sie zur Überprüfung des Downloads den SHA-256 mit `SHA256SUMS.txt` aus dem Release.

```powershell
Get-FileHash .\openOfficetab-0.4.0-setup-x64.exe -Algorithm SHA256
```

## Bedienung

- Wechseln Sie Dokumente per Klick, ziehen Sie Tabs zum Anordnen und schließen Sie sie per Mittelklick. Über **＋** öffnen Sie ein neues Dokument.
- Wählen Sie im Kontextmenü eines Tabs **Gruppe nach Dateiname sortieren**. Nur die aktuelle Gruppe wird sortiert. Zahlen vor der Dateiendung werden wie 1, 2, 10 geordnet.
- Viele Tabs werden auf mehrere Zeilen verteilt. Ziehen Sie am rechten Tabrand, um die Breite zu ändern. Einzeiliges Scrollen, Farben für die separate Tab-Leiste und Tastenkürzel lassen sich im Verwaltungscenter einstellen.
- Das Menüband und das Tab-Menü können Dokumente in ein eigenes Fenster verschieben. Fügen Sie Word-, Excel- und PowerPoint-Dokumente manuell zu einer Office-Gruppe für die laufende Sitzung hinzu.
- Normale und Strict-PPTX-Dateien können beim Umbenennen geöffnet bleiben. Andere unterstützte Formate werden gegebenenfalls neu geöffnet. Dabei kann der Rückgängig-Verlauf verloren gehen.

## Anzeigesprache

Wählen Sie im Verwaltungscenter **Deutsch** oder die **Windows-Einstellung**. Installer, Updatefenster und Office-Add-in verwenden dieselbe gespeicherte Sprache. Echte Dateinamen, Pfade und Dokumentinhalte bleiben im Original.

Außerhalb von Vereinfachtem Chinesisch, Englisch und Französisch kann Text abgeschnitten oder ungünstig umgebrochen sein. Auch Übersetzungsfehler sind möglich. Melden Sie bitte Sprache und betroffene Seite oder Menü. Ein Screenshot hilft bei der Nachstellung.

[Problem melden](https://github.com/xlennart/openOfficeTab/issues/new?template=bug_report.yml) · [Installationsanleitung (English)](docs/installation.en.md) · [MIT](LICENSE)
