<div align="center">

# Notepad5

**A lightweight, native, customisable text editor for Windows**

Enhanced fork of [zufuliu/notepad4](https://github.com/zufuliu/notepad4) r6392 · multi-tab · dark theme · automatic encoding detection · admin-free shell integration

[中文](readme.md) · **English**

</div>

![Notepad5 with three tabs in the dark theme](doc/images/multi-tab-dark.png)

---

## Why Notepad5

Notepad5 keeps what makes Notepad2 / Notepad4 great — **a single portable exe, instant startup, zero install** — and adds the pieces a daily editor is missing:

| Capability | Upstream Notepad4 | Notepad5 |
| --- | --- | --- |
| Multiple files | one document per window | **tabs**, each keeping its own encoding, line ends, lexer, undo history and scroll position |
| Dark theme | editor and some controls | window, menus, toolbar, **tab strip** and editor all dark, optionally following the system |
| Chinese encodings | GBK / UTF-8 | **GB18030** four-byte range, Korean UHC and more, with far fewer misdetections |
| Shell integration | requires administrator | file associations and notepad replacement work **per user** (HKCU) |
| Release shape | main exe + `matepath.exe` + locale resource DLLs | **one file**: the UI language is compiled in, matepath is embedded and unpacked on first use |
| Builds | x64 / Win32 / ARM64 | **win64 + win32** (no ARM64 build here) |

---

## Screenshots

**Dark theme with three tabs**: `gbk.txt`, `utf8.txt` and `Korean.lng`, each keeping its own encoding and scroll position; the status bar shows `UHC`.

![Dark theme with three tabs](doc/images/multi-tab-dark.png)

**Light theme**: the same window, tab strip included.

![Light theme](doc/images/light-theme.png)

**About dialog**: version, build info and the Gitee repository link.

<p align="center"><img src="doc/images/about-gitee.png" alt="About dialog" width="462"></p>

---

## Download

| Package | Arch | Notes |
| --- | :---: | --- |
| `Notepad5-v26.15.6392-win64-zh-Hans.zip` | x64 | Simplified Chinese UI, **recommended** |
| `Notepad5-v26.15.6392-win64-en.zip` | x64 | English UI |
| `Notepad5-v26.15.6392-win32-zh-Hans.zip` | x86 | for 32-bit Windows, Simplified Chinese |
| `Notepad5-v26.15.6392-win32-en.zip` | x86 | 32-bit, English |

Unzip anywhere and run `Notepad5.exe` — one file, portable, no registry writes, no installer.
Every package ships `SHA256SUMS.txt`; verify with `certutil -hashfile <file> SHA256`.

> A package holds nothing but the exe: the UI language is compiled into it, and matepath is embedded as a resource — the first *File → Browse* (Ctrl+M) or *Tools → Use matepath to Open Folder* unpacks it to `%LOCALAPPDATA%\Notepad5\<version>\matepath.exe`. The 32-bit build also runs on 64-bit Windows.

### UI language

This build is **single-language**: one exe carries one UI language, and there is no in-app language switcher. Pick `zh-Hans` for Chinese, `en` for English. The former multi-language and `i18n` packages (with `locale\` resource DLLs) are gone.

---

## Features

### One-file release
- A package contains a single `Notepad5.exe`: the menus, dialogs and string tables of one UI language live in its resources, so no `locale\<language>\Notepad5.dll` is needed.
- `matepath.exe` is embedded in the same exe as an RCDATA resource. The first *File → Browse* (Ctrl+M) or *Tools → Use matepath to Open Folder* unpacks it to `%LOCALAPPDATA%\Notepad5\<version>\matepath.exe` and starts it; a new build unpacks into a new version folder, so a stale copy is never reused.
- It still imports system DLLs only (`kernel32/user32/gdi32/comctl32/comdlg32/shlwapi/shell32/ole32/oleaut32/uxtheme/imm32/msvcrt`) — no MinGW runtime DLLs.

### Multi-tab editing
- Drop or open several files; each one gets its own tab, and the strip appears once the second file is open.
- Every tab keeps its own encoding, line ends, lexer, undo history, caret and scroll position.
- Each tab carries a `×` close button on its right; a tab is at most 240 px wide, then they split the strip width evenly and shrink as more open (down to 64 px, all DPI scaled).
- Right-click a tab for **Close Tab / Close Other Tabs / Close All Tabs**; the *File* menu also gains **Close Tab**.
- Closing the window walks every dirty tab, so nothing is silently lost.

### Appearance
- The dark theme covers window, menus, toolbar, tab strip and editor, and is compiled into the exe — a single folder is enough.
- *Settings → Style Theme* offers **Follow system / Light / Dark**, and following the system reacts live to Windows theme changes.
- The toolbar uses the [Lucide](https://lucide.dev) line icon set (16/24/32/40/48 px bitmaps), so strokes stay even in the dark theme; the embedded matepath browser got its own 15-slot toolbar redrawn from the same art.
- The tab strip takes the system UI font (`SPI_GETNONCLIENTMETRICS`, 110%, scaled with DPI), draws flat rectangular tabs with a blue indicator on the active one, and shows a vector close cross with a round hover backdrop.

### Automatic encoding detection
- BOM-less **GB18030** is detected correctly; four-byte characters (e.g. `𠀀`) no longer show up as `\xNN`.
- **Korean UHC / cp949**, whose bytes are also valid GBK, is settled by the system charset detector (MLang) instead of turning into mojibake.
- BOM-less UTF-16LE / BE, UTF-8, Big5, Shift-JIS and GBK are all detected by content.
- The result is shown in the status bar and can be changed with *Save As*.

### Admin-free Windows integration
- **File type associations** for 24 extensions (txt log ini md json xml c h cpp hpp cs java py go rs js ts php sql bat ps1 sh yaml toml), written to `HKCU\Software\Classes` — no administrator needed, and unticking removes them without disturbing an existing "Open with" preference.
- **Replace Windows Notepad** writes HKLM when elevated and falls back to HKCU otherwise, so it works either way.

### Languages and syntax
- Chinese and English, each as its own single-file package; the other 10 upstream locales (de fr it ja ko pl pt-BR ru sl zh-Hant) are not packaged in the single-file scheme yet.
- All upstream lexers, code folding, auto-completion and API lists come along.

---

## Changes since upstream r6392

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
| The context-menu entry still read `Edit with Notepad&4` | In the resource string the digit 4 doubled as the program name and as the mnemonic; after the rename to Notepad5 the name moved on but the mnemonic did not, so all 12 upstream resource sets now use `Notepad&5` |
| The Chinese package opened in English | A previous single-language build left objects behind, so the "multi-language" exe was linked with the locale loader compiled out; the build script now cleans up, and that Chinese package shipped `UILanguage=2052` (the single-language build no longer needs it) |
| Packages needed a `locale\` tree plus `matepath.exe` | Single-file instead: with `NP2_ENABLE_APP_LOCALIZATION_DLL=0` one language's resources are compiled into the exe (`locale\<lang>\*.rc` is compiled in place), and `matepath.exe` is embedded as RCDATA (id 201); `NP2_ENABLE_EMBED_MATEPATH` makes `TryBrowseFile()` unpack it to `%LOCALAPPDATA%\Notepad5\<version>\` and run it — the package holds one exe |
| `locale\zh-Hans\Notepad4.rc` pointed at `..\doc\Notepad5 DarkTheme.ini`, one level too shallow | The build failed with `can't open file`; fixed to `..\..\doc\`, matching the `..\..\res\` prefix used elsewhere in the same file |

---

## Upgrading from Notepad4

1. Put the new `Notepad5.exe` in a fixed folder (for example `C:\Program Files\Notepad5` or `D:\Tools\Notepad5`) — not in `%LOCALAPPDATA%\Notepad5`, which is where matepath gets unpacked.
2. Copy your old `Notepad4.ini` to `Notepad5.ini` in the same folder to keep the settings.
3. The old `%LOCALAPPDATA%\Notepad4` folder and its *Apps & features* entry can be removed by hand.

---

## Building from source

Requires MinGW-w64 (GCC 15 or newer) inside an MSYS2 environment.

```powershell
# single-file build: one Chinese and one English exe per architecture
# output in build\bin\SingleFile_x64 / SingleFile_win32
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 x64
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 win32

# packages (win64 / win32 / all), output in build\release
powershell -ExecutionPolicy Bypass -File build\mingw\pack_release.ps1 -Version v26.15.6392 -Arch all
```

The script drives g++ / windres with the same switches as `build\mingw\Makefile`: the C++ objects do not depend on the UI language, so each architecture compiles them once and links twice with a different `.res`. `build\bin\Release_x64\obj\libscintilla.a` (or the `Release_Win32` one) must already exist — Scintilla is not rebuilt by this repository.

<details>
<summary>Build traps worth knowing</summary>

- After running `build_singlelang.ps1` (the previous approach, which temporarily edited `config.h` to compile one language into the exe), a plain multi-language build must recompile its objects: leftover `.obj` files link an exe with `LoadLocalizedResourceDLL()` compiled out. The current `singlefile_build.ps1` does not touch any source file.
- `notepad4.mk` does **not** list `obj\libscintilla.a` as a prerequisite of the exe; after editing anything under `scintilla\src\*.cxx` delete the exe or `touch` a `.cpp`, or it will not relink.
- 32-bit builds must not link `-lmlang`: MLang is used only through `CoCreateInstance` and vtable calls, and the i686 mingw-w64 toolchain ships no `libmlang.a`.
- With a GCC `@response-file`, an option and its value must sit on **the same line** (`-Isrc`, never `-I` newline `src`), and paths must use forward slashes: backslash is an escape character there, so `src\EditLexers` collapses into `srcEditLexers`.
- The MSYS2 i686 g++ needs `E:\path\msys64\mingw32\bin` on `PATH` (its own libisl/libmpc DLLs live there); called directly without it, the compiler exits with status 1 and prints nothing at all.
- Resource scripts have the same rule: a `RCDATA "…"` path must use forward slashes, otherwise `\S` / `\n` are read as escape sequences and windres reports `unrecognized escape sequence`.

</details>

---

## Licence

BSD 3-Clause, inherited from upstream — see [License.txt](License.txt). Scintilla 5.6.9 keeps its own licence; the Lucide icons are ISC licensed.

- Gitee: <https://gitee.com/yuan71058/notepad5>
- GitHub: <https://github.com/yuan71058/Notepad5>
- Upstream: <https://github.com/zufuliu/notepad4>
