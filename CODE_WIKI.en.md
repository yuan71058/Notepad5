# Notepad5 Code Wiki

This document describes the working tree at `E:\SRC\notepad4-main`, version `26.23.6392` (upstream `r6392`, `VERSION_HASH 15084ec1`). All paths are relative to the repository root; line numbers come from the current sources and will drift as code changes.

Notepad5 is an enhanced fork of Notepad4: the product name is Notepad5, the release is a single exe carrying both Chinese and English UI, and the matepath file browser is compiled into that exe. Project files and source file names are still upstream's `Notepad4.*`; only the executable name and the product identifiers inside resources say Notepad5.

## 1. Overview

| Item | Value |
| --- | --- |
| Product | Notepad5 (`Notepad5.exe`, window class `Notepad5`) |
| Upstream | zufuliu/notepad4 r6392, BSD-3-Clause |
| Role | Lightweight Windows text / code editor, portable |
| Engine | Embedded Scintilla (editor, lexers, Direct2D / GDI back ends) |
| UI | Raw Win32 + Common Controls, owner-drawn menus, dark mode, per-monitor DPI |
| Language | C++20; Scintilla is C/C++; helper scripts in Python / PowerShell |
| Main project | `build/VisualStudio/Notepad4.vcxproj` (MSVC); `build/singlefile_build.ps1` (MinGW) |
| Release shape | three packages per architecture: *single-file* (one exe, five files) plus the *folder* shape in Chinese and English flavours (eight and six files) — six zips in total |
| Version | `src/VersionRev.h`: MINOR 26 / BUILD 21 / REV 6392 |
| Platforms | Windows Vista to 11, Server 2008 to 2025; Win32 and x64 only in this fork |

Five things differ from upstream: the two release shapes (single-file / folder, the folder one in three language flavours), the in-app UI language switch, settings and resources living under `%LOCALAPPDATA%`, help links pointing at this repository, and matepath following the editor's theme.

## 2. Directory map

| Path | Responsibility |
| --- | --- |
| `src/` | Application: window, editor wrapper, styles, encoding, completion, dialogs, helpers |
| `src/EditLexers/` | One `stl*.cpp` per language, each defining `EDITLEXER` tables |
| `scintilla/` | Embedded Scintilla: `src/` core, `lexers/`, `lexlib/`, `win32/` platform layer |
| `matepath/` | File browser, standalone Win32 project; embedded as RCDATA in the single-file package, shipped beside the exe in the folder ones |
| `md4c/` | Markdown preview parser (upstream mity/md4c C sources, MIT); must be compiled as C |
| `locale/` | Per-language resource projects; only `zh-Hans` is built here |
| `res/` | Icons, toolbar bitmaps, manifests |
| `build/` | `singlefile_build.ps1`, `mingw/pack_release.ps1`, VS projects, `BuildAll.py` |
| `doc/` | Default INI, dark theme INI, historical notes |
| `tools/` | Icon / resource / locale sample generators |
| `wiki/` | Upstream GitHub wiki submodule (not needed to build) |

## 3. Release shape: two languages in one exe

This is the part to understand first. English resources are compiled into the exe; Chinese resources are built as resource-only DLLs and embedded, together with `matepath.exe`, as RCDATA into the same exe, then unpacked to the user profile on first run.

### 3.1 At build time

1. `windres` compiles `locale/zh-Hans/Notepad4.rc` and `locale/zh-Hans/matepath.rc` into `.res` files.
2. `g++ -shared -nostdlib -Wl,--no-insert-timestamp` links them into `Notepad5.dll` (~160 KB) and `matepath.dll` (~191 KB) — resources only, no code.
3. The script writes a small `embed.rc` declaring three binaries as RCDATA:

| Resource ID | Constant | Payload | Unpacked to |
| --- | --- | --- | --- |
| 201 | `IDR_MATEPATH_EXE` | `matepath.exe` | `%LOCALAPPDATA%\Notepad5\<version>\matepath.exe` (portable mode: next to the exe) |
| 202 | `IDR_LOCALE_NOTEPAD5` | `Notepad5.dll` | `%LOCALAPPDATA%\Notepad5\<version>\locale\zh-Hans\Notepad5.dll` (portable mode: next to the exe) |
| 203 | `IDR_LOCALE_MATEPATH` | `matepath.dll` | `%LOCALAPPDATA%\Notepad5\<version>\locale\zh-Hans\matepath.dll` (portable mode: next to the exe) |

4. `embed.rc` becomes a COFF object and is linked once with the main `.res`, `libscintilla.a` and all `.obj` files, producing one `Notepad5.exe`.

The IDs are defined in `src/resource.h:7-9`.

### 3.2 At run time

- `wWinMain` (`src/Notepad4.cpp:508`) → `FindIniFile()` → `LoadFlags()` → `ExtractEmbeddedLocaleDLLs()` (call site `src/Notepad4.cpp:587`, implementation `src/Helpers.cpp:1752`).
- `ExtractEmbeddedLocaleDLLs()` builds the path from `GetEmbeddedRuntimeDir()` (`src/Helpers.cpp:1680`) — `%LOCALAPPDATA%\Notepad5\<VERSION_FILEVERSION>` — creates `locale\zh-Hans\`, and calls `ExtractEmbeddedResource()` (`src/Helpers.cpp:1712`) for payloads 202 and 203. An existing file is compared byte by byte (memory map plus `memcmp`) and only reused when it matches, otherwise overwritten — the earlier "same size, keep it" rule kept serving a stale DLL after a text-only rebuild. In portable mode (a `Notepad5.ini` next to the exe, detected by `IsPortableMode()`) that folder *is* the program folder: no version subdirectory and nothing under `%LOCALAPPDATA%`.
- `LoadLocalizedResourceDLL()` (`src/Helpers.cpp:1624`, called at `src/Notepad4.cpp:596` and `:644`) first looks for `locale\<lang>\` next to the exe, then falls back to the unpacked copy. If the Chinese DLL is missing it returns `nullptr` and the UI stays on the English resources compiled into the exe.
- matepath is not started with the editor: `TryBrowseFile()` (`src/Edit.cpp:6774`) calls `ExtractEmbeddedMatepath()` (`src/Edit.cpp:6759`) to unpack payload 201 into the version directory and then `ShellExecuteEx`. matepath keeps its own `matepath.ini` in that same directory.

So the only files outside the exe are two Chinese DLLs plus an on-demand `matepath.exe`; deleting them simply makes the next run recreate them.

### 3.3 The folder layout

The same sources build a second shape: compile `NP2_ENABLE_EMBED_LOCALE_DLL` and `NP2_ENABLE_EMBED_MATEPATH` both to 0 (`build\singlefile_build.ps1 -Layout folder`).

| | Single-file | Folder |
| --- | --- | --- |
| RCDATA payloads 201 / 202 / 203 | present | absent |
| `ExtractEmbeddedLocaleDLLs()` / `ExtractEmbeddedMatepath()` | compiled in, run at startup | inside `#if`, not compiled at all |
| Chinese DLLs come from | `%LOCALAPPDATA%\Notepad5\<version>\locale\zh-Hans\` | `locale\zh-Hans\` next to the exe (the loader's first-choice path) |
| matepath comes from | the unpacked copy in the version directory | `matepath.exe` next to the exe |
| Files per package | 5 | 8 (`matepath.exe` plus the two DLLs); 6 in the English flavour |
| Writes to the user profile | creates the version directory, three files (in portable mode: the program folder) | only `%LOCALAPPDATA%\Notepad5\Notepad5.ini` (settings; portable mode keeps it in the program folder) |

The folder shape also comes in two published default-language flavours (the same sources plus `-DNP2_DEFAULT_UILANGUAGE=1033` or `2052`, see 7.2): Chinese `Folder_<arch>_zh` and English `Folder_<arch>_en` (no `locale\` folder). A bilingual `Folder_<arch>` that follows the system can still be built, but it is not published. The baked default only decides what `UILanguage` means when the ini has no such key; the *Settings → Language* choice still wins and is still written to the ini.

The folder build has to be moved as a whole; carrying the exe away alone drops the UI back to English and loses matepath. In that layout matepath writes its ini beside its exe (its portable rule: any location outside `C:\Program Files` counts as portable), and the pack script strips such leftovers recursively.

## 4. Layers

```mermaid
flowchart TB
    subgraph Shell[Win32 shell]
        A[Notepad4.cpp<br/>window / messages / menus / file dispatch]
        B[Dialogs.cpp]
        C[DarkMode.cpp]
        D[Dlapi.cpp]
        E[Helpers.cpp<br/>INI / paths / DPI / unpacking]
    end
    subgraph Logic[Application logic]
        F[Edit.cpp]
        G[EditEncoding.cpp]
        H[EditAutoC.cpp]
        I[Styles.cpp]
    end
    subgraph Lang[Language definitions]
        K[EditLexer.h]
        L[EditLexers/stl*.cpp]
    end
    subgraph Engine[Scintilla]
        M[ScintillaWin.cxx]
        N[Editor / Document / EditView]
        O[Lexers + lexlib]
        P[SurfaceD2D / SurfaceGDI]
    end
    subgraph Res[Embedded payloads]
        Q[201 matepath.exe]
        R[202 / 203 Chinese resource DLLs]
    end
    A --> B & C & D & E & F & G & H & I
    I --> K --> L
    F & G & H & I --> M
    M --> N & O & P
    E -->|unpack| Q & R
```

### 4.1 Main flows

- **Startup**: `wWinMain` → `InitApplication` (704) → `InitInstance` (757) → register class, load resource DLL, set up DPI and dark mode.
- **Open**: menu / drag-drop / command line → `FileLoad` (7744) → `EditLoadFile` (`src/Edit.cpp:970`) → encoding and EOL detection → write into Scintilla → `Style_SetLexer`.
- **Editing**: `MainWndProc` (1123) → `MsgCommand` (3624) → `Edit*` → `SciCall_*` → Scintilla → `SCN_*` back into `MsgNotify` (5603) to refresh title and status bar.
- **Save**: `FileSave` (8023) → `EditSaveFile` (`src/Edit.cpp:1145`) → re-encode as needed (BOM included) → write → clear savepoint.
- **Language switch**: `SetUILanguage` (3185) stores `[Settings2] UILanguage` and offers a restart; after the restart `LoadFlags` (7208) reads it and `ValidateUILangauge` (3141) picks the radio item. Menu ids come from `LangIdFromMenu()`; `IsLanguageMenuAvailable()` probes `locale\<lang>\Notepad5.dll`, and `PruneUnavailableLanguages()` deletes the entries with no resources from `MsgCreate` (which is why the English folder build shows only System Language and English).

## 5. Modules

### 5.1 `src/Notepad4.cpp` — window and lifetime

| Function | Line | Role |
| --- | --- | --- |
| `wWinMain` | 508 | Entry point, common controls, window, message loop |
| `InitApplication` | 704 | Register window class, global resources |
| `InitInstance` | 757 | Create main window, load resource DLL, prepare DPI / dark mode |
| `MainWndProc` | 1123 | Dispatch `WM_COMMAND`, `WM_NOTIFY`, `WM_DPICHANGED`, `WM_THEMECHANGED` |
| `MsgDPIChanged` | 2979 | Recompute layout and style metrics |
| `MsgThemeChanged` | 3018 | Refresh colours when the system theme flips |
| `MsgCreate` | 2751 | Toolbar, status bar, editor window, menus |
| `MsgSize` | 3057 | Child layout |
| `MsgInitMenu` | 3291 | Update checks, MRU, language list before a menu opens |
| `MsgCommand` | 3624 | All menu / accelerator commands |
| `MsgNotify` | 5603 | Scintilla `SCN_*` and control notifications |
| `EditCreate` | 2613 | Create the Scintilla child window and direct-call pointer |
| `LoadSettings` / `SaveSettingsNow` | 6079 / 6362 | INI read / write |
| `ParseCommandLine` | 7101 | File, encoding, language, line, read-only switches |
| `LoadFlags` | 7208 | Reads `[Settings2]`: single instance, language, window modes |
| `FindIniFile` | 7289 | Chooses portable or `%LOCALAPPDATA%` ini |
| `FileLoad` / `FileSave` | 7744 / 8023 | Top-level open / save |
| `TabsSaveAll` | 4087 | Walks every tab and saves it; the exit path (1086) and the *Save All* command (6067, `IDM_FILE_SAVEALL`, `Ctrl+Alt+Shift+S`) both route through it |
| `ValidateUILangauge` / `SetUILanguage` | 3141 / 3185 | Language mapping, switching, persistence |

`FindIniFile()` rule: a `Notepad5.ini` next to the exe means portable mode; otherwise `%LOCALAPPDATA%\Notepad5\Notepad5.ini`, created along with the folder and seeded from `Notepad5.ini-default` and `Notepad5 DarkTheme.ini-default` beside the exe. The portable test is shared through `IsPortableMode()` (`src/Helpers.cpp`), which also picks the `GetAppDataFolder()` result, so the unpacked resources and the `AutoSave` / `Recover` / `Session` folders follow the ini into the program folder.

### 5.2 `src/Edit.cpp`

| Function | Line | Role |
| --- | --- | --- |
| `EditDetectEOLMode` | 429 | Line-ending detection (with SIMD branches) |
| `EditLoadFile` | 970 | Read, detect encoding and EOL, push into Scintilla |
| `EditSaveFile` | 1145 | Pull text, re-encode, write |
| `EditSortLines` | 4067 | Sorting (case, numeric, reverse) |
| `EditFindNext` | 5313 | Next match |
| `EditFindAll` | 5728 | Find all / select all matches |
| `EditReplaceAll` | 5803 | Replace in document |
| `EditReplaceAllInSelection` | 5870 | Replace inside selection |
| `ExtractEmbeddedMatepath` | 6759 | Unpack payload 201 |
| `TryBrowseFile` | 6774 | Browse command: unpack, launch matepath, report failure |

### 5.3 `src/SciCall.h`

`InitScintillaHandle` (24) resolves the pointer with `SCI_GETDIRECTPOINTER`; `SciCall(m,w,l)` (30) calls `Scintilla_DirectFunction` instead of `SendMessage`. The rest of the header is several hundred inline `SciCall_*` wrappers around `LRESULT` and pointer casts. The Scintilla entry point is `scintilla/win32/ScintillaWin.cxx:818`.

### 5.4 Styles and language definitions

- `EDITSTYLE` (`src/EditLexer.h:63`): one style slot (`iStyle/rid/pszName/pszDefault`).
- `EDITLEXER` (`src/EditLexer.h:77`): one language (resource ID, extensions, tab width, keyword table, style array).
- Each `src/EditLexers/stl*.cpp` defines one or more `EDITLEXER` objects collected in `pLexArray` in `Styles.cpp`.

Key functions in `src/Styles.cpp`:

| Function | Line | Role |
| --- | --- | --- |
| `Style_LoadTabSettings` / `Style_SaveTabSettings` | 836 / 847 | Per-language indentation settings |
| `Style_Load` / `Style_LoadAll` | 968 / 1036 | Read a scheme / load all languages and themes |
| `Style_Save` | 1084 | Persist the current scheme |
| `Style_OnDPIChanged` | 1307 | Recompute pixel metrics |
| `Style_SetLexer` | 1594 | Apply a lexer and refresh styles |
| `Style_SetLexerFromName` | 2993 | Match by file name / extension |
| `Style_SetLexerByLangIndex` / `Style_SetLexerFromID` | 3017 / 3215 | Switch by index / resource ID |

The theme (follow system / light / dark) is driven by `IDM_VIEW_STYLE_THEME_SYSTEM|LIGHT|DARK` (`src/resource.h:725-727`, values 40477-40479), placed under Settings > Style Theme.

### 5.5 Encoding and completion

- `EditDetermineEncoding` (`src/EditEncoding.cpp:2377`) combines BOM, UTF-8/7 validity, the system charset detector and INI precedence; internal default is `CPI_GLOBAL_DEFAULT = CPI_UTF8`.
- `EditCompleteWord` (`src/EditAutoC.cpp:1752`) and `EditAutoIndent` (2196) implement word-list completion and language-aware indentation.

### 5.6 Dark mode, dialogs, helpers

`src/DarkMode.cpp`: `DarkMode_DrawUAHMenu` (457) owner-draws system menus, `DarkMode_Init` (1517) probes OS support, `DarkMode_SetAppDarkMode` (1560) applies it, `DarkMode_ResolveStyleTheme` (1618) resolves "follow system" to light or dark, `DarkMode_ApplyToBars` (1656) handles toolbar and status bar, `DarkMode_InitDialog` (1672) themes dialogs from `WM_INITDIALOG`.

`src/Dialogs.cpp` holds dialog procedures, `src/Dlapi.cpp` the list-control callbacks, and `src/Helpers.cpp` the shared string / INI / path / DPI code plus the three unpacking helpers described in 3.2.

### 5.7 `matepath/`

A standalone Win32 program, shipped as payload 201. It uses the same localization mechanism (`matepath/src/config.h:15` also sets `NP2_ENABLE_APP_LOCALIZATION_DLL` to 1), with payload 203 as its Chinese resources. Its tab strip is owner-drawn (`TCS_OWNERDRAWFIXED` plus `WM_DRAWITEM`: `matepath/src/DarkMode.cpp:757`, `:1180`, `:1292`), which is why the strip follows the dark theme instead of staying light.

How its theme follows the editor:

1. `TryBrowseFile()` (`src/Edit.cpp:6774`) appends `-T light` or `-T dark` when it builds the command line, using `DarkMode_IsActive()`. Only done for the bundled matepath (`bDefaultExe`); a file browser the user configured themselves never sees the switch.
2. matepath parses `-T` in `ParseCommandLineOption()` (`matepath/src/matepath.cpp:2782`) into the global `iThemeOverride` (initial value `StyleTheme_Max+1` means no override).
3. `LoadSettings()` (`matepath/src/matepath.cpp:2448`) prefers `iThemeOverride`, otherwise reads `StyleTheme` from its ini with `StyleTheme_AppDefault` as the default (follow the system; it used to be hard-coded Dark).
4. When settings are saved while an override is active, the ini value `iThemeIniValue` is written back instead of the override. Picking a theme by hand in matepath's settings dialog clears the override (`matepath/src/Dialogs.cpp:865`), and that choice is what gets persisted.

So three things hold at once: the browser matches the editor when launched from it, follows the system when launched on its own, and never overwrites a theme the user picked inside matepath.

### 5.8 Markdown preview

Parsing is delegated to `md4c/` (upstream mity/md4c, CommonMark 0.31 compliant, MIT); our layer is `src/MarkdownPreview.cpp` / `src/MarkdownPreview.h`: `MdPreviewRender()` turns UTF-8 text into two parallel results — plain text plus style runs (`MdPreviewText/Length`, `MdPreviewRuns/RunCount`) — with runs carrying only `{iStyle, iStart, iLength}`; both buffers grow dynamically, so there is no fixed run cap any more. Style ids live in `PreviewStyleId` (`PreviewStyle_Body = 1` … `PreviewStyle_TableBorder = 19`, `PreviewStyle_TableGrid = 20`).

The window side lives in `src/Notepad4.cpp`:

| Function | Line | Responsibility |
| --- | --- | --- |
| `PreviewEnsureWindow` | 3805 | Creates the pane, a second Scintilla instance |
| `PreviewRender` | 3851 | Takes the active document text → `MdPreviewRender()` → feeds the pane and numbers its styles |
| `PreviewShow` | 3940 | Shows / hides the pane and re-lays out the editor |
| `PreviewSetupStyles` | 3504 | Assigns fonts and colours per style id for the current theme; headings pick a font that has CJK glyphs (`PreviewFaceHasCjk`, 3477) |
| `PreviewSyncScroll` | 3439 | Keeps both sides on the same first visible line |
| `PreviewSyncLineHeight` / `PreviewSyncZoom` | 3403 / 3424 | Panel line pitch and zoom follow the editor |
| `PreviewDrawTableGrid` | 3684 | Paints the solid table rules (below) |

Solid table rules: the border characters are demoted to `PreviewStyle_TableGrid` (foreground = background = `crBack`, still one cell wide but invisible), and the real lines are painted by `PreviewDrawTableGrid()` from `PreviewSubclassProc`'s `WM_PAINT` / `WM_PRINTCLIENT` with GDI at 3 px — horizontal lines through the row box centre, vertical lines spanning the box height, colour taken from `PreviewStyle_TableBorder`. Three traps: ① the first visible line is a *display* line and differs from the document line once wrapping kicks in, so it must be converted with `SCI_DOCLINEFROMVISIBLE` or tables above the viewport lose their rules; ② Scintilla scrolls by blitting, so `WM_VSCROLL` / `WM_HSCROLL` / `WM_MOUSEWHEEL` / `WM_KEYDOWN` / `WM_MBUTTONDOWN` / `WM_SIZE` must be followed by `RedrawWindow(..., RDW_INVALIDATE | RDW_UPDATENOW | RDW_NOERASE)` to paint the newly exposed strip; ③ programmatic scrolling (`SCI_SETFIRSTVISIBLELINE` inside `PreviewSyncScroll()`) needs the same repaint. Screenshot scripts go through `PrintWindow` → `WM_PRINTCLIENT`, so both branches must paint.

Commands: `IDM_VIEW_MARKDOWN_PREVIEW` (`src/resource.h`, 40542, `Ctrl+Alt+M`, on the toolbar and in the View menu), toggled by `PreviewShow()` from `MsgCommand` (7075) and ticked from `bPreviewVisible` in `MsgInitMenu` (5892). `md4c/*.c` must be compiled as C (`-x c -std=gnu11`); as C++ it fails on implicit `void*` conversions.

### 5.9 Closing tabs with the mouse, and the startup session

The tab strip is an owner-drawn `SysTabControl32` and its mouse messages are handled in `TabSubclassProc` (around 4445): `WM_LBUTTONUP` inside `TabCloseRect()` closes the tab, `WM_MBUTTONUP` (middle click) closes the tab under the pointer, and `WM_LBUTTONDBLCLK` (double click) does the same. The double-click branch has two extra guards — a hit inside the close button is ignored (the first click already closed that tab, so the second one would land on the tab that slid up), and so is a click within 500 ms of the previous mouse close (`s_dwTabCloseTick`), so a fast double click cannot close two tabs. Both paths end in `TabCloseIndex()` → `TabCloseActive()`, so a dirty document still prompts, and the last tab is reused as "File → New" instead of closing the window.

Startup behaviour is driven by `bRestoreSession` (near `src/Notepad4.cpp:164`, default `false`), ini key `[Settings2] RestoreSession`, menu item `IDM_SET_RESTORE_SESSION` (`src/resource.h`, 40590, *Settings → Other Settings → Restore Last Session at Startup*).

- `Session_Save()` (around 12124) **always** writes `<config dir>\Session\session.txt` on exit (`active=<tab index>` plus one `file=<path>` per line, UTF-8, with `count=` written last so a truncated write is recognizable), so flipping the switch on takes effect on the very next start.
- `Session_Restore()` (around 12182) returns immediately while `bRestoreSession` is false — a start is then a blank document. When it is true, the three "the user asked for something else" cases (file on the command line, document already has content, new from clipboard) still win, then each file is loaded with `FileLoad()` and the active tab restored.
- `Recover_RestoreSession()` in the same place is the separate crash-snapshot prompt; snapshots cover unsaved content only.

### 5.10 When the context menu offers Open Link

`EditOpenSelection()` (`src/Edit.cpp`) is now `EditOpenSelectionCore(type, bExecute)`: the first half only acquires the target — selection text, or `EditGetStringAroundCaret()` for the word under the caret — strips quotes and decides whether it is a scheme URL, `www.`, an e-mail address or a local path, resolving link / line / column and the kind; the second half is the `switch` that acts on it (`ShellExecute`, `TryBrowseFile`, the anchor regex search). With `bExecute` false it stops after resolution: `EditOpenSelection()` passes true, `EditCanOpenPathOrLink()` passes false.

`WM_CONTEXTMENU` (around `src/Notepad4.cpp:1460`) calls `EditCanOpenPathOrLink()` after `LoadMenu(IDR_POPUPMENU)` and before `TrackPopupMenuEx`; when it is false the handler `DeleteMenu`s `CMD_OPEN_PATH_OR_LINK` and drops any separator left in front of the first item (checking `GetMenuState(..., 0, MF_BYPOSITION) & MF_SEPARATOR` in a loop). The menu is a fresh `LoadMenu` copy per right-click, so the removal never leaks into the next one; `DestroyMenu` still runs at the end.

The rule matches what a click would do: only `type != OpenSelectionType_None` counts as openable — link, file, folder, e-mail, `www.`; an `#anchor` is reported as `OpenSelectionType_Link` during the dry run, otherwise it would be treated as "nothing here" and hidden.

## 6. Settings and UI language

- INI: `%LOCALAPPDATA%\Notepad5\Notepad5.ini`, or `Notepad5.ini` beside the exe in portable mode (the unpacked resources and the `AutoSave` / `Recover` / `Session` folders stay there too).
- Sections: `[Notepad5]`, `[Settings]`, `[Settings2]` (`INI_SECTION_NAME_FLAGS`, not `[Flags]`), `[Window Position]`, `[Styles]`, `[Toolbar Labels]`, `[Suppressed Messages]` (`src/Notepad4.h:165-170`).
- UI language: `[Settings2] UILanguage` — when the key is absent the compiled-in `NP2_DEFAULT_UILANGUAGE` applies; `1024` follows the system, `1033` English, `2052` Simplified Chinese. The menu lists only shipped languages: entries without a resource DLL are deleted while the window is created.
- Advanced defaults: font quality `SC_EFF_QUALITY_DEFAULT`, rendering technology `SC_TECHNOLOGY_DEFAULT` (`src/Notepad4.cpp:6275-6283`); they only apply when the ini has no key for them.
- Help links: the Online Wiki entry is resolved by `GetOnlineWikiLink()` (`src/Dialogs.cpp:161`) inside `OpenHelpLink()` (`src/Dialogs.cpp:174`): a Chinese UI opens `CODE_WIKI.md`, anything else opens `CODE_WIKI.en.md`. `LANG_USER_DEFAULT` is resolved through `GetUserDefaultUILanguage()` before the comparison.
- Theme: the editor stores `StyleTheme` under `[Styles]` (`-1` follow system, `0` light, `1` dark; `src/Styles.cpp:991`). matepath keeps the same key in its own `matepath.ini`, defaulting to follow-system; when the editor launches it, it also passes `-T light|dark`, which applies to that run only and never rewrites matepath's ini (see 5.7).

## 7. Building and releasing

### 7.1 Visual Studio (upstream route, still works)

Open `build/VisualStudio/Notepad4.sln`, pick Debug or Release for Win32 / x64, build. Output lands in `build/VisualStudio/<Platform>/<Configuration>/`.

### 7.2 MinGW builds (this fork's release route, two shapes × three languages)

```powershell
build\singlefile_build.ps1 x64                               # single-file: build\bin\SingleFile_x64\
build\singlefile_build.ps1 win32                             # single-file: build\bin\SingleFile_win32\
build\singlefile_build.ps1 x64   -Layout folder               # folder, bilingual: build\bin\Folder_x64\
build\singlefile_build.ps1 win32 -Layout folder               # folder, bilingual: build\bin\Folder_win32\
build\singlefile_build.ps1 x64   -Layout folder -UILanguage zh    # folder, Chinese: build\bin\Folder_x64_zh\
build\singlefile_build.ps1 x64   -Layout folder -UILanguage en    # folder, English: build\bin\Folder_x64_en\
```

The shapes differ in three switches in `src/config.h`, each wrapped in `#ifndef` so the build can override them with `-D`:

| Switch | Default | Meaning |
| --- | :---: | --- |
| `NP2_ENABLE_EMBED_LOCALE_DLL` | 1 | Embed `Notepad5.dll` / `matepath.dll` as RCDATA 202 / 203 and unpack them with `ExtractEmbeddedLocaleDLLs()` into `%LOCALAPPDATA%\Notepad5\<version>\locale\zh-Hans\` (portable mode: `locale\zh-Hans\` next to the exe); 0 reads `locale\<lang>\` next to the exe instead |
| `NP2_ENABLE_EMBED_MATEPATH` | 1 | Embed `matepath.exe` as RCDATA 201, unpacked on demand by `TryBrowseFile()`; 0 uses the `matepath.exe` beside the exe |
| `NP2_DEFAULT_UILANGUAGE` | 1024 | Default for `UILanguage` inside `LoadFlags()`: 1024 follows the system (`LANG_USER_DEFAULT`), 2052 is Simplified Chinese, 1033 English. `-UILanguage zh` passes 2052, `en` passes 1033 |

`-Layout folder` appends `-DNP2_ENABLE_EMBED_LOCALE_DLL=0 -DNP2_ENABLE_EMBED_MATEPATH=0`, links without the payload resources, and lays out `locale\zh-Hans\{Notepad5.dll, matepath.dll}` plus `matepath.exe` in the output folder; adding `-UILanguage zh|en` also passes `-DNP2_DEFAULT_UILANGUAGE=<2052|1033>`, and the English flavour ships no `locale\` folder at all (just `matepath.exe`). Because the macros are guarded with `#ifndef` in `config.h`, no source file is edited and every flavour builds from the same tree.

Artefacts per architecture:

- Single-file: `Notepad5.exe` (the product), `Notepad5.dll` and `matepath.dll` (Chinese resources waiting to be embedded) and `matepath.exe` (the browser waiting to be embedded).
- Folder: `Notepad5.exe` (about 1.1 MB smaller), `matepath.exe`, `locale\zh-Hans\{Notepad5.dll, matepath.dll}`; the English flavour keeps only the exe and `matepath.exe`.

The baked default only applies when the ini has no `UILanguage` key; whatever the user picks in *Settings → Language* still wins and is still written to the ini.

The script pins toolchain paths and `_WIN32_WINNT=0x0600`; for x86 the MSYS2 `mingw32\bin` must be on `PATH` or the compiler exits silently.

### 7.3 Packaging

```powershell
build\mingw\pack_release.ps1 -Version v26.23.6392 -Arch all -Layout langs
```

`-Layout` takes `embedded`, `folder`, `folder-zh`, `folder-en`, `both`, `all` or `langs`. Shipping uses `langs`: three packages per architecture — single-file `Notepad5-<ver>-win64.zip`, Chinese folder `Notepad5-<ver>-win64-zh-folder.zip`, English folder `Notepad5-<ver>-win64-en-folder.zip` (win32 likewise) — six zips, twelve files. `all` and `both` mean single-file plus the bilingual folder build only (two per architecture), because `singlefile_build.ps1` produces just `Folder_<arch>`; without `Folder_<arch>_zh` / `_en` output there is nothing to pack. The bilingual folder build is not published either (output folders carry the `_zh` / `_en` suffix, zip names the `-zh-folder` / `-en-folder` one).

Five files per single-file package: `Notepad5.exe`, `License.txt`, `说明.md`, `README.md`, `SHA256SUMS.txt`. The Chinese folder package holds eight: it adds `matepath.exe` and the two DLLs under `locale\zh-Hans\`; the English one holds six (no `locale\` folder). Each inserts a "which shape this is" note under the title of both package readmes. `{VER}` is substituted with the version without the `v` prefix, which is how the runtime unpack path `%LOCALAPPDATA%\Notepad5\<version>` reads `26.23.6392`. 7-Zip runs with `-mcu=on` (so the Chinese doc name is stored as UTF-8) and `-x'!Notepad5.ini' -x'!matepath.ini'` (so a test run's ini never ships; the folder layouts sweep them recursively). Every entry, subdirectories included, is stamped with the packaged `Notepad5.exe`'s own build time (`Get-PackStamp`, rounded to zip's 2-second granularity), and 7-Zip's NTFS creation / access fields are disabled (`-mtc=off -mta=off`), so packing the same inputs twice yields the same hash while Explorer shows a date that matches the binary.

The pack script also refuses to run when `Notepad5.exe` in the output folder is older than the newest file under `src\`, `matepath\src\` or `locale\`, printing the rebuild command instead — that guard exists because a stale embedded binary once shipped with a fixed bug missing.

Package docs live in `build/mingw/pack_docs/README-zh.md` and `README-en.md`; `{VER}` is substituted at pack time.

After packing, the script creates an annotated tag `v<version>` at HEAD (its body records the packed commit, layouts and architectures) and pushes it to both `origin` (Gitee) and `github` (GitHub), so a version number in a zip name always has a matching tag in the repositories. An existing tag is never moved automatically — a repack of the same version must not rewrite what was published; `-Retag` forces the move and `-NoTag` skips tagging for a local trial pack.

### 7.4 CI

The upstream `appveyor.yml` and `.github/workflows/main.yml` are still in the tree, but this fork does not release through CI and has no build runs recorded; the pipelines are effectively unused.

## 8. Key data structures

```mermaid
classDiagram
    class EDITLEXER {
        +int iLexer
        +int rid
        +DWORD lexerAttr
        +int defaultTabWidth
        +LPCWSTR szExtensions
        +LPCWSTR pszKeyWords
        +EDITSTYLE Styles[]
    }
    class EDITSTYLE {
        +int iStyle
        +int rid
        +LPCWSTR pszName
        +LPCWSTR pszDefault
    }
    class EditFindReplace {
        +UINT flags
        +LPCWSTR szFind
        +LPCWSTR szReplace
        +Prepare(UINT mask)
    }
    class NP2ENCODING {
        +UINT cp
        +int ncp
        +LPCWSTR name
    }
    EDITLEXER "1" *-- "n" EDITSTYLE
    EditFindNext --> EditFindReplace
    EditLoadFile --> NP2ENCODING
```

`EditFindReplace` is at `src/Edit.h:71`, `NP2ENCODING` at `src/Edit.h:523`.

## 9. Extending

### 9.1 Adding a language

1. Confirm the lexer ID in `scintilla/include/SciLexer.h`; reuse or add a `Lex*.cxx` in `scintilla/lexers/`.
2. Allocate an `NP2LEX_*` ID in `src/EditLexer.h`, add the language name string to `src/resource.h` and `src/Notepad4.rc`.
3. Create `src/EditLexers/stlYourLang.cpp` with the `EDITLEXER` and `EDITSTYLE` tables.
4. Register it in `pLexArray` in `Styles.cpp`.
5. Add it to `build/VisualStudio/Notepad4.vcxproj` and to the MinGW object list.
6. For localization, mirror the strings in `locale/zh-Hans/Notepad4.rc`, then rebuild the single file per 7.2.

### 9.2 Adding a feature flag

Add `NP2_ENABLE_*` in `src/config.h` and guard the code with `#if`. If the `build/BuildAll.py` route is used too, keep `defaultConfig` and `update_config_file()` in sync.

### 9.3 Changing UI text or menus

Menus exist twice: `src/Notepad4.rc` (English) and `locale/zh-Hans/Notepad4.rc` (Chinese). Change both or the two languages will diverge structurally. Verify by dumping resources: `LoadLibraryEx(..., LOAD_LIBRARY_AS_DATAFILE)` + `LoadMenu(100)` + `GetMenuString`.

## 10. Troubleshooting index

| Symptom | Look at |
| --- | --- |
| Mojibake on open | `EditDetermineEncoding` (`src/EditEncoding.cpp:2377`), `NP2ENCODING`, default encoding in the ini |
| A language does not highlight | `Style_SetLexerFromName` (`src/Styles.cpp:2993`), `EDITLEXER.szExtensions`, `pLexArray` |
| Controls stay light in dark mode | `DarkMode_ApplyToBars` (`src/DarkMode.cpp:1656`), the control's `WM_DRAWITEM` branch |
| Chinese UI does not appear | Is `locale\zh-Hans\Notepad5.dll` present in the version directory? Check the two-step lookup in `LoadLocalizedResourceDLL` |
| Language switch has no effect | Was `UILanguage` written to the ini? Resources only reload on restart |
| INI cannot be found | `FindIniFile` (`src/Notepad4.cpp:7289`) |
| Preview table rules drift or vanish after scrolling | First-visible-line conversion (`SCI_DOCLINEFROMVISIBLE`) and the post-scroll `RedrawWindow` around `PreviewDrawTableGrid` (`src/Notepad4.cpp:3684`) |
| Preview does not refresh | Whether `PreviewRender` (3851) runs, and what `MdPreviewRender()` returns |
| *Save All* stays greyed out | The result of `TabsAnyModified()` (`MsgInitMenu`, 5725) |
| Browse does nothing | Failure path of `TryBrowseFile` (`src/Edit.cpp:6774`), write permission on the version directory |
| Package hash changes every run | Pinned entry timestamps and `-mtc/-mta` on the 7-Zip command line |

## 11. Documentation map

- `readme.md` / `readme.en.md`: features, upgrading, build entry points.
- `doc/release-notes-v26.23.6392.md`: release notes for the current version (Chinese and English); `doc/release-notes-v26.19*` / `v26.20*` are historical.
- Chinese version of this document: `CODE_WIKI.md`.
- `doc/release.md`: upstream version history and system requirements (upstream view).
- `doc/Readme.txt`: Notepad2-era historical notes.
- `build/readme.txt`: manual compilation and sanitizer flags.
- `build/mingw/pack_docs/`: source of the package readmes.

> Line numbers were verified against this tree; if they no longer match after edits, search by function name.

