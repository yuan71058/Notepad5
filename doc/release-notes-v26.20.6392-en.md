# Notepad5 v26.20.6392 Release Notes

Released 2026-12-12

This release closes out everything done today, and from here on the packages are split by UI language: **Chinese single-file, English single-file, Chinese folder, English folder** — four packages, each one language only, no more "whatever the system language happens to be". All four come from the same sources and differ only in compile-time macros (embedded Chinese DLLs, default UI language).

## What changed today

- Toolbar icons redrawn as a Lucide linear set (30 icons), rendered 3× supersampled into 16/24/32/40/48 bitmaps — no more jagged, mismatched strokes; transparency now rides the alpha channel, so neither light nor dark theme shows black/white boxes.
- Toolbar buttons regrouped: File │ Edit │ Search │ View │ Panels (sidebar/preview/Vim) │ Window │ Exit (rightmost).
- Two new toolbar toggles: directory sidebar (`IDT_VIEW_SIDEBAR 40628`) and Vim mode (`IDT_VIEW_VIM_MODE 40629`).
- Sidebar and preview each got a custom-drawn header with a × close button; the tab strip now sits only over the editor, no longer running across the sidebar.
- Preview type now truly follows the program's font: the font name is passed to Scintilla as UTF-8, the charset is synced, the CJK fallback is `Microsoft YaHei UI`, and line height is padded to match the editor.
- Preview follows the editor's scrolling (`PreviewSyncScroll()`) and zoom (`PreviewSyncZoom()`).
- Theme switches repaint sidebar, panel headers and preview together; the active tab in the light theme uses system colours again.
- "Use large toolbar" became a real two-state toggle — one click, one trip.
- Vim mode lands (`src\VimMode.h/.cpp`): modes, motions, operators, text objects, registers, undo, `.` repeat, `:` commands, `/` and `?` search, IME released in Normal.
- Closing a tab now moves the preview and sidebar to the document that takes over.

## Features

### Find in files (P0-1)
- Edit → Find in Files: directory, wildcard filter, recurse, regex and case options.
- Hits are collected in a separate result window as `file:line:text`; double-click jumps to the file and line.
- 64 MB per file, at most 20000 files per run, directories starting with `.` are skipped; the scan is synchronous, so a huge tree freezes the UI while it runs.

### Directory sidebar (P0-2)
- A file list docked on the left shows the directory of the current document; double-click or Enter opens it in a new tab, the current file is highlighted.
- Width is draggable (120–600 at 96 DPI) and saved with the session.
- No recursive expansion, hidden files are not filtered.

### Crash recovery (P0-4)
- Modified tabs are snapshotted every 30 s into `%LOCALAPPDATA%\Notepad5\Recover`.
- After a crash the next start asks whether to recover; "yes" reopens the original paths as unsaved documents (title with `*`), so Ctrl+S overwrites the file directly.
- A clean exit clears the snapshots; up to 30 s of typing can be lost.

### Session restore (P0-3)
- Open tabs and the active tab are recorded on exit and restored on start, along with window size, position and maximised state.
- Sidebar and preview visibility and widths are saved too.
- Restore only runs when there is no file on the command line and the document is empty, so double-clicking a file is never hijacked.

### Live Markdown preview (Ctrl+Alt+M)
- Both the directory pane and the preview pane carry a header with a × that closes the pane; panes span from the toolbar to the status bar, and the tab strip only covers the editor.
- The preview has its own context menu: copy selection / copy all / select all / larger font / smaller font / close preview, localised in 11 languages.
- Renders as you type: headings 1–6, quotes, ordered/unordered lists, fenced code, tables, rules, plus inline `code`, **bold**, *italic*, [links](url) and strikethrough.
- **Type follows the editor's actual style**: font name, size and charset are taken from the style at the caret, so changing the default code font re-flows immediately. When the editor font has no CJK glyphs the preview uses `Microsoft YaHei UI`. Headings share the body size and are distinguished by weight and colour only.
- **Follows scrolling and zoom**: the preview maps the editor's scroll position by line ratio (clamped at the end), and the editor's zoom percentage is written straight to the preview.
- Light and dark palettes follow the theme; width is draggable (200–900) and saved with visibility.

### Vim mode (basics)

View → Vim mode (Ctrl+Alt+V), or the toolbar V button; a mode badge appears at the bottom right of the editor and the state is remembered in `VimMode`.

- **Modes**: Normal / Insert / Visual / Visual-Line / Replace, Esc returns to Normal. The IME is detached in Normal and reattached in Insert, so a Chinese IME no longer swallows hjkl.
- **Motions**: hjkl, w W b B e E, 0 ^ $, gg G, f F t T ; ,, %, { }.
- **Operators**: d c y combine with any motion, count or text object; dd cc yy, D C Y, x s S, r, J, ~, p P.
- **Text objects**: iw aw, i( a(, i[ a[, i{ a{, i" a", i' a'.
- **Registers**: `"a` … `"z`.
- **Undo/repeat**: u, Ctrl+R, `.` repeats the last change.
- **Search**: `/` and `?` jump to the first match, n N walk matches (still defective this release, see limitations).
- **Commands**: `:w`, `:q`, `:wq` / `:x`.

Deliberately out of scope: Vimscript, `:map`, autocmd, the plugin system, and anything that spawns processes (`:!cmd`, `:terminal`, `:make`, netrw).

## The four packages

| Package | UI language | Where the resources live | Pick it when |
|--|--|--|--|
| `-zh-single` | Simplified Chinese | Chinese DLLs and `matepath.exe` embedded, unpacked to `%LOCALAPPDATA%\Notepad5\26.20.6392` on first run | You want one exe that is Chinese on any Windows |
| `-en-single` | English | Only `matepath.exe` embedded; no Chinese DLLs and it does **not** read that unpack folder | You want one exe that is reliably English |
| `-zh-folder` | Simplified Chinese | `locale\zh-Hans\` DLLs and `matepath.exe` beside the exe, read from there | Portable install, Chinese |
| `-en-folder` | English | No `locale\` folder, `matepath.exe` beside the exe | Portable install, English |

- The Chinese packages open in Simplified Chinese on any Windows; Settings → Language can still switch to English (the English packages are the cheaper way to get English).
- The English packages ship no Chinese DLL, so the language menu offers English only — picking Chinese falls back to English on purpose.
- The English single-file build compiles out the `%LOCALAPPDATA%` fallback lookup, so a machine that already ran the Chinese single-file build (and still has the Chinese DLLs there) cannot turn it Chinese. Each package's menu bar was checked at runtime.

## Fixes

### v26.20.6392 (packaging)
- **Single-file builds could not be split by language**: `build\singlefile_build.ps1` used to reject `-Layout embedded -UILanguage zh|en`. It now accepts them, writes `SingleFile_<arch>_zh/_en` and `Folder_<arch>_zh/_en`, and `embed.rc` keeps only 201 (`matepath.exe`) for the English variants while the Chinese ones also embed 202/203 (the Chinese DLLs). The English single-file build additionally passes `-DNP2_ENABLE_EMBED_LOCALE_DLL=0` so even the lookup fallback is compiled out.
- **`pack_release.ps1` could not produce four language packages**: `-Layout` gained `embedded-zh`, `embedded-en` and `langs` (which expands to all four); suffixes became `-zh-single`, `-en-single`, `-zh-folder`, `-en-folder`, and each package gets its own single-file/folder note in `说明.md` / `README.md` (unpack path, language behaviour, move-the-whole-folder advice).
- **Verified**: all four packages were launched and their menu bars read — English ones `File|Edit|Search|…|Help`, Chinese ones `文件|编辑|搜索|…|帮助` — and the English single-file stayed English even after the Chinese single-file had unpacked its DLLs into the shared folder.

### r6406
- **No Vim switch on the toolbar**: added button 31 (`IDT_VIEW_VIM_MODE 40629`) with `29-vim.svg` (a V with a bar underneath) inside the Panels group after sidebar and preview, as a check button that stays pressed while Vim is on; the menu item, shortcut and button share one toggle.
- **Vim retest**: `G`/`gg`/`$`/`0`/`w`/`b`, `dd`+`u`, `yyp`+`u`, `diw`+`u`, `ciw`→Insert→Esc, `x`+`u`, `D`+`u`, `5dd`+`u`, `.` repeat all behaved; `:w`/`:q`/`:wq`/`:x` fine. `/` and `?` still do nothing this release — listed under limitations.

### r6405
- **Preview stayed on the tab that was just closed**: both paths of `TabCloseActive()` (neighbour takes over, last tab resets to an empty document) now call `SidebarRefresh()` and `PreviewRender()`; "close others" and "close all" go through the same code.

### r6403
- **Toolbar order was a history of appends, Exit stuck in the middle**: regrouped into File (new/open/browse/save/save as/save copy) │ Edit (undo/redo │ cut/copy/paste/delete) │ Search (find/replace) │ View (wrap/zoom in/zoom out │ scheme/scheme settings │ fold) │ Panels (sidebar/preview/Vim) │ Window (new window/favourites) │ **Exit rightmost**. Button count unchanged.

### r6402
- **No sidebar button on the toolbar**: added `IDT_VIEW_SIDEBAR 40628` with a left-split linear icon (`28-panel-left.svg`) matching the preview eye; the pressed state follows the sidebar.
- **Black-on-white active tab in the light theme**: the light branch now uses `COLOR_WINDOW` / `COLOR_WINDOWTEXT`; the dark branch keeps its palette.
- **Preview did not follow the editor's scrolling**: `PreviewSyncScroll()` maps "first visible line / total lines" onto the preview, driven by `SCN_UPDATEUI` / `SC_UPDATE_V_SCROLL`.
- **Preview did not follow zoom**: `PreviewSyncZoom()` writes `SCI_GETZOOM` to `SCI_SETZOOM`.

### r6401
- **Preview font was still not the configured one** (root cause): `PreviewSetStyle()` handed an `LPCWSTR` to `SCI_STYLESETFONT`, which wants UTF-8, so the name was truncated to a single character and a substitute font was used. It is now converted first.
- **Preview Chinese one size larger and loosely spaced**: `SCI_STYLESETCHARACTERSET` was never set; it is now copied from the editor style, and a font without CJK glyphs is replaced by `Microsoft YaHei UI` (checked with `GetGlyphIndicesW`).
- **Preview lines touching each other**: `SCI_SETEXTRAASCENT` / `SCI_SETEXTRADESCENT` pad the preview by the difference in `SCI_TEXTHEIGHT` (values go in wParam).
- **"Use large toolbar" needed two clicks to revert**: the 96→144→192 cycle became a real toggle.

### r6400
- **Jagged, mismatched toolbar icons**: rebuilt from 30 Lucide SVGs in `build\icons\lucide\`, `render_icons.ps1` supersamples 3× and downsamples into 16/24/32/40/48 32-bpp bitmaps with a uniform 2-unit round-capped stroke.
- **Transparency depended on colour-keying and worked half the time**: `Toolbar_BitmapHasAlpha()` sends bitmaps with a real alpha channel through `ImageList_Add` and only colour-keys the old ones; `ResizeImageForDPI()` forces a DIB section.
- **Sidebar stayed dark after switching to the light theme**: both themes now write text colour, background and theme handle explicitly; `MsgThemeChanged()` pushes the theme to the sidebar, panel headers and preview.
- **Preview body line height exceeded the editor's**: the body now uses exactly the caret style's size and headings differ only by weight and colour (a Scintilla document has a single line height).

### r6399
- **Icon inversion criterion**: decided by the actual toolbar background luminance (`Toolbar_BitmapKeyColor()` reads the first pixel).

### r6397
- **No way to close the sidebar or preview**: each pane got a custom-drawn header with a × equivalent to unchecking it in the View menu.
- **Tab strip ran across the sidebar**: the strip covers only the editor (`cx - sidebar - preview`); panes span toolbar to status bar.
- **Preview icon unreadable**: redrawn as an eye, and kept at 32 bpp so `MakeDarkModeBitmap()` applies in the dark theme.

### r6396
- **No preview button on the toolbar**: added `IDT_VIEW_PREVIEW 40627`; tray, menu and Ctrl+Alt+M still work.
- **Preview context menu dead**: `SetWindowSubclass` now handles `WM_CONTEXTMENU` with the six-item menu.
- **Find/replace buttons hijacked the preview**: `case IDT_EDIT_FIND:` / `case IDT_EDIT_REPLACE:` had been folded into the preview branch.

### r6395
- **Sidebar had data but looked empty**: no longer relies on `DarkMode_InitFileListView()`; it builds one 200 px column (96 DPI) itself.
- **Preview font ignored system settings**: base font and size now come from the editor's `STYLE_DEFAULT`, and styles are only rebuilt when they really change.
- **Sidebar/preview did not follow documents**: `FileLoad()` refreshes both panes.

### r6394
- **Preview showed stale content**: render immediately on load; typing debounce is 30 ms below 256 KB and 250 ms above.

### r6393
- **Syntax highlighting lost after switching tabs**: `TabLoadState()` rebuilds when the lexer differs.
- **Multi-file drop opened only one file**: loop over `DragQueryFile`'s count.
- **Panes squeezed the editor**: the editor always keeps at least a quarter of the client width.

## Known limitations

- Find in files scans synchronously: no progress bar, no cancel.
- The sidebar shows only the current document's directory, not a recursive tree.
- Preview scroll sync uses a line ratio; with wrapping the position can be off by half a screen. No HTML/PDF export.
- Preview headings share the body size on purpose (a Scintilla document has one line height; larger styles would inflate every line).
- With a non-CJK editor font the preview uses `Microsoft YaHei UI`, so Latin text there is proportional, not monospaced.
- Icons are 24-unit linear art; at 150% scaling (144 DPI) the 24 px set is drawn 1:1, and non-integer scale factors soften the edges slightly.
- After crash recovery Ctrl+S overwrites the original file.
- Vim mode has no Vimscript, `:map`, autocmd or plugins, and no `:!cmd`, `:terminal`, `:make` or netrw.
- No Visual-Block (Ctrl+V is still the system paste); v is character-wise, V line-wise.
- No undo tree: `u` uses Scintilla's linear stack, so `:earlier`/`:later` and undofile are out.
- Normal mode uses overwrite mode to get a block caret, so the status bar shows OVR; Insert restores it.
- Text objects `it` (inside tag) and `ip` (paragraph) are not implemented.
- `/` and `?` still fail: Enter neither jumps nor selects, so n/N do nothing. `:` commands are fine.

## Downloads

| Archive | Description | Entries | Main exe | zip |
|--|--|--|--|--|
| Notepad5-v26.20.6392-win64-zh-single.zip | x64 Chinese single-file (Chinese DLLs and matepath embedded) | 5 | 5,307,904 | 1,791,954 |
| Notepad5-v26.20.6392-win64-en-single.zip | x64 English single-file (matepath only) | 5 | 4,947,456 | 1,696,551 |
| Notepad5-v26.20.6392-win64-zh-folder.zip | x64 Chinese folder (`locale\zh-Hans\` beside the exe) | 8 | 4,130,816 | 1,792,278 |
| Notepad5-v26.20.6392-win64-en-folder.zip | x64 English folder (no locale folder) | 6 | 4,130,816 | 1,696,781 |

The English single-file build is about 360 KB smaller; that is exactly the two Chinese DLLs it leaves out.

Requirements: Windows 7 SP1 or later (the 64-bit build runs on Windows 7 x64 and up), no runtime to install; all four are statically linked MinGW builds.

## Release convention

From this release on, every version ships four packages — **Chinese single-file, English single-file, Chinese folder, English folder** — plus release notes in Chinese and English:

```
build\singlefile_build.ps1 x64 -Layout folder   -UILanguage zh
build\singlefile_build.ps1 x64 -Layout folder   -UILanguage en
build\singlefile_build.ps1 x64 -Layout embedded -UILanguage zh
build\singlefile_build.ps1 x64 -Layout embedded -UILanguage en
build\mingw\pack_release.ps1 -Version v26.20.6392 -Arch win64 -Layout langs
```
