# openOfficeTab · Windows x64

[简体中文](installation.md)

## 0.3.1 Beta

The 0.3.1 Beta adds **Français** to the shared language selector and recognizes French Windows display languages in **Follow Windows** mode. In **Appearance and interaction**, choose **Management center theme**, turn on **Bold the active tab title**, or assign commands for the previous tab, next tab, and tab bar visibility. To assign a shortcut, choose a different combination from Ctrl+Alt+Shift+F2 through F12 for each command and select **Apply settings**. See the [beta release notes](https://github.com/xlennart/openOfficeTab/blob/main/docs/release-notes-v0.3.1-beta.1.md).

In builds with the shortcut recorder, select the current value for a command and press your combination. Use Ctrl or Alt, optionally with Shift, and a letter, digit, F1–F12, Tab, an arrow, Home, End, Page Up or Page Down. Select **Clear** to remove an assignment, then **Apply settings** to save. An assigned key can take precedence over an Office command, so choose a combination you do not already use. In **Tab style**, choose **Separate panel** to choose between **White bar, gray active tab** and **Gray bar, white active tab**.

## 0.3.0

Version 0.3.0 is the stable release. Both update channels can offer this version to older clients. Save and exit all Office applications and the center before upgrading. The installer selects x86/x64 payloads by actual Office bitness. Try disposable document copies: **openOfficeTab Ribbon** or tab bar **… → Mixed Office group (experimental)…**, choose a document in another app, then add the third. The center's **Overview** page has the same entry.

The shorter **…** menu places display, appearance, language and close preferences under **Tab settings**. Minimize affects the whole mixed group; maximize, restore and move keep group placement aligned. **Recover tab bar and windows** exits mixed coordination. Regular/Strict PPTX rename keeps the presentation open; other supported formats may close/reopen and reset undo history. See the [mixed-group guide](mixed-office-groups.md) for steps and limits. Mixed groups remain experimental. Choosing Stable or Beta under **About & updates → Update channel** never downgrades the installed version.

Crowded tabs wrap automatically, up to four rows by default. Choose **Tab overflow** and **Maximum rows** in **Appearance and interaction** or the setup guide; two to six rows, single-row scrolling and individual right-edge resizing are available.

Native document tabs for Word, Excel, and PowerPoint. The native add-in supports English and Simplified Chinese. The installer and center share this language setting.

Version 0.3.0 selects native 32-bit or 64-bit Office support automatically on **64-bit Windows**. Both payloads are in the same EXE and ZIP; the center remains x64. See the [architecture and test notes](office-x86.en.md).

## Install

1. Save your work and fully exit Word, Excel, and PowerPoint, including background instances.
2. Run the EXE, select the Office components and click **Install**.
3. For the ZIP package, extract all files and run `Install.cmd`.
4. Reopen an Office document. The tab bar appears below the ribbon.

Installation is per user and needs no administrator rights. The installer does not close your documents or change Office security policy. Windows x64 with 32-bit or 64-bit Office is required. The 0.3.0 test environments are host Windows 11 Enterprise 26300 / Office 16.0.20625.20142 x64 and VMware Windows 11 Enterprise Evaluation LTSC 26100 / Office 16.0.20625.20142 x86; other builds and display setups have not all been verified. The installer is unsigned; compare the download with `SHA256SUMS.txt`.

## Interface language

Open **… → Language**. Choose **Follow Windows (default)**, **Simplified Chinese**, or **English**. Automatic mode uses Chinese for Chinese Windows display languages and English for other languages. The choice persists across restarts and syncs across running Office instances. Menus and ribbon labels refresh without rebuilding document panes. Native Office save prompts and Windows file/color dialogs keep their own application's or system language. File names, paths, and document content are never translated.

In the installer and center, use the language selector in the sidebar or setup content area. It saves the same preference as the native add-in; center windows refresh on focus after a native-language change. Updates preserve existing settings. The Chinese option retains its native name in the picker so users can identify it.

## Use

- Click a tab to switch; drag to reorder; middle-click or use `×` to close.
- Drag a tab's right edge to resize it (80–360 DIP).
- Right-click to save, close other tabs, lock, or move to an independent window.
- `+` creates a document; the down arrow lists documents; `…` opens settings.
- Single-taskbar mode is enabled by default for new configurations. It coordinates windows in the current group; independent windows and other groups are excluded.
- Closing from the window title bar offers current / group / cancel with a remember option. Office's own save prompts remain active.
- Recently closed files and per-file tab width / independent-window preferences are stored locally. Unsaved content is not backed up by this add-in.

Settings and logs live under `%LOCALAPPDATA%\openOfficetab`. File history stores encoded, unencrypted paths. Avoid posting those files publicly; use sanitized diagnostics instead.

## Uninstall and recovery

Save and fully exit Office before selecting **Diagnostics & repair → Uninstall** in the management center or running `Uninstall.cmd`. Settings are kept by default. To remove them, run `powershell -NoProfile -File .\scripts\uninstall.ps1 -RemoveSettings` from the extracted ZIP.

If tabs are hidden, use **Recover tabs and windows** on the ribbon. If the add-in does not load, open **Diagnostics & repair** in the management center; save and exit Office before **Repair**. Do not disable Office security prompts.

See the repository's validation record for the tested environment and limits.

MIT License · https://github.com/xlennart/openOfficeTab

## Management center and logs

Version 0.2.2 opens a separate window from **Check for updates**. It shows the new version and release notes, or **You're up to date**. Choose **Update now** to proceed. Save your work and exit Office; existing settings are kept. If Office is running, keep this window open to continue after Office exits.

Use the ribbon management-center entry or Start menu shortcut. Export a JSON report from **Diagnostics & repair → Export diagnostics and logs** and attach it to the original issue with the steps and approximate time. Structured logs exclude document names, paths, content, cell values, accounts and tokens by default; nothing is uploaded automatically. Update checks select available routes automatically, verify signed metadata and installer hashes, and preserve settings. Automatic download/install are opt-in; installation waits until Office exits.

If setup offers **Export redacted diagnostics**, save the JSON from that page and include the setup version and error message in your report. If the completion page reports a problem creating shortcuts or configuring background updates, you can still open the management center from the Office ribbon.

Choose **Start setup guide** after a fresh installation, or open **Overview → Setup guide** in the management center. Existing preferences populate the guide. Changes take effect when confirmed. Use the Office ribbon to select the documents in a mixed group.

Choose **Give feedback on GitHub** in the management center or after a setup failure to open the Issue templates. To include diagnostics, export and review the local JSON file before choosing whether to attach it to a public Issue.

## Beta update channel

Stable 0.3.0 can upgrade 0.2.3 Stable and 0.3.0 Beta clients. Diagnostic logging remains available; non-reproduction is not proof that every intermittent problem is resolved.

From 0.2.3-beta.1, choose **About & updates → Update channel → Stable / Beta**. Stable is the default. Manual and automatic checks share this preference. Switching channels never downgrades. Beta numbers compare numerically; a matching stable version supersedes its Beta. Version 0.2.2 and older remain on stable updates; download the prerelease setup to try Beta initially.

## Rename and support

For saved local documents, right-click the tab and choose **Rename file…**. Regular and Strict PPTX rename keeps the presentation open. Other supported formats save and reopen, resetting undo history; the dialog warns before confirmation. Read-only files, URL-based paths, multiple windows and unsupported formats are refused. Existing target files are never replaced. Network shares have not been fully validated.

In **About & updates**, use **Sponsor on Afdian** to support the project. OSS is the final fallback after existing download routes and keeps signature/hash verification; credentials are never packaged. See [current validation](https://github.com/xlennart/openOfficeTab/blob/main/docs/validation-v0.3.0.md) for actual coverage and limits.
