# Notepad5 {VER}

Windows text editor, fork of zufuliu/notepad4 r6392 with a dark theme and improved encoding detection.

This version ships in **two shapes with identical features**: the *single-file* (embedded) package is one `Notepad5.exe` with English resources compiled in and the Chinese ones plus `matepath.exe` embedded, unpacked into the user profile on first run; the *folder* package keeps the Chinese DLLs and `matepath.exe` beside the exe, reading them from the program folder and writing nothing to the user profile. The folder shape comes in three flavours - bilingual, Chinese and English - see the note above for this one.

## Contents

| File | Purpose |
| --- | --- |
| `Notepad5.exe` | main program, Chinese + English UI inside (the English folder package has no Chinese resources) |
| `License.txt` | licence |
| `说明.md` | Chinese readme |
| `README.md` | this file |
| `SHA256SUMS.txt` | checksums of every file in this package |
| `matepath.exe`, `locale\zh-Hans\*.dll` | folder packages only; the single-file package has these three inside the exe, and the English folder package ships only `matepath.exe` |

## Usage

1. Put `Notepad5.exe` anywhere, e.g. `C:\Program Files\Notepad5`, and run it. No installation.
2. Settings live in `%LOCALAPPDATA%\Notepad5\Notepad5.ini` (written on exit once something changed); delete it to start over. For a portable setup, put a `Notepad5.ini` next to the exe - that one wins.
3. UI language: Settings > Language offers System Language / English / 中文(简体); the default is System Language, i.e. it follows the Windows UI language. Switching asks whether to restart now and is stored as `UILanguage` in the ini.
4. File type associations: Settings > File Type Associations - per-user, written under `HKCU\Software\Classes`, no administrator rights needed.
5. Replace Windows Notepad: Settings > Advanced Settings > System Integration - writes HKLM when elevated, HKCU otherwise; both route `notepad.exe` to this program.
6. Theme: Settings > Style Theme offers Follow system / Light / Dark. The palette is built into the exe.

## Files written at run time

In the **embedded** package the first start unpacks the embedded Chinese resources to

```
%LOCALAPPDATA%\Notepad5\{VER}\locale\zh-Hans\Notepad5.dll
%LOCALAPPDATA%\Notepad5\{VER}\locale\zh-Hans\matepath.dll
```

The first *File > Browse* or the toolbar Browse button (Ctrl+M) also unpacks the embedded browser into the same version folder:

```
%LOCALAPPDATA%\Notepad5\{VER}\matepath.exe
```

matepath's own `matepath.ini` lands there as well. The folder is named after the version, so a new build unpacks a new copy and never picks up a stale one; an existing file of the same size is reused. Deleting `%LOCALAPPDATA%\Notepad5\{VER}` is harmless - it is recreated on the next start.

The **folder** package has none of this: the Chinese DLLs and `matepath.exe` live beside the exe and are read from there, `%LOCALAPPDATA%\Notepad5\{VER}` is never created. Keep the exe together with those files - carrying the exe away alone falls back to the English UI and loses matepath.

To use your own browser instead, set `filebrowser.exe=<path>` in the `[Settings2]` section of `Notepad5.ini`; it takes precedence over the bundled matepath.

## Changes over upstream
- Two release shapes: the embedded package compiles the English resources into the exe and embeds the Chinese ones (`Notepad5.dll`, `matepath.dll`) plus `matepath.exe` as RCDATA, unpacking them at startup, so the package holds a single exe; the folder package ships those three beside the exe and reads them in place.
- Two languages in one package: Settings > Language switches between System Language / English / 中文(简体); the change applies after a restart.
- Settings go to `%LOCALAPPDATA%\Notepad5\Notepad5.ini` by default; a `Notepad5.ini` next to the exe switches to portable mode.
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

## Known limitations

- Only Chinese and English are shipped; de / fr / it / ja / ko / pl / pt-BR / ru / sl / zh-Hant are not built for this version and are not listed in the switcher.
- Big5 and GBK share a large byte space, so very short Big5 texts may still be detected as GBK; longer texts get a confident verdict.
