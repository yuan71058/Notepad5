<div align="center">

# Notepad5

**轻量 · 原生 · 可定制的 Windows 文本编辑器**

[zufuliu/notepad4](https://github.com/zufuliu/notepad4) r6496 的增强分支 · 多标签 · 暗色主题 · Markdown 预览 · 编码自动识别 · 免管理员系统集成

**中文** · [English](readme.en.md)

</div>

---

## 为什么用它

Notepad5 保留 Notepad2 / Notepad4 的**绿色免安装、启动零延迟**，在此基础上补齐了日常编辑器最缺的几块：

| 能力 | Notepad4 上游 | Notepad5 |
| --- | --- | --- |
| 多文件 | 一次一个窗口 | **标签页**，各自保留编码 / 换行 / 语法 / 撤销 / 滚动位置 |
| 暗色主题 | 编辑区与部分控件 | 窗口、菜单、工具栏、**标签栏**、编辑区统一暗色，可跟随系统 |
| 中文编码 | GBK / UTF-8 | 补上 **GB18030 四字节区**、韩文 UHC 等，误判明显减少 |
| Markdown | 无预览 | **内置预览面板**（md4c 解析，表格用实线网格） |
| 系统集成 | 需要管理员 | 文件关联、替换记事本都支持**按当前用户**生效（HKCU） |
| 自动更新 | 无 | **帮助 → 检查更新**：读取仓库 `latest.json`，多镜像下载并强制 SHA-256 校验，失败自动回滚 |
| 发布形态 | 主程序 + `matepath.exe` + 语言资源 DLL | 两种形态：**单文件版**（一个 exe，资源内嵌、首次运行释放）与**目录版**（`locale\zh-Hans\` + `matepath.exe` 放在 exe 旁边）；目录版再分中文 / 英文 |
| 构建 | x64 / Win32 / ARM64 | **win64 + win32**（未出 ARM64） |

---

## 界面预览

**暗色主题 + 两个标签**：`notes.txt` 与当前活动的 `sample_code.c` 并排，后者按扩展名套上 C/C++ 语法方案（关键字、字符串、数字、注释分色），各自保留自己的编码、换行与滚动位置；状态栏显示 `C/C++ Source`、`UTF-8`、`LF`、`218 字节`。

![暗色主题与多标签](doc/images/multi-tab-dark.png)

**亮色主题**：同一个窗口切到亮色，标签栏、菜单、工具栏跟着变亮。

![亮色主题](doc/images/light-theme.png)

**Markdown 预览**：左侧源码，右侧实时预览——标题层级、列表、任务列表、删除线、引用与表格（实线网格，列宽随窗格宽度重排）。`Ctrl+Alt+M` 开关面板；拖动中间分隔条可把预览拉到任意宽度（编辑器保底 160 dip），`Ctrl+Alt+Shift+M` 只留预览，编辑器和标签条一起收起。面板只跟着 Markdown 文档走：打开或切到 `.md` 自动出现，切到别的文档自动收起（手动打开则只显示「不是 Markdown 文档」的提示）。

![Markdown 预览](doc/images/md-preview.png)

---

## 下载

同一版本出多种包，功能完全一致，按习惯挑一个即可。

**单文件版（推荐）**——可执行文件只有一个 `Notepad5.exe`，中英文都在里面，资源首次运行释放到用户目录：

| 包 | 架构 | 说明 |
| --- | :---: | --- |
| `Notepad5-v26.30.6496-win64.zip` | x64 | 单文件版，推荐 |
| `Notepad5-v26.30.6496-win32.zip` | x86 | 单文件版，给 32 位系统 |

**目录版**——`matepath.exe`（及中文 DLL）就在 exe 旁边，运行期不写用户目录；按默认界面语言分两种：

| 包 | 架构 | 界面语言 |
| --- | :---: | --- |
| `Notepad5-v26.30.6496-win64-zh-folder.zip` | x64 | **中文**：任何 Windows 上都以简体中文打开，可在设置里切英文 |
| `Notepad5-v26.30.6496-win32-zh-folder.zip` | x86 | **中文**，同上 |
| `Notepad5-v26.30.6496-win64-en-folder.zip` | x64 | **英文**：不带中文 DLL，体积最小 |
| `Notepad5-v26.30.6496-win32-en-folder.zip` | x86 | **英文**，同上 |

想要「目录版 + 跟随系统语言」的双语目录版，用 `build\singlefile_build.ps1 -Layout folder` 自行编译，不随发布提供。

解压到任意目录直接运行 `Notepad5.exe` 即可——绿色版，不写注册表、不需要安装。
每个包内附 `SHA256SUMS.txt`，可用 `certutil -hashfile 文件名 SHA256` 校验。

**单文件版**包内除说明文件外只有一个 `Notepad5.exe`：英文资源直接编在 exe 里，中文的 `Notepad5.dll` / `matepath.dll` 内嵌、首次启动释放到 `%LOCALAPPDATA%\Notepad5\<版本>\locale\zh-Hans\`；matepath 也内嵌，首次用「文件 → 浏览」或工具栏的「浏览」按钮（Ctrl+M）时释放到 `%LOCALAPPDATA%\Notepad5\<版本>\`。**exe 同级放一个 `Notepad5.ini` 就进便携模式**，上面这些文件和 AutoSave / Recover / Session 目录改为全部落在程序目录，`%LOCALAPPDATA%` 下一个目录都不建。

**目录版**包内除 exe 外还有 `matepath.exe`，中文包与双语包另有 `locale\zh-Hans\Notepad5.dll`、`locale\zh-Hans\matepath.dll`，程序直接从自身目录读取，**完全不写** `%LOCALAPPDATA%\Notepad5\<版本>\`。代价是不能只拷贝 exe，搬家要整个文件夹一起搬。中文包/英文包把默认界面语言编进 exe（`2052` / `1033`），所以落到任何语言的 Windows 上都按包名显示，不受系统语言影响。

所有包的配置都默认存在 `%LOCALAPPDATA%\Notepad5\Notepad5.ini`（exe 同级放一个 `Notepad5.ini` 则按便携模式走：配置、释放的资源、自动备份、崩溃恢复快照、会话记录全部写在程序目录，不碰 `%LOCALAPPDATA%`）。32 位包在 32 位与 64 位 Windows 上都能运行。

### 界面语言

程序内可切换：**设置 → 语言**，可选「系统语言 / English / 中文(简体)」，切换后提示重启，重启即生效。默认跟随系统语言：中文 Windows 显示中文，其他显示英文。

---

## 主要特性

### 发布形态：单文件版（集成版）/ 目录版
- 所有包由同一份源码构建，差别只在三个编译期宏：`NP2_ENABLE_EMBED_LOCALE_DLL`（中文 DLL 是否内嵌）、`NP2_ENABLE_EMBED_MATEPATH`（`matepath.exe` 是否内嵌）、`NP2_DEFAULT_UILANGUAGE`（ini 里没有 `UILanguage` 时用哪种界面语言，1024 跟随系统 / 2052 中文 / 1033 英文）。
- **单文件版**（集成版）：包内只有一个 `Notepad5.exe`。英文的菜单、对话框、字符串表直接编在 exe 资源里，中文的同名资源以 DLL 形式内嵌（资源 ID 202），启动时释放到 `%LOCALAPPDATA%\Notepad5\<版本>\locale\zh-Hans\`（`Notepad5.dll` 与 matepath 的 `matepath.dll`），之后按语言设置加载；`matepath.exe` 作为 RCDATA（201）内嵌，第一次用「文件 → 浏览」或工具栏的「浏览」按钮（Ctrl+M）时释放到同一版本目录再启动；升级后写到新版本目录，不会用到旧副本。
- **目录版**：中文 DLL 与 `matepath.exe` 随包发布、就地读取，运行期不向 `%LOCALAPPDATA%` 释放任何东西，适合要塞进只读介质或想完全掌握文件构成的场景；代价是移动时必须整目录搬。目录版按语言分三种：双语（跟随系统）、中文（默认 2052）、英文（默认 1033、不含中文 DLL），后两种在任意语言的 Windows 上都按包名打开。
- 配置默认写到 `%LOCALAPPDATA%\Notepad5\Notepad5.ini`，程序目录可以是只读的；exe 同级存在 `Notepad5.ini` 时按便携模式走——ini、释放的资源、`AutoSave`、`Recover`、`Session` 都落在 exe 所在目录，`%LOCALAPPDATA%` 下不再建目录（所以便携模式要求程序目录可写）。
- 两种包都只依赖系统 DLL（`kernel32/user32/gdi32/comctl32/comdlg32/advapi32/shlwapi/shell32/ole32/oleaut32/uxtheme/imm32/msvcrt`），不附带 MinGW 运行库。

### 检查更新（自动更新）
- **帮助 → 检查更新(&U)...**：从 `yuan71058/Notepad5` 仓库根目录的 `latest.json` 读取清单（内置 GitHub raw 镜像与 Gitee raw 备源依次回退），按数字版本号比较；发现新版本时显示更新说明与包大小。
- 下载自动选择与当前形态匹配的包（单文件版 `variant: single`、中文目录版 `folder-zh`、英文目录版 `folder-en`，`platform` 为 `win-x64` / `win-x86`），GitHub 链接自动套用加速镜像并支持断点续传、取消与重试；下载完成后**强制校验 SHA-256**，校验失败会删除并尝试下一个候选地址。
- 校验通过后由独立 PowerShell 脚本等待程序退出：单文件版备份并替换 `Notepad5.exe`；目录版整包解压替换 `Notepad5.exe`、`matepath.exe` 与语言 DLL，保留 `Notepad5.ini` 和其他用户文件，失败自动回滚并重启。程序目录不可写时会在退出前提示。
- 完整配置（清单地址、`latest.json` 字段、发布流程、调试和排查）：[doc/check-for-updates.md](doc/check-for-updates.md)。

### 界面语言
- 一个 exe 带中英文两套界面：设置 → 语言 可选「系统语言 / English / 中文(简体)」，切换后询问是否重启，重启生效。没有随包的语种不会出现在菜单里——英文目录版不铺 `locale\zh-Hans\`，所以它的语言菜单只剩「System Language / English」。
- 默认跟随系统语言；选择记在 ini 的 `UILanguage`（1033 = 英文，2052 = 简体中文，1024 = 跟随系统）。中文包/英文目录版把这个默认值编进了 exe，所以 ini 里没有这个键时也按包名走。
- 中文资源来自 `locale\zh-Hans\Notepad5.dll`（集成版是内嵌后释放到用户目录的那份，目录版就是包内那份），英文用 exe 自带资源。

### 多标签编辑
- **标签栏始终显示**：只打开一个文件也带标签栏，每个文档各占一个标签；拖入或打开多个文件时各开一个标签。
- 每个标签独立保存编码、换行格式、语法方案、撤销历史、光标、选区与滚动位置；切换标签时回到上次离开的位置（「设置 → 其他设置 → 切换标签时记住光标位置」可关闭，默认开启，ini 键 `[Settings] RememberCaretPosition`）。
- 每个标签右侧带 `×` 关闭按钮；**双击标签、或用鼠标中键点标签**也能直接关掉它（有未保存内容仍会提示）。
- **双击标签栏右侧的空白处**新建一个空白标签（「设置 → 其他设置 → 双击标签栏空白处新建标签」可关闭，默认开启，ini 键 `[Settings] TabBarDoubleClickNewTab`）。
- **在新标签页打开新文件**（默认开启，ini 键 `[Settings2] OpenInNewTab`，设置菜单可关闭）：资源管理器双击、命令行参数、拖入或第二个实例打开的文件，会进入已运行窗口的新标签；已在该窗口某个标签里打开的文件直接切到那个标签，不会重复打开；取消勾选后回到 Notepad4 式的「每个文件开新窗口」，命令行 `-n` 无论设置如何都强制新窗口。打开新标签不再先弹「是否保存当前文档」——当前标签仍留在原处。
- 标签右键菜单：**关闭标签 / 关闭其他标签 / 全部关闭**；「文件」菜单也新增 **关闭标签**。
- **启动时恢复上次会话（含未保存内容）**（「设置 → 其他设置」，默认勾选，ini 键 `[Settings] RestoreSession`）：关闭窗口时不逐个提示保存，所有标签——包括改过但没保存的内容和未命名文档——直接写入 `Session` 目录，下次启动原样恢复并保持「已修改」标记（保存时按原编码写回，GBK 等 ANSI 编码保存后不变）；同时恢复每个标签的光标与滚动位置。取消勾选则恢复旧行为：启动只开一个空白文档，关窗时逐个标签提示保存。
- **全部保存**：工具栏图标与「文件 → 全部保存」（`Ctrl+Alt+Shift+S`）一次保存所有改动过的标签，未命名的仍逐个询问保存位置。
- **跨标签查找 / 替换**：查找与替换对话框底部勾「在所有标签中搜索」，查找下一个 / 上一个会顺着标签环绕着找，命中就切标签并选中；查找全部跨标签统计、着色标记，并弹出一张命中列表，双击或回车直接跳到那一处；替换全部逐个标签执行，每个文档各留一条撤销记录。
- **视图设置按标签记忆**：缩放、空白符、行尾符、缩进参考线、长行标记各标签各一份，切过去恢复、切回来还原，新建标签继承当前设置。

### Markdown 预览
- 「视图 → Markdown 预览」（`Ctrl+Alt+M`）在同窗右侧开预览面板，编辑与预览滚动同步；再按一次或关掉面板回到整窗编辑。
- **面板只跟着 Markdown 文档走**：打开或切到 `.md` 自动展开，切到别的文档自动收起（自动收起不写 config，下次启动仍是正常分栏）；在非 Markdown 文档上手动打开，面板只显示「当前文档不是 Markdown 文档」的提示，空白文档给引导示例，「查看 → 仅显示预览」在非 Markdown 文档上置灰。
- 解析交给 [md4c](https://github.com/mity/md4c)（MIT，CommonMark 0.31 兼容），不用手写逐行转换：标题 1–6 级、有序 / 无序 / 松散列表、任务列表（`☐` / `☑`）、引用、代码块与行内代码、删除线、表格、自动识别裸 URL 与邮箱。
- 预览里的表格用 **GDI 实线网格**画（横线在行中心、竖线铺满行高），中文 / 等宽字体下也不会断线；面板宽度可拖动，表格按窗格宽度重排列宽。
- 重建预览只在末尾画一帧（期间关重绘），源文本与窗格列数都没变时直接跳过，滚动与拖窗格时先冻结再一次性重绘——打字、滚动都不闪。
- 只做预览，不导出：需要 HTML 请另存后用外部工具转换。

### 右键与链接
- 编辑区右键第一行是「**打开链接**」（`Open Link`）：URL、`file://`、本地路径都交给系统默认程序打开；**光标下没有链接或路径时这一项不出现**（选中的文字、光标所在词，或 `#锚点` 都算）。其余剪切 / 复制 / 粘贴 / 全选等项顺延到其后。

### 外观
- 暗色主题覆盖窗口、菜单、工具栏、标签栏与编辑区，主题内嵌进 exe，单文件夹即可用。
- 「设置 → 主题风格」可选 **跟随系统 / 亮色 / 暗色**；跟随系统时随 Windows 深浅色实时切换。
- 工具栏图标整套换成 [Lucide](https://lucide.dev) 线性图标（16/24/32/40/48 五档），暗色主题下线条均匀不发糊；内嵌的 matepath 文件浏览器用同一套线稿重画了它自己的 14 个按钮。
- **工具栏随窗口宽度自动折行**：窗口变窄时右侧图标自动折成多行，不会溢出隐藏；窗口拉宽后恢复单行，编辑区随工具栏高度同步调整。
- **标签悬停显示完整路径**：鼠标停在标签上时，在标签下方显示该标签的完整文件路径（未命名标签显示「无标题」），移开或点击即隐藏。
- 标签栏取系统界面字体（`SPI_GETNONCLIENTMETRICS`，字号 110%，按 DPI 缩放），页签为直角色块、活动页签顶部一条蓝色指示条；关闭按钮是矢量细线叉，悬停时出现圆形浅底。

### 编码自动识别
- 无 BOM 的 **GB18030** 正确识别，四字节扩展区（如 `𠀀`）不再显示成 `\xNN`。
- 与 GBK 字节重合的**韩文 UHC / cp949** 通过系统字符集检测器（MLang）判定，不再乱码；系统 ANSI（GBK 等）校验通过时只接受 CJK 双字节候选，避免单字节页（如 Windows-1254）抢占导致整篇乱码。
- 无 BOM 的 UTF-16LE / BE、UTF-8、Big5、Shift-JIS、GBK 等按内容判定。
- 编码判定结果写在状态栏，随时可「另存为」换编码。

### 免管理员的 Windows 集成
- **文件类型关联**：24 种常用扩展名（txt log ini md json xml c h cpp hpp cs java py go rs js ts php sql bat ps1 sh yaml toml），写 `HKCU\Software\Classes`，不需要管理员；取消勾选会干净移除，不破坏系统已有的「打开方式」。
- **替换 Windows 记事本**：有权限时写 HKLM（全局），否则自动退回 HKCU（仅当前用户），两边都可用。

### 语言与语法
- 中文、英文都在同一个包里；上游其余 10 种界面语言（de fr it ja ko pl pt-BR ru sl zh-Hant）这一版不出，语言菜单里也不列出。语言菜单按实际存在的资源生成：缺 DLL 的语种启动时直接从菜单里删掉，不会出现「点了没用、重启还是原语言」的项。
- 继承上游全部语法高亮方案、代码折叠、自动完成与 API 列表。

---

## 相对上游 r6496 的改动

| 现象 | 处理 |
| --- | --- |
| 短行 CRLF 文件打开后只剩 1–2 行，CR/LF 变成可见方框 | Scintilla `CellBuffer` 的标量分支用 `BitTestEx()` 判断行尾，在 MinGW 构建下恒不命中；改为直接比较 `\r` / `\n`（含 Unicode 行尾） |
| 跟随系统主题，重开变暗色 | 读取默认值与写入默认值不一致（`StyleTheme_Dark` vs `StyleTheme_AppDefault`），且 `SetIntEx` 只在值不等于默认时写键 → 选「跟随系统」时键被删掉 |
| 切标签后自动换行被关掉 | 新标签的 `EditFileVars` 被 memset 成 0，切换时 `Apply()` 把 `SC_WRAP_NONE` 写回 |
| 标签栏在暗色主题下仍是白底 | `SysTabControl32` 不发送 `NM_CUSTOMDRAW`，改为 `TCS_OWNERDRAWFIXED` + `WM_DRAWITEM` 自绘 |
| 「全部关闭」只是清空当前标签 | 最后一个标签走 `FileLoad(FileLoadFlag_New)`，`TabPrepareForLoad()` 又开了新标签；改为原地复用 |
| 标签栏字体不跟随程序、关闭按钮是文字 ×、最后一个标签右侧露出白色空白 | 自绘标签改用系统界面字体（110%），关闭图标改为矢量叉 + 悬停圆底，并把条带右侧空白统一成条带底色 |
| 高级设置默认是字体质量 ClearType、渲染技术 Direct2D | 默认改为字体质量**默认**、渲染技术**传统**（GDI）；只在 ini 没有对应键时生效，已有 ini 里的值不动 |
| 主题切换藏在「语法高亮」菜单里，不好找 | 「主题风格」子菜单移到「设置」下，紧跟「外观」之上；上游 12 套语言资源同步调整菜单结构 |
| matepath 工具栏仍是旧的彩色位图 | matepath 的 rc 指向自己的 `matepath\res\Toolbar*.bmp`（15 个图标位），与 Notepad5 用的 `res\Toolbar*.bmp` 同名不同文件，换主程序图标时它不会跟着变；用同一套 Lucide 线稿重新渲染 16/24/32/40/48 五个尺寸 |
| 右键菜单文字仍是「使用 Notepad5 编辑(&4)」 | 资源串 `Edit with Notepad&4` 里的 4 既是程序名又是助记符，改名 Notepad5 后名字变了、助记符没变；上游 12 套语言资源一并改成 `Notepad&5` / `(&5)` |
| matepath 永远是深色，不跟主程序的明暗 | 两处：matepath 的 `StyleTheme` 缺省值写死成 Dark（改为跟随系统）；主程序拉起它时也没传当前主题。现在 `TryBrowseFile()` 追加 `-T light|dark`，matepath 只在本次运行内应用，不覆盖它自己 ini 里的选择 |
| 中文包在英文 Windows 上打开是英文 | 单语言构建残留的 `.obj` 让多语言 exe 把 locale 加载器编译掉了；构建脚本改为结束即清理，当时的中文包还附带 `UILanguage=2052`（本版起由「设置 → 语言」决定界面语言，不再靠包区分） |
| 发布包要拖一个 `locale\` 目录加一个 `matepath.exe` | 默认改为集成版：英文资源编进 exe，中文资源做成 `Notepad5.dll` / `matepath.dll` 以 RCDATA（202 / 203）内嵌，启动时由 `ExtractEmbeddedLocaleDLLs()` 释放到 `%LOCALAPPDATA%\Notepad5\<版本>\locale\zh-Hans\`，加载器在原路径找不到时回落到该目录；`matepath.exe`（201）在 `TryBrowseFile()` 里按需释放，发布包只剩一个 exe。同时保留目录版（`-Layout folder`，编译期把两个内嵌开关关掉），两版并行发布 |
| 配置只能写在 exe 同级，装到 Program Files 就得提权 | `FindIniFile()` 改为默认 `%LOCALAPPDATA%\Notepad5\Notepad5.ini`，只有 exe 同级已存在 `Notepad5.ini` 时才走便携模式 |
| 界面语言固定死在包里，换语言要换包 | 语言菜单恢复为「系统语言 / English / 中文(简体)」并移到「设置 → 语言」；未出包的 10 种语言从菜单里去掉；缺资源 DLL 的语种（如英文目录版里的中文）启动时自动从菜单移除 |
| 帮助菜单里一堆入口指向上游 zufuliu/notepad4 | 保留「最新发布版本 / 问题反馈 / 在线 Wiki / 命令行帮助 / 关于」，前三项都走 `github.com/yuan71058/Notepad5`（在线 Wiki 打开 `CODE_WIKI.md`，中文版与英文版合在这一份文档里）；Project Home 与 Latest Build 两项连同中英文资源删掉；关于对话框的「项目地址」改为 `github.com/yuan71058/Notepad5` |
| 关掉未保存的文档时，「是否保存」弹两次 | 退出流程里 `TabsSaveAll()` 已逐个标签提示（含当前标签），之后又对当前文档调了一次 `FileSave(FileSaveFlag_Ask)`；删掉重复调用，`ExitApplication()` 只留 `TabsSaveAll()` |
| 一次拖入多个文件只打开第一个，其余被静默丢弃 | `MsgDropFiles()` 只向 `DragQueryFile()` 取了索引 0；改为按文件总数逐个装载，每个文件各占一个标签（`FileLoad()` 会自动要新标签），文件夹仍只弹选择框且仅当它是唯一一项 |
| 集成版改了对话框 / 菜单文字，重新编译后界面没变，目录版却正常 | `ExtractEmbeddedResource()` 原本「文件大小相同即复用」，而只改 DLU 数值或文案时字节数不变，`%LOCALAPPDATA%` 里的旧 DLL 一直被沿用；改为内存映射 + `memcmp` 逐字节比对，内容一致才复用，否则覆盖 |
| `locale\zh-Hans\Notepad4.rc` 引用 `..\doc\Notepad5 DarkTheme.ini` 少一层目录 | 编译时报 `can't open file`；补成 `..\..\doc\`，与同一文件里的 `..\..\res\` 前缀一致 |
| 查找 / 替换只作用于当前文档 | 新增「在所有标签中搜索」：查找下一个 / 上一个跨标签环绕，查找全部跨标签统计并弹出命中列表（双击或回车跳到那一处），替换全部逐个标签执行、各留撤销记录；不勾选时仍走原来的单文档路径 |
| 切标签后误报「当前文件已被删除 / 被修改」 | 切标签只换文档指针、没重装文件监视，新文档的路径被拿去和旧文档的时间戳比；改为切标签时重装 |
| 切标签后「查找全部」的后台着色扫描继续在另一个文档上跑 | 扫描靠定时器分片进行，切标签时没停；改为切标签前先停 |
| 缩放 / 空白符 / 行尾符 / 缩进参考线 / 长行标记切标签互相串 | 这些状态在 Scintilla 里属于视图而非文档；改为每个标签各存一份，切回时恢复，新标签继承当前设置 |
| Markdown 预览是手写逐行转换，表格、嵌套列表、引用常解析错 | 换成 **md4c**（C 源码 vendored 到 `md4c\`，必须按 C 编译），预览的文本与样式 run 全动态增长，旧的 4096 条上限消失 |
| 表格只能用字符拼框线，中文字体里 `─` 变短横、回退字体后线宽对不上 | 框线字符降级为不可见占位，由预览窗口用 GDI 画 3px 实线；滚动、程序化滚动、重绘后都会补画 |
| 多标签下要逐个标签保存 | 新增「全部保存」（工具栏图标 + 文件菜单 + `Ctrl+Alt+Shift+S`） |
| 文本里的链接右键要翻到「打开」 | 菜单项改名「打开链接」并提到右键第一行 |
| 预览窗格拖不动，窗口一变表格线就乱 | 预览宽度上限从 900 dip 取消（编辑器固定保底 160 dip），分隔条改为独立 8 dip 沟槽、整条可点；表格按窗格宽度重排列宽，超宽单元格按字符边界截断加「…」不再折行，网格线按单元格格坐标绘制、竖线贯通行间；新增「仅显示预览」`Ctrl+Alt+Shift+M` |
| 打开 Python / C++ 源码时右侧也按 Markdown 排版 | 预览改为只在 Markdown 文档上出现：切到别的文档自动收起、切回 `*.md` 自动恢复，非 Markdown 文档上手动打开只给一句提示，「仅显示预览」同时置灰 |
| 打字时预览一直在闪（空白 / 跳底 / 跳顶各画一帧） | 重建期间冻结重绘、末尾只画一帧；源文本哈希与窗格列数都没变则整次渲染跳过；滚动 / 滚轮 / 拖窗格先冻结再一次性重绘 |
| 标签条收窄后，预览上方留着一排「×」的旧像素 | 标签条即使隐藏也参与布局；宽度变化后整条标签行连同子窗口一起重画（`RDW_ALLCHILDREN`），旧格子与关闭叉不会残留 |
| 点一下分隔条，预览就自己变宽了 | 按下分隔条后移动不足 3 px 当点击处理，宽度不变也就不写 config；`PreviewWidth` 只在真实拖动时更新 |
| 窗口变窄时工具栏右侧图标被挤出、看不到 | 工具栏启用 `TBSTYLE_WRAPABLE`，窄窗口自动折成多行；ReBar band 改为可变高度并按折行后的工具栏高度同步（`ToolbarSyncHeight`），编辑区偏移随之调整 |
| 标签多了只看得到被截断的文件名，不知道完整路径 | 鼠标悬停标签时用自绘 Tooltip 在标签下方显示完整文件路径（活动标签取当前文件，未命名标签显示「无标题」），移开或按下即隐藏 |

---

## 从 Notepad4 升级

1. 把新的 `Notepad5.exe` 放到固定目录（例如 `C:\Program Files\Notepad5` 或 `D:\Tools\Notepad5`）；不要放进 `%LOCALAPPDATA%\Notepad5`，那是资源与 matepath 的释放目录。
2. 把旧的 `Notepad4.ini` 复制为 `Notepad5.ini` 放到 exe 同级，程序会按便携模式读它，设置即可沿用；也可以放到 `%LOCALAPPDATA%\Notepad5\Notepad5.ini`。
3. 旧的 `%LOCALAPPDATA%\Notepad4` 与「应用和功能」里的 Notepad4 条目可以手工删除。

---

## 从源码构建

需要 MinGW-w64（GCC 15 及以上）与 MSYS2 环境。

```powershell
# 单文件版：每个架构出一个中英文合一的 exe（默认 -Layout embedded）
# 产物在 build\bin\SingleFile_x64 / SingleFile_win32
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 x64
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 win32

# 目录版（双语）：exe + locale\zh-Hans\*.dll + matepath.exe
# 产物在 build\bin\Folder_x64 / Folder_win32
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 x64 -Layout folder
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 win32 -Layout folder

# 目录版（中文 / 英文）：用 -UILanguage zh|en 把默认界面语言编进 exe
# 产物在 build\bin\Folder_x64_zh、Folder_x64_en（win32 同理）
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 x64 -Layout folder -UILanguage zh
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 x64 -Layout folder -UILanguage en

# 单文件版：一个 exe 同时带中英文（英文在 exe 资源、中文在内嵌的 DLL 里），默认语言跟随系统
# 产物在 build\bin\SingleFile_x64（win32 同理）；embedded 不再接受 -UILanguage
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 x64 -Layout embedded
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 win32 -Layout embedded

# 打包：-Layout embedded|folder|folder-zh|folder-en|both|all|langs
# langs 每个架构出三套：单文件版（中英合一）+ -zh-folder + -en-folder，产物在 build\release
# 若 doc\release-notes-<版本>.md 存在，会一并复制成 build\release\发布说明-<版本>.md
# 打完包会在 HEAD 建附注 tag v<版本> 并推送到 origin(Gitee) 与 github(GitHub)
# 同名 tag 已存在时不移动（-Retag 强制移动，-NoTag 跳过）
powershell -ExecutionPolicy Bypass -File build\mingw\pack_release.ps1 -Version v26.30.6496 -Arch all -Layout langs
```

脚本按 `build\mingw\Makefile` 的同一组开关直接调用 g++ / windres：每种布局（含语言变体）每个架构编一套目标文件，因为内嵌开关与默认语言不同、不能共用；中文资源先用 windres + `g++ -shared -nostdlib` 做成 `Notepad5.dll` / `matepath.dll`，单文件版再连同 `matepath.exe` 一起作为 RCDATA 编进 exe；目录版跳过内嵌、直接把这三个文件放在输出目录（`locale\zh-Hans\` 下放两个 DLL，英文版不放），靠 `-DNP2_ENABLE_EMBED_LOCALE_DLL=0 -DNP2_ENABLE_EMBED_MATEPATH=0 -DNP2_DEFAULT_UILANGUAGE=<1033|2052>` 走读取与默认语言路径。所有布局都用 `build\bin\Release_x64\obj\libscintilla.a`（或 `Release_Win32` 下的那份），Scintilla 不随本仓库改动重编。

<details>
<summary>构建陷阱（踩过）</summary>

- （历史）`build_singlelang.ps1` 是上一版临时把某一语言编进 exe 的脚本，它会临时改 `config.h` 与 rc；现在改用 `singlefile_build.ps1`，不再改任何源文件。
- `notepad4.mk` **没有**把 `obj\libscintilla.a` 列为 exe 的依赖，改动 `scintilla\src\*.cxx` 后必须删掉 exe 或 `touch` 一个 .cpp，否则不会重新链接。
- 32 位不能链接 `-lmlang`：MLang 只经 `CoCreateInstance` 与虚表调用，而 i686 版 mingw-w64 未附带 `libmlang.a`。
- 用 GCC 的 `@响应文件` 批量编译时，**选项和它的值必须写在同一行**（`-Isrc`，不能 `-I` 换行再写 `src`），行内路径要用正斜杠：反斜杠在响应文件里是转义符，`src\EditLexers` 会被吃成 `srcEditLexers`。
- MSYS2 的 i686 g++ 需要 `E:\path\msys64\mingw32\bin` 在 `PATH` 里（它自己的 libisl/libmpc 等 DLL 在那儿），否则直接调用会一声不响地以退出码 1 结束，连 stderr 都没有。
- 同理，资源脚本里的文件路径（`RCDATA "…"`）也要用正斜杠，否则 `\S`、`\n` 这类会被当转义序列，报 `unrecognized escape sequence`。
- `md4c\`（Markdown 预览的解析器）是纯 C 源码，脚本里对这几个文件单独用 `-x c -std=gnu11 -Os` 编译；当 C++ 编译会对 `void*` 的隐式转换报错。

</details>

---

## 文档

- 代码结构、构建链路、打包与排查索引：[CODE_WIKI.md](CODE_WIKI.md)
- 检查更新（自动更新）配置、清单格式与发布流程：[doc/check-for-updates.md](doc/check-for-updates.md)
- 英文版在同一份文档的下半部分：[CODE_WIKI.md](CODE_WIKI.md) 的 `## English` 一节

---

## 许可

BSD 3-Clause，沿用上游，见 [License.txt](License.txt)。Scintilla 5.7.0 采用其自身许可；Markdown 预览解析用 md4c（MIT）；Lucide 图标为 ISC 许可，均由 `License.txt` 内的对应小节覆盖。

- Gitee：<https://gitee.com/yuan71058/notepad5>
- GitHub：<https://github.com/yuan71058/Notepad5>
- 上游：<https://github.com/zufuliu/notepad4>

---

## 请作者喝可乐

如果 Notepad5 帮到了你，欢迎请作者喝一瓶可乐——微信扫码即可：

<img src="doc/images/wechat-pay.png" width="320" alt="微信赞赏码">

