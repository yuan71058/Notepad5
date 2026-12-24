# Notepad5 代码文档（Code Wiki） / Code Wiki

一份文档，中文在前、English follows — 两份内容一一对应，改一处就改另一处。

版本 `26.30.6496`（上游 `r6496`，`VERSION_HASH 9698dc6`）。路径均相对仓库根目录，函数行号取自当前源码，改动后可能漂移。

One document: the Chinese edition comes first, the English edition is the translation of the same text. Version `26.30.6496` (upstream `r6496`, `VERSION_HASH 9698dc6`); all paths are relative to the repository root and line numbers will drift as code changes.

---

## 中文版

Notepad5 是 Notepad4 的增强分支：产品名改成 Notepad5，发布形态改成一个 exe 同时带中英文界面，并把 matepath 文件浏览器一起编进去。工程文件、源码文件名仍是上游的 `Notepad4.*`，只有可执行文件名与资源里的产品标识换成了 Notepad5。

### 1. 项目概览

| 项目 | 内容 |
| --- | --- |
| 产品名 | Notepad5（`Notepad5.exe`，窗口类 `Notepad5`） |
| 上游 | zufuliu/notepad4 r6496，BSD-3-Clause |
| 定位 | Windows 轻量文本 / 代码编辑器，绿色免安装 |
| 核心引擎 | 内嵌 Scintilla（编辑器、词法器、Direct2D / GDI 双后端） |
| UI | 原生 Win32 + Common Controls，自绘菜单与深色模式，高 DPI |
| 语言 | C++20；Scintilla 为 C/C++；辅助脚本 Python / PowerShell |
| 主工程 | `build/VisualStudio/Notepad4.vcxproj`（VS）；`build/singlefile_build.ps1`（MinGW） |
| 发布形态 | 每架构三种包：单文件版（1 个 exe，包内 5 个文件）与目录版的中文 / 英文两个变体（包内 8 / 6 个文件） |
| 版本 | `src/VersionRev.h`：MINOR 26 / BUILD 30 / REV 6496 |
| 支持系统 | Windows Vista ~ 11、Server 2008 ~ 2025；Win32 / x64（本分支只出这两者） |

与上游的差异集中在六处：两种发布形态（集成 / 目录）、界面语言切换、检查更新 / 自动更新、配置与资源落 `%LOCALAPPDATA%`、帮助链接指向本仓库、matepath 跟随主程序主题。

### 2. 目录职责

| 路径 | 职责 |
| --- | --- |
| `src/` | 主程序：窗口、编辑器封装、样式、编码、补全、对话框、辅助库 |
| `src/EditLexers/` | 每种语言一个 `stl*.cpp`，定义 `EDITLEXER` 静态表 |
| `scintilla/` | 内嵌 Scintilla：`src/` 内核、`lexers/` 词法、`lexlib/`、`win32/` 平台层 |
| `matepath/` | 文件浏览器，独立 Win32 工程；单文件版作为 RCDATA 内嵌，目录版随包同目录发布 |
| `md4c/` | Markdown 预览的解析器（上游 mity/md4c 的 C 源码，MIT），必须按 C 编译 |
| `locale/` | 各语言资源工程；本分支只编 `zh-Hans` |
| `res/` | 主程序图标、工具栏位图、manifest |
| `build/` | 构建脚本：`singlefile_build.ps1`、`mingw/pack_release.ps1`、VS 工程、`BuildAll.py` |
| `doc/` | 默认 INI、暗色主题 INI、历史说明 |
| `tools/` | 图标 / 资源 / 语言样例辅助脚本 |
| `wiki/` | 上游 GitHub Wiki 子模块（未初始化时不参与构建） |

### 3. 发布形态：一个 exe 怎么装下两种语言

这是本分支最需要先理解的部分。英文资源直接编进 exe；中文资源做成资源 DLL，再和 `matepath.exe` 一起作为 RCDATA 编进同一个 exe，首次运行时释放到用户目录。

#### 3.1 编译期

1. `windres` 把 `locale/zh-Hans/Notepad4.rc`、`locale/zh-Hans/matepath.rc` 各编成 `.res`。
2. `g++ -shared -nostdlib -Wl,--no-insert-timestamp` 把两个 `.res` 分别链接成 `Notepad5.dll`（约 160 KB）、`matepath.dll`（约 191 KB）——只有资源段，没有代码。
3. 脚本生成一小段 `embed.rc`，把三个二进制作为 RCDATA 声明：

| 资源 ID | 常量 | 内容 | 运行时落点 |
| --- | --- | --- | --- |
| 201 | `IDR_MATEPATH_EXE` | `matepath.exe` | `%LOCALAPPDATA%\Notepad5\<版本>\matepath.exe`（便携模式：exe 同级） |
| 202 | `IDR_LOCALE_NOTEPAD5` | `Notepad5.dll` | `%LOCALAPPDATA%\Notepad5\<版本>\locale\zh-Hans\Notepad5.dll`（便携模式：exe 同级 `locale\zh-Hans\`） |
| 203 | `IDR_LOCALE_MATEPATH` | `matepath.dll` | `%LOCALAPPDATA%\Notepad5\<版本>\locale\zh-Hans\matepath.dll`（便携模式：exe 同级 `locale\zh-Hans\`） |

4. `embed.rc` 编成 COFF，与主程序的 `.res`、`libscintilla.a`、全部 `.obj` 一次链接，得到一个 `Notepad5.exe`。

资源 ID 定义在 `src/resource.h:7-9`。

#### 3.2 运行期

- `wWinMain`（`src/Notepad4.cpp:508`）→ `FindIniFile()` → `LoadFlags()` → `ExtractEmbeddedLocaleDLLs()`（调用点 `src/Notepad4.cpp:587`，实现在 `src/Helpers.cpp:1752`）。
- `ExtractEmbeddedLocaleDLLs()` 用 `GetEmbeddedRuntimeDir()`（`src/Helpers.cpp:1680`）算出 `%LOCALAPPDATA%\Notepad5\<VERSION_FILEVERSION>`，建 `locale\zh-Hans\`，再逐个调 `ExtractEmbeddedResource()`（`src/Helpers.cpp:1712`）写出 202 / 203 两个 DLL。已存在的同名文件按内容比较（内存映射 + `memcmp`），字节一致才复用，否则覆盖——早先「同尺寸即跳过」会让只改文案的旧 DLL 一直被沿用。便携模式（exe 同级有 `Notepad5.ini`，由 `IsPortableMode()` 判定）下这个目录就是 exe 所在目录本身，不建版本子目录，也不碰 `%LOCALAPPDATA%`。
- 随后 `LoadLocalizedResourceDLL()`（`src/Helpers.cpp:1624`，调用点 `src/Notepad4.cpp:596` 与 `:644`）先看 exe 同级 `locale\<lang>\`，没有再回落到释放目录。找不到中文 DLL 就返回 `nullptr`，界面保持 exe 内的英文资源。
- matepath 不常驻：`TryBrowseFile()`（`src/Edit.cpp:6774`）在首次「浏览」时调 `ExtractEmbeddedMatepath()`（`src/Edit.cpp:6759`）释放 201 到版本目录，再 `ShellExecuteEx` 拉起。matepath 自己读 `matepath.ini`，也在同一个版本目录。

所以运行时的外部文件只有三个：两个中文 DLL + 按需的 `matepath.exe`，都不在 exe 旁边，删掉会重新生成。

#### 3.3 目录版

同一份源码还有第二种编法：把 `NP2_ENABLE_EMBED_LOCALE_DLL` 与 `NP2_ENABLE_EMBED_MATEPATH` 都编成 0（`build\singlefile_build.ps1 -Layout folder`）。

| 差别 | 单文件版 | 目录版 |
| --- | --- | --- |
| 内嵌 RCDATA 201 / 202 / 203 | 有 | 无 |
| `ExtractEmbeddedLocaleDLLs()` / `ExtractEmbeddedMatepath()` | 编译进去，启动即释放 | `#if` 括起来，完全不编译 |
| 中文 DLL 来源 | 释放目录 `%LOCALAPPDATA%\Notepad5\<版本>\locale\zh-Hans\` | exe 同级的 `locale\zh-Hans\`（`LoadLocalizedResourceDLL()` 的第一顺位路径本来就命中） |
| matepath 来源 | 释放目录里的副本 | exe 同级的 `matepath.exe`（`ShellExecuteEx` 直接用同名目录） |
| 包内文件 | 5 个 | 8 个（多 `matepath.exe` + 两个 DLL）；英文变体 6 个 |
| 用户目录写入 | 建版本目录、放三个文件（便携模式下改为程序目录） | 只写 `%LOCALAPPDATA%\Notepad5\Notepad5.ini`（配置；便携模式下也在程序目录） |

目录版还按默认界面语言分两个变体（同一份源码再加 `-DNP2_DEFAULT_UILANGUAGE=1033` 或 `2052`，见 7.2）：中文 `Folder_<arch>_zh`、英文 `Folder_<arch>_en`（不带 `locale\` 目录）。跟随系统的双语 `Folder_<arch>` 仍可编译，但不随发布出包。编进 exe 的默认值只决定 ini 里没有 `UILanguage` 键时用哪种语言，用户仍可在「设置 → 语言」里改，改了照样写 ini。

目录版要求整个文件夹一起移动；把 exe 单独拎走会退回英文界面、且找不到 matepath。matepath 的 ini 在目录版里写在 exe 旁（它的 portable 规则：exe 不在 `C:\Program Files` 下就写同目录），打包脚本会递归清掉这类残留。

### 4. 架构分层

```mermaid
flowchart TB
    subgraph Shell[Win32 外壳]
        A[Notepad4.cpp<br/>窗口 / 消息 / 菜单 / 文件调度]
        B[Dialogs.cpp<br/>通用对话框]
        C[DarkMode.cpp<br/>深色模式 / 自绘]
        D[Dlapi.cpp<br/>列表控件辅助]
        E[Helpers.cpp<br/>INI / 路径 / DPI / 资源释放]
    end
    subgraph Logic[应用逻辑]
        F[Edit.cpp<br/>编辑命令 / 查找替换]
        G[EditEncoding.cpp<br/>编码识别与转换]
        H[EditAutoC.cpp<br/>自动完成 / 缩进]
        I[Styles.cpp<br/>样式方案 / 词法器切换]
    end
    subgraph Lang[语言定义]
        K[EditLexer.h<br/>EDITLEXER / EDITSTYLE]
        L[EditLexers/stl*.cpp]
    end
    subgraph Engine[Scintilla]
        M[ScintillaWin.cxx]
        N[Editor / Document / EditView]
        O[Lexers + lexlib]
        P[SurfaceD2D / SurfaceGDI]
    end
    subgraph Res[内嵌资源]
        Q[201 matepath.exe]
        R[202 / 203 中文资源 DLL]
    end
    A --> B & C & D & E & F & G & H & I
    I --> K --> L
    F & G & H & I --> M
    M --> N & O & P
    E -->|释放| Q & R
```

#### 4.1 关键数据流

- **启动**：`wWinMain` → `InitApplication`（704）→ `InitInstance`（757）→ 注册窗口类、加载资源 DLL、初始化 DPI / 深色模式。
- **打开文件**：菜单 / 拖放 / 命令行 → `FileLoad`（7744）→ `EditLoadFile`（`src/Edit.cpp:970`）→ 编码探测 + EOL 检测 → 写入 Scintilla → `Style_SetLexer` 选词法器。
- **编辑命令**：`MainWndProc`（1123）→ `MsgCommand`（3624）→ `Edit*` 函数 → `SciCall_*` → Scintilla 改文档 → `SCN_*` 回 `MsgNotify`（5603）刷新标题 / 状态栏。
- **保存**：`FileSave`（8023）→ `EditSaveFile`（`src/Edit.cpp:1145`）→ 按目标编码回写（必要时加 BOM）→ 清 savepoint。
- **切换语言**：`SetUILanguage`（3185）写 `[Settings2] UILanguage` 并提示重启；重启后 `LoadFlags`（7208）读回，`ValidateUILangauge`（3141）决定菜单勾选项。菜单项来自 `LangIdFromMenu()`，是否可用由 `IsLanguageMenuAvailable()` 实探 `locale\<lang>\Notepad5.dll`，`PruneUnavailableLanguages()` 在 `MsgCreate` 里把缺资源的语种 `DeleteMenu` 掉（英文目录版因此只剩「System Language / English」）。

### 5. 核心模块

#### 5.1 `src/Notepad4.cpp` — 主窗口与生命周期

| 函数 | 行号 | 职责 |
| --- | --- | --- |
| `wWinMain` | 508 | 入口，初始化控件、建窗口、消息循环 |
| `InitApplication` | 704 | 注册窗口类、初始化通用资源 |
| `InitInstance` | 757 | 建主窗口、加载资源 DLL、准备 DPI / 深色模式 |
| `MainWndProc` | 1123 | 主消息过程，分发 `WM_COMMAND` / `WM_NOTIFY` / `WM_DPICHANGED` / `WM_THEMECHANGED` |
| `MsgDPIChanged` | 2979 | DPI 变化后重算布局与样式像素 |
| `MsgThemeChanged` | 3018 | 系统主题切换时刷新配色 |
| `MsgCreate` | 2751 | 建工具栏、状态栏、编辑控件、菜单 |
| `MsgSize` | 3057 | 子窗口布局 |
| `MsgInitMenu` | 3291 | 菜单弹出前更新勾选、MRU、语言列表 |
| `MsgCommand` | 3624 | 全部菜单 / 加速键命令分派 |
| `MsgNotify` | 5603 | Scintilla `SCN_*` 与控件通知 |
| `EditCreate` | 2613 | 创建 Scintilla 子窗口并初始化直接调用指针 |
| `LoadSettings` / `SaveSettingsNow` | 6079 / 6362 | 读写 INI |
| `ParseCommandLine` | 7101 | 解析文件、编码、语言、行号等参数 |
| `LoadFlags` | 7208 | 读 `[Settings2]`：单实例、语言、窗口模式等 |
| `FindIniFile` | 7289 | 决定 ini 位置（便携 / `%LOCALAPPDATA%`） |
| `FileLoad` / `FileSave` | 7744 / 8023 | 打开 / 保存顶层流程 |
| `TabsSaveAll` | 4087 | 遍历所有标签、逐个保存；退出流程（1086）与「全部保存」命令（6067，`IDM_FILE_SAVEALL`，`Ctrl+Alt+Shift+S`）都走它 |
| `ValidateUILangauge` / `SetUILanguage` | 3141 / 3185 | 语言映射、切换与持久化 |

`FindIniFile()` 的规则：exe 同级存在 `Notepad5.ini` 就走便携模式；否则用 `%LOCALAPPDATA%\Notepad5\Notepad5.ini`，目录不存在时创建，并从 exe 同级的 `Notepad5.ini-default`、`Notepad5 DarkTheme.ini-default` 复制初始配置。便携模式的判定统一走 `IsPortableMode()`（`src/Helpers.cpp`），同一开关还决定 `GetAppDataFolder()` 的返回值，所以释放的资源、`AutoSave`、`Recover`、`Session` 跟着 ini 一起留在程序目录。

#### 5.2 `src/Edit.cpp` — 编辑命令

| 函数 | 行号 | 职责 |
| --- | --- | --- |
| `EditDetectEOLMode` | 429 | 行尾风格检测（含 SIMD 分支） |
| `EditLoadFile` | 970 | 读盘、编码与 EOL 探测、写入 Scintilla |
| `EditSaveFile` | 1145 | 取文本、转码、写盘 |
| `EditSortLines` | 4067 | 行排序（大小写 / 数值 / 反序等） |
| `EditFindNext` | 5313 | 单次查找 |
| `EditFindAll` | 5728 | 全部查找 / 全选匹配 |
| `EditReplaceAll` | 5803 | 全文替换 |
| `EditReplaceAllInSelection` | 5870 | 选区内替换 |
| `ExtractEmbeddedMatepath` | 6759 | 释放内嵌 `matepath.exe` |
| `TryBrowseFile` | 6774 | 「浏览」入口：释放并拉起 matepath，带失败提示 |

#### 5.3 `src/SciCall.h` — Scintilla 直接调用

`InitScintillaHandle`（24）通过 `SCI_GETDIRECTPOINTER` 取指针，`SciCall(m,w,l)`（30）直接调 `Scintilla_DirectFunction`，绕过 `SendMessage`。其余数百个 `SciCall_*` 内联包装把 `LRESULT` 与指针转换收在一处。Scintilla 侧入口在 `scintilla/win32/ScintillaWin.cxx:818`。

#### 5.4 样式与语言定义

- `EDITSTYLE`（`src/EditLexer.h:63`）：单个样式槽（`iStyle/rid/pszName/pszDefault`）。
- `EDITLEXER`（`src/EditLexer.h:77`）：一种语言的定义（资源 ID、扩展名、Tab 宽度、关键字表、样式数组）。
- `src/EditLexers/stl*.cpp` 里每个文件定义一个或多个 `EDITLEXER`，由 `Styles.cpp` 的 `pLexArray` 汇总。

`src/Styles.cpp` 关键函数：

| 函数 | 行号 | 职责 |
| --- | --- | --- |
| `Style_LoadTabSettings` / `Style_SaveTabSettings` | 836 / 847 | 按语言读写缩进设置 |
| `Style_Load` / `Style_LoadAll` | 968 / 1036 | 读取样式方案、加载全部语言与主题 |
| `Style_Save` | 1084 | 保存当前方案 |
| `Style_OnDPIChanged` | 1307 | DPI 变化后重算像素值 |
| `Style_SetLexer` | 1594 | 应用词法器并刷新样式 |
| `Style_SetLexerFromName` | 2993 | 按文件名 / 扩展名匹配 |
| `Style_SetLexerByLangIndex` / `Style_SetLexerFromID` | 3017 / 3215 | 按索引 / 资源 ID 切换 |

主题（跟随系统 / 浅色 / 深色）由 `IDM_VIEW_STYLE_THEME_SYSTEM|LIGHT|DARK`（`src/resource.h:725-727`，值 40477~40479）驱动，菜单位置是「设置 → 主题风格」。

#### 5.5 编码、自动完成

- `EditDetermineEncoding`（`src/EditEncoding.cpp:2384`）：综合 BOM、UTF-8/7 合法性、区域检测与 INI 优先级决定编码；内部默认 `CPI_GLOBAL_DEFAULT = CPI_UTF8`。系统 ANSI 校验通过时 `DetectLegacyEncoding` 只让 CJK 双字节候选（如 UHC 949）覆盖，单字节候选仅在 ANSI 校验失败时采用。
- `EditCompleteWord`（`src/EditAutoC.cpp:1752`）、`EditAutoIndent`（同文件 2196）：词表驱动的补全与按语言规则的缩进。

#### 5.6 深色模式与对话框

`src/DarkMode.cpp`：`DarkMode_DrawUAHMenu`（457）自绘系统菜单，`DarkMode_Init`（1517）探测系统能力，`DarkMode_SetAppDarkMode`（1560）切换，`DarkMode_ResolveStyleTheme`（1618）把「跟随系统」解析成实际明暗，`DarkMode_ApplyToBars`（1656）处理工具栏 / 状态栏，`DarkMode_InitDialog`（1672）在对话框 `WM_INITDIALOG` 时套用主题。

`src/Dialogs.cpp` 是各类对话框过程；`src/Dlapi.cpp` 负责列表控件回调；`src/Helpers.cpp` 提供字符串、INI、路径、DPI 与资源释放工具，本分支新增的三个释放函数见 3.2。

#### 5.7 `matepath/` — 文件浏览器

独立 Win32 程序，编译产物作为 201 内嵌。自身也走同一套本地化机制（`matepath/src/config.h:15` 同样把 `NP2_ENABLE_APP_LOCALIZATION_DLL` 设为 1），中文资源就是内嵌的 203。标签栏是 `TCS_OWNERDRAWFIXED` + `WM_DRAWITEM` 自绘（`matepath/src/DarkMode.cpp:757`、`:1180`、`:1292`），所以深色主题下标签条会跟着变色，而不是停在浅色。

主题跟随主程序的链路：

1. 主程序 `TryBrowseFile()`（`src/Edit.cpp:6774`）在拼命令行时追加 `-T light` 或 `-T dark`，取值来自 `DarkMode_IsActive()`；只在用自带 matepath（`bDefaultExe`）时追加，用户自己配了别的文件浏览器不会收到这个参数。
2. matepath 的 `ParseCommandLineOption()`（`matepath/src/matepath.cpp:2782`）解析 `-T`，写进全局 `iThemeOverride`（初值 `StyleTheme_Max+1` 表示无覆盖）。
3. `LoadSettings()`（`matepath/src/matepath.cpp:2448`）优先用 `iThemeOverride`，否则读 ini 的 `StyleTheme`，缺省 `StyleTheme_AppDefault`（跟随系统，原来是硬编码 Dark）。
4. 保存时若仍处于覆盖状态，写回的是 ini 原值 `iThemeIniValue`，不是本次覆盖值；用户在 matepath 设置里手动改主题会清掉覆盖（`matepath/src/Dialogs.cpp:865` 附近），此后按自己的选择持久化。

所以三件事同时成立：被主程序拉起时明暗一致、matepath 单独启动时跟随系统、用户在 matepath 里的独立选择不会被主程序覆盖掉。

#### 5.8 Markdown 预览

解析交给 `md4c/`（上游 mity/md4c，CommonMark 0.31 兼容，MIT），我们这层封装在 `src/MarkdownPreview.cpp` / `src/MarkdownPreview.h`：`MdPreviewRender()` 把 UTF-8 文本渲染成「纯文本 + 样式 run」两条并行结果（`MdPreviewText/Length`、`MdPreviewRuns/RunCount`），run 只有 `{iStyle, iStart, iLength}` 三列；文本缓冲与 run 数组都动态增长，没有固定条数上限。样式 id 见 `PreviewStyleId`（`PreviewStyle_Body = 1` … `PreviewStyle_TableBorder = 19`，`PreviewStyle_TableGrid = 20`）。

窗口侧在 `src/Notepad4.cpp`：

| 函数 | 行号 | 职责 |
| --- | --- | --- |
| `PreviewEnsureWindow` | 3805 | 建预览的第二个 Scintilla 实例（面板） |
| `PreviewRender` | 3851 | 取当前文档文本 → `MdPreviewRender()` → 灌进面板并编号样式 |
| `PreviewShow` | 3940 | 显示 / 隐藏面板，重排主编辑区 |
| `PreviewSetupStyles` | 3504 | 按当前主题给每个样式 id 设字体与配色，标题挑含 CJK 字形的字体（`PreviewFaceHasCjk`，3477） |
| `PreviewSyncScroll` | 3439 | 按首个可见行同步两侧滚动 |
| `PreviewSyncLineHeight` / `PreviewSyncZoom` | 3403 / 3424 | 面板行高、缩放与编辑器保持一致 |
| `PreviewDrawTableGrid` | 3684 | 在面板上画表格实线（见下） |

表格实线：框线字符降级成 `PreviewStyle_TableGrid`（前景＝背景＝`crBack`，仍占一格宽但看不见），真线由 `PreviewSubclassProc` 的 `WM_PAINT` / `WM_PRINTCLIENT` 调 `PreviewDrawTableGrid()` 用 GDI 画 3px 实线——横线落在行盒中心，竖线铺满行盒高度，颜色取 `PreviewStyle_TableBorder`。三个易漏点：① 首个可见行是**显示行**，折行后与文档行号不同，必须 `SCI_DOCLINEFROMVISIBLE` 换算，否则滚动后上方表格没线；② Scintilla 滚动是位块搬运，`WM_VSCROLL` / `WM_HSCROLL` / `WM_MOUSEWHEEL` / `WM_KEYDOWN` / `WM_MBUTTONDOWN` / `WM_SIZE` 之后要 `RedrawWindow(..., RDW_INVALIDATE | RDW_UPDATENOW | RDW_NOERASE)` 补画新露出的一条；③ 程序化滚动（`PreviewSyncScroll()` 里的 `SCI_SETFIRSTVISIBLELINE`）之后同样要重绘。截图脚本走 `PrintWindow` → `WM_PRINTCLIENT`，两处分支都得画。

命令：`IDM_VIEW_MARKDOWN_PREVIEW`（`src/resource.h`，40542，`Ctrl+Alt+M`，工具栏与「视图」菜单各一份），`MsgCommand`（7075）切 `PreviewShow()`，`MsgInitMenu`（5892）按 `bPreviewVisible` 打勾。`md4c/*.c` 必须按 C 编译（`-x c -std=gnu11`），当 C++ 编会在 `void*` 隐式转换上报错。

#### 5.9 标签的关闭手势、光标记忆与启动时的会话

标签栏在只有一个标签时也显示（`TabUpdateVisibility()` 的 `bShow = s_iTabCount > 0`，此前为 `> 1`，这样单文件窗口也带标签栏、空白区也能双击）。标签栏是自绘的 `SysTabControl32`，鼠标消息在 `TabSubclassProc`（4445 附近）里处理：`WM_LBUTTONUP` 命中 `TabCloseRect()` 就关，`WM_MBUTTONUP`（中键）关掉指针下那个标签，`WM_LBUTTONDBLCLK`（双击标签）同样关；双击落在最后一个标签右侧的空白区（`TCM_HITTEST` 返回 `-1` 且 `pt.x >= 最后一项 right`）时调 `TabNewEmpty()` 新建空白标签，受 `bTabBarDoubleClickNew`（默认 true，ini `[Settings] TabBarDoubleClickNewTab`，菜单 `IDM_VIEW_TABDBLCLK_NEW` 40594）控制。`SysTabControl32` 对最后一个标签右侧空白区的 `WM_NCHITTEST` 返回 `HTTRANSPARENT`，真实鼠标点击会转给父窗口、子类收不到 `WM_LBUTTONDBLCLK`（只有直接 `SendMessage` 的测试能过）；`TabSubclassProc` 把落在自身客户区的 `HTTRANSPARENT` 改回 `HTCLIENT`，真实双击才会进入新建分支。双击分支的两个额外判断——落点在关闭按钮内则忽略（第一次点击已经把标签关了，第二次会落到顶上来的另一个标签），以及距上一次鼠标关闭不足 500 ms（`s_dwTabCloseTick`）也忽略，避免连点误关——只作用于命中标签项的分支。两条关闭路径最后都走 `TabCloseIndex()` → `TabCloseActive()`，因此未保存的内容照常弹保存提示，只剩一个标签时按「文件 → 新建」原地复用。

**标签悬停显示完整路径**：`CreateTabBar()` 为标签栏自建 `TOOLTIPS_CLASS`（`TTF_TRACK | TTF_ABSOLUTE`，不再用 `TCS_TOOLTIPS`），`TabSubclassProc` 的 `WM_MOUSEMOVE` 用 `TCM_HITTEST` 取标签索引后调 `TabTooltipShow()` 在标签项左下方显示完整路径（活动标签取 `szCurFile`，其余取 `s_tab[i].szFile`，空路径显示 `IDS_UNTITLED`）；离开、按下鼠标或标签更新时调 `TabTooltipHide()`。

**工具栏自动折行**：工具栏带 `TBSTYLE_WRAPABLE`，ReBar band 改为 `RBBS_VARIABLEHEIGHT`（不再固定高度）；`ToolbarSyncHeight()` 按折行后的工具栏窗口高度用 `RB_SETBANDINFO` 同步 band 的 `cyChild`，`MsgSize()` 与 `TBN_ENDADJUST` 后调用并更新 `cyReBar` 与编辑区 y 偏移，窗口变窄时图标折成多行、拉宽后恢复单行。

**光标/选区/滚动按标签记忆**：Scintilla 的 caret、selection、`firstVisibleLine`、`xOffset` 都挂在 view 而不是 document 上（`Editor::SetDocPointer` 会 `sel.Clear()`），所以切换文档后必须手动恢复。`EditorTabState` 新增 `iCurrentPos` / `iAnchorPos` / `iFirstVisibleLine` / `iXOffset` 四个字段：`TabSaveViewState()` 用 `SCI_GETCURRENTPOS` / `SCI_GETANCHOR` / `SCI_GETFIRSTVISIBLELINE` / `SCI_GETXOFFSET` 保存，`TabApplyViewState()` 末尾在 `bRememberCaretPos`（默认 true，ini `[Settings] RememberCaretPosition`，菜单 `IDM_VIEW_REMEMBERCARET` 40593）为真时调用 `TabApplyCaretState()`，依次 `SCI_SETSEL`（先 clamp 到 `[0, SCI_GETLENGTH]`）、`SCI_SETFIRSTVISIBLELINE`、`SCI_SETXOFFSET` 恢复；设置关掉后行为回到补丁前（切回标签光标在 0）。

**在新标签页打开新文件**：`[Settings2] OpenInNewTab`（`bOpenInNewTab`，默认 true，菜单 `IDM_VIEW_OPENINNEWTAB` 40592，切换时 `IniSetBoolEx` 立即写 ini）。`LoadFlags()` 里：命令行 `/r`、`/n` 优先；都没有时，`bOpenInNewTab` 为真就把 `flagNoReuseWindow=false`、`flagSingleFileInstance=false`，于是 `ActivatePrevInst()` 走「复用任意已有窗口」分支，用 `WM_COPYDATA` 把文件送进已有窗口（`MainWndProc` 里按 `FileLoad(FileLoadFlag_Default, ...)` 自动开新标签）。无文件参数启动时 `ActivatePrevInst()` 提前返回 false，仍开新窗口（除非显式打开 `ReuseWindow`）；`IDM_FILE_RESTART` / 新窗口命令的重启参数带 `-n`，不会被复用逻辑劫走。`WM_COPYDATA` 收到文件时先 `TabActivateByPath()`（`TabFindByPath()` 按 `PathEquivalent` 比较，活动标签比 `szCurFile`，其余比 `s_tab[i].szFile`），已打开的文件直接切过去不重复开。`bOpenInNewTab` 为假时回到旧的 `bReuseWindow` / `bSingleFileInstance` 组合。另外 `FileLoad()` 的保存提示前加了 `TabWillReuseForLoad()` 判断：只有真正替换当前标签的装载（同路径重载、`DontSave`、空白未命名标签复用、`s_bTabReuseForNew`）才 `FileSave(Ask)`，落到新标签的装载不先提示保存当前文档。

**启动会话（含未保存内容）**：`bRestoreSession`（`src/Notepad4.cpp` 顶部，默认 `true`）走 ini `[Settings] RestoreSession` 与菜单 `IDM_SET_RESTORE_SESSION`（40590）。`[Settings]` 的布尔项由 `LoadSettings()` / `SaveSettings()` 通过 `IniSectionParser` 读写，`[Settings2]` 是 Flags 节（`INI_SECTION_NAME_FLAGS`）。

- 退出：`ExitApplication()` 在 `bRestoreSession` 为真时不再 `TabsSaveAll(true)` 弹保存提示，直接 `DestroyWindow`；`WM_QUERYENDSESSION` 同样直接放行。`WM_DESTROY` 先 `Recover_EndSession()` 再 `Session_Save()`。
- `Session_Save()`（约 12740 行）遍历所有标签（切换标签读取 live 状态，最后切回原活动标签），先清掉旧的 `Session\tab_*.bin`，再写 `Session\session.txt`（UTF-8，`v=2` 头，`active=NNNN` 四位补零后由 `Session_PatchActive()` 回填，末尾 `count=`）。每行一条记录：`tab=<dirty>|<encoding>|<原encoding>|<eol>|<caret>|<anchor>|<首可见行>|<x offset>|<utf8 路径>`（路径可为空 = 未命名文档）。已修改（含仅编码标记变化）且非空的标签把文本经 `Recover_GetTextUtf8()` 写成 UTF-8 的 `tab_<序号>.bin`；未修改且空的未命名标签跳过。`bRestoreSession` 关闭时不写内容缓冲、只按旧格式写干净文件的 `file=<路径>` 行，且不保存未保存内容。
- `Session_Restore()`（约 12960 行）在 `bRestoreSession` 为假、命令行给了文件、当前文档非空或从剪贴板新建时直接返回；用 `Session_EnumOtherWindow()` 枚举同类窗口，已有另一个 Notepad5 窗口时也跳过（第二个窗口不复制会话）。逐行解析：`tab=` 行 8 个整数用 `Session_NextInt()` 解析（不走 `swscanf`），随后 `Session_IsPristineTab()` 保证落在干净的空未命名标签上（否则 `TabNewEmpty()`，失败则 `TabRollbackEmpty()` 回滚）。脏标签把 bin 加 UTF-8 BOM 写成 `restore.tmp` → `FileLoad(Default)` 载入 → 删除临时文件并从 MRU 移除（避免最近文件出现 restore.tmp）→ `Session_ApplyRestoredTab()`：改回原路径 / `SetDlgItemText(IDC_FILENAME)` / `Style_SetLexerFromFile`；若记录的编码与载入的 UTF-8 不同则 `EditSetNewEncoding(当前, 记录, TRUE)` 转回原编码并 `SciCall_SetCodePage`，恢复 `iOriginalEncoding`、EOL、`bDocumentModified=rec.bDirty`、状态栏 / 工具栏 / 标题 / 标签文字，再按记录恢复光标与滚动并 `InstallFileWatching(false)`。`file=` 行（旧格式）直接 `FileLoad()`。restore 期间临时关掉 `bWarnLineEndings`，避免混合换行缓冲弹提示；最后由 `s_rgTabOfRecord[]` 把 `active=` 记录的序号映射回真实标签索引并 `TabSwitchTo`。
- `Recover_RestoreSession()` 是独立的一套崩溃快照（PID 目录 + 仅活动脏标签），与本会话恢复并存；正常退出时 `Recover_EndSession()` 清掉快照，只剩 `Session\`。

#### 5.10 右键「打开链接」何时出现

`EditOpenSelection()`（`src/Edit.cpp`）拆成了 `EditOpenSelectionCore(type, bExecute)`：前半段只做「取选中文本 / `EditGetStringAroundCaret()` 取光标词 → 去引号 → 认协议、`www.`、邮箱、本地路径 → 解析出 link / 行号 / 列号与类型」，后半段的 `switch` 才是执行（`ShellExecute`、`TryBrowseFile`、锚点正则查找）。`bExecute` 为假时只跑到解析为止，`EditOpenSelection()` 传真、`EditCanOpenPathOrLink()` 传假。

`WM_CONTEXTMENU`（`src/Notepad4.cpp:1460` 附近）在 `LoadMenu(IDR_POPUPMENU)` 之后、`TrackPopupMenuEx` 之前调 `EditCanOpenPathOrLink()`，为假就 `DeleteMenu` 掉 `CMD_OPEN_PATH_OR_LINK` 并把紧跟的空分隔符一起删（`GetMenuState(..., 0, MF_BYPOSITION) & MF_SEPARATOR` 逐个清）。菜单是每次右键新 `LoadMenu` 的副本，删掉不会影响下一次，末尾照旧 `DestroyMenu`。

判定口径与点击行为一致：只有 `type != OpenSelectionType_None` 才算「有东西可开」，即链接 / 文件 / 目录 / 邮箱 / `www.`；`#锚点` 在干跑时把 `type` 记成 `OpenSelectionType_Link`（否则会当成「什么都没有」而被藏掉）。

### 6. 配置与界面语言

- 配置文件：`%LOCALAPPDATA%\Notepad5\Notepad5.ini`（便携模式为 exe 同级 `Notepad5.ini`，此时释放的资源与 `AutoSave` / `Recover` / `Session` 也在 exe 目录）。
- 常用节：`[Notepad5]`、`[Settings]`、`[Settings2]`（`INI_SECTION_NAME_FLAGS`，注意不是 `[Flags]`）、`[Window Position]`、`[Styles]`、`[Toolbar Labels]`、`[Suppressed Messages]`（`src/Notepad4.h:165-170`）。
- 界面语言：`[Settings2]` 的 `UILanguage`——没有该键时用编进 exe 的默认值（`NP2_DEFAULT_UILANGUAGE`），`1024` 跟随系统，`1033` 英文，`2052` 简体中文。语言菜单只列实际随包的语种：缺资源 DLL 的项在窗口创建时从菜单里删掉。
- 高级设置默认值：字体质量 `SC_EFF_QUALITY_DEFAULT`、渲染技术 `SC_TECHNOLOGY_DEFAULT`（`src/Notepad4.cpp:6275-6283`），只对没写过这两个键的 ini 生效。
- 帮助链接：「在线 Wiki」统一指向 `CODE_WIKI.md`——那份文档把中文版与英文版放在一起，中文在前，不再按界面语言分流。
- 主题：主程序 `[Styles]` 的 `StyleTheme`（`-1` 跟随系统 / `0` 浅色 / `1` 深色，`src/Styles.cpp:991`）。matepath 的同一键在它自己的 `matepath.ini`，默认跟随系统；被主程序拉起时会额外收到 `-T light|dark`，只作用于这一次运行，不改写它自己的 ini（见 5.7）。

### 7. 构建与发布

#### 7.1 Visual Studio（上游路线，仍在）

打开 `build/VisualStudio/Notepad4.sln`，选 Debug / Release × Win32 / x64，编译即可；产物在 `build/VisualStudio/<Platform>/<Configuration>/`。

#### 7.2 MinGW 构建（本分支发布路线，两种形态 × 三种语言）

```powershell
build\singlefile_build.ps1 x64                              # 单文件版：产物 build\bin\SingleFile_x64\
build\singlefile_build.ps1 win32                            # 单文件版：产物 build\bin\SingleFile_win32\
build\singlefile_build.ps1 x64   -Layout folder              # 目录版（双语）：产物 build\bin\Folder_x64\
build\singlefile_build.ps1 win32 -Layout folder              # 目录版（双语）：产物 build\bin\Folder_win32\
build\singlefile_build.ps1 x64   -Layout folder -UILanguage zh   # 目录版（中文）：build\bin\Folder_x64_zh\
build\singlefile_build.ps1 x64   -Layout folder -UILanguage en   # 目录版（英文）：build\bin\Folder_x64_en\
```

不同形态的差别在三个内嵌 / 默认值开关（`src/config.h`，都用 `#ifndef` 包着，可由命令行 `-D` 覆盖）：

| 开关 | 默认 | 说明 |
| --- | :---: | --- |
| `NP2_ENABLE_EMBED_LOCALE_DLL` | 1 | 把 `Notepad5.dll` / `matepath.dll` 作为 RCDATA（202 / 203）编进 exe，运行时由 `ExtractEmbeddedLocaleDLLs()` 释放到 `%LOCALAPPDATA%\Notepad5\<版本>\locale\zh-Hans\`（便携模式释放到 exe 同级 `locale\zh-Hans\`）；为 0 时改从 exe 旁的 `locale\<语言>\` 读取 |
| `NP2_ENABLE_EMBED_MATEPATH` | 1 | 把 `matepath.exe` 作为 RCDATA（201）编进 exe，`TryBrowseFile()` 按需释放；为 0 时直接用 exe 旁的 `matepath.exe` |
| `NP2_DEFAULT_UILANGUAGE` | 1024 | `LoadFlags()` 里 `UILanguage` 的缺省值：1024 = 跟随系统（`LANG_USER_DEFAULT`），2052 = 简体中文，1033 = 英文。`-UILanguage zh` 传 2052、`en` 传 1033 |

`-Layout folder` 时脚本给编译行追加 `-DNP2_ENABLE_EMBED_LOCALE_DLL=0 -DNP2_ENABLE_EMBED_MATEPATH=0`、链接时不再带内嵌资源，并在输出目录铺好 `locale\zh-Hans\{Notepad5.dll, matepath.dll}` 与 `matepath.exe`；再叠 `-UILanguage zh|en` 时多传一个 `-DNP2_DEFAULT_UILANGUAGE=<2052|1033>`，英文变体不铺 `locale\` 目录（只放 `matepath.exe`）。因为宏在 `config.h` 里用 `#ifndef` 包着，脚本不需要改任何源文件，各变体共用同一份源码。

各形态每个架构的产物：

- 单文件版：`Notepad5.exe`（成品）、`Notepad5.dll`、`matepath.dll`（待内嵌的中文资源）、`matepath.exe`（待内嵌的浏览器）。
- 目录版：`Notepad5.exe`（成品，体积少约 1.1 MB）、`matepath.exe`、`locale\zh-Hans\{Notepad5.dll, matepath.dll}`；英文变体只有 exe 与 `matepath.exe`。

编进 exe 的默认语言只影响「ini 里没有 `UILanguage` 键」时的取值，用户在「设置 → 语言」里的选择仍然优先，并按老规矩写进 ini。

脚本内固定了工具链路径与 `_WIN32_WINNT=0x0600`，x86 需要把 MSYS2 的 `mingw32\bin` 放进 `PATH`，否则编译器静默退出。

#### 7.3 打包

```powershell
build\mingw\pack_release.ps1 -Version v26.30.6496 -Arch all -Layout langs
```

`-Layout` 取 `embedded` / `folder` / `folder-zh` / `folder-en` / `both` / `all` / `langs`，决定打哪几种包。发布用的是 `langs`：每架构三套，单文件版 `Notepad5-<ver>-win64.zip`、中文目录版 `Notepad5-<ver>-win64-zh-folder.zip`、英文目录版 `Notepad5-<ver>-win64-en-folder.zip`（win32 同理），共 6 个 zip（12 个文件）。`all` 与 `both` 都只指单文件版 + 双语目录版（每架构 2 个），因为 `singlefile_build.ps1` 只产出 `Folder_<arch>`，没有 `Folder_<arch>_zh` / `_en` 的编译产物时不能打；双语目录版也不随发布提供（编号后缀的目录名分别是 `_zh`/`_en`，zip 名用 `-zh-folder`/`-en-folder` 前缀）。

单文件版包内 5 个文件：`Notepad5.exe`、`License.txt`、`说明.md`、`README.md`、`SHA256SUMS.txt`；中文目录版 8 个，多出 `matepath.exe` 与 `locale\zh-Hans\` 下的两个 DLL，英文目录版 6 个（无 `locale\` 目录），并在包内说明的标题下插入一段「本包是哪种形态」的提示（中文与英文各一份）。`{VER}` 在模板里替换成不带 `v` 的版本号，用于写运行时释放目录 `%LOCALAPPDATA%\Notepad5\<版本>`（实测是 `26.30.6496`，没有前缀 `v`）。7-Zip 参数含 `-mcu=on`（中文文件名按 UTF-8 存）与 `-x'!Notepad5.ini' -x'!matepath.ini'`（防止测试实例写出的 ini 混入，目录版会递归清理）。归档前把所有条目（含子目录）的时间戳钉成该包 `Notepad5.exe` 自身的编译时间（`Get-PackStamp`，按 zip 的 2 秒粒度取整），并关掉 NTFS 创建 / 访问时间字段（`-mtc=off -mta=off`），因此同样输入两次打包哈希一致，资源管理器里看到的日期也和二进制对得上。

打包脚本还会检查输出目录里的 `Notepad5.exe` 是否比 `src\` / `matepath\src\` / `locale\` 里最新的源文件更旧，旧了就报错并打印重编命令——避免把旧二进制打进新包。

打完包脚本接着在 HEAD 处建一个附注 tag `v<版本>`（正文写打包所用的 commit、布局与架构），并推送到 `origin`（Gitee）与 `github`（GitHub）两个远端的同名 tag，保证包名里的版本号在库里一定有对应标签。同名 tag 已存在时不移动、只提示，避免重打同一版本改写已发布的标签；`-Retag` 强制移动，`-NoTag` 跳过打标签（本地试打时用）。

文档文本放在 `build/mingw/pack_docs/README-zh.md`、`README-en.md`，打包时替换 `{VER}` 生成包内说明。

#### 7.4 CI

仓库里有上游的 `appveyor.yml` 与 `.github/workflows/main.yml`，但本分支的发布不走 CI，也没有自动化构建记录；`.github` 下的流水线未启用。

### 8. 关键数据结构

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

`EditFindReplace` 在 `src/Edit.h:71`，`NP2ENCODING` 在 `src/Edit.h:523`。

### 9. 扩展指南

#### 9.1 加一种语言高亮

1. `scintilla/include/SciLexer.h` 确认词法器 ID，`scintilla/lexers/` 复用或新增 `Lex*.cxx`。
2. `src/EditLexer.h` 分配 `NP2LEX_*` 资源 ID，`src/resource.h` 与 `src/Notepad4.rc` 加语言名字符串。
3. 新建 `src/EditLexers/stlYourLang.cpp`，写 `EDITLEXER` + `EDITSTYLE` 表。
4. 在 `Styles.cpp` 的 `pLexArray` 注册。
5. 加进 `build/VisualStudio/Notepad4.vcxproj` 与 MinGW 的对象列表。
6. 需要本地化就同步 `locale/zh-Hans/Notepad4.rc`，再按 7.2 重编。

#### 9.2 加一个功能开关

在 `src/config.h` 加 `NP2_ENABLE_*`，代码里用 `#if` 包住；若还要走 `build/BuildAll.py` 打包，记得在 `defaultConfig` 与 `update_config_file()` 里同步。

#### 9.3 改界面文案 / 菜单

菜单在 `src/Notepad4.rc`（英文）与 `locale/zh-Hans/Notepad4.rc`（中文）各一份，改一处必须同步另一处，否则切语言后菜单结构会不一致。改完用资源反查验证：`LoadLibraryEx(..., LOAD_LIBRARY_AS_DATAFILE)` + `LoadMenu(100)` + `GetMenuString` 递归 dump。

#### 9.4 自动更新 / 检查更新

- 实现：`src/UpdateChecker.cpp` / `src/UpdateChecker.h`；菜单命令 `IDM_HELP_CHECK_UPDATE` 在 `src/Notepad4.cpp` 的 `MsgCommand` 中打开 `IDD_UPDATE` 对话框。
- 清单源：`kUpdateManifestUrls` 指向 `yuan71058/Notepad5` 仓库根目录 `latest.json` 的 GitHub raw 镜像、GitHub raw 直连、GitHub Release `latest/download/latest.json` 与 Gitee raw 备源；测试时可用环境变量 `NOTEPAD5_UPDATE_MANIFEST_URL` 覆盖。
- 清单格式：`version`、`notes`、`assets[{name, platform, variant, url, sha256, size}]`；`platform` 用 `win-x64` / `win-x86`，`variant` 为 `single` / `folder-zh` / `folder-en`；文件名必须含 `notepad5`。程序按当前构建形态（单文件 / 中文目录 / 英文目录）精确匹配 `variant`（缺省时按旧文件名规则兼容单文件），再按架构/平台最高分选择，SHA-256 必填。
- 流程：清单回退 → 数字版本比较 → 资产选择 → `%TEMP%\Notepad5-update\` 断点下载（GitHub 链接自动展开 `kUpdateMirrors`）→ 强制 SHA-256 校验 → 写 `apply-update.ps1` 等待退出。单文件版备份替换 `Notepad5.exe`；目录版校验 zip 路径与必需文件后解压整包，用 `Notepad5.update-backup.<PID>` 备份并替换 `Notepad5.exe`、`matepath.exe`、语言 DLL，保留 `Notepad5.ini` 和其他用户文件；失败回滚并重启。
- 完整字段说明、发布步骤、测试与排查见 `doc/check-for-updates.md`。

### 10. 排查索引

| 现象 | 先看 |
| --- | --- |
| 打开乱码 | `EditDetermineEncoding`（`src/EditEncoding.cpp:2384`）、`NP2ENCODING` 表、INI 默认编码 |
| 某语言不高亮 | `Style_SetLexerFromName`（`src/Styles.cpp:2993`）、`EDITLEXER.szExtensions`、`pLexArray` |
| 深色主题下控件发白 | `DarkMode_ApplyToBars`（`src/DarkMode.cpp:1656`）、对应控件的 `WM_DRAWITEM` 分支 |
| 中文界面没生效 | 释放目录是否存在 `locale\zh-Hans\Notepad5.dll`；`LoadLocalizedResourceDLL` 的两级查找顺序 |
| 切语言后没变 | `UILanguage` 是否写进 ini；重启前不会换资源 |
| 找不到 ini | `FindIniFile`（`src/Notepad4.cpp:7289`） |
| 预览表格滚动后竖线/横线错位或消失 | `PreviewDrawTableGrid`（`src/Notepad4.cpp:3684`）的首可见行换算（`SCI_DOCLINEFROMVISIBLE`）与滚动后的 `RedrawWindow` |
| 预览内容不刷新 | `PreviewRender`（3851）是否被调用、`MdPreviewRender()` 的返回 |
| 「全部保存」灰着 | `TabsAnyModified()` 的结果（`MsgInitMenu`，5725） |
| 「浏览」打不开 | `TryBrowseFile`（`src/Edit.cpp:6774`）的释放失败提示、版本目录写权限 |
| 检查更新失败 / 下载 404 / 找不到可用包 | `latest.json` 的 `version`、`assets[].platform`（`win-x64` / `win-x86`）、`assets[].variant`（与当前程序形态匹配）、`url`、`sha256`；Release 附件是否已上传；见 `doc/check-for-updates.md` |
| 更新替换失败 / 重启异常 | `%TEMP%\Notepad5-update\apply-update.log`；程序目录写权限、单文件版 `Notepad5.exe.bak` 与目录版 `Notepad5.update-backup.<PID>` 回滚记录 |
| 打包哈希每次都变 | 归档时间戳是否被钉死、`-mtc/-mta` 是否关闭 |

### 11. 文档地图

- `readme.md` / `readme.en.md`：功能、升级、构建入口。
- `doc/release-notes-v26.30.6496.md`：当前版本的发布说明（中英双语），`doc/release-notes-v26.19*` / `v26.20*` 是历史档。
- `doc/check-for-updates.md`：检查更新 / 自动更新配置、清单格式与发布流程。
- 英文版在本文件下半部分（`## English`）。
- `doc/release.md`：上游版本历史与系统要求（上游视角，本分支的发布说明另发）。
- `doc/Readme.txt`：Notepad2 时代的历史说明。
- `build/readme.txt`：手工编译与 sanitizer 参数。
- `build/mingw/pack_docs/`：包内中英文说明源文件。

> 行号以本次核对为准；若代码改动后对不上，按函数名搜索即可。

---

## English

Notepad5 is an enhanced fork of Notepad4: the product name is Notepad5, the release is a single exe carrying both Chinese and English UI, and the matepath file browser is compiled into that exe. Project files and source file names are still upstream's `Notepad4.*`; only the executable name and the product identifiers inside resources say Notepad5.

### 1. Overview

| Item | Value |
| --- | --- |
| Product | Notepad5 (`Notepad5.exe`, window class `Notepad5`) |
| Upstream | zufuliu/notepad4 r6496, BSD-3-Clause |
| Role | Lightweight Windows text / code editor, portable |
| Engine | Embedded Scintilla (editor, lexers, Direct2D / GDI back ends) |
| UI | Raw Win32 + Common Controls, owner-drawn menus, dark mode, per-monitor DPI |
| Language | C++20; Scintilla is C/C++; helper scripts in Python / PowerShell |
| Main project | `build/VisualStudio/Notepad4.vcxproj` (MSVC); `build/singlefile_build.ps1` (MinGW) |
| Release shape | three packages per architecture: *single-file* (one exe, five files) plus the *folder* shape in Chinese and English flavours (eight and six files) — six zips in total |
| Version | `src/VersionRev.h`: MINOR 26 / BUILD 30 / REV 6496 |
| Platforms | Windows Vista to 11, Server 2008 to 2025; Win32 and x64 only in this fork |

Six things differ from upstream: the two release shapes (single-file / folder, the folder one in three language flavours), the in-app UI language switch, Check for Updates / self-update, settings and resources living under `%LOCALAPPDATA%`, help links pointing at this repository, and matepath following the editor's theme.

### 2. Directory map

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

### 3. Release shape: two languages in one exe

This is the part to understand first. English resources are compiled into the exe; Chinese resources are built as resource-only DLLs and embedded, together with `matepath.exe`, as RCDATA into the same exe, then unpacked to the user profile on first run.

#### 3.1 At build time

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

#### 3.2 At run time

- `wWinMain` (`src/Notepad4.cpp:508`) → `FindIniFile()` → `LoadFlags()` → `ExtractEmbeddedLocaleDLLs()` (call site `src/Notepad4.cpp:587`, implementation `src/Helpers.cpp:1752`).
- `ExtractEmbeddedLocaleDLLs()` builds the path from `GetEmbeddedRuntimeDir()` (`src/Helpers.cpp:1680`) — `%LOCALAPPDATA%\Notepad5\<VERSION_FILEVERSION>` — creates `locale\zh-Hans\`, and calls `ExtractEmbeddedResource()` (`src/Helpers.cpp:1712`) for payloads 202 and 203. An existing file is compared byte by byte (memory map plus `memcmp`) and only reused when it matches, otherwise overwritten — the earlier "same size, keep it" rule kept serving a stale DLL after a text-only rebuild. In portable mode (a `Notepad5.ini` next to the exe, detected by `IsPortableMode()`) that folder *is* the program folder: no version subdirectory and nothing under `%LOCALAPPDATA%`.
- `LoadLocalizedResourceDLL()` (`src/Helpers.cpp:1624`, called at `src/Notepad4.cpp:596` and `:644`) first looks for `locale\<lang>\` next to the exe, then falls back to the unpacked copy. If the Chinese DLL is missing it returns `nullptr` and the UI stays on the English resources compiled into the exe.
- matepath is not started with the editor: `TryBrowseFile()` (`src/Edit.cpp:6774`) calls `ExtractEmbeddedMatepath()` (`src/Edit.cpp:6759`) to unpack payload 201 into the version directory and then `ShellExecuteEx`. matepath keeps its own `matepath.ini` in that same directory.

So the only files outside the exe are two Chinese DLLs plus an on-demand `matepath.exe`; deleting them simply makes the next run recreate them.

#### 3.3 The folder layout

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

### 4. Layers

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

#### 4.1 Main flows

- **Startup**: `wWinMain` → `InitApplication` (704) → `InitInstance` (757) → register class, load resource DLL, set up DPI and dark mode.
- **Open**: menu / drag-drop / command line → `FileLoad` (7744) → `EditLoadFile` (`src/Edit.cpp:970`) → encoding and EOL detection → write into Scintilla → `Style_SetLexer`.
- **Editing**: `MainWndProc` (1123) → `MsgCommand` (3624) → `Edit*` → `SciCall_*` → Scintilla → `SCN_*` back into `MsgNotify` (5603) to refresh title and status bar.
- **Save**: `FileSave` (8023) → `EditSaveFile` (`src/Edit.cpp:1145`) → re-encode as needed (BOM included) → write → clear savepoint.
- **Language switch**: `SetUILanguage` (3185) stores `[Settings2] UILanguage` and offers a restart; after the restart `LoadFlags` (7208) reads it and `ValidateUILangauge` (3141) picks the radio item. Menu ids come from `LangIdFromMenu()`; `IsLanguageMenuAvailable()` probes `locale\<lang>\Notepad5.dll`, and `PruneUnavailableLanguages()` deletes the entries with no resources from `MsgCreate` (which is why the English folder build shows only System Language and English).

### 5. Modules

#### 5.1 `src/Notepad4.cpp` — window and lifetime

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

#### 5.2 `src/Edit.cpp`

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

#### 5.3 `src/SciCall.h`

`InitScintillaHandle` (24) resolves the pointer with `SCI_GETDIRECTPOINTER`; `SciCall(m,w,l)` (30) calls `Scintilla_DirectFunction` instead of `SendMessage`. The rest of the header is several hundred inline `SciCall_*` wrappers around `LRESULT` and pointer casts. The Scintilla entry point is `scintilla/win32/ScintillaWin.cxx:818`.

#### 5.4 Styles and language definitions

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

#### 5.5 Encoding and completion

- `EditDetermineEncoding` (`src/EditEncoding.cpp:2384`) combines BOM, UTF-8/7 validity, the system charset detector and INI precedence; internal default is `CPI_GLOBAL_DEFAULT = CPI_UTF8`. When the system ANSI code page accepts the text, `DetectLegacyEncoding` lets only CJK double-byte candidates (e.g. UHC 949) override it; single-byte candidates are used only after ANSI validation fails.
- `EditCompleteWord` (`src/EditAutoC.cpp:1752`) and `EditAutoIndent` (2196) implement word-list completion and language-aware indentation.

#### 5.6 Dark mode, dialogs, helpers

`src/DarkMode.cpp`: `DarkMode_DrawUAHMenu` (457) owner-draws system menus, `DarkMode_Init` (1517) probes OS support, `DarkMode_SetAppDarkMode` (1560) applies it, `DarkMode_ResolveStyleTheme` (1618) resolves "follow system" to light or dark, `DarkMode_ApplyToBars` (1656) handles toolbar and status bar, `DarkMode_InitDialog` (1672) themes dialogs from `WM_INITDIALOG`.

`src/Dialogs.cpp` holds dialog procedures, `src/Dlapi.cpp` the list-control callbacks, and `src/Helpers.cpp` the shared string / INI / path / DPI code plus the three unpacking helpers described in 3.2.

#### 5.7 `matepath/`

A standalone Win32 program, shipped as payload 201. It uses the same localization mechanism (`matepath/src/config.h:15` also sets `NP2_ENABLE_APP_LOCALIZATION_DLL` to 1), with payload 203 as its Chinese resources. Its tab strip is owner-drawn (`TCS_OWNERDRAWFIXED` plus `WM_DRAWITEM`: `matepath/src/DarkMode.cpp:757`, `:1180`, `:1292`), which is why the strip follows the dark theme instead of staying light.

How its theme follows the editor:

1. `TryBrowseFile()` (`src/Edit.cpp:6774`) appends `-T light` or `-T dark` when it builds the command line, using `DarkMode_IsActive()`. Only done for the bundled matepath (`bDefaultExe`); a file browser the user configured themselves never sees the switch.
2. matepath parses `-T` in `ParseCommandLineOption()` (`matepath/src/matepath.cpp:2782`) into the global `iThemeOverride` (initial value `StyleTheme_Max+1` means no override).
3. `LoadSettings()` (`matepath/src/matepath.cpp:2448`) prefers `iThemeOverride`, otherwise reads `StyleTheme` from its ini with `StyleTheme_AppDefault` as the default (follow the system; it used to be hard-coded Dark).
4. When settings are saved while an override is active, the ini value `iThemeIniValue` is written back instead of the override. Picking a theme by hand in matepath's settings dialog clears the override (`matepath/src/Dialogs.cpp:865`), and that choice is what gets persisted.

So three things hold at once: the browser matches the editor when launched from it, follows the system when launched on its own, and never overwrites a theme the user picked inside matepath.

#### 5.8 Markdown preview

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

#### 5.9 Closing tabs with the mouse, caret memory, and the startup session

The strip is shown even with a single tab (`TabUpdateVisibility()` uses `bShow = s_iTabCount > 0` instead of `> 1`), so a single-file window keeps its tab strip and blank area. It is an owner-drawn `SysTabControl32` and its mouse messages are handled in `TabSubclassProc` (around 4445): `WM_LBUTTONUP` inside `TabCloseRect()` closes the tab, `WM_MBUTTONUP` (middle click) closes the tab under the pointer, and `WM_LBUTTONDBLCLK` on a tab item does the same; a double-click on the empty area right of the last tab (`TCM_HITTEST` returns `-1` and `pt.x >=` the last item's right edge) calls `TabNewEmpty()` instead, gated by `bTabBarDoubleClickNew` (default true, ini `[Settings] TabBarDoubleClickNewTab`, menu `IDM_VIEW_TABDBLCLK_NEW` 40594). `SysTabControl32` returns `HTTRANSPARENT` from `WM_NCHITTEST` over the empty area right of the last tab, so real mouse clicks there are routed to the parent and never reach the subclass (`SendMessage` tests bypassed this); `TabSubclassProc` now maps `HTTRANSPARENT` inside its own client rect back to `HTCLIENT`, so a real double-click enters the new-tab branch. The two double-click guards — a hit inside the close button is ignored (the first click already closed that tab, so the second one would land on the tab that slid up), and so is a click within 500 ms of the previous mouse close (`s_dwTabCloseTick`) — apply to the item branch only. Both close paths end in `TabCloseIndex()` → `TabCloseActive()`, so a dirty document still prompts, and the last tab is reused as "File → New" instead of closing the window.

**Full path on tab hover**: `CreateTabBar()` creates its own `TOOLTIPS_CLASS` (`TTF_TRACK | TTF_ABSOLUTE`, replacing `TCS_TOOLTIPS`); `TabSubclassProc`'s `WM_MOUSEMOVE` resolves the tab index with `TCM_HITTEST` and `TabTooltipShow()` shows the full path under the tab's lower-left corner (active tab uses `szCurFile`, others `s_tab[i].szFile`, empty path shows `IDS_UNTITLED`); leaving, pressing a mouse button or updating tabs calls `TabTooltipHide()`.

**Toolbar auto-wrap**: the toolbar carries `TBSTYLE_WRAPABLE` and the ReBar band uses `RBBS_VARIABLEHEIGHT` instead of a fixed height. `ToolbarSyncHeight()` syncs the band's `cyChild` with the wrapped toolbar window height via `RB_SETBANDINFO`; `MsgSize()` and `TBN_ENDADJUST` call it and update `cyReBar` plus the editor's y offset, so icons wrap onto extra rows on narrow windows and return to one row when widened.

**Caret / selection / scroll per tab**: Scintilla keeps caret, selection, `firstVisibleLine` and `xOffset` on the view, not the document (`Editor::SetDocPointer` calls `sel.Clear()`), so they have to be saved and restored manually. `EditorTabState` gained `iCurrentPos`, `iAnchorPos`, `iFirstVisibleLine`, `iXOffset`: `TabSaveViewState()` stores them via `SCI_GETCURRENTPOS` / `SCI_GETANCHOR` / `SCI_GETFIRSTVISIBLELINE` / `SCI_GETXOFFSET`; `TabApplyViewState()` ends with `TabApplyCaretState()` while `bRememberCaretPos` (default true, ini `[Settings] RememberCaretPosition`, menu `IDM_VIEW_REMEMBERCARET` 40593) is on — `SCI_SETSEL` (clamped to `[0, SCI_GETLENGTH]`), then `SCI_SETFIRSTVISIBLELINE`, then `SCI_SETXOFFSET`. With the option off switching tabs behaves as before (caret at 0).

**Open new files in a new tab**: `[Settings2] OpenInNewTab` (`bOpenInNewTab`, default true, menu `IDM_VIEW_OPENINNEWTAB` 40592, written immediately with `IniSetBoolEx`). In `LoadFlags()`: `/r` and `/n` still win; otherwise when `bOpenInNewTab` is on it forces `flagNoReuseWindow=false` and `flagSingleFileInstance=false`, so `ActivatePrevInst()` takes the "reuse any running window" branch and hands the file over via `WM_COPYDATA` (`MainWndProc` calls `FileLoad(FileLoadFlag_Default, ...)`, which opens a new tab). Launching without a file argument returns false early from `ActivatePrevInst()` and still opens a new window (unless `ReuseWindow` is on); the relaunch parameters of Restart / New Window carry `-n`, so they cannot be captured by the reuse path. On receiving a file, `WM_COPYDATA` first tries `TabActivateByPath()` (`TabFindByPath()` compares with `PathEquivalent`, active tab against `szCurFile`, others against `s_tab[i].szFile`): a file already open in a tab is brought to front instead of duplicated. Turning `bOpenInNewTab` off falls back to the old `bReuseWindow` / `bSingleFileInstance` combination. `FileLoad()` additionally asks `TabWillReuseForLoad()` before its `FileSave(Ask)`: only loads that actually replace the current tab (same-path reload, `DontSave`, pristine untitled tab reuse, `s_bTabReuseForNew`) prompt to save it; a load that lands in a new tab leaves the current document untouched and unasked.

**Startup session, unsaved content included**: `bRestoreSession` (near the top of `src/Notepad4.cpp`, default `true`), ini `[Settings] RestoreSession`, menu `IDM_SET_RESTORE_SESSION` (40590). `[Settings]` booleans are read/written by `LoadSettings()` / `SaveSettings()` through `IniSectionParser`; `[Settings2]` is the Flags section (`INI_SECTION_NAME_FLAGS`).

- Exit: with `bRestoreSession` on, `ExitApplication()` no longer calls `TabsSaveAll(true)`; it goes straight to `DestroyWindow` (and `WM_QUERYENDSESSION` returns `TRUE`). `WM_DESTROY` runs `Recover_EndSession()` then `Session_Save()`.
- `Session_Save()` (around line 12740) walks every tab (switching tabs to read live state, then switching back to the original active tab), drops the previous `Session\tab_*.bin` files, and writes `Session\session.txt` (UTF-8, `v=2` header, `active=NNNN` four digits patched by `Session_PatchActive()`, `count=` last). Each record: `tab=<dirty>|<encoding>|<orig encoding>|<eol>|<caret>|<anchor>|<first visible line>|<x offset>|<utf8 path>` (empty path = untitled). A modified non-empty tab (encoding-only change counts as modified) writes its text as UTF-8 `tab_<n>.bin` via `Recover_GetTextUtf8()`; pristine untitled tabs are skipped. When `bRestoreSession` is off no buffers are written and only clean files are listed as old-style `file=<path>` lines, with no unsaved content stored.
- `Session_Restore()` (around line 12960) returns immediately if `bRestoreSession` is off, a file was given on the command line, the document already has content, or it came from the clipboard; `Session_EnumOtherWindow()` also skips when another Notepad5 window exists (a second window does not duplicate the session). Each `tab=` line is parsed with `Session_NextInt()` (not `swscanf`); `Session_IsPristineTab()` guarantees the record lands in a clean untitled tab (`TabNewEmpty()` otherwise, undone by `TabRollbackEmpty()`). A dirty tab is written as `restore.tmp` with a UTF-8 BOM, loaded with `FileLoad(Default)`, the temp file removed and dropped from the MRU (so it never shows in Recent Files), then `Session_ApplyRestoredTab()` sets the original path / `SetDlgItemText(IDC_FILENAME)` / `Style_SetLexerFromFile`, converts the loaded UTF-8 text back with `EditSetNewEncoding(current, stored, TRUE)` + `SciCall_SetCodePage` when the stored encoding differs, restores `iOriginalEncoding`, EOL, `bDocumentModified = rec.bDirty`, status bar / toolbar / title / tab labels, caret and scroll, and calls `InstallFileWatching(false)`. Old-style `file=` lines simply go through `FileLoad()`. `bWarnLineEndings` is disabled while restoring so mixed-EOL buffers do not raise the warning dialog; finally `s_rgTabOfRecord[]` maps the `active=` record index back to the real tab and calls `TabSwitchTo`.
- `Recover_RestoreSession()` in the same place is the separate crash-snapshot prompt; normal exit clears the snapshots with `Recover_EndSession()`, leaving only `Session\`.

#### 5.10 When the context menu offers Open Link

`EditOpenSelection()` (`src/Edit.cpp`) is now `EditOpenSelectionCore(type, bExecute)`: the first half only acquires the target — selection text, or `EditGetStringAroundCaret()` for the word under the caret — strips quotes and decides whether it is a scheme URL, `www.`, an e-mail address or a local path, resolving link / line / column and the kind; the second half is the `switch` that acts on it (`ShellExecute`, `TryBrowseFile`, the anchor regex search). With `bExecute` false it stops after resolution: `EditOpenSelection()` passes true, `EditCanOpenPathOrLink()` passes false.

`WM_CONTEXTMENU` (around `src/Notepad4.cpp:1460`) calls `EditCanOpenPathOrLink()` after `LoadMenu(IDR_POPUPMENU)` and before `TrackPopupMenuEx`; when it is false the handler `DeleteMenu`s `CMD_OPEN_PATH_OR_LINK` and drops any separator left in front of the first item (checking `GetMenuState(..., 0, MF_BYPOSITION) & MF_SEPARATOR` in a loop). The menu is a fresh `LoadMenu` copy per right-click, so the removal never leaks into the next one; `DestroyMenu` still runs at the end.

The rule matches what a click would do: only `type != OpenSelectionType_None` counts as openable — link, file, folder, e-mail, `www.`; an `#anchor` is reported as `OpenSelectionType_Link` during the dry run, otherwise it would be treated as "nothing here" and hidden.

### 6. Settings and UI language

- INI: `%LOCALAPPDATA%\Notepad5\Notepad5.ini`, or `Notepad5.ini` beside the exe in portable mode (the unpacked resources and the `AutoSave` / `Recover` / `Session` folders stay there too).
- Sections: `[Notepad5]`, `[Settings]`, `[Settings2]` (`INI_SECTION_NAME_FLAGS`, not `[Flags]`), `[Window Position]`, `[Styles]`, `[Toolbar Labels]`, `[Suppressed Messages]` (`src/Notepad4.h:165-170`).
- UI language: `[Settings2] UILanguage` — when the key is absent the compiled-in `NP2_DEFAULT_UILANGUAGE` applies; `1024` follows the system, `1033` English, `2052` Simplified Chinese. The menu lists only shipped languages: entries without a resource DLL are deleted while the window is created.
- Advanced defaults: font quality `SC_EFF_QUALITY_DEFAULT`, rendering technology `SC_TECHNOLOGY_DEFAULT` (`src/Notepad4.cpp:6275-6283`); they only apply when the ini has no key for them.
- Help links: the Online Wiki entry is resolved by `GetOnlineWikiLink()` (`src/Dialogs.cpp:161`) inside `OpenHelpLink()` (`src/Dialogs.cpp:174`): it always opens `CODE_WIKI.md`, which carries the Chinese edition first and the English edition below, so the UI language no longer picks a file.
- Theme: the editor stores `StyleTheme` under `[Styles]` (`-1` follow system, `0` light, `1` dark; `src/Styles.cpp:991`). matepath keeps the same key in its own `matepath.ini`, defaulting to follow-system; when the editor launches it, it also passes `-T light|dark`, which applies to that run only and never rewrites matepath's ini (see 5.7).

### 7. Building and releasing

#### 7.1 Visual Studio (upstream route, still works)

Open `build/VisualStudio/Notepad4.sln`, pick Debug or Release for Win32 / x64, build. Output lands in `build/VisualStudio/<Platform>/<Configuration>/`.

#### 7.2 MinGW builds (this fork's release route, two shapes × three languages)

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

#### 7.3 Packaging

```powershell
build\mingw\pack_release.ps1 -Version v26.30.6496 -Arch all -Layout langs
```

`-Layout` takes `embedded`, `folder`, `folder-zh`, `folder-en`, `both`, `all` or `langs`. Shipping uses `langs`: three packages per architecture — single-file `Notepad5-<ver>-win64.zip`, Chinese folder `Notepad5-<ver>-win64-zh-folder.zip`, English folder `Notepad5-<ver>-win64-en-folder.zip` (win32 likewise) — six zips, twelve files. `all` and `both` mean single-file plus the bilingual folder build only (two per architecture), because `singlefile_build.ps1` produces just `Folder_<arch>`; without `Folder_<arch>_zh` / `_en` output there is nothing to pack. The bilingual folder build is not published either (output folders carry the `_zh` / `_en` suffix, zip names the `-zh-folder` / `-en-folder` one).

Five files per single-file package: `Notepad5.exe`, `License.txt`, `说明.md`, `README.md`, `SHA256SUMS.txt`. The Chinese folder package holds eight: it adds `matepath.exe` and the two DLLs under `locale\zh-Hans\`; the English one holds six (no `locale\` folder). Each inserts a "which shape this is" note under the title of both package readmes. `{VER}` is substituted with the version without the `v` prefix, which is how the runtime unpack path `%LOCALAPPDATA%\Notepad5\<version>` reads `26.30.6496`. 7-Zip runs with `-mcu=on` (so the Chinese doc name is stored as UTF-8) and `-x'!Notepad5.ini' -x'!matepath.ini'` (so a test run's ini never ships; the folder layouts sweep them recursively). Every entry, subdirectories included, is stamped with the packaged `Notepad5.exe`'s own build time (`Get-PackStamp`, rounded to zip's 2-second granularity), and 7-Zip's NTFS creation / access fields are disabled (`-mtc=off -mta=off`), so packing the same inputs twice yields the same hash while Explorer shows a date that matches the binary.

The pack script also refuses to run when `Notepad5.exe` in the output folder is older than the newest file under `src\`, `matepath\src\` or `locale\`, printing the rebuild command instead — that guard exists because a stale embedded binary once shipped with a fixed bug missing.

Package docs live in `build/mingw/pack_docs/README-zh.md` and `README-en.md`; `{VER}` is substituted at pack time.

After packing, the script creates an annotated tag `v<version>` at HEAD (its body records the packed commit, layouts and architectures) and pushes it to both `origin` (Gitee) and `github` (GitHub), so a version number in a zip name always has a matching tag in the repositories. An existing tag is never moved automatically — a repack of the same version must not rewrite what was published; `-Retag` forces the move and `-NoTag` skips tagging for a local trial pack.

#### 7.4 CI

The upstream `appveyor.yml` and `.github/workflows/main.yml` are still in the tree, but this fork does not release through CI and has no build runs recorded; the pipelines are effectively unused.

### 8. Key data structures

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

### 9. Extending

#### 9.1 Adding a language

1. Confirm the lexer ID in `scintilla/include/SciLexer.h`; reuse or add a `Lex*.cxx` in `scintilla/lexers/`.
2. Allocate an `NP2LEX_*` ID in `src/EditLexer.h`, add the language name string to `src/resource.h` and `src/Notepad4.rc`.
3. Create `src/EditLexers/stlYourLang.cpp` with the `EDITLEXER` and `EDITSTYLE` tables.
4. Register it in `pLexArray` in `Styles.cpp`.
5. Add it to `build/VisualStudio/Notepad4.vcxproj` and to the MinGW object list.
6. For localization, mirror the strings in `locale/zh-Hans/Notepad4.rc`, then rebuild the single file per 7.2.

#### 9.2 Adding a feature flag

Add `NP2_ENABLE_*` in `src/config.h` and guard the code with `#if`. If the `build/BuildAll.py` route is used too, keep `defaultConfig` and `update_config_file()` in sync.

#### 9.3 Changing UI text or menus

Menus exist twice: `src/Notepad4.rc` (English) and `locale/zh-Hans/Notepad4.rc` (Chinese). Change both or the two languages will diverge structurally. Verify by dumping resources: `LoadLibraryEx(..., LOAD_LIBRARY_AS_DATAFILE)` + `LoadMenu(100)` + `GetMenuString`.

#### 9.4 Auto-update / Check for Updates

- Implementation: `src/UpdateChecker.cpp` / `src/UpdateChecker.h`; menu command `IDM_HELP_CHECK_UPDATE` in `src/Notepad4.cpp` (`MsgCommand`) opens the `IDD_UPDATE` dialog.
- Manifest sources: `kUpdateManifestUrls` points at `latest.json` in the root of `yuan71058/Notepad5` (GitHub raw mirrors, raw GitHub, GitHub Release `latest/download/latest.json`, and a Gitee raw fallback); tests can override with the `NOTEPAD5_UPDATE_MANIFEST_URL` environment variable.
- Manifest schema: `version`, `notes`, `assets[{name, platform, variant, url, sha256, size}]`; `platform` is `win-x64` / `win-x86` and `variant` is `single` / `folder-zh` / `folder-en`; asset names must contain `notepad5`. The updater matches the running build's variant (falling back to the legacy filename heuristic when `variant` is absent) and then picks the highest architecture/platform score; SHA-256 is mandatory.
- Flow: manifest fallback → numeric version compare → asset selection → resumable download under `%TEMP%\Notepad5-update\` (GitHub URLs expanded through `kUpdateMirrors`) → mandatory SHA-256 check → generated `apply-update.ps1` waits for exit. Single-file updates back up and replace `Notepad5.exe`; folder updates validate zip paths and required files, unpack the full package, back up under `Notepad5.update-backup.<PID>` and replace `Notepad5.exe`, `matepath.exe` and locale DLLs while preserving `Notepad5.ini` and other user files, rolling back on failure and restarting.
- Full schema, release steps, debugging and troubleshooting: `doc/check-for-updates.md`.

### 10. Troubleshooting index

| Symptom | Look at |
| --- | --- |
| Mojibake on open | `EditDetermineEncoding` (`src/EditEncoding.cpp:2384`), `NP2ENCODING`, default encoding in the ini |
| A language does not highlight | `Style_SetLexerFromName` (`src/Styles.cpp:2993`), `EDITLEXER.szExtensions`, `pLexArray` |
| Controls stay light in dark mode | `DarkMode_ApplyToBars` (`src/DarkMode.cpp:1656`), the control's `WM_DRAWITEM` branch |
| Chinese UI does not appear | Is `locale\zh-Hans\Notepad5.dll` present in the version directory? Check the two-step lookup in `LoadLocalizedResourceDLL` |
| Language switch has no effect | Was `UILanguage` written to the ini? Resources only reload on restart |
| INI cannot be found | `FindIniFile` (`src/Notepad4.cpp:7289`) |
| Preview table rules drift or vanish after scrolling | First-visible-line conversion (`SCI_DOCLINEFROMVISIBLE`) and the post-scroll `RedrawWindow` around `PreviewDrawTableGrid` (`src/Notepad4.cpp:3684`) |
| Preview does not refresh | Whether `PreviewRender` (3851) runs, and what `MdPreviewRender()` returns |
| *Save All* stays greyed out | The result of `TabsAnyModified()` (`MsgInitMenu`, 5725) |
| Browse does nothing | Failure path of `TryBrowseFile` (`src/Edit.cpp:6774`), write permission on the version directory |
| Check for Updates fails / download 404 / no matching asset | `version`, `assets[].platform` (`win-x64` / `win-x86`), `assets[].variant` (must match the running build shape), `url`, `sha256` in `latest.json`; whether the Release assets were uploaded; see `doc/check-for-updates.md` |
| Update replacement fails / restart looks wrong | `%TEMP%\Notepad5-update\apply-update.log`; program-folder write permission and rollback paths `Notepad5.exe.bak` (single-file) or `Notepad5.update-backup.<PID>` (folder) |
| Package hash changes every run | Pinned entry timestamps and `-mtc/-mta` on the 7-Zip command line |

### 11. Documentation map

- `readme.md` / `readme.en.md`: features, upgrading, build entry points.
- `doc/release-notes-v26.30.6496.md`: release notes for the current version (Chinese and English); `doc/release-notes-v26.19*` / `v26.20*` are historical.
- `doc/check-for-updates.md`: Check for Updates / auto-update configuration, manifest schema and release workflow.
- Chinese version of this document: `CODE_WIKI.md`.
- `doc/release.md`: upstream version history and system requirements (upstream view).
- `doc/Readme.txt`: Notepad2-era historical notes.
- `build/readme.txt`: manual compilation and sanitizer flags.
- `build/mingw/pack_docs/`: source of the package readmes.

> Line numbers were verified against this tree; if they no longer match after edits, search by function name.
