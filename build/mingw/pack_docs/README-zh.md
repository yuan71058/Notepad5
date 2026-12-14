# Notepad5 {VER}

Windows 文本编辑器，基于 zufuliu/notepad4 r6392，带暗色主题、编码探测增强与 Markdown 预览。

## 本包内容

| 文件 | 说明 |
| --- | --- |
| `Notepad5.exe` | 主程序（英文目录版不含中文资源） |
| `License.txt` | 许可证 |
| `说明.md` / `README.md` | 中文 / 英文说明 |
| `SHA256SUMS.txt` | 本包校验值 |
| `matepath.exe`、`locale\zh-Hans\*.dll` | 仅目录版有；单文件版把这三者编进 exe |

## 使用

1. 放到任意目录双击运行，不需要安装。
2. 设置存在 `%LOCALAPPDATA%\Notepad5\Notepad5.ini`（退出时写入），删掉即恢复默认。
3. 界面语言：设置 → 语言（系统语言 / English / 中文），重启生效。
4. 文件类型关联、替换系统记事本、主题风格：设置菜单里各自有对应项。

## 便携与运行时文件

- **想便携**：在 exe 同目录放一个 `Notepad5.ini`，程序优先用它；此时内嵌资源、自动保存、崩溃恢复、会话都落在程序目录，不写 `%LOCALAPPDATA%`。
- **单文件版**首次启动把内嵌的中文 DLL 与 `matepath.exe` 释放到 `%LOCALAPPDATA%\Notepad5\{VER}\`，删掉该目录下次会重建。
- **目录版**不写用户目录：中文 DLL 与 `matepath.exe` 从 exe 旁边读取，搬家要整目录一起搬。

## 本版重点改动

- **Markdown 预览（Ctrl+Alt+M）**：解析交给 md4c（CommonMark + GFM），表格、删除线、任务列表、自动链接都能认；表格画成实线框线网格，任务列表显示 ☐ / ☑。
- **多标签 + 全部保存**：文件菜单 / 工具栏 / `Ctrl+Alt+Shift+S` 一次保存所有改动过的标签。
- **便携模式修好**：exe 同级有 `Notepad5.ini` 时不再在 `%LOCALAPPDATA%` 建目录。
- **查找替换勾选项重启后保留**；编辑器右键首项为「打开链接」。
- 界面：标签栏自绘并跟随明暗主题、工具栏 Lucide 线性图标、暗色配色适配。
- 编码识别增强：无 BOM 的 GB18030、与 GBK 重合的韩文不再乱码。

## 已知限制

- 只有中文、英文两种界面语言。
- 很短的 Big5 文本仍可能判为 GBK（字节重合），长文本可正确识别。
- 预览里的图片只显示 `[alt] 路径`，代码围栏不做语法高亮。
