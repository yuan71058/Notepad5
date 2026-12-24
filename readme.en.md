<div align="center">

# Notepad5

**A lightweight, native, customisable text editor for Windows**

Enhanced fork of [zufuliu/notepad4](https://github.com/zufuliu/notepad4) r6496 · multi-tab · dark theme · Markdown preview · automatic encoding detection · admin-free shell integration

[中文](readme.md) · **English**

</div>

---

## Why Notepad5

Notepad5 keeps what makes Notepad2 / Notepad4 great — **a single portable exe, instant startup, zero install** — and adds the pieces a daily editor is missing:

| Capability | Upstream Notepad4 | Notepad5 |
| --- | --- | --- |
| Multiple files | one document per window | **tabs**, each keeping its own encoding, line ends, lexer, undo history and scroll position |
| Dark theme | editor and some controls | window, menus, toolbar, **tab strip** and editor all dark, optionally following the system |
| Chinese encodings | GBK / UTF-8 | **GB18030** four-byte range, Korean UHC and more, with far fewer misdetections |
| Markdown | no preview | **built-in preview pane** (md4c parser, tables drawn with solid rules) |
| Shell integration | requires administrator | file associations and notepad replacement work **per user** (HKCU) |
| Auto-update | none | **Help → Check for Updates**: reads the repository `latest.json`, downloads through mirrors, enforces SHA-256 and rolls back on failure |
| Release shape | main exe + `matepath.exe` + locale resource DLLs | **two shapes**: *single-file* (one exe, resources unpacked on first run) and *folder* (`locale\zh-Hans\` plus `matepath.exe` beside the exe); the folder shape comes in Chinese and English flavours |
| Builds | x64 / Win32 / ARM64 | **win64 + win32** (no ARM64 build here) |

---

## Screenshots

**Dark theme with two tabs**: `notes.txt` beside the active `sample_code.c`, which picks up the C/C++ lexer from its extension (keywords, strings, numbers and comments in colour); each tab keeps its own encoding, line ends and scroll position, and the status bar shows `C/C++ Source`, `UTF-8`, `LF`, `218 字节`.

![Dark theme with two tabs](doc/images/multi-tab-dark.png)

**Light theme**: the same window with the light palette — tab strip, menus and toolbar all follow.

![Light theme](doc/images/light-theme.png)

**Markdown preview**: source on the left, live preview on the right — headings, lists, task list, strikethrough, quotes, and tables whose solid rules re-flow with the pane width. `Ctrl+Alt+M` toggles the pane, the splitter gives the preview any width it is dragged to (the editor keeps 160 dip), and `Ctrl+Alt+Shift+M` keeps only the preview, hiding the editor and the tab strip. The pane follows Markdown documents: it opens by itself for a `.md` file and collapses when you switch to any other document (opening it by hand there shows a "not a Markdown document" note).

![Markdown preview](doc/images/md-preview.png)

---

## Download

Every package carries the same features; pick whichever packaging you prefer.

**Single-file build (recommended)** — the only executable is `Notepad5.exe` with both languages inside, resources unpacked into the user profile on first run:

| Package | Arch | Notes |
| --- | :---: | --- |
| `Notepad5-v26.30.6496-win64.zip` | x64 | single-file build, recommended |
| `Notepad5-v26.30.6496-win32.zip` | x86 | single-file build for 32-bit Windows |

**Folder build** — `matepath.exe` (plus the Chinese DLLs) sits beside the exe, nothing is written to the user profile; two language flavours:

| Package | Arch | UI language |
| --- | :---: | --- |
| `Notepad5-v26.30.6496-win64-zh-folder.zip` | x64 | **Chinese**: opens in Simplified Chinese on any Windows, English still selectable |
| `Notepad5-v26.30.6496-win32-zh-folder.zip` | x86 | **Chinese**, same |
| `Notepad5-v26.30.6496-win64-en-folder.zip` | x64 | **English**: no Chinese DLL, smallest package |
| `Notepad5-v26.30.6496-win32-en-folder.zip` | x86 | **English**, same |

Want a bilingual folder build (follows the system language)? Compile it yourself with `build\singlefile_build.ps1 -Layout folder`; it is not published.

Unzip anywhere and run `Notepad5.exe` — portable, no registry writes, no installer.
Every package ships `SHA256SUMS.txt`; verify with `certutil -hashfile <file> SHA256`.

**Single-file build**: apart from the readme files the package holds nothing but the exe. English lives in the exe resources, the Chinese `Notepad5.dll` / `matepath.dll` ride along as RCDATA and are unpacked on first start into `%LOCALAPPDATA%\Notepad5\<version>\locale\zh-Hans\`; matepath is embedded too, and the first *File → Browse* or the toolbar Browse button (Ctrl+M) unpacks it into `%LOCALAPPDATA%\Notepad5\<version>\`.

**Folder build**: the package also carries `matepath.exe`, and the Chinese flavour adds `locale\zh-Hans\Notepad5.dll` and `locale\zh-Hans\matepath.dll`, all read from the program folder; nothing is ever written to `%LOCALAPPDATA%\Notepad5\<version>\`. The catch: you cannot copy the exe alone, move the whole folder. The Chinese and English flavours compile their default UI language into the exe (2052 / 1033), so they open in the labelled language on any Windows regardless of the system locale.

Every package keeps settings in `%LOCALAPPDATA%\Notepad5\Notepad5.ini`; put a `Notepad5.ini` next to the exe for portable mode, and then the settings, unpacked resources, auto-save, recovery snapshots and session list all stay in the program folder — no directory is created under `%LOCALAPPDATA%` at all. The 32-bit build also runs on 64-bit Windows.

### UI language

Switch inside the program: **Settings → Language** offers System Language / English / 中文(简体); the change is applied after a restart. The default follows the Windows UI language.

---

## Features

### Release shapes: single-file (embedded) / folder
- Every package comes from the same sources; the differences are three compile-time macros — `NP2_ENABLE_EMBED_LOCALE_DLL` (Chinese DLLs inside the exe), `NP2_ENABLE_EMBED_MATEPATH` (`matepath.exe` inside the exe) and `NP2_DEFAULT_UILANGUAGE` (the UI language used when the ini has no `UILanguage` key: 1024 follows the system, 2052 Chinese, 1033 English).
- **Single-file build** (embedded): a package contains a single `Notepad5.exe`. The English menus, dialogs and string tables are compiled in, the Chinese set travels as an embedded DLL (resource id 202), so no `locale\<language>\Notepad5.dll` has to sit next to it.
- On startup the Chinese DLLs are unpacked to `%LOCALAPPDATA%\Notepad5\<version>\locale\zh-Hans\` (`Notepad5.dll` and matepath's `matepath.dll`) and loaded according to the language setting; `matepath.exe` is an embedded RCDATA resource that the first *File → Browse* or the toolbar Browse button (Ctrl+M) unpacks into the same version folder and starts. A new build unpacks into a new version folder, so a stale copy is never reused.
- **Folder**: `locale\zh-Hans\Notepad5.dll`, `locale\zh-Hans\matepath.dll` and `matepath.exe` are shipped beside the exe and read from there; nothing is unpacked to `%LOCALAPPDATA%` at all, which suits read-only media or setups where you want to know exactly what files the program consists of. Two flavours are published: Chinese (default 2052) and English (default 1033, no Chinese DLL), the latter opening in the labelled language on any Windows; a bilingual folder build that follows the system is available by compiling with `-Layout folder`.
- Settings default to `%LOCALAPPDATA%\Notepad5\Notepad5.ini`, so the program folder may be read-only; a `Notepad5.ini` next to the exe switches to portable mode.
- Both shapes import system DLLs only (`kernel32/user32/gdi32/comctl32/comdlg32/advapi32/shlwapi/shell32/ole32/oleaut32/uxtheme/imm32/msvcrt`) — no MinGW runtime DLLs.

### Check for Updates (auto-update)
- **Help → Check for &Updates...**: reads `latest.json` from the root of the `yuan71058/Notepad5` repository (trying built-in GitHub raw mirrors and a Gitee raw fallback in order), compares numeric version parts, and shows release notes and package size when a newer version exists.
- Downloads the package matching the running build shape (`variant` is `single`, `folder-zh` or `folder-en`; `platform` is `win-x64` / `win-x86` in the manifest); GitHub URLs are expanded through accelerator mirrors and support resume, cancel and retry. **SHA-256 is enforced** after download; a mismatch deletes the file and tries the next candidate.
- After verification a detached PowerShell script waits for the editor to exit: the single-file build backs up and replaces `Notepad5.exe`; folder builds unpack and replace `Notepad5.exe`, `matepath.exe` and the locale DLLs as a package while preserving `Notepad5.ini` and other user files, rolling back on failure and restarting. A read-only program folder is rejected before exit.
- Full details (manifest URLs, `latest.json` schema, release workflow, debugging and troubleshooting): [doc/check-for-updates.md](doc/check-for-updates.md).

### UI language
- One exe carries both languages: Settings → Language offers System Language / English / 中文(简体), and the change asks whether to restart now. A language whose resources are not shipped never shows up there - the English folder build has no `locale\zh-Hans\`, so its menu lists only System Language and English.
- The default follows the Windows UI language; the choice is stored as `UILanguage` in the ini (1033 = English, 2052 = Simplified Chinese, 1024 = follow the system). The Chinese and English packages compile that default in, so a missing key still means the package language.
- Chinese comes from `locale\zh-Hans\Notepad5.dll` (embedded then unpacked in the embedded package, shipped in the folder package), English from the exe's own resources.

### Multi-tab editing
- **The tab strip is always visible**, even with a single file open; each document gets its own tab, and dropping or opening several files gives each one its own tab.
- Every tab keeps its own encoding, line ends, lexer and undo history, and remembers its **caret, selection and scroll position** across tab switches (*Settings → Other Settings → Remember Caret Position per Tab*, on by default, ini key `[Settings] RememberCaretPosition`).
- Each tab carries a `×` close button on its right (a tab is at most 240 px wide, then they split the strip width evenly and shrink as more open, down to 64 px, all DPI scaled); **double-clicking a tab or middle-clicking it** closes that tab as well, and dirty documents still prompt.
- **Double-click the empty area right of the last tab** to open a new blank tab (*Settings → Other Settings → Double-click Tab Bar Empty Area to New Tab*, on by default, ini key `[Settings] TabBarDoubleClickNewTab`).
- **Open new files in a new tab** (on by default, ini key `[Settings2] OpenInNewTab`, switchable in the Settings menu): files opened by double-clicking in Explorer, from the command line, by dropping them or from a second instance land in a new tab of the running window; a file already open in a tab is brought to front instead of being duplicated. Unticking it restores the classic Notepad4 behaviour of a new window per file; `-n` always forces a separate window. Opening into a new tab no longer asks to save the current document first — that tab simply stays open.
- Right-click a tab for **Close Tab / Close Other Tabs / Close All Tabs**; the *File* menu also gains **Close Tab**.
- **Restore last session, unsaved content included** (*Settings → Other Settings*, on by default, ini key `[Settings] RestoreSession`): closing the window no longer prompts tab by tab — every tab, including modified buffers and untitled documents, is written to the `Session` folder and restored on the next start with its modified state (saving writes back in the original encoding, ANSI/GBK included); caret and scroll positions are restored as well. Unticking it restores the old behaviour: a single blank document at startup and a save prompt for each dirty tab on exit.
- **Save All**: the toolbar icon and *File → Save All* (`Ctrl+Alt+Shift+S`) save every modified tab in one go; untitled tabs still ask for a path one by one.
- **Find and replace across tabs**: tick *Search in all tabs* at the bottom of the Find and Replace dialogs. Find next / previous then walks the tabs, switching to the one with a hit and selecting it; Find all counts and marks the hits of every tab and opens a hit list where a double-click or Enter jumps to that match; Replace all edits every tab, each document keeping its own undo step.
- **Per-tab view state**: zoom, whitespace and EOL display, indent guides and long line markers are stored per tab, restored when switching back, and inherited by a new tab.

### Markdown preview
- *View → Markdown Preview* (`Ctrl+Alt+M`) opens a pane on the right of the same window; editor and preview scroll in sync, and pressing it again (or closing the pane) returns to a full-width editor.
- **The pane follows Markdown documents**: it opens by itself when you open or switch to a `.md` file and collapses when you switch to anything else (that automatic collapse is not written to the config, so the next start is a normal split view). Opening it by hand on a non-Markdown document shows only a "not a Markdown document" note, an empty document gets the guided sample, and *View → Preview Only* is greyed out there.
- Parsing is done by [md4c](https://github.com/mity/md4c) (MIT, CommonMark 0.31 compliant) instead of a hand-written line-by-line converter: headings 1–6, ordered / unordered / loose lists, task lists (`☐` / `☑`), block quotes, fenced and inline code, strikethrough, tables, and bare URLs / e-mail addresses.
- Tables in the preview are drawn with **solid GDI rules** (horizontal lines through the row centre, vertical lines spanning the row box), so they stay unbroken with Chinese or monospaced fonts; the pane width is draggable and columns re-flow with it.
- A rebuild paints exactly one frame at the end (painting is off meanwhile) and is skipped outright when neither the source hash nor the pane width changed; scrolling, wheeling and resizing freeze the pane first and repaint once — typing and scrolling no longer flicker.
- Preview only, no export: convert with an external tool if you need HTML.

### Links and right-click
- The first entry of the editor's right-click menu is **Open Link**: URLs, `file://` and local paths go to the default system handler; the entry is **left out entirely when there is no link or path under the caret** (a selection, the word under the caret and `#anchor` all count). Cut / copy / paste and the rest follow below it.

### Appearance
- The dark theme covers window, menus, toolbar, tab strip and editor, and is compiled into the exe — a single folder is enough.
- *Settings → Style Theme* offers **Follow system / Light / Dark**, and following the system reacts live to Windows theme changes.
- The toolbar uses the [Lucide](https://lucide.dev) line icon set (16/24/32/40/48 px bitmaps), so strokes stay even in the dark theme; the embedded matepath browser got its own toolbar (14 buttons, 15 icon slots) redrawn from the same art.
- **The toolbar wraps with the window width**: when the window narrows, icons on the right flow onto extra rows instead of disappearing; widening the window restores one row and the editor area follows the toolbar height.
- **Hover a tab for the full path**: a tooltip under the tab shows that tab's complete file path (untitled tabs show "Untitled"); it hides when the mouse leaves or the button is pressed.
- The tab strip takes the system UI font (`SPI_GETNONCLIENTMETRICS`, 110%, scaled with DPI), draws flat rectangular tabs with a blue indicator on the active one, and shows a vector close cross with a round hover backdrop.

### Automatic encoding detection
- BOM-less **GB18030** is detected correctly; four-byte characters (e.g. `𠀀`) no longer show up as `\xNN`.
- **Korean UHC / cp949**, whose bytes are also valid GBK, is settled by the system charset detector (MLang) instead of turning into mojibake; when the system ANSI code page (GBK etc.) accepts the text only CJK double-byte candidates may override it, so single-byte pages such as Windows-1254 cannot hijack the file.
- BOM-less UTF-16LE / BE, UTF-8, Big5, Shift-JIS and GBK are all detected by content.
- The result is shown in the status bar and can be changed with *Save As*.

### Admin-free Windows integration
- **File type associations** for 24 extensions (txt log ini md json xml c h cpp hpp cs java py go rs js ts php sql bat ps1 sh yaml toml), written to `HKCU\Software\Classes` — no administrator needed, and unticking removes them without disturbing an existing "Open with" preference.
- **Replace Windows Notepad** writes HKLM when elevated and falls back to HKCU otherwise, so it works either way.

### Languages and syntax
- Chinese and English ship in the same package; the other 10 upstream locales (de fr it ja ko pl pt-BR ru sl zh-Hant) are not built for this version and are not listed in the switcher. The list is built from what actually exists: languages without a resource DLL are deleted from the menu at startup, so there is never an entry that silently does nothing.
- All upstream lexers, code folding, auto-completion and API lists come along.

---

## Changes since upstream r6496

| Symptom | Fix |
| --- | --- |
| Short CRLF files reopened as 1–2 lines with visible CR/LF boxes | The scalar branch of Scintilla's `CellBuffer` tested line ends with `BitTestEx()`, which never matched in this MinGW build; it now compares `\r` / `\n` (plus Unicode line ends) directly |
| "Follow system" theme came back dark after a restart | The read default differed from the write default (`StyleTheme_Dark` vs `StyleTheme_AppDefault`), and `SetIntEx` only writes a key when it differs from the default — picking "follow system" deleted it |
| Word wrap turned off after switching tabs | A new tab's `EditFileVars` was memset to zero, and `Apply()` on switch pushed `SC_WRAP_NONE` |
| Tab strip stayed light in the dark theme | `SysTabControl32` never sends `NM_CUSTOMDRAW`; the strip is now `TCS_OWNERDRAWFIXED` with `WM_DRAWITEM` painting |
| "Close All" only cleared the current tab | The last tab went through `FileLoad(FileLoadFlag_New)`, and `TabPrepareForLoad()` opened yet another tab; it now reuses the tab in place |
| Advanced defaults were font quality ClearType and rendering Direct2D | Now font quality **Default** and rendering **Legacy GDI**; this only applies when the ini has no key for them, existing values stay |
| The theme switch was buried under the Scheme menu | The `Style Theme` submenu moved to the Settings menu, directly above Appearance; all 12 upstream resource sets got the same menu structure |
| The matepath toolbar still used the old colour bitmaps | matepath's resource script points at its own `matepath\res\Toolbar*.bmp` (15 slots) rather than the same-named files under `res\`, so swapping the editor icons never touched it; all five sizes (16/24/32/40/48) were re-rendered from the same Lucide line art |
| matepath was always dark and ignored the editor's theme | Two causes: matepath's `StyleTheme` key defaulted to Dark instead of follow-system, and the editor never told it the current brightness. `TryBrowseFile()` now passes `-T light|dark`; matepath applies it to that run only and keeps its own ini choice intact |
| The context-menu entry still read `Edit with Notepad&4` | In the resource string the digit 4 doubled as the program name and as the mnemonic; after the rename to Notepad5 the name moved on but the mnemonic did not, so all 12 upstream resource sets now use `Notepad&5` |
| Every Help menu entry (project home, latest release, issue, feature request, online wiki) went to upstream `zufuliu/notepad4` | *Latest Release*, *Report Issue* and *Online Wiki* remain, all on `github.com/yuan71058/Notepad5` (Online Wiki opens `CODE_WIKI.md`, which carries both editions), followed by *Command Line Help* and *About*; Project Home and Latest Build are gone from both the English and the Chinese resources; the About box's project link now reads `github.com/yuan71058/Notepad5` |
| The Chinese package opened in English | A previous single-language build left objects behind, so the "multi-language" exe was linked with the locale loader compiled out; the build script now cleans up, and that Chinese package shipped `UILanguage=2052` (the language is now picked in Settings → Language instead of by package) |
| Packages needed a `locale\` tree plus `matepath.exe` | The default is now the embedded package: English resources are compiled into the exe, the Chinese ones become `Notepad5.dll` / `matepath.dll`, embedded as RCDATA (202 / 203) and unpacked at startup by `ExtractEmbeddedLocaleDLLs()` to `%LOCALAPPDATA%\Notepad5\<version>\locale\zh-Hans\`; the loader falls back to that folder, and `matepath.exe` (201) is unpacked on demand by `TryBrowseFile()` — the package holds one exe. The folder package is kept as well (`-Layout folder`, both embed switches compiled out), and both shapes ship side by side |
| Settings could only live next to the exe, so installing under Program Files needed rights | `FindIniFile()` defaults to `%LOCALAPPDATA%\Notepad5\Notepad5.ini` and only uses portable mode when a `Notepad5.ini` already sits next to the exe |
| The UI language was fixed at build time | The Language menu is back with System Language / English / 中文(简体) and sits under Settings → Language; the 10 locales that are not built are dropped from the menu, and any language without a resource DLL (Chinese in the English folder build, say) is removed from the menu at startup |
| Closing an unsaved document asked whether to save twice | The exit path already calls `TabsSaveAll()`, which prompts for every modified tab including the active one, and then called `FileSave(FileSaveFlag_Ask)` on the active document once more; the duplicate is gone and `ExitApplication()` keeps only `TabsSaveAll()` |
| Dropping several files opened only the first and silently dropped the rest | `MsgDropFiles()` asked `DragQueryFile()` for index 0 only; it now reads the file count and loads each path into its own tab (`FileLoad()` asks for a new tab when needed), while a dropped folder still opens the file dialog and only when it is the single item |
| A dialog or menu text change in the single-file build never showed up after a rebuild, while the folder build was fine | `ExtractEmbeddedResource()` reused any existing file with the same size, and editing DLU values or strings keeps the byte count identical, so the old DLL in `%LOCALAPPDATA%` kept being loaded; it now compares bytes (memory map plus `memcmp`) and overwrites unless the content matches |
| `locale\zh-Hans\Notepad4.rc` pointed at `..\doc\Notepad5 DarkTheme.ini`, one level too shallow | The build failed with `can't open file`; fixed to `..\..\doc\`, matching the `..\..\res\` prefix used elsewhere in the same file |
| Find and replace only ever saw the active document | Added *Search in all tabs*: find next / previous wrap through the tabs, find all counts every tab and opens a hit list (double-click or Enter jumps), replace all edits every tab with a per-document undo step; with the box unticked the old single-document path runs unchanged |
| Switching tabs reported the other file as deleted or changed | The switch replaced the document pointer but never reinstalled file watching, so the new path was compared against the old timestamp; it is reinstalled on every switch now |
| A running "find all" scan kept working on the wrong document after a switch | The scan is driven by a timer in slices and was not stopped on switching; it is stopped before the switch |
| Zoom, whitespace, EOLs, indent guides and long line markers leaked between tabs | Those live on the Scintilla *view*, not the document; each tab now stores its own copy, restores it on switching, and a new tab inherits the current settings |
| Markdown preview was a hand-written line converter that mis-parsed tables, nested lists and quotes | Replaced by **md4c** (C sources vendored under `md4c\`, which must be compiled as C), with preview text and style runs growing dynamically, so the old 4096-run cap is gone |
| Table borders had to be spelled out with characters, and `─` turns into a short dash in Chinese fonts while fallback fonts break the alignment | Border characters became invisible placeholders, and the preview window paints 3 px solid rules with GDI; lines are repainted after scrolling, programmatic scrolling and redraws |
| Saving several tabs meant saving them one at a time | Added **Save All** (toolbar icon + File menu + `Ctrl+Alt+Shift+S`) |
| The link entry sat further down the right-click menu as "Open" | Renamed to **Open Link** and moved to the first row |
| The preview pane could not be dragged and the table grid tore apart on resize | The 900 dip preview cap is gone (the editor keeps a fixed 160 dip minimum) and the splitter is its own 8 dip groove that can be grabbed anywhere; table columns are redistributed over the pane width, an over-wide cell is cut at a character boundary with an ellipsis instead of wrapping, and borders are painted on the cell grid so vertical strokes run through the row boundaries; new **preview only** mode on `Ctrl+Alt+Shift+M` |
| Python or C++ source was laid out as Markdown in the right-hand pane | The pane now appears for Markdown documents only: it collapses when you switch away and comes back on `*.md`; opened by hand elsewhere it shows a one-line note, and *Preview Only* is greyed out there |
| The preview flickered while typing (blank, jumped to the end, jumped to the top - one frame each) | Painting is frozen for the whole rebuild and exactly one frame is shown; a render whose source hash and pane width are unchanged is skipped entirely; scrolling, wheeling and resizing freeze first and repaint once |
| After the tab strip narrowed, a row of stale close crosses stayed above the preview | The strip is laid out even while hidden, and a width change repaints the whole strip row, children included (`RDW_ALLCHILDREN`), so no old frames or crosses survive |
| One click on the splitter widened the preview by itself | Moving less than 3 px after pressing the splitter counts as a click, so the width stays put and nothing is written to the config; `PreviewWidth` only changes on a real drag |
| Toolbar icons on the right were pushed out of view on narrow windows | The toolbar now has `TBSTYLE_WRAPABLE` and wraps onto extra rows; the ReBar band is variable-height and follows the wrapped toolbar via `ToolbarSyncHeight`, and the editor offset is adjusted accordingly |
| With many tabs only a truncated filename was visible, with no full path | Hovering a tab shows a custom tooltip below it with the complete file path (the active tab uses the current file, untitled tabs show "Untitled"); it hides on leaving or mouse down |

---

## Upgrading from Notepad4

1. Put the new `Notepad5.exe` in a fixed folder (for example `C:\Program Files\Notepad5` or `D:\Tools\Notepad5`) — not in `%LOCALAPPDATA%\Notepad5`, which is where the resources and matepath get unpacked.
2. Copy your old `Notepad4.ini` to `Notepad5.ini` next to the exe (portable mode picks it up) or to `%LOCALAPPDATA%\Notepad5\Notepad5.ini`.
3. The old `%LOCALAPPDATA%\Notepad4` folder and its *Apps & features* entry can be removed by hand.

---

## Building from source

Requires MinGW-w64 (GCC 15 or newer) inside an MSYS2 environment.

```powershell
# single-file build (default -Layout embedded): one dual-language exe per architecture
# output in build\bin\SingleFile_x64 / SingleFile_win32
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 x64
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 win32

# folder build (bilingual): exe + locale\zh-Hans\*.dll + matepath.exe
# output in build\bin\Folder_x64 / Folder_win32
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 x64 -Layout folder
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 win32 -Layout folder

# folder build, Chinese / English: -UILanguage zh|en bakes the default UI language in
# output in build\bin\Folder_x64_zh and Folder_x64_en (win32 likewise)
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 x64 -Layout folder -UILanguage zh
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 x64 -Layout folder -UILanguage en

# single-file build: one exe carrying both languages (English in its own resources,
# Chinese in the embedded satellite DLLs), default UI language follows the system
# output in build\bin\SingleFile_x64 (win32 likewise); embedded no longer takes -UILanguage
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 x64 -Layout embedded
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 win32 -Layout embedded

# packages: -Layout embedded|folder|folder-zh|folder-en|both|all|langs
# langs emits three per architecture: single-file (both languages) + -zh-folder + -en-folder
# doc\release-notes-<ver>.md, when present, is copied to build\release\发布说明-<ver>.md
# packing also creates an annotated tag v<ver> at HEAD and pushes it to origin (Gitee)
# and github (GitHub); an existing tag is not moved (-Retag forces it, -NoTag skips)
powershell -ExecutionPolicy Bypass -File build\mingw\pack_release.ps1 -Version v26.30.6496 -Arch all -Layout langs
```

The script drives g++ / windres with the same switches as `build\mingw\Makefile`: each layout (language variants included) compiles its own set of C++ objects per architecture, since the embed switches and default language differ and objects cannot be shared; the Chinese resources are turned into `Notepad5.dll` / `matepath.dll` with windres plus `g++ -shared -nostdlib`, the single-file layout then links them together with `matepath.exe` as RCDATA, while the folder layout skips the embedding and drops the three files into the output folder (`locale\zh-Hans\` holding the two DLLs, none in the English build), relying on `-DNP2_ENABLE_EMBED_LOCALE_DLL=0 -DNP2_ENABLE_EMBED_MATEPATH=0 -DNP2_DEFAULT_UILANGUAGE=<1033|2052>`. Every layout needs `build\bin\Release_x64\obj\libscintilla.a` (or the `Release_Win32` one) to already exist — Scintilla is not rebuilt by this repository.

<details>
<summary>Build traps worth knowing</summary>

- After running `build_singlelang.ps1` (the previous approach, which temporarily edited the resources to compile one language into the exe), a plain multi-language build must recompile its objects: leftover `.obj` files link an exe with `LoadLocalizedResourceDLL()` compiled out. The current `singlefile_build.ps1` does not touch any source file.
- `notepad4.mk` does **not** list `obj\libscintilla.a` as a prerequisite of the exe; after editing anything under `scintilla\src\*.cxx` delete the exe or `touch` a `.cpp`, or it will not relink.
- 32-bit builds must not link `-lmlang`: MLang is used only through `CoCreateInstance` and vtable calls, and the i686 mingw-w64 toolchain ships no `libmlang.a`.
- With a GCC `@response-file`, an option and its value must sit on **the same line** (`-Isrc`, never `-I` newline `src`), and paths must use forward slashes: backslash is an escape character there, so `src\EditLexers` collapses into `srcEditLexers`.
- The MSYS2 i686 g++ needs `E:\path\msys64\mingw32\bin` on `PATH` (its own libisl/libmpc DLLs live there); called directly without it, the compiler exits with status 1 and prints nothing at all.
- Resource scripts have the same rule: a `RCDATA "…"` path must use forward slashes, otherwise `\S` / `\n` are read as escape sequences and windres reports `unrecognized escape sequence`.
- `md4c\` (the Markdown preview parser) is plain C: the script compiles those files separately with `-x c -std=gnu11 -Os`, since compiling them as C++ fails on implicit `void*` conversions.

</details>

---

## Documentation

- Code structure, build chain, packaging and troubleshooting: [CODE_WIKI.md](CODE_WIKI.md), English edition in the `## English` section
- Check for Updates (auto-update) configuration, manifest schema and release workflow: [doc/check-for-updates.md](doc/check-for-updates.md)
- Chinese version: [CODE_WIKI.md](CODE_WIKI.md)

---

## Licence

BSD 3-Clause, inherited from upstream — see [License.txt](License.txt). Scintilla 5.7.0 keeps its own licence; the Markdown preview uses md4c (MIT); the Lucide icons are ISC licensed — all three have their own section in `License.txt`.

- Gitee: <https://gitee.com/yuan71058/notepad5>
- GitHub: <https://github.com/yuan71058/Notepad5>
- Upstream: <https://github.com/zufuliu/notepad4>

---

## Buy the author a cola

If Notepad5 has been useful to you, you are welcome to buy the author a bottle of cola — just scan the WeChat Pay QR code below:

<img src="doc/images/wechat-pay.png" width="320" alt="WeChat Pay QR code">

