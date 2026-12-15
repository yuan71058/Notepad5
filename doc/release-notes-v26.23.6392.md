# Notepad5 v26.23.6392 发布说明 / Release Notes

2026-12-15 · 中文在前，English follows.

## 中文说明

这一版专治 Markdown 预览「不好用」的三件事：**窗格宽度终于能随手拖**，**表格跟着窗格一起重排、网格线不再乱**，还多了一个 **只看预览** 的模式。

x64 与 win32 各三套：单文件（中英合一）、中文目录版、英文目录版，共 6 个包，同一份源码。

### 本版改动

- **分隔条能拖动了**：之前给预览宽度设了 900 dip 的硬上限，分隔条又被编辑器、预览两块窗格各盖住一半，实际只剩几像素可以抓。现在分隔条是独立的 8 dip 沟槽（暗色主题自动换成深色），整条都能点中，编辑器保留 160 dip 最小宽度，预览想拖多宽就多宽，松手即重排。
- **表格随窗宽重排**：预览里的表格按窗格宽度重新分配列宽（按自然宽度等比拉伸或收缩），单元格太挤就按字符边界截断并以「…」收尾，一行永远是一行——折行正是原来网格线错位的根源。
- **网格线不再乱**：框线改按单元格格坐标绘制（不再跟着字形位置走），行距取相邻两行的真实间距，竖线贯通行间、不再是一段段短划线；窗口放大缩小、拖动边框后 120 ms 防抖重渲染，列宽变了网格立刻跟上。
- **列宽按 UTF-8 实际字宽计算**：中文算 2 格、制表框线算 1 格，中英混排时列分隔符的位置不再逐行漂移。
- **新增「仅显示预览」**：`Ctrl+Alt+Shift+M`（也可用预览右键菜单或「查看」菜单）把编辑器和标签条收起来，预览占满整窗；再按一次回到左右分栏。开关记在 `Notepad5.ini` 的 `PreviewOnly` 里，下次启动照旧。多文档切换仍可用 `Ctrl+Tab`。

### 三套包的区别

| 包 | 界面语言 | 资源位置 |
|--|--|--|
| `win64` / `win32` | 中英合一 | 中文 DLL 与 `matepath.exe` 内嵌，首次运行释放到 `%LOCALAPPDATA%\Notepad5\26.23.6392` |
| `-zh-folder` | 简体中文 | `locale\zh-Hans\` 与 `matepath.exe` 在 exe 旁边，不写用户目录 |
| `-en-folder` | 英文 | 不带 `locale\` 目录，`matepath.exe` 在 exe 旁边 |

三套都支持便携模式（exe 同级放 `Notepad5.ini`）。

### 体积与许可

x64 单文件 5,399,040 字节，x86 单文件 5,600,256 字节。BSD 3-Clause 沿用上游，Scintilla 5.6.9、md4c（MIT）、Lucide（ISC）的全文都在随包的 `License.txt` 里。

### 下载

`Notepad5-v26.23.6392-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`，每包附 `SHA256SUMS.txt`。

---

## English

This release fixes the three things that made the Markdown preview awkward: **the pane can finally be dragged to any width**, **tables re-flow with the pane instead of tearing**, and there is a new **preview-only** mode.

Three packages per architecture (x64 / win32): single-file (both languages), Chinese folder, English folder — six packages from one source.

### What's new

- **The splitter drags**: the preview width used to be capped at 900 dip, and the splitter sat half under the editor and half under the preview, leaving only a few pixels to grab. It is now its own 8 dip groove (a darker one in the dark theme) that can be grabbed anywhere along its length. The editor keeps a 160 dip minimum, the preview takes whatever width you give it, and the layout settles as soon as you let go.
- **Tables re-flow with the window**: the preview redistributes column widths over the pane width (scaling natural widths up or down), and a cell that no longer fits is cut at a character boundary and ended with an ellipsis. A row is always one row — wrapping is what used to knock the grid out of place.
- **The grid stays put**: borders are painted on the cell grid instead of on glyph positions, the row pitch is taken from the real distance to the next line, and vertical strokes run through the row boundaries instead of reading as dashes. Window resizes and splitter drags re-render after a 120 ms debounce, so the grid follows the new column widths.
- **Column widths follow real UTF-8 widths**: CJK counts as two cells and box-drawing characters as one, so cell separators no longer drift from row to row in mixed text.
- **Preview only**: `Ctrl+Alt+Shift+M` (also in the preview context menu and the View menu) hides the editor and the tab strip so the preview fills the window; press it again for side-by-side. The state is stored as `PreviewOnly` in `Notepad5.ini`. `Ctrl+Tab` still switches documents.

### The three packages

| Package | UI language | Resources |
|--|--|--|
| `win64` / `win32` | both | Chinese DLLs and `matepath.exe` embedded, unpacked to `%LOCALAPPDATA%\Notepad5\26.23.6392` on first run |
| `-zh-folder` | Simplified Chinese | `locale\zh-Hans\` and `matepath.exe` beside the exe; nothing written to the user profile |
| `-en-folder` | English | no `locale\` folder; `matepath.exe` beside the exe |

All three support portable mode (a `Notepad5.ini` beside the exe).

### Size and licence

x64 single-file 5,399,040 bytes, x86 single-file 5,600,256 bytes. BSD 3-Clause inherited from upstream; the full texts of Scintilla 5.6.9, md4c (MIT) and Lucide (ISC) ship in `License.txt`.

### Downloads

`Notepad5-v26.23.6392-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`; each ships `SHA256SUMS.txt`.