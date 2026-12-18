# Notepad5 {VER}

Windows text editor, fork of zufuliu/notepad4 r6392 with a dark theme, better encoding detection and a Markdown preview.

## Contents

| File | Purpose |
| --- | --- |
| `Notepad5.exe` | main program (the English folder package carries no Chinese resources) |
| `License.txt` | licence |
| `说明.md` / `README.md` | Chinese / English readme |
| `SHA256SUMS.txt` | checksums for this package |
| `matepath.exe`, `locale\zh-Hans\*.dll` | folder packages only; the single-file package has these three inside the exe |

## Usage

1. Put `Notepad5.exe` anywhere and run it. No installation.
2. Settings live in `%LOCALAPPDATA%\Notepad5\Notepad5.ini` (written on exit); delete it to start over.
3. UI language: Settings > Language (System / English / Chinese); takes effect after a restart.
4. File associations, replacing Windows Notepad and the theme all sit in the Settings menu.

## Portable and run-time files

- **Portable**: drop a `Notepad5.ini` next to the exe and it wins. Embedded resources, AutoSave, crash recovery and sessions then live in the program folder; nothing is written to `%LOCALAPPDATA%`.
- **Single-file package**: the first start unpacks the embedded Chinese DLLs and `matepath.exe` into `%LOCALAPPDATA%\Notepad5\{VER}\`; delete that folder and it is rebuilt.
- **Folder package**: writes nothing to the user profile - the DLLs and `matepath.exe` are read beside the exe, so move the whole folder, not just the exe.

## What's new in this release

- **Open new files in a new tab**: files from Explorer double-click, the command line, drag-and-drop or a second instance land in a new tab of the running window (a file already open is brought to front) instead of opening a new window per file; switchable in *Settings → Other Settings*, and `-n` always forces a separate window.
- **The tab strip is always visible (single file included); double-click its empty area** for a new blank tab (switchable in *Settings → Other Settings*).
- **Remember caret, selection and scroll position per tab** (switchable in *Settings → Other Settings*).
- **Restore last session at startup, unsaved content included**: closing no longer prompts tab by tab; modified buffers and untitled documents are written to the `Session` folder and restored with their modified state in the original encoding (ANSI/GBK stays ANSI/GBK); switchable in *Settings → Other Settings*.
- **Multi-tab + Save all**: File menu, toolbar and `Ctrl+Alt+Shift+S` save every modified tab at once.
- **Markdown preview (Ctrl+Alt+M)**: parsing is done by md4c (CommonMark + GFM), tables are drawn as solid box grids and task lists show ☐ / ☑.
- **Portable mode fixed**: with a `Notepad5.ini` beside the exe no `%LOCALAPPDATA%` folder is created any more.
- **Find/replace checkboxes survive a restart**; the editor context menu starts with "Open link".
- UI: self-drawn tab strip that follows light/dark, Lucide line toolbar icons, dark palette polish.
- Encoding detection: BOM-less GB18030 and Korean text overlapping GBK no longer show as mojibake.

## Known limitations

- Only Chinese and English UI are provided.
- Very short Big5 text may still be taken for GBK (shared bytes); longer text is detected correctly.
- Images in the preview show as `[alt] path` and fenced code is not syntax highlighted.
