# Notepad5 {VER}

Windows text editor, fork of zufuliu/notepad4 r6392 with a dark theme and improved encoding detection.

From this version on the release is **one file**: `Notepad5.exe` is the whole program. The UI language resources are compiled into the exe, so there is no `locale` folder, and there is no separate `matepath.exe`.

## Contents

| File | Purpose |
| --- | --- |
| `Notepad5.exe` | main program, single file, UI language built in |
| `License.txt` | licence |
| `README.md` | this file |
| `SHA256SUMS.txt` | checksums of every file in this package |

The Chinese and English packages differ only in UI language; switching languages means using the other package - the program no longer has a language switcher.

## Usage

1. Put `Notepad5.exe` anywhere, e.g. `C:\Program Files\Notepad5`, and run it. No installation.
2. Settings live in `Notepad5.ini` next to the exe (written on exit once something changed); delete it to start over.
3. File type associations: Settings > File Type Associations - per-user, written under `HKCU\Software\Classes`, no administrator rights needed.
4. Replace Windows Notepad: Settings > Advanced Settings > System Integration - writes HKLM when elevated, HKCU otherwise; both route `notepad.exe` to this program.
5. Theme: Settings > Style Theme offers Follow system / Light / Dark. The palette is built into the exe.

## matepath (file browser)

`matepath.exe` is embedded in `Notepad5.exe` as a resource. The first time you use File > Browse (Ctrl+M) or Tools > Use matepath to Open Folder, it is unpacked to

```
%LOCALAPPDATA%\Notepad5\{VER}\matepath.exe
```

and started from there; later calls reuse that copy. A new build unpacks into a folder named after the new version, so a stale copy is never picked up. To use your own browser instead, set `filebrowser.exe=<path>` in the `[Settings2]` section of `Notepad5.ini`; it takes precedence over the embedded matepath.

## Changes over upstream
- Single-file release: UI language resources are compiled into the exe (satellite resource DLLs disabled) and `matepath.exe` is embedded as a resource, unpacked to `%LOCALAPPDATA%` on first use; each package holds a single exe.
- Fixed line breaks being lost in small files with short lines (under 64 bytes): the whole text collapsed onto one line because the Scintilla byte-scan missed CR/LF.
- Fixed Close All leaving one tab open plus an extra empty tab.
- Each tab has a close button on its right; tabs grow up to 240 px (DPI-scaled) and share the width down to 64 px as more open; the tab context menu offers Close Tab / Close Other Tabs / Close All Tabs.
- Owner-drawn tab strip that follows the dark/light theme, with an accent bar on the active tab.
- Tab labels use the system UI font (same family as the menus, 110%, scaled with DPI); the close button is a vector cross with a round hover backdrop.
- Advanced Settings defaults: font quality = Default, rendering = Legacy GDI (no longer Direct2D + ClearType by default).
- The `Style Theme` submenu moved from the Scheme menu to Settings (just above Appearance) in all 12 upstream menu resource sets (English + 11 languages).
- Switch themes from *Settings → Style Theme*: **Follow system / Light / Dark**.
- Fixed word wrap being reset when switching tabs.
- Multi-tab editing: files opened or dropped each get their own tab; click to switch, close with the tab cross or the context menu, and each tab keeps its own encoding, undo history and scroll position.
- Toolbar icons redrawn from the Lucide line icon set (27 slots): crisp in both light and dark themes.
- The embedded matepath toolbar was redrawn from the same art (15 slots) instead of the old colour bitmaps.
- The context-menu entry now reads `Edit with Notepad&5`: the old `Notepad&4` kept the digit 4 as its mnemonic after the rename. All 12 upstream resource sets fixed.
- About dialog now links to the Gitee repository (yuan71058/notepad4).
- Dark theme palette, toolbar icons and dialog tuning.
- Better encoding detection: BOM-less GB18030 is reported as GB18030; files whose bytes are also valid GBK (Korean UHC/cp949, ...) are resolved through the system charset detector instead of showing mojibake.
- New "File Type Associations" dialog (24 common extensions, per-user).
- "Replace Windows Notepad" works without administrator rights.

## Known limitation

- The single-file build carries one UI language: Chinese and English are separate packages, and there is no in-app language switcher.
- Big5 and GBK share a large byte space, so very short Big5 texts may still be detected as GBK; longer texts get a confident verdict.
