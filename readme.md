<div align="center">

# Notepad5

**轻量 · 原生 · 可定制的 Windows 文本编辑器**

[zufuliu/notepad4](https://github.com/zufuliu/notepad4) r6392 的增强分支 · 多标签 · 暗色主题 · 编码自动识别 · 免管理员系统集成

**中文** · [English](readme.en.md)

</div>

![Notepad5 多标签与暗色主题](doc/images/multi-tab-dark.png)

---

## 为什么用它

Notepad5 保留 Notepad2 / Notepad4 的**单文件绿色、启动零延迟**，在此基础上补齐了日常编辑器最缺的几块：

| 能力 | Notepad4 上游 | Notepad5 |
| --- | --- | --- |
| 多文件 | 一次一个窗口 | **标签页**，各自保留编码 / 换行 / 语法 / 撤销 / 滚动位置 |
| 暗色主题 | 编辑区与部分控件 | 窗口、菜单、工具栏、**标签栏**、编辑区统一暗色，可跟随系统 |
| 中文编码 | GBK / UTF-8 | 补上 **GB18030 四字节区**、韩文 UHC 等，误判明显减少 |
| 系统集成 | 需要管理员 | 文件关联、替换记事本都支持**按当前用户**生效（HKCU） |
| 发布形态 | 主程序 + `matepath.exe` + 语言资源 DLL | **单文件**：界面语言编进 exe，matepath 内嵌、首次使用自动释放 |
| 构建 | x64 / Win32 / ARM64 | **win64 + win32**（未出 ARM64） |

---

## 界面预览

**暗色主题 + 三个标签**：`gbk.txt`、`utf8.txt`、`Korean.lng` 各自保持编码与滚动位置，状态栏显示 `UHC`。

![暗色主题与多标签](doc/images/multi-tab-dark.png)

**亮色主题**：同一份界面，标签栏跟随主题切换。

![亮色主题](doc/images/light-theme.png)

**关于对话框**：版本、构建信息，右栏是对应的 Gitee 仓库链接。

<p align="center"><img src="doc/images/about-gitee.png" alt="关于对话框" width="462"></p>

---

## 下载

| 包 | 架构 | 说明 |
| --- | :---: | --- |
| `Notepad5-v26.15.6392-win64-zh-Hans.zip` | x64 | 简体中文界面，**推荐** |
| `Notepad5-v26.15.6392-win64-en.zip` | x64 | 英文界面 |
| `Notepad5-v26.15.6392-win32-zh-Hans.zip` | x86 | 32 位系统用，简体中文 |
| `Notepad5-v26.15.6392-win32-en.zip` | x86 | 32 位，英文 |

解压到任意目录直接运行 `Notepad5.exe` 即可——单文件、绿色版，不写注册表、不需要安装。
每个包内附 `SHA256SUMS.txt`，可用 `certutil -hashfile 文件名 SHA256` 校验。

> 包只有一个 exe：界面语言资源编在 exe 内，matepath 也内嵌在其中，首次用「文件 → 浏览」（Ctrl+M）或「工具 → 使用 matepath 打开文件夹」时自动释放到 `%LOCALAPPDATA%\Notepad5\<版本>\matepath.exe`。32 位包在 32 位与 64 位 Windows 上都能运行。

### 界面语言

本版是**单语种构建**，一个 exe 只有一种界面语言，程序内没有语言切换菜单：要中文就下 `zh-Hans` 包，要英文就下 `en` 包。之前的多语言包（`locale\` 资源 DLL）与 `i18n` 包在本版不再提供。

---

## 主要特性

### 单文件发布
- 发布包只有一个 `Notepad5.exe`：界面语言的菜单、对话框、字符串表都编在 exe 的资源里，不再需要 `locale\<语言>\Notepad5.dll`。
- `matepath.exe` 作为 RCDATA 资源内嵌在同一个 exe 里，第一次用「文件 → 浏览」（Ctrl+M）或「工具 → 使用 matepath 打开文件夹」时释放到 `%LOCALAPPDATA%\Notepad5\<版本>\matepath.exe` 再启动；升级后释放到新版本目录，不会用到旧副本。
- 仍然只依赖系统 DLL（`kernel32/user32/gdi32/comctl32/comdlg32/shlwapi/shell32/ole32/oleaut32/uxtheme/imm32/msvcrt`），不附带 MinGW 运行库。

### 多标签编辑
- 拖入或打开多个文件各占一个标签，打开第二个文件后标签栏自动出现。
- 每个标签独立保存编码、换行格式、语法方案、撤销历史、光标与滚动位置。
- 每个标签右侧带 `×` 关闭按钮；标签少时最宽 240 px，多了按窗口宽度平分并自动缩窄（最小 64 px，均按 DPI 缩放）。
- 标签右键菜单：**关闭标签 / 关闭其他标签 / 全部关闭**；「文件」菜单也新增 **关闭标签**。
- 关闭窗口或退出时逐个标签提示保存，不会漏存。

### 外观
- 暗色主题覆盖窗口、菜单、工具栏、标签栏与编辑区，主题内嵌进 exe，单文件夹即可用。
- 「设置 → 主题风格」可选 **跟随系统 / 亮色 / 暗色**；跟随系统时随 Windows 深浅色实时切换。
- 工具栏图标整套换成 [Lucide](https://lucide.dev) 线性图标（16/24/32/40/48 五档），暗色主题下线条均匀不发糊；内嵌的 matepath 文件浏览器用同一套线稿重画了它自己的 15 个按钮。
- 标签栏取系统界面字体（`SPI_GETNONCLIENTMETRICS`，字号 110%，按 DPI 缩放），页签为直角色块、活动页签顶部一条蓝色指示条；关闭按钮是矢量细线叉，悬停时出现圆形浅底。

### 编码自动识别
- 无 BOM 的 **GB18030** 正确识别，四字节扩展区（如 `𠀀`）不再显示成 `\xNN`。
- 与 GBK 字节重合的**韩文 UHC / cp949** 通过系统字符集检测器（MLang）判定，不再乱码。
- 无 BOM 的 UTF-16LE / BE、UTF-8、Big5、Shift-JIS、GBK 等按内容判定。
- 编码判定结果写在状态栏，随时可「另存为」换编码。

### 免管理员的 Windows 集成
- **文件类型关联**：24 种常用扩展名（txt log ini md json xml c h cpp hpp cs java py go rs js ts php sql bat ps1 sh yaml toml），写 `HKCU\Software\Classes`，不需要管理员；取消勾选会干净移除，不破坏系统已有的「打开方式」。
- **替换 Windows 记事本**：有权限时写 HKLM（全局），否则自动退回 HKCU（仅当前用户），两边都可用。

### 语言与语法
- 中文、英文各出单文件包；上游其余 10 种界面语言（de fr it ja ko pl pt-BR ru sl zh-Hant）在单文件方案里暂不出包。
- 继承上游全部语法高亮方案、代码折叠、自动完成与 API 列表。

---

## 相对上游 r6392 的改动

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
| 中文包在英文 Windows 上打开是英文 | 单语言构建残留的 `.obj` 让多语言 exe 把 locale 加载器编译掉了；构建脚本改为结束即清理，当时的中文包还附带 `UILanguage=2052`（本版起单语种构建，已不需要） |
| 发布包要拖一个 `locale\` 目录加一个 `matepath.exe` | 改为单文件：`NP2_ENABLE_APP_LOCALIZATION_DLL=0` 把某一语言的资源直接编进 exe（`locale\<语言>\*.rc` 就地参与编译），`matepath.exe` 以 RCDATA（ID 201）内嵌；`NP2_ENABLE_EMBED_MATEPATH` 打开时在 `TryBrowseFile()` 里释放到 `%LOCALAPPDATA%\Notepad5\<版本>\` 再 ShellExecute，发布包只剩一个 exe |
| `locale\zh-Hans\Notepad4.rc` 引用 `..\doc\Notepad5 DarkTheme.ini` 少一层目录 | 编译时报 `can't open file`；补成 `..\..\doc\`，与同一文件里的 `..\..\res\` 前缀一致 |

---

## 从 Notepad4 升级

1. 把新的 `Notepad5.exe` 放到固定目录（例如 `C:\Program Files\Notepad5` 或 `D:\Tools\Notepad5`）；不要放进 `%LOCALAPPDATA%\Notepad5`，那是 matepath 的释放目录。
2. 把旧的 `Notepad4.ini` 复制为 `Notepad5.ini` 放到同一目录，设置即可沿用。
3. 旧的 `%LOCALAPPDATA%\Notepad4` 与「应用和功能」里的 Notepad4 条目可以手工删除。

---

## 从源码构建

需要 MinGW-w64（GCC 15 及以上）与 MSYS2 环境。

```powershell
# 单文件构建：每个架构出一个中文、一个英文 exe
# 产物在 build\bin\SingleFile_x64 / SingleFile_win32
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 x64
powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 win32

# 打包（win64 / win32 / all），产物在 build\release
powershell -ExecutionPolicy Bypass -File build\mingw\pack_release.ps1 -Version v26.15.6392 -Arch all
```

脚本按 `build\mingw\Makefile` 的同一组开关直接调用 g++ / windres：C++ 目标文件与界面语言无关，每个架构只编一次，再用不同的 `.res` 链接两次；`build\bin\Release_x64\obj\libscintilla.a`（或 `Release_Win32` 下的那份）要先存在，Scintilla 不随本仓库改动重编。

<details>
<summary>构建陷阱（踩过）</summary>

- （历史）`build_singlelang.ps1` 是上一版临时把某一语言编进 exe 的脚本，它会临时改 `config.h` 与 rc；现在改用 `singlefile_build.ps1`，不再改任何源文件。
- `notepad4.mk` **没有**把 `obj\libscintilla.a` 列为 exe 的依赖，改动 `scintilla\src\*.cxx` 后必须删掉 exe 或 `touch` 一个 .cpp，否则不会重新链接。
- 32 位不能链接 `-lmlang`：MLang 只经 `CoCreateInstance` 与虚表调用，而 i686 版 mingw-w64 未附带 `libmlang.a`。
- 用 GCC 的 `@响应文件` 批量编译时，**选项和它的值必须写在同一行**（`-Isrc`，不能 `-I` 换行再写 `src`），行内路径要用正斜杠：反斜杠在响应文件里是转义符，`src\EditLexers` 会被吃成 `srcEditLexers`。
- MSYS2 的 i686 g++ 需要 `E:\path\msys64\mingw32\bin` 在 `PATH` 里（它自己的 libisl/libmpc 等 DLL 在那儿），否则直接调用会一声不响地以退出码 1 结束，连 stderr 都没有。
- 同理，资源脚本里的文件路径（`RCDATA "…"`）也要用正斜杠，否则 `\S`、`\n` 这类会被当转义序列，报 `unrecognized escape sequence`。

</details>

---

## 许可

BSD 3-Clause，沿用上游，见 [License.txt](License.txt)。Scintilla 5.6.9 采用其自身许可；Lucide 图标为 ISC 许可。

- Gitee：<https://gitee.com/yuan71058/notepad5>
- GitHub：<https://github.com/yuan71058/Notepad5>
- 上游：<https://github.com/zufuliu/notepad4>
