# Notepad5 v26.21.6392 发布说明 / Release Notes

2026-12-14 · 中文在前，English follows.

## 中文说明

这一版的重点是 **Markdown 预览重做**：解析换成开源库 md4c，表格改成实线框线网格。另外补上多标签的"全部保存"，修掉便携模式仍建 `%LOCALAPPDATA%` 目录、查找替换勾选项重启丢失。

x64 与 win32 各三套：单文件（中英合一）、中文目录版、英文目录版，共 6 个包，同一份源码。

### 本版改动

- **Markdown 预览换内核**：接入 md4c（MIT，CommonMark 0.31 兼容），表格、删除线、任务列表、自动链接都能认；输出缓冲改为动态增长，长文档不再丢尾部。
- **表格是实线网格**：顶边框、表头分隔线、每行横线、左右竖线、底边框齐全；网格线由预览窗口用 GDI 画 3px 实线（字符只留占位宽度并涂成背景色），滚动、缩放后仍闭合。
- **任务列表显示 ☐ / ☑**；列表嵌套缩进与松散列表空行修好。
- **全部保存**：文件菜单 / 工具栏 / `Ctrl+Alt+Shift+S`，只保存改动过的标签。
- **编辑器右键首项改为「打开链接」**。
- **便携模式**：exe 同级有 `Notepad5.ini` 时，内嵌 DLL、AutoSave、Recover、Session 全落程序目录，不再建 `%LOCALAPPDATA%\Notepad5`。
- **查找替换勾选项重启后保留。**

### 三套包的区别

| 包 | 界面语言 | 资源位置 |
|--|--|--|
| `win64` / `win32` | 中英合一 | 中文 DLL 与 `matepath.exe` 内嵌，首次运行释放到 `%LOCALAPPDATA%\Notepad5\26.21.6392` |
| `-zh-folder` | 简体中文 | `locale\zh-Hans\` 与 `matepath.exe` 在 exe 旁边，不写用户目录 |
| `-en-folder` | 英文 | 不带 `locale\` 目录，`matepath.exe` 在 exe 旁边 |

三套都支持便携模式（exe 同级放 `Notepad5.ini`）。

### 体积与许可

x64 单文件 5,393,408 字节，x86 单文件 5,595,136 字节。md4c 为 MIT，许可已并入随包发布的 `License.txt`（`doc\md4c-License.txt` 为同一份全文）。

### 已知限制

- 预览表格网格是画在窗口上的，将来加"预览导出图片/PDF"需复用同一套画线逻辑。
- 预览不加载图片（只显示 `[alt] 路径`），代码围栏不做高亮。

### 下载

`Notepad5-v26.21.6392-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`，每包附 `SHA256SUMS.txt`。

---

## English

This release is mainly a **rebuild of the Markdown preview**: the parser is now the open-source md4c and tables are drawn as solid box grids. It also adds "Save all" for multi-tab, and fixes portable mode still creating `%LOCALAPPDATA%` folders plus find/replace options being forgotten on restart.

Three packages per architecture (x64 / win32): single-file (both languages), Chinese folder, English folder - six packages from one source.

### What's new

- **New Markdown engine**: md4c (MIT, CommonMark 0.31 compliant), so tables, strikethrough, task lists and autolinks work; output buffers grow dynamically, so long documents no longer lose their tail.
- **Tables are solid grids**: top border, header rule, a rule between every row, verticals and bottom border; the pane paints 3 px GDI lines (glyphs only keep their cell width and are inked in the background colour), and the grid stays closed after scrolling or zooming.
- **Task lists show ☐ / ☑**; nested list indentation and loose-list blank lines fixed.
- **Save all**: File menu, toolbar and `Ctrl+Alt+Shift+S`; only modified tabs are written.
- **Editor context menu starts with "Open link"**.
- **Portable mode**: with `Notepad5.ini` beside the exe, embedded DLLs, AutoSave, Recover and Session stay in the program folder - no `%LOCALAPPDATA%\Notepad5` is created.
- **Find/replace checkboxes survive a restart.**

### The three packages

| Package | UI language | Resources |
|--|--|--|
| `win64` / `win32` | both | Chinese DLLs and `matepath.exe` embedded, unpacked to `%LOCALAPPDATA%\Notepad5\26.21.6392` on first run |
| `-zh-folder` | Simplified Chinese | `locale\zh-Hans\` and `matepath.exe` beside the exe; nothing written to the user profile |
| `-en-folder` | English | no `locale\` folder; `matepath.exe` beside the exe |

All three support portable mode (a `Notepad5.ini` beside the exe).

### Size and licence

x64 single-file 5,393,408 bytes, x86 single-file 5,595,136 bytes. md4c is MIT; its notice now sits in the shipped `License.txt` (`doc\md4c-License.txt` holds the same text).

### Known limitations

- The table grid is painted onto the window; a future "export preview" feature would have to reuse the same painting code.
- The preview does not load images (shows `[alt] path`) and does not highlight fenced code.

### Downloads

`Notepad5-v26.21.6392-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`; each ships `SHA256SUMS.txt`.
