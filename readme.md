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
| 暗色主题 | 局部着色 | 窗口、菜单、工具栏、**标签栏**、编辑区统一暗色，可跟随系统 |
| 中文编码 | GBK / UTF-8 | 补上 **GB18030 四字节区**、韩文 UHC 等，误判明显减少 |
| 系统集成 | 需要管理员 | 文件关联、替换记事本都支持**按当前用户**生效（HKCU） |
| 构建 | 仅 64 位 | **win64 + win32** 双架构，11 种界面语言 |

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
| `Notepad5-v26.13.6392-win64-zh-Hans.zip` | x64 | 自带简体中文界面资源，**推荐** |
| `Notepad5-v26.13.6392-win64-en.zip` | x64 | 纯英文，体积最小 |
| `Notepad5-v26.13.6392-win64-i18n.zip` | x64 | 11 种界面语言：de fr it ja ko pl pt-BR ru sl zh-Hans zh-Hant |
| `Notepad5-v26.13.6392-win32-zh-Hans.zip` | x86 | 32 位系统用，自带简体中文 |
| `Notepad5-v26.13.6392-win32-en.zip` | x86 | 32 位，纯英文 |
| `Notepad5-v26.13.6392-win32-i18n.zip` | x86 | 32 位，11 种界面语言 |

解压到任意目录直接运行 `Notepad5.exe` 即可——绿色版，不写注册表、不需要安装。
每个包内附 `SHA256SUMS.txt`，可用 `certutil -hashfile 文件名 SHA256` 校验。

> 64 位与 32 位的 `locale\` 资源 DLL 不通用，请配套使用；32 位包在两个架构的 Windows 上都能跑。

### 界面语言

`zh-Hans` 包根目录自带 `Notepad5.ini`（仅含下面一段），因此在英文 Windows 上打开也是中文；删掉它即跟随系统语言。

```ini
[Settings2]
UILanguage=2052
```

也可以在「设置 → 高级设置 → 界面语言」里切换。

---

## 主要特性

### 多标签编辑
- 拖入或打开多个文件各占一个标签，标签栏在两个以上标签时自动出现。
- 每个标签独立保存编码、换行格式、语法方案、撤销历史、光标与滚动位置。
- 标签右上角 `×` 关闭；标签少时按窗口宽度铺满，多了自动缩窄（最小约 64 px）。
- 标签右键菜单：**关闭 / 关闭其他 / 全部关闭**；「文件」菜单新增 **关闭标签**。
- 关闭窗口或退出时逐个标签提示保存，不会漏存。

### 外观
- 暗色主题覆盖窗口、菜单、工具栏、标签栏与编辑区，主题内嵌进 exe，单文件夹即可用。
- 「设置 → 主题风格」可选 **跟随系统 / 亮色 / 暗色**；跟随系统时随 Windows 深浅色实时切换。
- 工具栏图标整套换成 [Lucide](https://lucide.dev) 线性图标，暗色主题下线条均匀不发糊；随包的 matepath 文件浏览器用同一套线稿重画了它自己的 15 个按钮。
- 标签栏沿用菜单同款界面字体（按 DPI 缩放），页签为直角色块、活动页签顶部一条蓝色指示条；关闭按钮是矢量细线叉，悬停时出现圆形浅底。

### 编码自动识别
- 无 BOM 的 **GB18030** 正确识别，四字节扩展区（如 `𠀀`）不再显示成 `\xNN`。
- 与 GBK 字节重合的**韩文 UHC / cp949** 通过系统字符集检测器（MLang）判定，不再乱码。
- 无 BOM 的 UTF-16LE / BE、UTF-8、Big5、Shift-JIS、GBK 等按内容判定。
- 编码判定结果写在状态栏，随时可「另存为」换编码。

### 免管理员的 Windows 集成
- **文件类型关联**：24 种常用扩展名（txt log ini md json xml c h cpp hpp cs java py go rs js ts php sql bat ps1 sh yaml toml），写 `HKCU\Software\Classes`，不需要管理员；取消勾选会干净移除，不破坏系统已有的「打开方式」。
- **替换 Windows 记事本**：有权限时写 HKLM（全局），否则自动退回 HKCU（仅当前用户），两边都可用。

### 语言与语法
- 11 种界面语言（de fr it ja ko pl pt-BR ru sl zh-Hans zh-Hant）。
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
| 主题切换藏在「语法高亮」菜单里，不好找 | 「主题风格」子菜单移到「设置」下，紧跟「外观」之上；12 种语言同步调整菜单结构 |
| 随包的 matepath 工具栏仍是旧的彩色位图 | matepath 的 rc 指向自己的 `matepath\res\Toolbar*.bmp`（15 个图标位），与 Notepad5 用的 `res\Toolbar*.bmp` 同名不同文件，换主程序图标时它不会跟着变；用同一套 Lucide 线稿重新渲染 16/24/32/40/48 五个尺寸 |
| 右键菜单文字仍是「使用 Notepad5 编辑(&4)」 | 资源串 `Edit with Notepad&4` 里的 4 既是程序名又是助记符，改名 Notepad5 后名字变了、助记符没变；12 个语言一并改成 `Notepad&5` / `(&5)` |
| 中文包在英文 Windows 上打开是英文 | 单语言构建残留的 `.obj` 让多语言 exe 把 locale 加载器编译掉了；构建脚本改为结束即清理，中文包附带 `UILanguage=2052` |

---

## 从 Notepad4 升级

1. 解压新包到固定目录（例如 `%LOCALAPPDATA%\Notepad5`）。
2. 把旧的 `Notepad4.ini` 复制为 `Notepad5.ini`，设置即可沿用。
3. 旧的 `%LOCALAPPDATA%\Notepad4` 与「应用和功能」里的 Notepad4 条目可以手工删除。

---

## 从源码构建

需要 MinGW-w64（GCC 15 及以上）与 MSYS2 环境。

```bat
cd build\mingw

:: 64 位
mingw32-make TRIPLET=x86_64-w64-mingw32 LTO=1 -r -j8

:: 32 位
mingw32-make TRIPLET=i686-w64-mingw32 LTO=1 -r -j8

:: 界面语言资源 DLL（x64 / Win32）
build_locale.bat Release x64
build_locale.bat Release Win32

:: 打包（win64 / win32 / all）
powershell -ExecutionPolicy Bypass -File pack_release.ps1 -Arch all
```

<details>
<summary>构建陷阱（踩过）</summary>

- 先跑过 `build_singlelang.ps1` 再构建多语言版，必须让目标文件重新编译：该脚本把 `NP2_ENABLE_APP_LOCALIZATION_DLL` 改成 0，若复用残留 `.obj`，链接出来的 exe 里 `LoadLocalizedResourceDLL()` 已被编译掉，任何 `locale\<lang>\Notepad5.dll` 都不会加载。脚本现在会自动清理 `obj\Notepad5\*.obj`、`obj\matepath\*.obj` 与 exe。
- `notepad4.mk` **没有**把 `obj\libscintilla.a` 列为 exe 的依赖，改动 `scintilla\src\*.cxx` 后必须删掉 exe 或 `touch` 一个 .cpp，否则不会重新链接。
- 32 位不能链接 `-lmlang`：MLang 只经 `CoCreateInstance` 与虚表调用，而 i686 版 mingw-w64 未附带 `libmlang.a`。
- `build_singlelang.ps1` 会把 `lto-wrapper` 的提示写到 stderr，PowerShell 会当成错误记录并让 `$LASTEXITCODE` 为 1，实际构建成功——以 exe 大小/时间戳为准。

</details>

---

## 许可

BSD 3-Clause，沿用上游，见 [License.txt](License.txt)。Scintilla 5.6.9 采用其自身许可；Lucide 图标为 ISC 许可。

- Gitee：<https://gitee.com/yuan71058/notepad5>
- GitHub：<https://github.com/yuan71058/Notepad5>
- 上游：<https://github.com/zufuliu/notepad4>
