# Notepad5 v26.21.6392 发布说明 / Release Notes

发布日期 2026-12-14 · Released 2026-12-14

中文在前，English follows.

---

## 中文说明

这一版主要是把 **Markdown 预览重做了一遍**：解析内核换成开源库 md4c，表格从"一行行拼字符"改成窗口自绘的实线网格。另外补上多标签的"全部保存"，修掉便携模式还在 `%LOCALAPPDATA%` 建目录、查找替换勾选项重启被清空两个老问题。

x64 与 win32 各有三套：**单文件版**（中英文合在一个 exe 里）、**中文目录版**、**英文目录版**，共 6 个包。所有包出自同一份源码，版本号 v26.21.6392。

### 今天的改动汇总

- **Markdown 预览换解析内核**：接入 md4c 0.6.0（MIT），按 CommonMark + GFM 解析，表格、删除线、任务列表、自动链接都能认了；解析结果与样式表改为动态增长，长文档不再在尾部静默丢内容。
- **表格画成真正的框线网格**：顶边框、表头分隔线、每行之间的横线、左右竖线与底边框齐全，整张表用等宽字体对齐，列宽按显示宽度算（CJK 记 2 格），歪表也能闭合。
- **表格线改为实线**：网格不再靠 `━ ┃` 字符拼，改由预览窗口在绘制时用 GDI 画 3px 实线，行交界处严丝合缝（字符只保留占位宽度、用背景色上色看不见），滚动、缩放后依然对齐。
- **任务列表有勾选框**：`- [ ]` / `- [x]` 渲染成 `☐` / `☑`，读起来是勾选框而不是残留语法。
- **列表缩进修好**：嵌套列表的续行按层级缩进、正文对齐到项目符号后的文字；松散列表的空行保留，紧凑列表仍连排。
- **多标签"全部保存"**：文件菜单 / 标签右键菜单 / 工具栏（第 31 格图标）/ `Ctrl+Alt+Shift+S` 四处同源，一次保存所有改动过的标签。
- **编辑器右键首项改成"打开链接"**：光标落在 URL 上时第一行就是它，位置比原来的靠下更好找。
- **便携模式不再污染系统目录**：exe 同级放了 `Notepad5.ini` 就认定便携，内嵌 DLL、AutoSave、Recover、Session 全部落在程序目录，`%LOCALAPPDATA%\Notepad5` 一个目录都不建。
- **查找替换的勾选项重启后保留**，不再每次启动被清空。

### 新增功能

#### Markdown 预览（Ctrl+Alt+M）

- 解析交给 [md4c](https://github.com/mity/md4c) 0.6.0，规则是 CommonMark + GFM：ATX/Setext 标题、段落、强调、行内与围栏代码、引用（含嵌套）、有序/无序列表（含嵌套、松散/紧凑）、链接与自动链接、图片、分隔线、表格、删除线、任务列表、反斜杠转义。
- 渲染层新写 `src\MarkdownPreview.cpp`：输出文本与样式 run 都用动态缓冲（`std::vector` 增长），原来 4096 条 run 的固定上限消失；实测 2000 小节、28 万字节的文档渲染出 6214 条 run 正常。
- 表格整张用等宽字体 `Consolas` 渲染，列宽按显示宽度计算并补齐短行，所以边框能闭合；表头加粗，网格线单独一条弱色样式。
- 抽屉式取舍（保持有意的简化）：软换行按 CommonMark 并成空格（不启用 `MD_FLAG_HARD_SOFT_BREAKS`）；图片只显示 `[alt] 路径`，不画图；围栏代码不做语法高亮。

#### 多标签"全部保存"

- `IDM_FILE_SAVEALL = 40031`，文件菜单、标签右键菜单、工具栏第 31 格、`Ctrl+Alt+Shift+S` 四个入口指向同一个命令。
- 只保存有改动（标题带 `*`）的标签，未改动的跳过；保存中某个文件失败不会中断其余标签。

#### 工具栏与菜单

- 工具栏图标那套改造本版未动（旧的 Lucide 线性图标继续用）；本版新增的"全部保存"图标沿用同一套 3 倍超采样渲染。

### 修复

#### 便携模式仍建 `%LOCALAPPDATA%`

- **根因**：便携判断只写在 `FindIniFile()` 里，另外三处写目录的地方各自用 `%LOCALAPPDATA%\Notepad5`：`GetEmbeddedRuntimeDir()`（单文件版释放内嵌 DLL）、`AutoSave_GetDefaultFolder()`、`Recover_GetFolder()` / `Session_GetFilePath()`（后两者从 AutoSave 的父目录推导），所以 ini 放对了位置也挡不住它们建目录。
- **修法**：新增 `IsPortableMode()`（exe 同级存在 `Notepad5.ini` 即判定便携）与 `GetAppDataFolder()`，四个位置全部改走这两个函数。便携时内嵌 DLL 释放到 `locale\zh-Hans\`（exe 同级），AutoSave / Recover / Session 落在程序目录，不再建版本子目录。
- **实测**（x64 单文件版，先清空 `%LOCALAPPDATA%\Notepad5`）：有 `Notepad5.ini` 时该目录不存在，程序目录下出现 `locale\zh-Hans\{Notepad5.dll,matepath.dll}`、`AutoSave`、`Recover`、`Session`；无 ini 时行为与常规安装一致。

#### 查找替换勾选项重启丢失

- **根因**：选项只写进了会话状态，启动时没有回填。
- **修法**：把"区分大小写 / 全词匹配 / 正则 / 循环查找 / 全选"等勾选状态纳入设置持久化，启动时读回并还原到对话框。

#### 表格线的两次返工（同版本内）

- 第一版用 Unicode 制表符 `┌─┬┐`：Consolas 里没有这套字形，回退到别的字体后线宽与格宽对不上，画出来是一串断开的短横 → 改成 ASCII `+ - |`。
- 第二版发现即使 ASCII 也盖不住行交界：预览为了对齐编辑器行距，给每行加了 `SCI_SETEXTRAASCENT/DESCENT` 留白，字符只能在字体格子里画那么高 → 最终改为窗口自绘实线。
- 自绘时踩到两个坑并已修：首可见行是**显示行**（折行后与文档行号不一致），需用 `SCI_DOCLINEFROMVISIBLE` 换算；Scintilla 滚动是位块搬运、只补画新露出的一条，已画好的线会留在旧位置，所以在滚动与同步滚动后强制重绘。

### 三套发布包的区别

每种架构（x64 / win32）各出三套：

| 包 | 界面语言 | 资源位置 | 适用 |
|--|--|--|--|
| `win64` / `win32`（无后缀） | **中英文合一** | 英文在 exe 自身资源里；中文 DLL 与 `matepath.exe` 内嵌，首次运行释放到 `%LOCALAPPDATA%\Notepad5\26.21.6392` | 只想拿一个 exe，语言跟系统走、也能随时切 |
| `-zh-folder` | 简体中文 | `locale\zh-Hans\` 两个 DLL 与 `matepath.exe` 放在 exe 旁边，从程序目录读取 | 便携/绿色，且要确定是中文 |
| `-en-folder` | 英文 | 不带 `locale\` 目录，`matepath.exe` 与 exe 同目录 | 便携/绿色，且要确定是英文 |

- 单文件版首次启动跟随 Windows 显示语言，之后「设置 → 语言」可随时切换。
- 目录版不往 `%LOCALAPPDATA%` 释放任何东西；单文件版释放到 `%LOCALAPPDATA%\Notepad5\26.21.6392`，删掉该目录下次运行会重新释放。
- 便携模式（exe 同级放 `Notepad5.ini`）对三套包都适用，时代替上述释放/写入位置。
- 每个包的 `说明.md` / `README.md` 开头写明自己是哪一套、语言行为和搬家注意事项。

### 体积

| 包 | 大小 |
|--|--|
| x64 单文件版 `Notepad5.exe` | 5,393,408 字节 |
| x86 单文件版 `Notepad5.exe` | 5,595,136 字节 |

md4c 用 `-Os` 单独编译并按对象标签并入链接，接入后 x64 单文件版比换库前（5,336,064）多约 57 KB；表格自绘实线再加约 3 KB。

### 许可

md4c 为 MIT 许可，已并入 `doc\License.txt` 末尾的第三方说明，全文另存 `doc\md4c-License.txt`。

### 已知限制

- 预览的表格网格线是"画在窗口上"的，不是文本内容：将来若要加"预览导出图片/PDF"，导出路径需要复用同一套画线逻辑，否则导出的表格没有线。
- 预览里图片只显示 `[alt] 路径`，不缩放、不加载。
- 代码围栏不做语法高亮。
- 表格单元格不支持单元格内换行与多行内容。
- 在文件中查找为同步扫描，大目录下界面会短暂无响应（沿用上一版行为）。

### 下载

| 包 | 文件 |
|--|--|
| x64 单文件（中英文） | `Notepad5-v26.21.6392-win64.zip` |
| x64 中文目录版 | `Notepad5-v26.21.6392-win64-zh-folder.zip` |
| x64 英文目录版 | `Notepad5-v26.21.6392-win64-en-folder.zip` |
| x86 单文件（中英文） | `Notepad5-v26.21.6392-win32.zip` |
| x86 中文目录版 | `Notepad5-v26.21.6392-win32-zh-folder.zip` |
| x86 英文目录版 | `Notepad5-v26.21.6392-win32-en-folder.zip` |

每个包内附 `SHA256SUMS.txt`，可校验完整性。

### 发布约定

- 版本号 `26.21.6392` = 年份.发布序号.修订号；同一份源码出 6 个包，包内 exe 完全一致（除语言默认值与内嵌/目录布局）。
- 每个包固定 `License.txt`、`说明.md`、`README.md`、`SHA256SUMS.txt`；打包时剔除运行后产生的 `Notepad5.ini` / `matepath.ini`。
- 重新编译一律全量重建（先删产物目录），不复用对象缓存。

---

## English

This release is mostly a **rebuild of the Markdown preview**: the parser is now the open-source md4c, and tables are drawn as solid lines by the pane instead of being spelled out with characters. Alongside that come "Save all" for multi-tab, plus fixes for portable mode still creating `%LOCALAPPDATA%` folders and for find/replace options being forgotten on restart.

Three packages per architecture (x64 / win32): a **single-file** build (both UI languages inside one exe), a **Chinese folder** build and an **English folder** build — six packages in total, all from the same source, version v26.21.6392.

### What changed today

- **New Markdown engine**: md4c 0.6.0 (MIT), parsing CommonMark + GFM, so tables, strikethrough, task lists and autolinks are understood; the output text and style runs now grow dynamically, so long documents no longer lose their tail silently.
- **Tables are real box grids**: top border, header rule, a rule between every row, left/right verticals and a bottom border, all aligned on a monospace font with column widths measured by display width (CJK counts as two cells), so even ragged tables close.
- **Grid lines are solid**: no longer spelled with `━ ┃` glyphs. The pane paints 3 px GDI lines on top; the glyphs only keep their cell width and are inked in the background colour, so the grid stays seamless across line boundaries — including after scrolling and zooming.
- **Task lists show check boxes**: `- [ ]` / `- [x]` render as `☐` / `☑`.
- **List indentation fixed**: continuation and nested blocks are indented per level and body text aligns after the bullet; loose lists keep their blank lines, tight lists stay compact.
- **Save all**: File menu, tab context menu, toolbar slot 31 and `Ctrl+Alt+Shift+S` all trigger one command that saves every modified tab.
- **Editor context menu opens with "Open link"**: when the caret sits on a URL, that item is the first row.
- **Portable mode no longer touches system folders**: with `Notepad5.ini` next to the exe, embedded DLLs, AutoSave, Recover and Session all live beside the program, and no `%LOCALAPPDATA%\Notepad5` directory is created at all.
- **Find/replace checkboxes survive a restart.**

### New features

#### Markdown preview (Ctrl+Alt+M)

- Parsing is delegated to md4c 0.6.0 with CommonMark + GFM: ATX/Setext headings, paragraphs, emphasis, inline and fenced code, block quotes (nested), ordered/unordered lists (nested, loose/tight), links and autolinks, images, thematic breaks, tables, strikethrough, task lists, backslash escapes.
- `src\MarkdownPreview.cpp` is new: text and style runs use `std::vector`, so the old 4096-run ceiling is gone — a 279 KB / 2000-section document renders 6214 runs cleanly.
- Tables are laid out on `Consolas` with display-width columns and padded short rows so borders close; the header is bold and the grid uses its own dim colour.

#### Save all

- `IDM_FILE_SAVEALL = 40031`; File menu, tab context menu, toolbar slot 31 and `Ctrl+Alt+Shift+S` share one command.
- Only modified tabs (title with `*`) are written; a failure on one file does not abort the rest.

### Fixes

#### Portable mode still created `%LOCALAPPDATA%`

- **Root cause**: the portability test lived only in `FindIniFile()`, while three other writers used `%LOCALAPPDATA%\Notepad5` directly: `GetEmbeddedRuntimeDir()` (unpacking the embedded DLLs), `AutoSave_GetDefaultFolder()`, and `Recover_GetFolder()` / `Session_GetFilePath()` (derived from the AutoSave parent). A correctly placed ini could not stop them.
- **Fix**: added `IsPortableMode()` (an ini beside the exe wins) and `GetAppDataFolder()`; all four sites go through them. In portable mode embedded DLLs unpack to `locale\zh-Hans\` beside the exe and AutoSave / Recover / Session live in the program folder, with no version subdirectory.
- **Verified** (x64 single file, `%LOCALAPPDATA%\Notepad5` wiped first): with the ini that directory stays absent and the program folder gains `locale\zh-Hans\{Notepad5.dll,matepath.dll}`, `AutoSave`, `Recover`, `Session`; without it behaviour matches a normal install.

#### Find/replace options lost on restart

- The checkboxes were only kept in session state and never restored at startup; they are now persisted with the settings and re-applied to the dialog.

#### Table lines, two reworks inside one release

- Unicode box glyphs (`┌─┬┐`) first: Consolas has no such glyphs, the fallback font's advance did not match the cell width and the grid came out as detached dashes → switched to ASCII `+ - |`.
- Even ASCII could not bridge line boundaries: the pane pads every line to the editor's pitch with `SCI_SETEXTRAASCENT/DESCENT`, and a glyph only reaches as tall as the font cell → the pane now paints the grid itself.
- Two pitfalls found and fixed while painting: the first visible line is a *display* line (word wrap makes it differ from the document line number), so `SCI_DOCLINEFROMVISIBLE` is used; and Scintilla scrolls by blitting and repaints only the newly exposed strip, which left painted lines behind, so a full repaint is forced after scrolling and after the scroll sync.

### The three packages

| Package | UI language | Resources | Best for |
|--|--|--|--|
| `win64` / `win32` | **both** | English in the exe's own resources; Chinese DLLs and `matepath.exe` embedded, unpacked to `%LOCALAPPDATA%\Notepad5\26.21.6392` on first run | one exe, follows the system language, switchable |
| `-zh-folder` | Simplified Chinese | `locale\zh-Hans\` DLLs and `matepath.exe` beside the exe, read from disk | portable, pinned to Chinese |
| `-en-folder` | English | no `locale\` folder; `matepath.exe` beside the exe | portable, pinned to English |

- Folder packages never write to `%LOCALAPPDATA%`; the single-file build unpacks to `%LOCALAPPDATA%\Notepad5\26.21.6392` and re-unpacks if that folder is deleted.
- Portable mode (a `Notepad5.ini` beside the exe) applies to all three and replaces those locations.
- Each package's `README.md` / `说明.md` states which build it is, its language behaviour and the "move the whole folder" note.

### Size

| Package | Size |
|--|--|
| x64 single-file `Notepad5.exe` | 5,393,408 bytes |
| x86 single-file `Notepad5.exe` | 5,595,136 bytes |

md4c is compiled separately with `-Os` and linked by object tag: about +57 KB over the pre-md4c x64 build (5,336,064), plus ~3 KB for the painted grid.

### License

md4c is MIT; its notice is appended to `doc\License.txt` and the full text ships as `doc\md4c-License.txt`.

### Known limitations

- The table grid is painted onto the window, not part of the text: an "export preview to image/PDF" feature would have to reuse the same painting code or the exported table would have no lines.
- Images show as `[alt] path`; nothing is loaded or scaled.
- Fenced code is not syntax highlighted.
- Table cells do not support in-cell line breaks or multi-line content.
- Find in files still scans synchronously, so the UI can stall briefly on huge trees (unchanged from the previous release).

### Downloads

| Package | File |
|--|--|
| x64 single-file (both languages) | `Notepad5-v26.21.6392-win64.zip` |
| x64 Chinese folder | `Notepad5-v26.21.6392-win64-zh-folder.zip` |
| x64 English folder | `Notepad5-v26.21.6392-win64-en-folder.zip` |
| x86 single-file (both languages) | `Notepad5-v26.21.6392-win32.zip` |
| x86 Chinese folder | `Notepad5-v26.21.6392-win32-zh-folder.zip` |
| x86 English folder | `Notepad5-v26.21.6392-win32-en-folder.zip` |

Every package carries `SHA256SUMS.txt` for integrity checks.

### Release conventions

- `26.21.6392` = year.release.revision; six packages from one source, identical exes apart from the default language and the embedded/folder layout.
- Each package ships `License.txt`, `说明.md`, `README.md`, `SHA256SUMS.txt`; `Notepad5.ini` / `matepath.ini` produced by a test run are stripped.
- Rebuilds are always full (product directory deleted first), never from object cache.
