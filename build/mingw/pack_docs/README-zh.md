# Notepad5 {VER}

Notepad5 是一个 Windows 文本编辑器（基于 zufuliu/notepad4 r6392，带暗色主题与编码探测增强）。

本版有**两种发布形态，功能完全一致**：集成版是一个 `Notepad5.exe`（英文资源直接编在里面，中文资源与 `matepath.exe` 内嵌，首次运行释放到用户目录）；目录版把中文 DLL 与 `matepath.exe` 放在 exe 旁边、直接从程序目录读取，运行期不写用户目录。

## 本包内容

| 文件 | 说明 |
| --- | --- |
| `Notepad5.exe` | 主程序，中英文界面都在里面 |
| `License.txt` | 许可证 |
| `说明.md` | 中文说明（本文件） |
| `README.md` | 英文说明 |
| `SHA256SUMS.txt` | 本包所有文件的校验值 |
| `matepath.exe`、`locale\zh-Hans\*.dll` | 仅目录版有；集成版把这三者编在 exe 里 |

## 使用

1. 把 `Notepad5.exe` 放到任意目录（例如 `C:\Program Files\Notepad5`），双击即可运行，不需要安装。
2. 配置存放在 `%LOCALAPPDATA%\Notepad5\Notepad5.ini`（改过设置后退出时才写入），删掉即恢复默认。想做绿色便携版，就在 exe 同目录放一个 `Notepad5.ini`，程序会优先用这一个。
3. 界面语言：设置 → 语言，可选「系统语言 / English / 中文(简体)」，默认「系统语言」（跟着 Windows 界面语言走）。切换后会询问是否立即重启，重启即生效；选择记在 ini 的 `UILanguage`。
4. 文件类型关联：设置 → 文件类型关联，勾选需要的扩展名（写入 `HKCU\Software\Classes`，无需管理员权限）。
5. 替换 Windows 记事本：设置 → 高级设置 → 系统集成，勾选「通过注册表替换 Windows 记事本」（有管理员权限时写 HKLM，否则写 HKCU，两种都能让 `notepad.exe` 与本程序关联）。
6. 主题：设置 → 主题风格，可选「跟随系统 / 亮色 / 暗色」。配色方案已内置在 exe 里。

## 运行时释放的文件

集成版首次启动会把内嵌的中文资源写到：

```
%LOCALAPPDATA%\Notepad5\{VER}\locale\zh-Hans\Notepad5.dll
%LOCALAPPDATA%\Notepad5\{VER}\locale\zh-Hans\matepath.dll
```

第一次用「文件 → 浏览」（Ctrl+M）或「工具 → 使用 matepath 打开文件夹」时，再把内嵌的浏览器释放到同一个版本目录：

```
%LOCALAPPDATA%\Notepad5\{VER}\matepath.exe
```

matepath 自己的 `matepath.ini` 也在这个目录。目录名带版本号，升级后写到新目录，不会捡到旧副本；已有同尺寸文件则直接复用。删掉整个 `%LOCALAPPDATA%\Notepad5\{VER}` 目录没有副作用，下次启动会重新释放。

**目录版没有这一节**：中文 DLL 与 `matepath.exe` 就在 exe 旁边，程序直接读取，`%LOCALAPPDATA%\Notepad5\{VER}` 不会被创建；但 exe 与这些文件必须放在同一个文件夹里，只拷 exe 会变成英文界面、也找不到 matepath。

想换成自己的浏览器，可在 `Notepad5.ini` 的 `[Settings2]` 里写 `filebrowser.exe=<路径>`，优先级高于内置的 matepath。

## 相对上游的改动
- 两种发布形态：集成版把英文资源编进 exe、中文资源（`Notepad5.dll`、`matepath.dll`）与 `matepath.exe` 以 RCDATA 内嵌并在启动时释放，发布包只剩一个 exe；目录版把这三者放在 exe 旁边就地读取。
- 双语言单包：设置 → 语言 可在系统语言 / English / 中文(简体) 之间切换，切换后重启生效。
- 配置默认写到 `%LOCALAPPDATA%\Notepad5\Notepad5.ini`；exe 同级存在 `Notepad5.ini` 时按便携模式优先使用。
- 修复短行小文件（64 字节以内）打开后换行丢失、整段挤成一行的问题（Scintilla 逐字节行尾扫描失效）。
- 修复标签右键「全部关闭」只关掉一个标签并残留空标签的问题。
- 每个标签右侧带 × 关闭按钮；标签最宽 240 px（按 DPI 缩放），多个标签平分缩窄、最小 64 px；右键菜单为「关闭标签 / 关闭其他标签 / 全部关闭」。
- 标签栏改为自绘，跟随暗色/亮色主题，选中标签带蓝色指示条。
- 标签栏文字改用系统界面字体（与菜单同族，字号 110%，按 DPI 缩放），关闭按钮改为矢量叉 + 悬停圆形底。
- 「高级设置」默认值：字体质量＝默认、渲染技术＝传统（GDI），不再默认走 Direct2D + ClearType。
- 「主题风格」子菜单由「语法高亮」移到「设置」下（紧跟外观），上游 12 套菜单资源（英文 + 11 种语言）同步调整。
- 修正切换标签后换行状态被重置的问题。
- 支持多标签：拖入或打开多个文件各占一个标签，可点击切换，用标签上的 × 或右键菜单关闭，切换时保留各自的编码、撤销历史与滚动位置。
- 工具栏图标整套换成 Lucide 线性图标（主程序 27 个按钮位），暗色主题下不再发灰发糊。
- 内嵌的 matepath 工具栏换成同一套线稿重画（15 个按钮位），不再是与主题脱节的旧彩色图标。
- 右键菜单文字改为「使用 Notepad5 编辑(&5)」：原串是 `Edit with Notepad&4`，名字里的 4 同时充当助记符，改名后名字变了助记符没变；上游 12 套语言资源一并修正。
- 关于对话框新增 Gitee 仓库链接（yuan71058/notepad4）。
- 暗色主题配色与各对话框的适配。
- 编码自动识别增强：无 BOM 的 GB18030 正确识别为 GB18030；与 GBK 字节重合的韩文（UHC/cp949）等经由系统字符集检测器判定，不再显示为乱码。
- 新增「文件类型关联」对话框（24 种常用扩展名，按当前用户设置）。
- 「替换 Windows 记事本」不再强制要求管理员权限。

## 已知限制

- 只提供中文、英文两种界面语言；de / fr / it / ja / ko / pl / pt-BR / ru / sl / zh-Hant 这一版不出，切换菜单里也不列出。
- Big5 与 GBK 存在大量字节重合，很短的 Big5 文本仍可能被判为 GBK；长文本会获得足够置信度并正确识别。
