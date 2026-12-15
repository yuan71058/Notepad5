# Notepad5 v26.25.6392 发布说明 / Release Notes

2026-12-15 · 中文在前，English follows.

## 中文说明

这一版把 Markdown 预览从「能用」往「好用」推了一步：**预览只跟着 Markdown 文档出现**，编辑时**不再闪屏**，**标签条不再压到预览上**，分隔条也不会被一次点击点歪。

x64 与 win32 各三套：单文件（中英合一）、中文目录版、英文目录版，共 6 个包，同一份源码。

### 本版改动

- **预览只在 Markdown 文档时出现**：打开或切到 `.md` 自动展开，切到别的文档自动收起，不会再拿 Python / C++ 源码当 Markdown 排版。手动按 `Ctrl+Alt+M` 打开非 Markdown 文档，面板只显示「当前文档不是 Markdown 文档」的提示；「查看 → 仅显示预览」在非 Markdown 文档上置灰、快捷键不响应。空白文档给的是引导示例，不会误报成「不是 Markdown」。自动收起不写进 `Notepad5.ini`，下次启动仍是正常的左右分栏。
- **预览不再闪屏**：重建预览原来是「清空 → 追加 → 光标复位」三步，每一步都会画一帧（空白、跳到底部、跳回顶部），打字时看起来一直在闪。现在整段重建期间关掉重绘，末尾只画一帧；源文本哈希与窗格列数都没变时直接跳过重建；提示文本不变也不再重画。滚动、滚轮、拖动窗格时，先冻结再一次性重绘，表格线直接落在正确位置。
- **标签条不再压到预览上**：标签条此前在隐藏状态下不参与布局（单标签、仅预览、切文档的瞬间），会带着上一次的整窗宽度回来，压在预览标题上，右侧只剩一排名叫「×」的按钮。现在标签条无论显示与否都参与布局，宽度变化后整条标签行连同子窗口一起重画，旧格子和叉不会留在预览上方。
- **单击分隔条不再把窗格点歪**：按下分隔条后移动不足 3 px 视为点击而非拖动，窗格宽度保持不变，也就不会把那个宽度写进配置。
- **预览宽度不再莫名变宽**：`PreviewWidth` 只在真正拖动分隔条时更新，之前一次误点会把约 2/3 窗宽的数值存进 `Notepad5.ini`，下次启动就「自己变大了」。
- **帮助菜单精简**：保留「最新发布版本 / 问题反馈 / 在线 Wiki / 命令行帮助 / 关于 Notepad5」，其中前三项都指向本项目的 GitHub 仓库（在线 Wiki 打开 `CODE_WIKI.md`，中英文合为一份文档，中文在前），只删掉 `项目主页` 与 `最新测试版本` 两项（中英文资源一并删除）；关于对话框的「项目地址」改为 `github.com/yuan71058/Notepad5`。readme 中英文两版同步核对了本轮的预览、标签条与帮助菜单行为。
- **代码文档中英文合并**：`CODE_WIKI.md` 一个文件同时放中文版与 `## English` 英文版，原来的 `CODE_WIKI.en.md` 删除，帮助菜单的在线 Wiki 不再按界面语言分流。

### 三套包的区别

| 包 | 界面语言 | 资源位置 |
|--|--|--|
| `win64` / `win32` | 中英合一 | 中文 DLL 与 `matepath.exe` 内嵌，首次运行释放到 `%LOCALAPPDATA%\Notepad5\26.25.6392` |
| `-zh-folder` | 简体中文 | `locale\zh-Hans\` 与 `matepath.exe` 在 exe 旁边，不写用户目录 |
| `-en-folder` | 英文 | 不带 `locale\` 目录，`matepath.exe` 在 exe 旁边 |

三套都支持便携模式（exe 同级放 `Notepad5.ini`）。

### 体积与许可

x64 单文件约 5.4 MB，x86 单文件约 5.6 MB。BSD 3-Clause 沿用上游，Scintilla 5.6.9、md4c（MIT）、Lucide（ISC）的全文都在随包的 `License.txt` 里。

### 下载

`Notepad5-v26.25.6392-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`，每包附 `SHA256SUMS.txt`。

---

## English

This release moves the Markdown preview from "it works" to "it behaves": the pane **only appears for Markdown documents**, typing **no longer flashes**, the **tab strip no longer covers the preview**, and a single click on the splitter no longer resizes the pane by accident.

Six packages per release, same source: x64 and win32, each as a bilingual single file, a Chinese folder build and an English folder build.

### What changed

- **Preview follows Markdown only**: opening or switching to a `.md` document reveals the pane, switching to anything else collapses it, so Python or C++ source is never laid out as Markdown again. Pressing `Ctrl+Alt+M` on a non-Markdown document shows a "not a Markdown document" note instead of a fake rendering, and "View → Preview Only" is greyed out there. An empty document gets the guided sample rather than that note. The automatic collapse is not persisted, so the next start is a normal split view.
- **No more flashing**: rebuilding the pane used to be clear, append, reset caret - three frames the user could see (blank, jumped to the end, jumped back to the top). The rebuild now runs with painting switched off and shows exactly one frame, and a render whose source hash and column count are unchanged is skipped entirely. Scrolling, wheeling and resizing freeze the pane first and repaint once, so the painted table borders land at the right offset.
- **Tab strip stays inside the editor column**: while hidden (single tab, preview-only, mid-switch) the strip used to keep the full-window width it had before the preview existed, then came back on top of the preview header as a row of lone close buttons. It is now laid out whether or not it is visible, and a width change repaints the whole strip row, children included, so no old frames or crosses are left behind.
- **A click on the splitter is just a click**: moving less than 3 px after pressing the splitter keeps the pane width, so a stray click cannot move the edge or persist a new width.
- **Preview width no longer grows by itself**: `PreviewWidth` is only written by a real drag; a stray click used to store roughly two thirds of the window into `Notepad5.ini`, which looked like the pane resizing itself on the next start.
- **Leaner Help menu**: *Latest Release*, *Report Issue* and *Online Wiki* stay and all point at this project's GitHub repository (Online Wiki opens `CODE_WIKI.md`, one document holding both editions, Chinese first), with *Command Line Help* and *About Notepad5* below them; only *Project Home* and *Latest Build* were dropped, from both the English and the Chinese resources. The About box's project link now reads `github.com/yuan71058/Notepad5`. Both readme editions were re-checked against the preview, tab strip and Help menu behaviour of this release.
- **One code wiki, both languages**: `CODE_WIKI.md` now carries the Chinese edition and the `## English` edition in the same file, `CODE_WIKI.en.md` is gone, and the Online Wiki entry no longer switches by UI language.

### The three builds

| Package | UI language | Where the resources live |
|--|--|--|
| `win64` / `win32` | bilingual | Chinese DLL and `matepath.exe` embedded, extracted on first run to `%LOCALAPPDATA%\Notepad5\26.25.6392` |
| `-zh-folder` | Simplified Chinese | `locale\zh-Hans\` and `matepath.exe` next to the exe, nothing written to the user profile |
| `-en-folder` | English | no `locale\` directory, `matepath.exe` next to the exe |

All three support portable mode (put `Notepad5.ini` next to the exe).

### Size and license

About 5.4 MB for the x64 single file and 5.6 MB for the x86 one. BSD 3-Clause as upstream; the full texts for Scintilla 5.6.9, md4c (MIT) and Lucide (ISC) ship in `License.txt`.

### Downloads

`Notepad5-v26.25.6392-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`, each with `SHA256SUMS.txt`.