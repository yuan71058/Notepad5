# Notepad5 v26.20.6392 发布说明 / Release Notes

发布日期 2026-12-12 · Released 2026-12-12

中文在前，English follows.

---

## 中文说明

这一版把今天的改动一次性收口。**单文件版中英文合在一个 exe 里**（首次跟随 Windows 语言，之后可在设置里切换）；目录版按界面语言分开，**中文目录版 / 英文目录版**各一个；x64 与 win32 各有同样三套，共 6 个包。所有包出自同一份源码。

发布后同日又修掉了 Vim 的 `/`、`?` 搜索，**6 个包已用修正后的代码重出**（版本号不变，早先那批包作废）。

### 今天的改动汇总

- 工具栏图标整套重画：改用 Lucide 线性图标（30 个），3 倍超采样渲染出 16/24/32/40/48 五套位图，解决锯齿与粗细不一；透明底改走 alpha 通道，浅色/暗色主题都不再出现黑方块。
- 工具栏按钮按功能分组重排：文件 │ 编辑 │ 查找 │ 视图 │ 面板（侧栏/预览/Vim）│ 窗口 │ 退出（放最右）。
- 工具栏补两个开关：目录侧栏（`IDT_VIEW_SIDEBAR 40628`）、Vim 模式（`IDT_VIEW_VIM_MODE 40629`）。
- 侧栏、预览各加一条自绘标题栏与 × 关闭按钮；标签条只铺在编辑器那一段，不再压到侧栏上方。
- 预览字体真正跟随程序设置：字体名按 UTF-8 传给 Scintilla、字符集同步、CJK 回退面统一为 `Microsoft YaHei UI`、行高按编辑器补齐。
- 预览跟随编辑器滚动（`PreviewSyncScroll()`）与缩放（`PreviewSyncZoom()`）。
- 明暗主题切换时侧栏、面板标题条、预览一起换色；浅色主题的激活标签改回系统色。
- "使用大工具栏"从三态改成两态，一次点击一个来回。
- Vim 模式落地（`src\VimMode.h/.cpp`）：模态、移动、操作符、文本对象、寄存器、撤销、`. `重复、`:` 命令、`/` `?` 搜索（绕回 + 全部命中高亮 + `*` `#` + `:noh`），Normal 下自动解绑输入法。
- 关标签后预览/侧栏跟到接替上来的文档。
- 新增的三个工具栏按钮（预览 / 侧栏 / Vim）补上鼠标悬停提示：字符串资源里补 `IDT_VIEW_PREVIEW`、`IDT_VIEW_SIDEBAR`、`IDT_VIEW_VIM_MODE` 三条（英文基资源 + 简体 + 繁體），提示走和其余按钮同一条 `TTN_NEEDTEXT` → `GetString()` 路径，中文界面显示“Markdown 预览 / 目录侧栏 / Vim 模式”。
- 发布后同日修掉 Vim 的 `/`、`?` 搜索失效（根因是目标区间与搜索长度两个参数都传错），四套包按修正后的代码重出。

### 新增功能

#### 在文件中查找（P0-1）
- 编辑菜单 → 在文件中查找，支持目录、通配符过滤、包含子目录、正则与大小写选项。
- 命中结果汇总到一个独立的结果窗口，逐条列出 文件:行号:内容，双击直接跳到对应文件与行。
- 单文件上限 64 MB、单次最多扫描 20000 个文件、跳过以 `.` 开头的目录；扫描为同步执行，大目录下界面会在扫描期间短暂无响应。

#### 目录侧栏（P0-2）
- 可在左侧挂一个文件列表，显示当前文档所在目录这一层的内容，双击或回车即在新标签打开，当前文件自动高亮。
- 侧栏宽度可通过拖动分隔条调整，范围 120–600（96 DPI 单位），宽度随会话保存。
- 目录侧栏不会自动展开子目录，也不隐藏隐藏文件。

#### 崩溃恢复（P0-4）
- 每 30 秒对已修改的标签写一份快照，存在 `%LOCALAPPDATA%\Notepad5\Recover`。
- 进程异常退出后再次启动会询问是否恢复，选择"是"则按原路径重新打开，内容保持为未保存状态（标题带 `*`），此时直接 Ctrl+S 会覆盖原文件。
- 正常退出会清理快照；最多可能丢失最近 30 秒内的输入。

#### 会话恢复（P0-3）
- 关闭时记录打开的标签与当前活动标签，下次启动自动还原；窗口大小、位置、最大化状态同样还原。
- 侧栏与预览面板的显示状态、宽度一并保存。
- 只有启动时没有命令行文件参数、且文档为空的情况下才执行恢复，正常"双击打开一个文件"不会被历史会话干扰。

#### Markdown 实时预览（Ctrl+Alt+M）
- 左侧目录、右侧预览两个面板各带一条标题栏，右端一个 × 可以直接关掉面板；面板从工具栏下沿铺满到底，标签条只出现在编辑器那一段，不会再横穿面板标题。
- 预览面板右键有自己的菜单：复制选中 / 复制全文 / 全选 / 放大字号 / 缩小字号 / 关闭预览，界面文案跟随 11 种语言资源。
- 右侧停靠面板，边输入边渲染：标题 1–6、引用、有序/无序列表、代码围栏、表格、分隔线，行内支持 `代码`、**粗体**、*斜体*、[链接](url) 与删除线。
- **字体与字号跟随编辑器实际样式**：预览取编辑器光标处样式所用的字体名、字号、字符集；编辑器换了"默认代码字体"后即时重排。编辑器用不含中文的西文字体时，预览自动改用 `Microsoft YaHei UI` 渲染。标题与正文同字号，只靠加粗与颜色区分。
- **跟随滚动与缩放**：编辑器滚动时预览按行号比例同步（滚到末尾夹到最后一行），编辑器缩放百分比直接写给预览，两个面板字号与位置一致。
- 暗色/亮色两套配色跟随主题，宽度可拖动（200–900），宽度与显隐状态随会话保存。

#### Vim 模式（基础功能）

视图 → Vim 模式（Ctrl+Alt+V）或工具栏 V 按钮打开，编辑区右下角出现模式角标，状态随 ini 的 `VimMode` 记住。

- **模态**：Normal / Insert / Visual / Visual-Line / Replace，Esc 回 Normal。Normal 下输入法自动解绑，切回 Insert 自动挂回，中文输入法不再吃掉 hjkl。
- **移动**：hjkl、w W b B e E、0 ^ $、gg G、f F t T ; ,、%、{ }。
- **操作符**：d c y 可与任意移动、计数、文本对象组合；dd cc yy、D C Y、x s S、r、J、~、p P。
- **文本对象**：iw aw、i( a(、i[ a[、i{ a{、i" a"、i' a'。
- **寄存器**：`"a`…`"z` 命名寄存器。
- **撤销/重复**：u 撤销、Ctrl+R 重做；`.` 重复上一次变更。
- **搜索**：`/` 与 `?` 跳到匹配、`n` / `N` 前后跳并带计数，`*` / `#` 搜光标下的词，命中默认绕回（`wrapscan`），全部命中带高亮，`:noh` 取消高亮。
- **命令**：`:w` 保存、`:q` 关闭、`:wq` / `:x` 保存并关闭、`:noh` 取消搜索高亮。

刻意不做的：Vimscript、`:map`、autocmd、插件体系，以及 `:!cmd`、`:terminal`、`:make`、netrw 这类要拉起外部进程的东西。

### 三套发布包的区别

每种架构（x64 / win32）各出三套：

| 包 | 界面语言 | 资源位置 | 适用 |
|--|--|--|--|
| `win64` / `win32`（无后缀） | **中英文合一** | 英文在 exe 自身资源里；中文 DLL 与 `matepath.exe` 内嵌，首次运行释放到 `%LOCALAPPDATA%\Notepad5\26.20.6392` | 只想拿一个 exe，语言跟系统走、也能随时切 |
| `-zh-folder` | 简体中文 | `locale\zh-Hans\` 两个 DLL 与 `matepath.exe` 放在 exe 旁边，从程序目录读取 | 便携/绿色，且要确定是中文 |
| `-en-folder` | 英文 | 不带 `locale\` 目录，`matepath.exe` 与 exe 同目录 | 便携/绿色，且要确定是英文 |

- 单文件版首次启动跟随 Windows 显示语言（中文系统就是中文、英文系统就是英文），之后「设置 → 语言」可随时切换 —— 中英文都在里面，不需要另装一个包。
- 中文目录版在任何语言的 Windows 上打开都是简体中文；英文目录版不带中文 DLL，语言菜单里只有英文，选中文也只会回落英文，避免"英文包变中文"。
- 目录版都不会往 `%LOCALAPPDATA%` 释放任何东西；单文件版释放到 `%LOCALAPPDATA%\Notepad5\26.20.6392`，删掉该目录下次运行会重新释放。
- 每个包的 `说明.md` / `README.md` 开头会写明自己是哪一套、语言行为和搬家注意事项。

### 修复

#### v26.20.6392（Vim 搜索）
- **`/`、`?` 回车不跳转、`n`/`N` 没反应（根因，两个叠在一起）**：`SearchOnce()` 里用 `Sci(SCI_SETTARGETEND, len)` 把目标区间的**结尾当成了 wParam**，而 `SCI_SETTARGETEND` 要的是 wParam，结果目标区间一直停在 `0..0`，任何搜索都命中不了；`FindForward()` 又把"区间长度"（如 46）当成 `SCI_SEARCHINTARGET` 的 wParam 传进去，而这条消息要的是**模式串长度**（如 7），于是即使区间正确也会拿一个 46 字符的串去比对。现在统一走 `SciCall_SetTargetRange(start, end)`（start 在 wParam、end 在 lParam），搜索长度一律取 `strlen(pattern)`。
- **补齐 vim 的搜索行为**：命中默认绕回（`wrapscan`），`?` 在光标前找不到时绕到文档末尾；`n`/`N` 支持计数（`3n`）；新增 `*` / `#` 搜光标下的词；全部命中用指示器 11 画高亮框（深浅主题各一套颜色），`:noh` 取消；`/`、`?` 直接回车重复上一次搜索；命令角标由固定的 `:` 改成实际输入的 `/`、`?`。
- **实测**（`Folder_x64_zh`，46 字节样本文档，三处 `English`）：`/English` → 选中 6..13；`n` → 19..26、`n` → 33..40、`n` 绕回 6..13；`N` → 33..40、19..26；`?alpha` → 0..5；`/zzz` 无匹配时选区保持不动；`:noh` 后指示器清零；`w` 到 `English` 上按 `*` → 跳到下一处 19..26 并高亮。日志里 `target=0..46`、`hit=6`，链路不再是"设了区间但搜不到"。

#### v26.20.6392（发布打包）
- **单文件版本来就应该中英文合一**：`build\singlefile_build.ps1` 的 embedded 布局恢复原行为——一个 exe 里同时带英文（自身资源）与中文（内嵌的 `Notepad5.dll` / `matepath.dll`，连同 `matepath.exe` 一起作为 RCDATA 201/202/203），默认界面语言跟随系统（1024）；对 embedded 再传 `-UILanguage zh|en` 会直接报错提示改用目录版，避免再出现"半语言单文件"。
- **多语言目录版**：`Folder_<arch>_zh` / `Folder_<arch>_en` 两套目录版，`pack_release.ps1` 的 `-Layout` 支持 `folder-zh` / `folder-en`，包名后缀 `-zh-folder` / `-en-folder`；英文目录版不铺 `locale\` 目录。
- **补齐 x86**：`-Arch all` 一次出 win64 + win32，两个架构各三套；32 位用 `build\bin\Release_Win32\obj\libscintilla.a` 与 i686 工具链，产物 `Folder_win32_zh/_en`、`SingleFile_win32`。
- **发布说明随包放进编译目录**：打包结束时把 `doc\release-notes-<版本>.md` 复制到 `build\release\发布说明-<版本>.md`，和 6 个 zip 放在一起。
- **包内说明**：`说明.md` / `README.md` 开头按包型注入对应文案（单文件版说明"中英文都集成在里面、跟随系统语言、可随时切换"；中文/英文目录版各自说明语言行为与搬家注意事项）。
- **实测菜单语言**：x64/win32 单文件版在中文系统下都是 `文件|编辑|…|帮助`（跟随系统）；目录版 `-zh-folder` 中文、`-en-folder` 英文，win32 两套同样验证。

#### v26.20.6392（工具栏提示）
- **新增的三个图标鼠标划过没提示**：提示文字走 `WM_NOTIFY` 的 `TTN_NEEDTEXT` → `GetString(idFrom)` 取字符串资源，而 `40627`/`40628`/`40629` 在字符串表里根本没有条目（老按钮的 `IDT_FILE_NEW`、`IDT_EDIT_UNDO` 等都有）。在 `src\Notepad4.rc`（英文基资源）与 `locale\zh-Hans`、`locale\zh-Hant` 三处补齐，中文界面显示“Markdown 预览 / 目录侧栏 / Vim 模式”。核验方式：`LoadLibraryEx` 按资源加载后 `LoadString`，单文件版 exe 返回英文三条，中文目录版的 `Notepad5.dll` 返回中文三条，与 `IDT_FILE_NEW`（New）等同源。
- **顺带复查**：`tbbMainWnd[]` 的 `szText` 全为空不是 bug，提示一律由字符串资源提供，所以新按钮必须同时补资源 id，加按钮时不能只加图标。

#### r6406
- **工具栏上找不到 Vim 开关**：新增第 31 个按钮（`IDT_VIEW_VIM_MODE 40629`），图标 `29-vim.svg`（V 形加底部横条），放在"面板"组里侧栏、预览之后，可勾选，Vim 开着即按下态；菜单项、快捷键与按钮共用同一个 toggle。
- **Vim 功能复测**：`G`/`gg`/`$`/`0`/`w`/`b`、`dd`+`u`、`yyp`+`u`、`diw`+`u`、`ciw`→Insert→Esc、`x`+`u`、`D`+`u`、`5dd`+`u`、`.` 重复均符合预期；`:w`/`:q`/`:wq`/`:x` 正常。`/` 与 `?` 当时未生效，已由上一条的搜索修复解决。

#### r6405
- **关掉一个标签后，预览还停在刚关掉的文档上**：`TabCloseActive()` 的两条路径（邻居接替、最后一个标签复位成空文档）都补上 `SidebarRefresh()` 与 `PreviewRender()`；关闭「其他标签」「全部标签」走同一处，一并修好。

#### r6403
- **工具栏按钮顺序杂乱、退出夹在中间**：按功能分组重排——文件（新建/打开/浏览/保存/另存为/保存副本）│ 编辑（撤销/重做 │ 剪切/复制/粘贴/删除）│ 查找（查找/替换）│ 视图（自动换行/放大/缩小 │ 配色方案/方案设置 │ 折叠）│ 面板（侧栏/预览/Vim）│ 窗口（新窗口/收藏）│ **退出放最右**。按钮总数与之前一致。

#### r6402
- **工具栏上没有"侧边栏"按钮**：补上 `IDT_VIEW_SIDEBAR 40628`，图标为与预览成对的"左分栏"线性图标（`28-panel-left.svg`），按下状态跟随侧栏显隐。
- **浅色主题下激活标签是黑底白字**：浅色分支改用系统色（`COLOR_WINDOW` / `COLOR_WINDOWTEXT`），深色分支保持原深色调。
- **预览页不跟随代码窗口滚动**：新增 `PreviewSyncScroll()`，按"首个可见行 / 总行数"比例映射，挂在 `SCN_UPDATEUI` 的 `SC_UPDATE_V_SCROLL` 上。
- **预览页不跟随缩放**：新增 `PreviewSyncZoom()`，把编辑器 `SCI_GETZOOM` 写给预览 `SCI_SETZOOM`。

#### r6401
- **预览页字体仍然不是程序设置的那一款**（根因）：`PreviewSetStyle()` 把 `LPCWSTR` 直接传给要 UTF-8 的 `SCI_STYLESETFONT`，字体名被截成一个字符，预览一直在用替补字体。现在先转 UTF-8 再传。
- **预览中文比编辑器大一号、字距松**：补上 `SCI_STYLESETCHARACTERSET`；编辑器字体不含中文时整块换 `Microsoft YaHei UI`（用 `GetGlyphIndicesW` 判断有无中文字形）。
- **预览行与行贴在一起**：按两边 `SCI_TEXTHEIGHT` 差值补 `SCI_SETEXTRAASCENT` / `SCI_SETEXTRADESCENT`（数值放在 wParam）。
- **"使用大工具栏"要连点两次才复原**：从 96→144→192 三态改为真正的两态，一次点击一个来回。

#### r6400
- **工具栏图标有锯齿、彼此不协调**：整套改用 Lucide 线性图标（`build\icons\lucide\` 30 个 SVG），`render_icons.ps1` 3 倍超采样后降采样，输出 16/24/32/40/48 五套 32 bpp 位图，笔画统一 2 单位、圆头端点。
- **图标透明底依赖掩色，时好时坏**：新增 `Toolbar_BitmapHasAlpha()`，带原生 alpha 的走 `ImageList_Add`，旧图才走"背景色→alpha 0"转换；`ResizeImageForDPI()` 后强制转成 DIB section。
- **运行时切换明暗主题后侧栏仍是深色**：两种主题都显式写文字色、背景色与主题句柄；`MsgThemeChanged()` 把主题推给侧栏、面板标题条与预览。
- **预览正文的行高比编辑器大**：正文严格等于编辑器光标处样式字号，标题只靠加粗 + 颜色区分（Scintilla 整个文档只有一个行高）。

#### r6399
- **图标反色判据**：按工具条实际背景色亮度决定是否反色（新增 `Toolbar_BitmapKeyColor()` 取位图首像素 RGB）。

#### r6397
- **侧栏、预览没有关闭入口**：两个面板顶上各加一条自绘标题栏，右端 × 与菜单取消勾选等价。
- **标签条压到了侧栏上方**：标签条只铺编辑器那一段（`cx - 侧栏 - 预览`），面板从工具栏下沿铺到状态栏。
- **预览图标看不清**：改画成一只眼睛，并保证位图 32 bpp，暗色下 `MakeDarkModeBitmap()` 才会生效。

#### r6396
- **工具栏没有预览按钮**：新增 `IDT_VIEW_PREVIEW 40627`，托盘/菜单/Ctrl+Alt+M 依旧可用。
- **预览页右键不能用**：用 `SetWindowSubclass` 接管 `WM_CONTEXTMENU`，弹出 6 项菜单。
- **修正工具栏查找/替换按钮**：`case IDT_EDIT_FIND:` / `case IDT_EDIT_REPLACE:` 原本被误并进预览分支，点"查找""替换"会切换预览面板。

#### r6395
- **侧栏有数据但看起来是空的**：不再依赖 `DarkMode_InitFileListView()`，自建一列 200 px（96 DPI），文件名正常显示。
- **预览字体不跟随系统设置**：改为读编辑器 `STYLE_DEFAULT` 的字体与字号作基准，只在真的变化时重建样式表。
- **侧栏/预览不跟随文档**：`FileLoad()` 后显式刷新两个面板。

#### r6394
- **预览停在旧内容**：加载后立即渲染；输入侧防抖改为"小于 256 KB 30 ms、更大 250 ms"。

#### r6393
- **多标签下切换标签后语法高亮失效**：`TabLoadState()` 比对 lexer，不同就重建。
- **多文件拖放只打开一个**：按 `DragQueryFile` 总数循环加载。
- **面板挤压编辑区**：编辑器始终保留至少四分之一客户区宽度。

### 已知限制

- 在文件中查找为同步扫描，没有进度条也不能取消。
- 侧栏只显示当前文档所在目录的下一层，不是递归目录树。
- 预览滚动同步按行号比例估算，预览因为自动换行把一行拆成多行时，位置会有半屏以内偏差；预览不支持导出 HTML/PDF。
- 预览标题与正文同字号（刻意的：Scintilla 一个文档只有一个行高，放大的样式会把正文一起撑高）。
- 编辑器字体不含中文时预览改用 `Microsoft YaHei UI`，此时预览里的西文是比例字体。
- 图标是 24 单位网格线性图标，在 150% 缩放（144 DPI）下用 24 px 那一套原样绘制；非整数缩放比例下边缘会略软。
- 崩溃快照恢复后按 Ctrl+S 会直接覆盖原文件。
- Vim 模式不含 Vimscript、`:map`、autocmd 与插件体系，也没有 `:!cmd`、`:terminal`、`:make`、netrw。
- Vim 模式没有 Visual-Block（Ctrl+V 仍是系统粘贴），v 是字符级、V 是行级。
- Vim 模式没有撤销树：`u` 走 Scintilla 线性撤销栈，`:earlier`/`:later`、undofile 做不到。
- Normal 下用 overwrite 模式换来块状光标，状态栏会显示 OVR；切回 Insert 即恢复。
- 文本对象 `it`（标签内）与 `ip`（段落）暂未实现。
- Vim 的搜索按字面匹配（`SCFIND_NONE`），不支持正则、`\c`/`\C` 与 `incsearch` 逐字预览。

### 下载

| 压缩包 | 说明 | 包内项数 | 主程序大小 | zip 大小 |
|--|--|--|--|--|
| Notepad5-v26.20.6392-win64.zip | x64 单文件版，**中英文合一**（中文 DLL 与 matepath 内嵌） | 5 | 5,312,000 | 1,793,777 |
| Notepad5-v26.20.6392-win64-zh-folder.zip | x64 中文目录版（`locale\zh-Hans\` 在 exe 旁） | 8 | 4,134,400 | 1,793,534 |
| Notepad5-v26.20.6392-win64-en-folder.zip | x64 英文目录版（不带 locale 目录） | 6 | 4,134,400 | 1,698,017 |
| Notepad5-v26.20.6392-win32.zip | win32 单文件版，中英文合一 | 5 | 5,512,192 | 1,810,885 |
| Notepad5-v26.20.6392-win32-zh-folder.zip | win32 中文目录版 | 8 | 4,233,216 | 1,811,600 |
| Notepad5-v26.20.6392-win32-en-folder.zip | win32 英文目录版 | 6 | 4,233,216 | 1,716,128 |

单文件版比同架构目录版大约 1.2 MB，差值就是内嵌的中文 DLL 与 `matepath.exe`。同一目录里另有一份 `发布说明-v26.20.6392.md`。

系统要求：Windows 7 SP1 及以上，无需安装运行库；六个包均为 MinGW 静态链接。

### 发布约定

从本版起，每次发版都出三套 × 两个架构，共 6 个包：**单文件版（中英文合一）+ 中文目录版 + 英文目录版**，x64 与 win32 各一份；发布说明随包复制到 `build\release`。构建命令：

```
build\singlefile_build.ps1 x64   -Layout embedded
build\singlefile_build.ps1 x64   -Layout folder -UILanguage zh
build\singlefile_build.ps1 x64   -Layout folder -UILanguage en
build\singlefile_build.ps1 win32 -Layout embedded
build\singlefile_build.ps1 win32 -Layout folder -UILanguage zh
build\singlefile_build.ps1 win32 -Layout folder -UILanguage en
build\mingw\pack_release.ps1 -Version v26.20.6392 -Arch all -Layout langs
```

---

## English

Released 2026-12-12

This release closes out everything done today. **The single-file package carries both UI languages in one exe** (it follows the Windows language on first run and can be switched in Settings); the folder layout ships one language per package, Chinese and English; both x64 and win32 get the same three, six packages in total, all from one source tree.

The same day also fixed Vim's `/` and `?` search, and **all six packages were rebuilt from the corrected tree** (same version number; the earlier uploads are superseded).

### What changed today

- Toolbar icons redrawn as a Lucide linear set (30 icons), rendered 3× supersampled into 16/24/32/40/48 bitmaps — no more jagged, mismatched strokes; transparency now rides the alpha channel, so neither light nor dark theme shows black/white boxes.
- Toolbar buttons regrouped: File │ Edit │ Search │ View │ Panels (sidebar/preview/Vim) │ Window │ Exit (rightmost).
- Two new toolbar toggles: directory sidebar (`IDT_VIEW_SIDEBAR 40628`) and Vim mode (`IDT_VIEW_VIM_MODE 40629`).
- Sidebar and preview each got a custom-drawn header with a × close button; the tab strip now sits only over the editor, no longer running across the sidebar.
- Preview type now truly follows the program's font: the font name is passed to Scintilla as UTF-8, the charset is synced, the CJK fallback is `Microsoft YaHei UI`, and line height is padded to match the editor.
- Preview follows the editor's scrolling (`PreviewSyncScroll()`) and zoom (`PreviewSyncZoom()`).
- Theme switches repaint sidebar, panel headers and preview together; the active tab in the light theme uses system colours again.
- "Use large toolbar" became a real two-state toggle — one click, one trip.
- Vim mode lands (`src\VimMode.h/.cpp`): modes, motions, operators, text objects, registers, undo, `.` repeat, `:` commands, `/` and `?` search with wrap, match highlighting, `*` / `#`, `:noh`; IME released in Normal.
- Closing a tab now moves the preview and sidebar to the document that takes over.
- The three new toolbar buttons (preview / sidebar / Vim) finally get hover tooltips: added `IDT_VIEW_PREVIEW`, `IDT_VIEW_SIDEBAR` and `IDT_VIEW_VIM_MODE` entries to the string table (English base plus Simplified and Traditional Chinese), using the same `TTN_NEEDTEXT` → `GetString()` path as every other button — Chinese UI shows "Markdown 预览 / 目录侧栏 / Vim 模式".
- `/` and `?` search, broken in the first build, fixed the same day — see Fixes; the four packages were rebuilt.

### Features

#### Find in files (P0-1)
- Edit → Find in Files: directory, wildcard filter, recurse, regex and case options.
- Hits are collected in a separate result window as `file:line:text`; double-click jumps to the file and line.
- 64 MB per file, at most 20000 files per run, directories starting with `.` are skipped; the scan is synchronous, so a huge tree freezes the UI while it runs.

#### Directory sidebar (P0-2)
- A file list docked on the left shows the directory of the current document; double-click or Enter opens it in a new tab, the current file is highlighted.
- Width is draggable (120–600 at 96 DPI) and saved with the session.
- No recursive expansion, hidden files are not filtered.

#### Crash recovery (P0-4)
- Modified tabs are snapshotted every 30 s into `%LOCALAPPDATA%\Notepad5\Recover`.
- After a crash the next start asks whether to recover; "yes" reopens the original paths as unsaved documents (title with `*`), so Ctrl+S overwrites the file directly.
- A clean exit clears the snapshots; up to 30 s of typing can be lost.

#### Session restore (P0-3)
- Open tabs and the active tab are recorded on exit and restored on start, along with window size, position and maximised state.
- Sidebar and preview visibility and widths are saved too.
- Restore only runs when there is no file on the command line and the document is empty, so double-clicking a file is never hijacked.

#### Live Markdown preview (Ctrl+Alt+M)
- Both the directory pane and the preview pane carry a header with a × that closes the pane; panes span from the toolbar to the status bar, and the tab strip only covers the editor.
- The preview has its own context menu: copy selection / copy all / select all / larger font / smaller font / close preview, localised in 11 languages.
- Renders as you type: headings 1–6, quotes, ordered/unordered lists, fenced code, tables, rules, plus inline `code`, **bold**, *italic*, [links](url) and strikethrough.
- **Type follows the editor's actual style**: font name, size and charset are taken from the style at the caret, so changing the default code font re-flows immediately. When the editor font has no CJK glyphs the preview uses `Microsoft YaHei UI`. Headings share the body size and are distinguished by weight and colour only.
- **Follows scrolling and zoom**: the preview maps the editor's scroll position by line ratio (clamped at the end), and the editor's zoom percentage is written straight to the preview.
- Light and dark palettes follow the theme; width is draggable (200–900) and saved with visibility.

#### Vim mode (basics)

View → Vim mode (Ctrl+Alt+V), or the toolbar V button; a mode badge appears at the bottom right of the editor and the state is remembered in `VimMode`.

- **Modes**: Normal / Insert / Visual / Visual-Line / Replace, Esc returns to Normal. The IME is detached in Normal and reattached in Insert, so a Chinese IME no longer swallows hjkl.
- **Motions**: hjkl, w W b B e E, 0 ^ $, gg G, f F t T ; ,, %, { }.
- **Operators**: d c y combine with any motion, count or text object; dd cc yy, D C Y, x s S, r, J, ~, p P.
- **Text objects**: iw aw, i( a(, i[ a[, i{ a{, i" a", i' a'.
- **Registers**: `"a` … `"z`.
- **Undo/repeat**: u, Ctrl+R, `.` repeats the last change.
- **Search**: `/` and `?` jump to a match, `n` / `N` walk matches (with counts), `*` / `#` search the word under the caret, matches wrap by default (`wrapscan`), all hits are highlighted, `:noh` clears the highlight.
- **Commands**: `:w`, `:q`, `:wq` / `:x`, `:noh`.

Deliberately out of scope: Vimscript, `:map`, autocmd, the plugin system, and anything that spawns processes (`:!cmd`, `:terminal`, `:make`, netrw).

### The three packages

Each architecture (x64 / win32) ships three:

| Package | UI language | Where the resources live | Pick it when |
|--|--|--|--|
| `win64` / `win32` (no suffix) | **Chinese + English in one exe** | English in the exe's own resources; the Chinese DLLs and `matepath.exe` embedded, unpacked to `%LOCALAPPDATA%\Notepad5\26.20.6392` on first run | You want one exe, language following Windows and switchable |
| `-zh-folder` | Simplified Chinese | `locale\zh-Hans\` DLLs and `matepath.exe` beside the exe, read from there | Portable install, Chinese |
| `-en-folder` | English | No `locale\` folder, `matepath.exe` beside the exe | Portable install, English |

- The single-file package follows the Windows display language on first run (Chinese on a Chinese system, English on an English one) and can be switched any time in Settings > Language — both languages are inside, no second download needed.
- The Chinese folder package opens in Simplified Chinese on any Windows; the English one ships no Chinese DLL, so its language menu offers English only — picking Chinese falls back to English on purpose.
- Folder packages unpack nothing to `%LOCALAPPDATA%`; the single-file package unpacks to `%LOCALAPPDATA%\Notepad5\26.20.6392` and re-extracts if that folder is deleted.
- Every package's `说明.md` / `README.md` states which one it is, how the language behaves and that the whole folder must move together.

### Fixes

#### v26.20.6392 (Vim search)
- **`/` and `?` never moved the caret and `n` / `N` did nothing — two bugs stacked**: `SearchOnce()` sent the target-range end as `Sci(SCI_SETTARGETEND, len)`, i.e. as wParam, while that message reads its end from wParam too — but the value landed in the wrong slot for the pair, leaving the target at `0..0`, so no search could ever hit. `FindForward()` then passed the *range length* (46) as `SCI_SEARCHINTARGET`'s wParam, which expects the *pattern length* (7), so even a valid range compared a 46-character string. Both now go through `SciCall_SetTargetRange(start, end)` (start in wParam, end in lParam) and always pass `strlen(pattern)`.
- **The rest of vim's search behaviour**: matches wrap by default (`wrapscan`), and `?` with nothing before the caret wraps to the last match in the buffer; `n` / `N` accept counts (`3n`); `*` / `#` search the word under the caret; all hits are boxed with indicator 11 (one colour per theme) and `:noh` clears them; a bare `/` + Enter or `?` + Enter repeats the last search; the mode badge now shows the real `/` or `?` instead of a hardcoded `:`.
- **Verified** (`Folder_x64_zh`, 46-byte sample, three `English`): `/English` selects 6..13; `n` → 19..26, `n` → 33..40, `n` wraps to 6..13; `N` → 33..40 then 19..26; `?alpha` → 0..5; `/zzz` with no match leaves the selection alone; `:noh` clears the indicator; `w` onto `English` then `*` jumps to 19..26 and highlights.

#### v26.20.6392 (packaging)
- **The single-file package is bilingual, as it should be**: the embedded layout in `build\singlefile_build.ps1` is back to one exe carrying English (its own resources) and Chinese (the embedded `Notepad5.dll` / `matepath.dll`, plus `matepath.exe` as RCDATA 201/202/203), with the default UI language following the system (1024). Passing `-UILanguage zh|en` with embedded is now rejected with a pointer to the folder layout, so no half-language single-file build can appear again.
- **Multi-language folder packages**: `Folder_<arch>_zh` / `Folder_<arch>_en`, produced with `-Layout folder-zh` / `folder-en`; the English folder ships no `locale\` directory at all.
- **x86 added**: `-Arch all` builds win64 and win32; each gets the three packages. The 32-bit build uses `build\bin\Release_Win32\obj\libscintilla.a` and the i686 toolchain, output `Folder_win32_zh/_en` and `SingleFile_win32`.
- **Release notes land in the build directory**: when `doc\release-notes-<ver>.md` exists, packing copies it to `build\release\发布说明-<ver>.md` next to the zips.
- **In-package notes**: `说明.md` / `README.md` are prefixed with text matching the package (single-file: both languages inside, follows the system, switchable; each folder package: its language behaviour and move-the-whole-folder advice).
- **Menu bar check**: x64 and win32 single-file builds both read `文件|编辑|…|帮助` on this Chinese system (following the system); `-zh-folder` is Chinese and `-en-folder` English, verified on win32 as well.

#### v26.20.6392 (toolbar tooltips)
- **The three new icons had no tooltip on hover**: tooltip text comes from `TTN_NEEDTEXT` → `GetString(idFrom)` against the string table, and `40627`/`40628`/`40629` simply had no entries (older buttons such as `IDT_FILE_NEW` and `IDT_EDIT_UNDO` do). Added them in `src\Notepad4.rc` (English base) plus `locale\zh-Hans` and `locale\zh-Hant`, so a Chinese UI reads "Markdown 预览 / 目录侧栏 / Vim 模式". Verified by loading the binaries as resource modules and calling `LoadString`: the single-file exe returns the three English strings, the Chinese folder build's `Notepad5.dll` returns the three Chinese ones, same source as `IDT_FILE_NEW` (New).
- **Checked while there**: the all-empty `szText` in `tbbMainWnd[]` is not a bug — every tooltip is resolved from string resources, so a new button needs a resource id as well, not just an icon.

#### r6406
- **No Vim switch on the toolbar**: added button 31 (`IDT_VIEW_VIM_MODE 40629`) with `29-vim.svg` (a V with a bar underneath) inside the Panels group after sidebar and preview, as a check button that stays pressed while Vim is on; the menu item, shortcut and button share one toggle.
- **Vim retest**: `G`/`gg`/`$`/`0`/`w`/`b`, `dd`+`u`, `yyp`+`u`, `diw`+`u`, `ciw`→Insert→Esc, `x`+`u`, `D`+`u`, `5dd`+`u`, `.` repeat all behaved; `:w`/`:q`/`:wq`/`:x` fine. `/` and `?` did nothing at that point and are fixed in the search entry above.

#### r6405
- **Preview stayed on the tab that was just closed**: both paths of `TabCloseActive()` (neighbour takes over, last tab resets to an empty document) now call `SidebarRefresh()` and `PreviewRender()`; "close others" and "close all" go through the same code.

#### r6403
- **Toolbar order was a history of appends, Exit stuck in the middle**: regrouped into File (new/open/browse/save/save as/save copy) │ Edit (undo/redo │ cut/copy/paste/delete) │ Search (find/replace) │ View (wrap/zoom in/zoom out │ scheme/scheme settings │ fold) │ Panels (sidebar/preview/Vim) │ Window (new window/favourites) │ **Exit rightmost**. Button count unchanged.

#### r6402
- **No sidebar button on the toolbar**: added `IDT_VIEW_SIDEBAR 40628` with a left-split linear icon (`28-panel-left.svg`) matching the preview eye; the pressed state follows the sidebar.
- **Black-on-white active tab in the light theme**: the light branch now uses `COLOR_WINDOW` / `COLOR_WINDOWTEXT`; the dark branch keeps its palette.
- **Preview did not follow the editor's scrolling**: `PreviewSyncScroll()` maps "first visible line / total lines" onto the preview, driven by `SCN_UPDATEUI` / `SC_UPDATE_V_SCROLL`.
- **Preview did not follow zoom**: `PreviewSyncZoom()` writes `SCI_GETZOOM` to `SCI_SETZOOM`.

#### r6401
- **Preview font was still not the configured one** (root cause): `PreviewSetStyle()` handed an `LPCWSTR` to `SCI_STYLESETFONT`, which wants UTF-8, so the name was truncated to a single character and a substitute font was used. It is now converted first.
- **Preview Chinese one size larger and loosely spaced**: `SCI_STYLESETCHARACTERSET` was never set; it is now copied from the editor style, and a font without CJK glyphs is replaced by `Microsoft YaHei UI` (checked with `GetGlyphIndicesW`).
- **Preview lines touching each other**: `SCI_SETEXTRAASCENT` / `SCI_SETEXTRADESCENT` pad the preview by the difference in `SCI_TEXTHEIGHT` (values go in wParam).
- **"Use large toolbar" needed two clicks to revert**: the 96→144→192 cycle became a real toggle.

#### r6400
- **Jagged, mismatched toolbar icons**: rebuilt from 30 Lucide SVGs in `build\icons\lucide\`, `render_icons.ps1` supersamples 3× and downsamples into 16/24/32/40/48 32-bpp bitmaps with a uniform 2-unit round-capped stroke.
- **Transparency depended on colour-keying and worked half the time**: `Toolbar_BitmapHasAlpha()` sends bitmaps with a real alpha channel through `ImageList_Add` and only colour-keys the old ones; `ResizeImageForDPI()` forces a DIB section.
- **Sidebar stayed dark after switching to the light theme**: both themes now write text colour, background and theme handle explicitly; `MsgThemeChanged()` pushes the theme to the sidebar, panel headers and preview.
- **Preview body line height exceeded the editor's**: the body now uses exactly the caret style's size and headings differ only by weight and colour (a Scintilla document has a single line height).

#### r6399
- **Icon inversion criterion**: decided by the actual toolbar background luminance (`Toolbar_BitmapKeyColor()` reads the first pixel).

#### r6397
- **No way to close the sidebar or preview**: each pane got a custom-drawn header with a × equivalent to unchecking it in the View menu.
- **Tab strip ran across the sidebar**: the strip covers only the editor (`cx - sidebar - preview`); panes span toolbar to status bar.
- **Preview icon unreadable**: redrawn as an eye, and kept at 32 bpp so `MakeDarkModeBitmap()` applies in the dark theme.

#### r6396
- **No preview button on the toolbar**: added `IDT_VIEW_PREVIEW 40627`; tray, menu and Ctrl+Alt+M still work.
- **Preview context menu dead**: `SetWindowSubclass` now handles `WM_CONTEXTMENU` with the six-item menu.
- **Find/replace buttons hijacked the preview**: `case IDT_EDIT_FIND:` / `case IDT_EDIT_REPLACE:` had been folded into the preview branch.

#### r6395
- **Sidebar had data but looked empty**: no longer relies on `DarkMode_InitFileListView()`; it builds one 200 px column (96 DPI) itself.
- **Preview font ignored system settings**: base font and size now come from the editor's `STYLE_DEFAULT`, and styles are only rebuilt when they really change.
- **Sidebar/preview did not follow documents**: `FileLoad()` refreshes both panes.

#### r6394
- **Preview showed stale content**: render immediately on load; typing debounce is 30 ms below 256 KB and 250 ms above.

#### r6393
- **Syntax highlighting lost after switching tabs**: `TabLoadState()` rebuilds when the lexer differs.
- **Multi-file drop opened only one file**: loop over `DragQueryFile`'s count.
- **Panes squeezed the editor**: the editor always keeps at least a quarter of the client width.

### Known limitations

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
- Vim search matches literally (`SCFIND_NONE`): no regex, no `\c`/`\C`, no `incsearch` preview.

### Downloads

| Archive | Description | Entries | Main exe | zip |
|--|--|--|--|--|
| Notepad5-v26.20.6392-win64.zip | x64 single-file, **Chinese + English in one exe** (Chinese DLLs and matepath embedded) | 5 | 5,312,000 | 1,793,777 |
| Notepad5-v26.20.6392-win64-zh-folder.zip | x64 Chinese folder (`locale\zh-Hans\` beside the exe) | 8 | 4,134,400 | 1,793,534 |
| Notepad5-v26.20.6392-win64-en-folder.zip | x64 English folder (no locale folder) | 6 | 4,134,400 | 1,698,017 |
| Notepad5-v26.20.6392-win32.zip | win32 single-file, Chinese + English | 5 | 5,512,192 | 1,810,885 |
| Notepad5-v26.20.6392-win32-zh-folder.zip | win32 Chinese folder | 8 | 4,233,216 | 1,811,600 |
| Notepad5-v26.20.6392-win32-en-folder.zip | win32 English folder | 6 | 4,233,216 | 1,716,128 |

The single-file build is about 1.2 MB larger than the folder build of the same architecture; that is the embedded Chinese DLLs plus `matepath.exe`. A copy of `发布说明-v26.20.6392.md` sits in the same folder.

Requirements: Windows 7 SP1 or later, no runtime to install; all six are statically linked MinGW builds.

### Release convention

From this release on, every version ships three packages per architecture — **single-file (both languages) + Chinese folder + English folder** — for x64 and win32 (six zips), and the notes are copied into `build\release`:

```
build\singlefile_build.ps1 x64   -Layout embedded
build\singlefile_build.ps1 x64   -Layout folder -UILanguage zh
build\singlefile_build.ps1 x64   -Layout folder -UILanguage en
build\singlefile_build.ps1 win32 -Layout embedded
build\singlefile_build.ps1 win32 -Layout folder -UILanguage zh
build\singlefile_build.ps1 win32 -Layout folder -UILanguage en
build\mingw\pack_release.ps1 -Version v26.20.6392 -Arch all -Layout langs
```
