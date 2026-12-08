# Notepad5 {VER}

Windows text editor, fork of zufuliu/notepad4 r6392 with a dark theme and improved encoding detection.

## Contents

| File | Purpose |
| --- | --- |
| `Notepad5.exe` | main program (English UI, locale DLL support) |
| `matepath.exe` | path tool (optional) |
| `locale\...` | UI language resources (included per package) |
| `optional\Notepad5.ini` | sample config - copy next to the exe to activate |
| `optional\Notepad5 DarkTheme.ini` | dark theme palette - copy next to the exe to activate |
| `SHA256SUMS.txt` | checksums of every file in this package |

## Usage

1. Extract to a fixed location, e.g. `C:\Program Files\Notepad5`.
2. Run `Notepad5.exe`.
3. UI language: Settings > Advanced Settings > UI Language, or write into `Notepad5.ini` next to the exe:

   ```ini
   [Settings2]
   UILanguage=2052
   ```

4. File type associations: Settings > File Type Associations - per-user, written under `HKCU\Software\Classes`, no administrator rights needed.
5. Replace Windows Notepad: Settings > System Integration - writes HKLM when elevated, HKCU otherwise; both route `notepad.exe` to this program.

## Changes over upstream
- Fixed line breaks being lost in small files with short lines (under 64 bytes): the whole text collapsed onto one line because the Scintilla byte-scan missed CR/LF.
- Fixed Close All leaving one tab open plus an extra empty tab.
- Tab headers now have a close button, stretch to fill the window when few tabs are open and shrink as more open; right-click a tab for Close / Close Others / Close All.
- Owner-drawn tab strip that follows the dark/light theme, with an accent bar on the active tab.
- Tab labels use the system UI font (same family as the menus, 110%, scaled with DPI); the close button is a vector cross with a round hover backdrop.
- Advanced Settings defaults: font quality = Default, rendering = Legacy GDI (no longer Direct2D + ClearType by default).
- The `Style Theme` submenu moved from the Scheme menu to Settings (just above Appearance) in all 12 locales.
- Switch themes from *Settings → Style Theme*: **Follow system / Light / Dark**.
- Fixed word wrap being reset when switching tabs.
- Multi-tab editing: files opened or dropped each get their own tab; click to switch, File > Close Tab to close, and each tab keeps its own encoding, undo history and scroll position.

- Toolbar icons redrawn from the Lucide line icon set (27 slots): crisp in both light and dark themes.
- The bundled matepath toolbar was redrawn from the same art (15 slots) instead of the old colour bitmaps.
- The context-menu entry now reads `Edit with Notepad&5`: the old `Notepad&4` kept the digit 4 as its mnemonic after the rename. All 12 locales fixed.
- About dialog now links to the Gitee repository (yuan71058/notepad4).
- Dark theme palette, toolbar icons and dialog tuning.
- Better encoding detection: BOM-less GB18030 is reported as GB18030; files whose bytes are also valid GBK (Korean UHC/cp949, ...) are resolved through the system charset detector instead of showing mojibake.
- New "File Type Associations" dialog (24 common extensions, per-user).
- "Replace Windows Notepad" works without administrator rights.

## Known limitation

- Big5 and GBK share a large byte space, so very short Big5 texts may still be detected as GBK; longer texts get a confident verdict.
