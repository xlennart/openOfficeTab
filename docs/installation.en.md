# openOfficeTab · Windows x64

[简体中文](installation.md)

## 0.3.3

Select **⌄ Document list** on the tab bar and search by file name at the top of the drop-down. Use Up and Down to select, Enter to switch, or Esc to dismiss the list. Assign a shortcut for **Search tabs** under **Appearance → Shortcuts** in the management center. Left and right sidebars have taller tab rows and a wider hover area when collapsed.

Mixed Office groups are a stable feature in 0.3.3. Enable **Automatically join mixed Office group** under **Appearance → Layout & behavior** in the management center, or use **Mixed Office group…** in the **openOfficeTab** Ribbon to add documents manually. Groups last for the current session. [Mixed-group guide](mixed-office-groups.md)

## Transfer settings between computers

Open **Overview** in the management center and select **Export settings**. Install openOfficeTab on the other computer, then select **Import settings** on the same page and choose the JSON file. The file contains preferences such as interface language, tab appearance, and shortcuts. Imported docking and visibility preferences also apply to running add-ins that support live syncing.

## 0.3.2

Use **Appearance → Layout & behavior** to set sidebar docking, width, and edge reveal. Drag the document-facing edge to resize a sidebar. [Release notes](release-notes-v0.3.2.md)

## 0.3.2-beta.1

To try the Beta, select **Beta** under **About & updates → Update channel**. Under **Appearance → Tab appearance**, turn on **Accent line on hover**, then select **Apply settings**. Word can match the workspace background when **Follow Office** and the default **Blended tabs** colors are selected. [Beta notes](https://github.com/xlennart/openOfficeTab/releases/tag/v0.3.2-beta.1)

## 0.3.1

Under **Appearance → Tab appearance**, choose **Management center theme** or turn on **Bold the active tab title**. Under **Tab style**, select **Separate panel** to choose between **White bar, gray active tab** and **Gray bar, white active tab**.

Click the current shortcut value for an action and press your combination. Use Ctrl or Alt, optionally with Shift, and a letter, digit, F1–F12, Tab, an arrow, Home, End, Page Up or Page Down. Select **Clear** to remove an assignment and **Apply settings** to save. An assigned key can take precedence over an Office command, so choose a combination you do not already use. [0.3.1 release notes](https://github.com/xlennart/openOfficeTab/releases/tag/v0.3.1)

## 0.3.0

Both update channels can offer 0.3.1 to older clients. Save and exit all Office applications and the center before upgrading. The installer selects x86/x64 payloads by actual Office bitness. Try disposable document copies: **openOfficeTab Ribbon** or tab bar **… → Mixed Office group (experimental)…**, choose a document in another app, then add the third. The center's **Overview** page has the same entry.

The shorter **…** menu places display, appearance, language and close preferences under **Tab settings**. Minimize affects the whole mixed group; maximize, restore and move keep group placement aligned. **Recover tab bar and windows** exits mixed coordination. Regular/Strict PPTX rename keeps the presentation open; other supported formats may close/reopen and reset undo history. See the [mixed-group guide](mixed-office-groups.md) for steps and limits. Mixed groups remain experimental. Choosing Stable or Beta under **About & updates → Update channel** never downgrades the installed version.

Crowded tabs wrap automatically, up to four rows by default. Choose **Tab overflow** and **Maximum rows** under **Appearance → Layout & behavior** or in the setup guide; two to six rows, single-row scrolling and individual right-edge resizing are available.

Version 0.3.1 selects native 32-bit or 64-bit Office support automatically on **64-bit Windows**. Both payloads are in the same EXE and ZIP; the center remains x64. See the [architecture and test notes](office-x86.en.md).

## Install

1. Save your work and fully exit Word, Excel, and PowerPoint, including background instances.
2. Run the EXE, select the Office components and click **Install**.
3. For the ZIP package, extract all files and run `Install.cmd`.
4. Reopen an Office document. The tab bar appears below the ribbon.

Installation is per user and needs no administrator rights. The installer does not close your documents or change Office security policy. Windows x64 with 32-bit or 64-bit Office is required. The 0.3.0 test environments are host Windows 11 Enterprise 26300 / Office 16.0.20625.20142 x64 and VMware Windows 11 Enterprise Evaluation LTSC 26100 / Office 16.0.20625.20142 x86; other builds and display setups have not all been verified. The installer is unsigned; compare the download with `SHA256SUMS.txt`.

## Interface language

Open **… → Tab settings → Language** and choose **Follow Windows (default)** or select one of ten interface languages. Automatic mode matches the Windows display language and falls back to English. Your choice is saved and syncs across running Office instances. Ribbon labels, menus and subsequent add-in dialogs refresh. File names, paths, document content, Office prompts and native Windows dialogs retain their own language.

In the installer and center, use the language selector in the sidebar or setup content area. It saves the same preference as the native add-in. Center windows refresh on focus after a native-language change. Updates preserve existing settings.

**Language feedback**　Pages in languages other than Simplified Chinese, English and French may have clipped text, awkward wrapping or translation errors. Please include the language, page or menu, and a screenshot if possible. [Report an issue](https://github.com/xlennart/openOfficeTab/issues/new/choose)

## Use

- Click a tab to switch; drag to reorder; middle-click or use `×` to close.
- In the tab bar’s “…” menu, open **Tab settings** and choose **Tabs at left** or **Tabs at right**. Side tabs use a single column. Scroll with the mouse wheel, switch tabs with Up and Down, and drag tabs to reorder them. To resize the sidebar, drag its document-facing edge or set **Sidebar width** in the menu or management center. Vertical and horizontal widths are saved separately.
- Use the arrow at the top of the side bar to collapse or expand it. In the management center, open **Appearance → Shortcuts** to assign **Collapse or expand side tab bar**.
- Enable **Reveal collapsed sidebar at window edge** in **Tab settings** to hide the expand button while collapsed. Hover at the docked edge to show the sidebar temporarily. Move away to collapse it again.
- Drag a tab's right edge to resize it (80–360 DIP) when the tab bar is at the top or bottom.
- Right-click to save, close other tabs, lock, or move to an independent window.
- `+` creates a document; the down arrow lists documents; `…` opens settings.
- Single-taskbar mode is enabled by default for new configurations. It coordinates windows in the current group; independent windows and other groups are excluded.
- Closing from the window title bar offers current / group / cancel with a remember option. Office's own save prompts remain active.
- Recently closed files and per-file tab width / independent-window preferences are stored locally. Unsaved content is not backed up by this add-in.

Settings and logs live under `%LOCALAPPDATA%\openOfficetab`. File history stores encoded, unencrypted paths. Avoid posting those files publicly; use sanitized diagnostics instead.

## Visual tab groups

- Drag a tab to the middle of another tab. Pause until **Release to create group** or **Release to join group** appears, then release. Drop near a tab edge to reorder.
- Click the group name to collapse or expand it. Right-click the name to rename it in the tab bar, change the color, or choose **New document in group**. While renaming, press Enter to save or Esc to cancel.
- For a group within one Office app, choose **Collect documents in one folder…** and select a destination. **Copy files** is the default and keeps the originals. **Move files** moves saved, writable documents within the same drive, then reopens them. The destination must have no conflicting file names.
- Reopening a saved file restores its visual group. Choose **Pin tab group** from the group’s context menu, then use **Pinned groups** on the openOfficeTab ribbon to open any closed files in that group. For a group you want to restore each time, enable **Open when Office starts**.
- Word, Excel, and PowerPoint each open the group’s saved files for their own app. Save new documents to a local or shared file path first. The pinned paths are stored in local settings and are excluded from diagnostic exports.

## Uninstall and recovery

Save and fully exit Office before selecting **Diagnostics & repair → Uninstall** in the management center or running `Uninstall.cmd`. Settings are kept by default. To remove them, run `powershell -NoProfile -File .\scripts\uninstall.ps1 -RemoveSettings` from the extracted ZIP.

If tabs are hidden, use **Recover tabs and windows** on the ribbon. If the add-in does not load, open **Diagnostics & repair** in the management center; save and exit Office before **Repair**. Do not disable Office security prompts.

See the repository's validation record for the tested environment and limits.

MIT License · https://github.com/xlennart/openOfficeTab

## Management center and logs

Version 0.2.2 opens a separate window from **Check for updates**. It shows the new version and release notes, or **You're up to date**. Choose **Update now** to proceed. Save your work and exit Office; existing settings are kept. If Office is running, keep this window open to continue after Office exits.

Use the ribbon management-center entry or Start menu shortcut. Export a JSON report from **Diagnostics & repair → Export diagnostics and logs** and attach it to the original issue with the steps and approximate time. Structured logs exclude document names, paths, content, cell values, accounts and tokens by default; nothing is uploaded automatically. Update checks select available routes automatically, verify signed metadata and installer hashes, and preserve settings. Automatic download/install are opt-in; installation waits until Office exits.

If setup offers **Export redacted diagnostics**, save the JSON from that page and include the setup version and error message in your report. If the completion page reports a problem creating shortcuts or configuring background updates, you can still open the management center from the Office ribbon.

Choose **Start setup guide** after a fresh installation, or open **Overview → Setup guide** in the management center. Existing preferences populate the guide. Changes take effect when confirmed. Choose **Mixed Office group** to enable automatic joining.

Choose **Give feedback on GitHub** in the management center or after a setup failure to open the Issue templates. To include diagnostics, export and review the local JSON file before choosing whether to attach it to a public Issue.

## Beta update channel

Stable 0.3.0 can upgrade 0.2.3 Stable and 0.3.0 Beta clients. Diagnostic logging remains available; non-reproduction is not proof that every intermittent problem is resolved.

From 0.2.3-beta.1, choose **About & updates → Update channel → Stable / Beta**. Stable is the default. Manual and automatic checks share this preference. Switching channels never downgrades. Beta numbers compare numerically; a matching stable version supersedes its Beta. Version 0.2.2 and older remain on stable updates; download the prerelease setup to try Beta initially.

## Rename and support

For saved local documents, right-click the tab and choose **Rename file…**. Regular and Strict PPTX rename keeps the presentation open. Other supported formats save and reopen, resetting undo history; the dialog warns before confirmation. Read-only files, URL-based paths, multiple windows and unsupported formats are refused. Existing target files are never replaced. Network shares have not been fully validated.

In **About & updates**, use **Sponsor on Afdian** to support the project. OSS is the final fallback after existing download routes and keeps signature/hash verification; credentials are never packaged. See [current validation](https://github.com/xlennart/openOfficeTab/blob/main/docs/validation-v0.3.0.md) for actual coverage and limits.
