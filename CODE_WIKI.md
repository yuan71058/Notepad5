# Notepad4 Code Wiki

> 本文基于仓库当前工作树（工作目录 `E:\SRC\notepad4-main`）源码、构建脚本、CI 与文档实证整理，面向需要快速理解并修改代码的开发者。文中所有路径均相对仓库根目录，关键实现附带当前源码行号，便于跳转核对。

## 1. 项目概览

| 项目 | 内容 |
| --- | --- |
| 名称 | Notepad4（formerly Notepad2⨯2 / Notepad2++） |
| 定位 | Windows 平台轻量、单文件优先、绿色免安装的文本 / 代码编辑器 |
| 核心引擎 | 内嵌 Scintilla（文本编辑组件、词法分析器、Win32 渲染） |
| UI 技术 | 原生 Win32 API、Common Controls、工具栏 / 状态栏、自绘菜单、Direct2D / GDI 双后端、高 DPI、深色模式 |
| 语言 | C++20 为主，Scintilla 部分 C++/C 混合；构建/本地化辅助脚本为 Python |
| 许可 | BSD-3-Clause（见 `License.txt`） |
| 主程序工程 | `build/VisualStudio/Notepad4.vcxproj` |
| 文件浏览器插件 | `matepath`（作为独立 EXE/插件，通过命令行/菜单调用） |
| 外部文档 | `wiki/` 为 `https://github.com/zufuliu/notepad4.wiki.git` 子模块，按需初始化后查看 |

项目在原始 Notepad2 4.2.25 基础上大幅增强：更多语言语法高亮与补全、深色模式、Direct2D DirectWrite、高 DPI、RTL / 双向文本、Base64 / 数值转换、文件比较、文件监控、自动保存、表达式评估、行操作批处理等。`readme.md` 是功能总览，`doc/Readme.txt` 为历史 Notepad2 说明，`doc/release.md` 跟踪版本与安装方式。

支持矩阵：Windows Vista ~ 11、Server 2008 ~ 2025；架构 Win32 / x64 / ARM64，并额外提供 AVX2 / AVX512 优化构建。自 `v25.07r5738` 起不再支持 Windows XP / 2003 / WinRT ARM32（见 `doc/release.md`）。

## 2. 顶层目录与职责

| 路径 | 职责 |
| --- | --- |
| `src/` | 应用核心：主窗口、编辑器封装、词法样式、编码、补全、对话框、辅助库 |
| `src/EditLexers/` | 每种语言一个 `stl*.cpp`：定义 `EDITLEXER` 表（关键字、样式、扩展名、自动完成词表） |
| `scintilla/` | 上游 Scintilla 子集：`include/` API 头、`lexers/` 各语言词法器、`lexlib/` 词法基础库、`src/` 编辑内核、`win32/` 平台窗口实现、`call/` 调用约定 |
| `matepath/` | 附带的文件浏览器插件（独立 Win32 工程，含 src、res、doc） |
| `locale/` | 各语言资源 DLL：`de/ fr/ it/ ja/ ko/ pl/ pt-BR/ ru/ sl/ zh-Hans/ zh-Hant`，含 `.rc` 与 `.vcxproj` |
| `build/` | Visual Studio / CodeLite / MinGW 工程、批处理、`BuildAll.py`、`Toolset.py`、`make_zip.bat` 等发布脚本 |
| `build/VisualStudio/` | 主工程 `Notepad4.vcxproj`、解决方案、批量构建 `build.bat` |
| `res/` | 主程序图标、光标、位图、manifest 等资源 |
| `doc/` | 历史说明、发布说明、默认 INI / 暗色主题配置 |
| `tools/` | 图标/资源生成与语言样例辅助脚本（`AccessKey.py`、`Bitmap.py`、`GenerateTable.py` 等） |
| `wiki/` | GitHub Wiki 子模块（需 `git submodule update --init`） |
| `.github/workflows/main.yml` | GitHub Actions 多工具链 / 多架构 CI 与制品上传 |

## 3. 整体架构与分层

```mermaid
flowchart TB
    subgraph Win32Shell[Win32 Shell / 主程序]
        A[Notepad4.cpp<br/>主窗口 / 消息循环 / 菜单 / 文件 IO 调度]
        B[Dialogs.cpp<br/>通用对话框]
        C[DarkMode.cpp<br/>深色模式 / 主题绘制]
        D[Dlapi.cpp<br/>对话框与列表辅助]
        E[Helpers.cpp / Helpers.h<br/>字符串 / INI / DPI / 本地化]
    end

    subgraph AppLogic[应用逻辑层]
        F[Edit.cpp / Edit.h<br/>编辑命令 / 查找替换 / 排序 / 文本变换]
        G[EditEncoding.cpp<br/>编码识别 / 转换 / UTF 系列校验]
        H[EditAutoC.cpp<br/>自动完成 / 缩进 / CallTip]
        I[Styles.cpp / Styles.h<br/>样式方案 / 语言切换 / 工具栏]
        J[SciCall.h<br/>Scintilla 直接调用封装]
    end

    subgraph LangDef[Language Definitions]
        K[EditLexer.h<br/>EDITLEXER / EDITSTYLE]
        L[src/EditLexers/stl*.cpp<br/>各语言定义表]
    end

    subgraph Scintilla[Scintilla Engine]
        M[ScintillaWin.cxx<br/>Win32 窗口 / 通知 / DirectFunction]
        N[Editor / Document / EditView / CellBuffer<br/>编辑内核]
        O[Lexers + lexlib<br/>词法分析]
        P[SurfaceD2D / SurfaceGDI<br/>绘制后端]
    end

    subgraph Resources[资源与扩展]
        Q[res/ 图标位图]
        R[locale/* 语言 DLL]
        S[doc/*.ini 默认配置]
        T[matepath 文件浏览器]
    end

    A --> B
    A --> C
    A --> D
    A --> E
    A --> F
    A --> G
    A --> H
    A --> I
    F --> J
    G --> J
    H --> J
    I --> J
    I --> K
    K --> L
    J --> M
    M --> N
    M --> O
    M --> P
    A -.->|WM_COMMAND/WM_NOTIFY/SCI 消息| M
    M -.->|SCN_* 通知| A
    I --> Q
    A --> R
    A --> S
    A -.->|启动/菜单调用| T
```

### 3.1 关键数据流

- **启动**：`wWinMain`（`src/Notepad4.cpp:507`）→ `InitApplication` → `InitInstance` → 高 DPI / 深色模式初始化 → 创建 Scintilla 子窗口 → `LoadSettings` → 解析命令行 / 加载文件。
- **文件打开**：菜单/拖放/命令行 → `FileLoad` → `EditLoadFile`（读取字节 + 编码识别 + EOL 检测）→ `SciCall` 写入 Scintilla → `Style_SetLexer` 依据扩展名 / 内容选择词法器 → 更新状态栏 / MRU。
- **编辑命令**：`WM_COMMAND` → `MainWndProc` → 对应命令处理（多数落入 `Edit.cpp` 的 `Edit*` 函数）→ `SciCall_*` → Scintilla 修改文档 → `SCN_*` 通知回主窗口更新 UI。
- **查找替换**：`EditFindReplace` 结构收集模式与标志 → `EditFindNext/EditFindAll/EditReplaceAll` → `SciCall(SCI_FINDTEXTFULL/SEARCHINTARGET/REPLACETARGET...)`。
- **保存**：`FileSave` → `EditSaveFile` → 编码回写（必要时 BOM / 转码）→ 写文件 → 清除 savepoint。
- **样式 / 语言切换**：扩展名或用户选择 → `Style_SetLexer*` → 查找 `pLexArray` 中的 `EDITLEXER` → 应用 `EDITSTYLE` 到 Scintilla 样式槽 → 更新菜单、状态栏、自动完成词表。

## 4. 核心模块说明

### 4.1 `src/Notepad4.cpp` — 主窗口与应用生命周期

这是整个应用的入口和调度中心（约 8200 行）。主要全局状态：

- `hwndEdit` / `hwndMain`：Scintilla 编辑控件与主窗口句柄。
- `szIniFile` / `szCurFile`：配置文件路径与当前文件路径。
- `fvCurFile`：当前文件视图 / 状态信息。
- `mruFile` / `mruFind` / `mruReplace`：最近文件、查找、替换列表（`MRUList`）。
- `tbbMainWnd[]`：工具栏按钮定义（`src/Notepad4.cpp:75`）。
- `g_uCurrentDPI` / `g_uSystemDPI` / `uiLanguage`（`src/Notepad4.cpp:327`）。

关键函数：

| 函数 | 行号 | 职责 |
| --- | --- | --- |
| `int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR,int)` | 507 | 应用入口：初始化通用控件、创建窗口、进入消息循环 |
| `BOOL InitApplication(HINSTANCE)` | 698 | 注册主窗口类、初始化全局资源 |
| `void InitInstance(HINSTANCE,int)` | 751 | 创建主窗口、加载本地化 DLL、准备 DPI/深色模式、创建编辑控件 |
| `LRESULT CALLBACK MainWndProc(HWND,UINT,WPARAM,LPARAM)` | 1111 | 主消息过程：分发 `WM_COMMAND`、`WM_NOTIFY`、`WM_DPICHANGED`、`WM_SETTINGCHANGE`、自定义 `APPM_*` 等 |
| `LRESULT MsgCreate(...)` | 1863 | `WM_CREATE`：创建工具栏、状态栏、邮件栏、Scintilla 子窗口、菜单 |
| `void MsgSize(...)` | 2132 | 布局子窗口、重排工具栏与状态栏 |
| `void MsgInitMenu(...)` | 2356 | 菜单弹出前动态更新（勾选状态、语言列表、MRU） |
| `LRESULT MsgNotify(...)` | 4660 | 处理 `WM_NOTIFY`，包括 Scintilla `SCN_*` 通知与通用控件通知 |
| `void LoadSettings()` | 5128 | 从 `Notepad4.ini` 读取所有设置（窗口位置、样式、缩进、编码等） |
| `void SaveSettingsNow(bool,bool)` / `void SaveSettings(bool)` | 5411 / 5450 | 写回设置（区分立即保存与延迟保存） |
| `void ParseCommandLine()` | 6150 | 解析命令行文件、编码、语言、行号、只读等参数 |
| `void FindIniFile()` | 6338 | 定位 INI（程序目录 / 用户目录策略） |
| `bool FileLoad(FileLoadFlag,LPCWSTR)` | 6792 | 打开文件的顶层流程 |
| `bool FileSave(FileSaveFlag)` | 7063 | 保存文件的顶层流程 |
| `void EditCreate(HWND)` | 1725 | 创建 Scintilla 子窗口并初始化直接调用接口 |

主窗口通过 `SciCall.h` 与 Scintilla 通信，通过 `WM_COMMAND`/`WM_NOTIFY` 驱动 UI；Scintilla 通知在 `MsgNotify` 中更新状态栏、标题、修改标记等。

### 4.2 `src/Edit.h` / `src/Edit.cpp` — 编辑命令与文本处理 API

这是主窗口与 Scintilla 之间的“语义层”：把菜单命令翻译成一组 Scintilla 调用，并封装常用文本算法。

`src/Edit.h` 中重要类型：

- `EditFindReplace`（`src/Edit.h:71`）：查找/替换参数结构，含 `Prepare(UINT mask)` 规范化标志。
- `EditMarkAll`（`src/Edit.h:310`）：增量“标记全部”状态机（`Reset/Start/Continue/Stop/MarkAll`）。
- `EditAutoCompletionConfig`（`src/Edit.h:411`）：自动完成配置。
- `NP2ENCODING`（`src/Edit.h:523`）：编码描述（CP / BOM / 名称）。
- `EditTabSettings`（`src/Edit.h:665`）与 `EditFileVars`（`src/Edit.h:679`）：缩进与文件变量（Init/Apply/GetEncoding）。
- `IndicatorNumber_*` / `MarginNumber_*`（`src/Edit.h:286`）：Scintilla 指示器和页边距编号常量。

关键实现（均在 `src/Edit.cpp`）：

| 函数 | 行号 | 职责 |
| --- | --- | --- |
| `EditDetectEOLMode(LPCSTR,DWORD,EditFileIOStatus&)` | 429 | 检测 CRLF / LF / CR 行尾风格（含 SIMD 优化分支） |
| `EditLoadFile(LPWSTR,EditFileIOStatus&)` | 968 | 读文件字节、检测编码与 EOL、写入 Scintilla |
| `EditSaveFile(LPCWSTR,int,EditFileIOStatus&)` | 1143 | 从 Scintilla 取文本、按编码转换并写盘 |
| `EditSortLines(EditSortFlag)` | 4065 | 行排序（支持大小写、数值、反转等） |
| `EditFindNext(EditFindReplace&,bool)` | 5311 | 下一次匹配 |
| `EditFindAll(EditFindReplace&,bool)` | 5726 | 查找全部 / 选择全部 |
| `EditReplaceAll(EditFindReplace&)` | 5801 | 全文档替换 |
| `EditReplaceAllInSelection(...)` | 5868 | 选区内替换 |

其他封装：Base64 编解码、进制转换、缩进与空格互转、上下移动行、行注释切换、括号/引号包裹、折叠控制等。

### 4.3 `src/SciCall.h` — Scintilla 直接调用桥

Scintilla 提供两种通知方式：窗口消息 `SendMessage(hwndEdit, SCI_*, ...)` 和高性能直接指针 `Scintilla_DirectFunction`。本项目采用后者为主。

- `InitScintillaHandle(HWND)`（`src/SciCall.h:24`）：通过 `SCI_GETDIRECTPOINTER` 取得 `g_hScintilla`。
- `#define SciCall(m,w,l) Scintilla_DirectFunction(g_hScintilla,(m),(w),(l))`（`src/SciCall.h:30`）。
- 数百个内联 `SciCall_*` 包装器，例如 `SciCall_GetText/ReplaceSel/FindTextFull/SearchInTarget/ReplaceTargetRE/SetCodePage/SetTechnology/SetBidirectional` 等，屏蔽 `LRESULT` 与指针转换细节。

Scintilla 侧实现位于 `scintilla/win32/ScintillaWin.cxx:4660`（`Scintilla_DirectFunction`），类注册与资源释放位于同文件 `Scintilla_RegisterClasses` / `Scintilla_ReleaseResources`（`4712/4718`）。

### 4.4 `src/Styles.h` / `src/Styles.cpp` / `src/EditLexer.h` — 语法与样式系统

采用两层模型：

1. **语言定义层（静态表）**：`EDITLEXER`（`src/EditLexer.h:77`）描述一种语言：资源 ID（`rid`，如 `NP2LEX_CPP=63001`）、属性 `lexerAttr`、默认 Tab 宽度、关键字属性 `keywordAttr`、扩展名 `szExtensions`、样式缓冲 `szStyleBuf`、关键字表 `pszKeyWords` 和样式数组 `Styles`。`EDITSTYLE`（`src/EditLexer.h:63`）描述单个样式槽：`iStyle/rid/pszName/pszDefault`。
2. **语言实例层（stl*.cpp）**：`src/EditLexers/stlCPP.cpp`、`stlPython.cpp` 等每个文件定义一个或多个 `EDITLEXER` 静态对象，集中放在 `pLexArray`，由 `LINK_LEXER` 之类宏在 `Styles.cpp` 链接。

`Styles.cpp` 关键函数：

| 函数 | 行号 | 职责 |
| --- | --- | --- |
| `Style_LoadTabSettings` / `Style_SaveTabSettings` | 660 / 671 | 按语言读写缩进设置 |
| `Style_Load()` | 792 | 从 INI 加载样式方案 |
| `Style_LoadAll(StyleLoadFlag)` | 859 | 加载所有语言样式与主题 |
| `Style_Save()` | 907 | 保存当前样式方案 |
| `Style_SetLexer(PEDITLEXER,BOOL)` | 1417 | 应用某个词法器到 Scintilla 并刷新样式 |
| `Style_SetLexerFromName(...)` | 2816 | 按文件名/扩展名匹配语言 |
| `Style_SetLexerByLangIndex(int)` | 2840 | 按语言索引切换 |
| `Style_SetLexerFromID(int)` | 3038 | 按资源 ID 切换 |
| `Style_OnDPIChanged(...)` | 1130 | DPI / 缩放后重新计算样式像素值 |

INI 中的 `[Styles]`、`[Settings2]`、`[File Extensions]` 等节由 `Notepad4.h` 中的宏定义（见压缩记录中的 `Notepad4.h` 摘要）。

### 4.5 `src/EditEncoding.cpp` — 编码识别与转换

`src/EditEncoding.cpp` 提供 `NCP_*`（代码页来源）与 `CPI_*`（代码页 ID）常量实现，核心函数：

- `int EditDetermineEncoding(LPCWSTR pszFile, char *lpData, DWORD cbData, int *encodingFlag)`（`src/EditEncoding.cpp:2332`）：综合 BOM、UTF-8/UTF-7 合法性、区域设置、INI 优先级判断文件编码。
- `RecodeAsUTF8`：把任意代码页文本转换为 UTF-8 供 Scintilla 显示。
- `IsUTF8/IsUTF7/IsUTF8Signature/Encoding_Match`：编码探测辅助。
- 使用 `CPI_GLOBAL_DEFAULT = CPI_UTF8` 作为默认内部编码。

文件保存时按用户选择或原文件编码回写，必要时写 BOM。

### 4.6 `src/EditAutoC.cpp` — 自动完成与智能缩进

- `void EditCompleteWord(int iCondition, bool autoInsert)`（`src/EditAutoC.cpp:1752`）：根据当前词、语言词表与缓存生成候选列表。
- `void EditAutoIndent()`（`src/EditAutoC.cpp:2196`）：按语言括号/缩进规则插入换行与缩进。
- `EditAutoCompletionConfig`（`src/Edit.h:411`）控制触发字符、阈值、忽略大小写等。
- 支持 CallTip（`CallTipInfo` / `EditShowCallTip`）与 LaTeX 风格 emoji 输入（受 `NP2_ENABLE_LATEX_LIKE_EMOJI_INPUT` 控制）。

### 4.7 `src/DarkMode.cpp` / `src/Dialogs.cpp` / `src/Dlapi.cpp` / `src/Helpers.cpp`

- **DarkMode.cpp**：通过非公开 `uxtheme.dll` 序数（133、137 等）探测 Win10/11 深色模式支持；维护 `g_DarkModeStatus`；`DarkMode_Init`（`1517`）、`DarkMode_SetAppDarkMode`（`1560`）、`DarkMode_ApplyToBars`（`1656`）、`DarkMode_InitDialog`（`1672`）、`DarkMode_DrawUAHMenu`（`457`）负责系统菜单/控件自绘与主题同步。
- **Dialogs.cpp**：通用对话框过程（打开文件、另存为、编码选择、 Tab 设置、系统整合、信息框等），几乎每个对话框在 `WM_INITDIALOG` 调用 `DarkMode_InitDialog`。
- **Dlapi.cpp**：对话框列表控件辅助（`LVN_GETDISPINFO`/`LVN_DELETEITEM` 回调支持），供文件列表/MRU 使用。
- **Helpers.cpp/.h**：全项目共享的字符串、数值、INI 解析、路径、DPI、本地化 DLL 加载工具；包含 SIMD 优化的字符串扫描（AVX2/AVX512 条件编译）。

### 4.8 `scintilla/` — 编辑引擎

- `scintilla/src/`：文档模型（`Document.cxx`、`CellBuffer.cxx`）、编辑器（`Editor.cxx`、`EditView.cxx`)、自动完成/ CallTip、撤销历史、RESearch（正则）、CaseConvert 等。
- `scintilla/lexers/`：每种语言 `Lex*.cxx`，由 `lexlib/Accessor/LexerBase/LexerModule/StyleContext/WordList` 支撑。
- `scintilla/win32/`：Win32 窗口封装 `ScintillaWin.cxx`、平台工具 `PlatWin.cxx`、绘制后端 `SurfaceD2D.cxx`（Direct2D）/ `SurfaceGDI.cxx`。
- `scintilla/include/`：Scintilla API 头（`Scintilla.h`、`SciLexer.h`、`ScintillaCall.h` 等）与 boost regex 头。

主工程把 Scintilla 源文件直接编译进 exe（非独立 DLL），见 `build/VisualStudio/Notepad4.vcxproj` 的 `ClCompile Include` 列表。

## 5. 关键数据结构与类型关系

```mermaid
classDiagram
    class NP2PARAMS {
        +flagFileSpecified
        +flagReadOnlyMode
        +flagLexerSpecified
        +iInitialLexer
        +iInitialLine
        +iInitialColumn
        +iSrcEncoding
    }
    class EDITLEXER {
        +int iLexer
        +int rid
        +DWORD lexerAttr
        +int defaultTabWidth
        +DWORD keywordAttr
        +int keywordCount
        +LPCWSTR szExtensions
        +LPCWSTR szStyleBuf
        +LPCWSTR pszKeyWords
        +EDITSTYLE Styles[]
        +GetStyleValue()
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
    class EditFileIOStatus {
        +encoding
        +eolMode
        +bDetectedUTF8
        +flags
    }
    class NP2ENCODING {
        +UINT cp
        +int ncp
        +LPCWSTR name
    }
    class StyleDefinition {
        +int rid
        +int style
        +LPCWSTR value
    }

    MainWndProc --> NP2PARAMS : WM_COPYDATA
    MainWndProc --> EditFileIOStatus
    FileLoad --> EditFileIOStatus
    EditLoadFile --> NP2ENCODING
    EditFindNext --> EditFindReplace
    Style_SetLexer --> EDITLEXER
    EDITLEXER "1" *-- "n" EDITSTYLE
    Style_Load --> StyleDefinition
```

## 6. 依赖关系与编译边界

- **主程序依赖**：Win32 SDK（user32/gdi32/comctl32/ole32/shlwapi/uxtheme/dwmapi 等）、Scintilla 源码、C++ 标准库、C++20 编译器。
- **词法引擎**：Scintilla `lexers/` + `lexlib/` 直接编译；`boost regex` 用于 `RESearch`（`BOOST_REGEX_STANDALONE`、`NO_CXX11_REGEX`）。
- **本地化**：`NP2_ENABLE_APP_LOCALIZATION_DLL=1` 时运行时加载 `locale/<lang>/Notepad5.dll`（由 `Locale.py`/`.vcxproj` 生成）；`NP2_ENABLE_LOCALIZE_LEXER_NAME/STYLE_NAME` 控制词法器名/样式名本地化。本分支 `src/config.h` 把它设为 1：英文资源编进 exe，中文资源做成 `Notepad5.dll` 内嵌并在启动时释放到 `%LOCALAPPDATA%\Notepad5\<版本>\locale\zh-Hans\`（见 7.7）。
- **功能开关**（`src/config.h`）：`NP2_ENABLE_CUSTOMIZE_TOOLBAR_LABELS`、`NP2_ENABLE_HIDPI_IMAGE_RESOURCE`、`NP2_ENABLE_DOT_LOG_FEATURE`、`NP2_ENABLE_APP_LOCALIZATION_DLL`、`NP2_ENABLE_EMBED_MATEPATH`、`NP2_ENABLE_EMBED_LOCALE_DLL`、`NP2_ENABLE_TEST_LOCALIZATION_LAYOUT`、`NP2_ENABLE_LOCALIZE_LEXER_NAME`、`NP2_ENABLE_LOCALIZE_STYLE_NAME`；上游的 `build/BuildAll.py` 在打包前重写该文件（本分支不走这条流水线）。
- **SIMD / 平台宏**：`NP2_USE_SSE2/AVX2/AVX512`、`_WIN32_WINNT`（0x0600~0x0A00）、`UNICODE`、`NOMINMAX`、`WIN32_LEAN_AND_MEAN`、`STRICT_TYPED_ITEMIDS`、`_CRT_SECURE_NO_WARNINGS`。
- **插件边界**：`matepath` 独立构建、通过菜单/命令行与主程序交互；不是链接进主 exe 的库。本分支在 `NP2_ENABLE_EMBED_MATEPATH=1` 时把 `matepath.exe` 作为 RCDATA（`IDR_MATEPATH_EXE`=201）编进主 exe，`Edit.cpp` 的 `TryBrowseFile()` 首次使用时释放到 `%LOCALAPPDATA%\Notepad5\<版本>\` 再 `ShellExecuteEx`。
- **仓库内依赖图**：

```mermaid
flowchart LR
    Notepad4.cpp --> Edit.cpp
    Notepad4.cpp --> Styles.cpp
    Notepad4.cpp --> Dialogs.cpp
    Notepad4.cpp --> DarkMode.cpp
    Notepad4.cpp --> Helpers.cpp
    Edit.cpp --> SciCall.h
    EditEncoding.cpp --> SciCall.h
    EditAutoC.cpp --> SciCall.h
    Styles.cpp --> SciCall.h
    Styles.cpp --> EditLexer.h
    EditLexer.h --> StlFiles[src/EditLexers/stl*.cpp]
    SciCall.h --> ScintillaWin.cxx
    ScintillaWin.cxx --> Core[Editor / Document / EditView]
    ScintillaWin.cxx --> Lexers[Lexers / lexlib]
    Notepad4.cpp -.WM_COMMAND.-> Edit.cpp
    Notepad4.cpp -.WM_COPYDATA/命令行.-> matepath
    locale DLL -.运行时加载.-> Notepad4.cpp
```

> 说明：上图为概念依赖；严格的函数级调用关系可由 IDE / clangd 进一步生成。文中给出的行号取自当前工作树，后续修改可能漂移。

## 7. 运行、构建与调试

### 7.1 运行环境

- 直接运行发布包中的 exe（本分支产品名为 `Notepad5.exe`，工程文件名仍是上游的 `Notepad4.*`；绿色软件，配置默认在 EXE 同目录 `Notepad5.ini`，也可由 `FindIniFile` 决定位置）。
- 系统要求：见第 1 节；XP/2003 已不再支持。
- 本地化 DLL 与 `matepath.exe` 为可选组件；本分支把它们都编进 exe、运行时释放到 `%LOCALAPPDATA%\Notepad5\<版本>\`（见 7.7）。配置默认也在这个目录（`Notepad5.ini`），exe 同级存在 `Notepad5.ini` 时按便携模式走。

### 7.2 使用 Visual Studio 构建（推荐）

1. 打开 `build/VisualStudio/Notepad4.sln`（或工程 `Notepad4.vcxproj`）。
2. 选择配置：Debug/Release × Win32/x64/ARM64/AVX2/AVX512。
3. 编译：MSBuild 或 `Ctrl+Shift+B`。工程已包含所有 Scintilla 源文件和 `src/EditLexers/stl*.cpp`。
4. 输出：默认在 `build/VisualStudio/<Platform>/<Configuration>/Notepad4.exe`。

批量构建脚本：

```bat
cd build\VisualStudio
build.bat Build x64 Release 1
```

CI（`build/VisualStudio/build.bat ... 1`）中的 `1` 表示执行后续本地化资源构建（`locale/build.bat`）。

### 7.3 使用 Python 打包发布

`build/BuildAll.py` 负责：

- `activeLocaleList` 中 12 种语言的资源构建；
- `update_config_file()` 重写 `src/config.h` 与 `matepath/src/config.h`；
- `get_app_version()` 读 `src/VersionRev.h` 生成版本号；
- 备份/还原资源、拷贝 `License.txt`、`doc/Notepad4.ini`、`doc/Notepad4 DarkTheme.ini`、`matepath/doc/matepath.ini` 到临时目录；
- 按架构（Win32/x64/ARM64/AVX2/AVX512）调用工程构建并 `make_zip.bat` 生成发布压缩包。

手工编译示例见 `build/readme.txt`：使用 `cl /std:c++20 /O2 /GS- /GR- /Gv` 等参数；ASan/UBSan 可配合 Clang/LLVM MSVC 或 `llvm-mingw` 配置。

### 7.4 MinGW / LLVM 构建

- `build/mingw/` 提供 Makefile / 工程文件，支持 GCC 与 Clang，CRT 为 UCRT；CI 中包含 `llvm-mingw` 与 `mingw` 工具链作业。
- 交叉编译变量与工具链检测见 `build/Toolset.py`、`build/install_llvm.bat`、`build/install_mingw.bat`。

### 7.5 CI 流程（`.github/workflows/main.yml`）

1. 检出源码；
2. 用 `sed` 把 `src/VersionRev.h` 和 `matepath/src/VersionRev.h` 的 revision 写成 8 位 commit hash；
3. 按矩阵调用 `build\VisualStudio\build.bat Build <plat> <cfg> 1`；
4. 调用 `locale\build.bat` 构建本地化 DLL；
5. `build\make_zip.bat` 生成压缩包；
6. `actions/upload-artifact` 上传各架构产物。

### 7.6 本地化构建

- `locale/*.vcxproj` 编译各语言 `.rc` 为资源 DLL；`locale/Locale.py` 生成 / 同步项目文件。
- `locale/build.bat` / `build.bat all` 构建全部语言；`build/mingw/build_locale.bat Release x64|Win32` 是 MinGW 下的等价方案。
- 运行时由 `Helpers.cpp` 的 `LoadLocalizedResourceDLL()` 按 `uiLanguage` 从 exe 同级 `locale\<语言>\` 加载对应 DLL；本分支在原路径加载失败时再试 `%LOCALAPPDATA%\Notepad5\<版本>\locale\<语言>\`（`NP2_ENABLE_EMBED_LOCALE_DLL` 释放出来的那份）。

### 7.7 本分支的单文件发布（MinGW）

上游那套 VS + `BuildAll.py` + `make_zip.bat` 在本分支不用，发布走两个脚本：

```powershell
# 每个架构产出一个中英文合一的 Notepad5.exe 到 build\bin\SingleFile_<arch>
build\singlefile_build.ps1 x64
build\singlefile_build.ps1 win32

# 两个 zip（win64 / win32）到 build\release
build\mingw\pack_release.ps1 -Version v26.16.6392 -Arch all
```

- 语言资源：英文用 `src\Notepad4.rc` 直接编进 exe；中文把 `locale\zh-Hans\Notepad4.rc`、`locale\zh-Hans\matepath.rc` 用 windres 编成 `.res`，再 `g++ -shared -nostdlib` 链接成资源-only 的 `Notepad5.dll` / `matepath.dll`。
- 内嵌：脚本生成一小段 `.rc`，把 `matepath.exe`（`IDR_MATEPATH_EXE`=201）、`Notepad5.dll`（`IDR_LOCALE_NOTEPAD5`=202）、`matepath.dll`（`IDR_LOCALE_MATEPATH`=203）作为 RCDATA 编成独立 COFF，与 exe 的 `.res` 一起链接，所以一个架构只链接一次。
- 运行时：`WinMain` 在加载资源 DLL 之前调 `ExtractEmbeddedLocaleDLLs()`（`Helpers.cpp`），把两个 DLL 写到 `%LOCALAPPDATA%\Notepad5\<版本>\locale\zh-Hans\`；`TryBrowseFile()` 需要 matepath 时调 `ExtractEmbeddedMatepath()` 释放 `matepath.exe` 到 `%LOCALAPPDATA%\Notepad5\<版本>\`。两者共用 `GetEmbeddedRuntimeDir()` / `ExtractEmbeddedResource()`，按尺寸判断是否需要覆盖。
- 配置：`FindIniFile()` 默认写 `%LOCALAPPDATA%\Notepad5\Notepad5.ini`，只有 exe 同级已存在 `Notepad5.ini` 时才按便携模式走。
- 构建脚本按 `build/mingw/Makefile` 的开关调 g++ / windres；`libscintilla.a` 复用 `build/bin/Release_x64`、`Release_Win32` 下已编好的那份。

### 7.8 调试建议

- 主窗口消息入口断点：`src/Notepad4.cpp:1111 MainWndProc`；SCN 通知在 `MsgNotify`（`4660`）。
- 打开/保存流程断点：`FileLoad`（`6792`）→ `EditLoadFile`（`src/Edit.cpp:968`）；`FileSave`（`7063`）→ `EditSaveFile`（`src/Edit.cpp:1143`）。
- 编辑命令：先断 `MainWndProc` 的 `WM_COMMAND` 分支，再进入对应 `Edit*` 函数。
- Scintilla 边界：断 `src/SciCall.h:30` 的 `SciCall` 或 `scintilla/win32/ScintillaWin.cxx:4660 Scintilla_DirectFunction`。
- 样式问题：断 `Style_SetLexer`（`src/Styles.cpp:1417`）与 `Style_OnDPIChanged`（`1130`）。
- 深色模式：断 `DarkMode_Init`（`src/DarkMode.cpp:1517`）、`DarkMode_ResolveStyleTheme`（`1618`）。

## 8. 扩展指南

### 8.1 增加一种语言高亮 / 补全

1. 在 `scintilla/include/SciLexer.h` 确认或新增词法器 ID；在 `scintilla/lexers/` 提供或复用 `Lex*.cxx`。
2. 在 `src/EditLexer.h` 分配 `NP2LEX_*` 资源 ID（当前范围约 63000~63200），并在 `src/Notepad4.rc` / `resource.h` 增加语言名字符串。
3. 新建 `src/EditLexers/stlYourLang.cpp`，定义 `EDITLEXER` 与 `EDITSTYLE` 表（关键字、注释、字符串、数字样式、扩展名、自动完成词）。
4. 在 `Styles.cpp` 的 `pLexArray` 中链接该实例（参照 `LINK_LEXER` 宏用法）。
5. 在 `build/VisualStudio/Notepad4.vcxproj` 的 `ClCompile` 列表加入新 `.cpp`；同步 CodeLite / MinGW 工程文件。
6. 如有本地化需求，更新 `locale/*` 的 `.rc` 字符串并运行 `locale/Locale.py` 同步工程。
7. 编译后用 `Style_SetLexerFromName` 路径验证扩展名识别，用 `Style_SetLexerByLangIndex` 验证菜单切换。

### 8.2 增加功能开关

1. 在 `src/config.h` 增加 `NP2_ENABLE_*` 宏；如需打包期切换，在 `build/BuildAll.py:defaultConfig` 加入对应值。
2. 在相关模块用 `#if NP2_ENABLE_*` 包裹代码；参考 `NP2_ENABLE_APP_LOCALIZATION_DLL` 的用法。
3. 更新 `build/BuildAll.py` 的 `update_config_file()` 以在发布构建中写入正确值。

### 8.3 修改文件编码行为

- 入口：`EditDetermineEncoding`（`src/EditEncoding.cpp:2332`）决定打开编码；`EditLoadFile` / `EditSaveFile` 负责转码与 BOM。
- 注意 `CPI_GLOBAL_DEFAULT=CPI_UTF8` 与 Scintilla 内部 `SCI_SETCODEPAGE` 的一致性。

## 9. 常见问题与排查索引

| 现象 | 优先检查 |
| --- | --- |
| 打开乱码 | `src/EditEncoding.cpp:2332`、`NP2ENCODING` 表、INI 中默认编码设置 |
| 某语言不高亮 | `Style_SetLexerFromName`（`Styles.cpp:2816`）、`EDITLEXER.szExtensions`、`pLexArray` 注册 |
| 深色模式异常 | `DarkMode_Init`（`DarkMode.cpp:1517`）、`g_DarkModeStatus`、系统版本序数 API |
| 高 DPI 布局错位 | `MsgDPIChanged`（`Notepad4.cpp:1214` 附近）、`Style_OnDPIChanged`（`Styles.cpp:1130`） |
| 自动完成无效 | `EditCompleteWord`（`EditAutoC.cpp:1752`）、`EditAutoCompletionConfig`、语言 `pszKeyWords` |
| 找不到 INI | `FindIniFile`（`Notepad4.cpp:6338`） |
| 构建失败（缺少 Scintilla 符号） | 确认 `build/VisualStudio/Notepad4.vcxproj` 包含 `scintilla/**` 的 `ClCompile` 项与 include 路径 |

## 10. 文档地图与进一步阅读

- `readme.md`：功能总览、支持系统、贡献与许可说明。
- `doc/Readme.txt`：原始 Notepad2 说明与语法扩展机制（历史参考）。
- `doc/release.md`：版本变更、系统要求、winget/choco 安装、FindInFiles。
- `build/readme.txt`：手工编译与 sanitizer 配置说明。
- `wiki/`：GitHub Wiki 子模块（初始化后含更多使用/开发页面）。
- 源码注释：`src/Notepad4.cpp`、`src/Edit.cpp`、`src/Styles.cpp` 中保留大量设计说明与历史背景。

> 本文按当前代码结构生成；要获得函数级调用图，可在 Visual Studio 中使用“代码图”，或用 clangd + call-hierarchy 工具从本文列出的入口函数继续展开。
