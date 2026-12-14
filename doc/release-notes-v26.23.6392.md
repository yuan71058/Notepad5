# Notepad5 v26.23.6392 发布说明 / Release Notes

2026-12-14 · 中文在前，English follows.

## 中文说明

这一版只修一处：**右键菜单的「打开链接」不再无条件出现**。

x64 与 win32 各三套：单文件（中英合一）、中文目录版、英文目录版，共 6 个包，同一份源码。

### 本版改动

- **「打开链接」按需出现**：只有当光标下的词、选中的文字或 `#锚点` 确实是个链接、本地路径、文件夹、邮箱或 `www.` 时，右键菜单第一行才有这一项；纯文字上右键直接从「撤销」开始，不再留一项点了没反应的东西。
- 判定与点击行为同源（同一段解析代码干跑一遍），所以「有这一项」就意味着点下去一定能打开。

### 三套包的区别

| 包 | 界面语言 | 资源位置 |
|--|--|--|
| `win64` / `win32` | 中英合一 | 中文 DLL 与 `matepath.exe` 内嵌，首次运行释放到 `%LOCALAPPDATA%\Notepad5\26.23.6392` |
| `-zh-folder` | 简体中文 | `locale\zh-Hans\` 与 `matepath.exe` 在 exe 旁边，不写用户目录 |
| `-en-folder` | 英文 | 不带 `locale\` 目录，`matepath.exe` 在 exe 旁边 |

三套都支持便携模式（exe 同级放 `Notepad5.ini`）。

### 下载

`Notepad5-v26.23.6392-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`，每包附 `SHA256SUMS.txt`。

---

## English

One fix in this release: **"Open Link" no longer sits in the right-click menu unconditionally**.

Three packages per architecture (x64 / win32): single-file (both languages), Chinese folder, English folder — six packages from one source.

### What's new

- **Open Link appears only when it can act**: the first row is there when the word under the caret, the selection or an `#anchor` really is a link, local path, folder, e-mail address or `www.` name. Right-clicking plain text now starts at Undo instead of offering an entry that does nothing.
- The test runs the same resolution code the click would, so "the row is there" means "clicking it opens something".

### The three packages

| Package | UI language | Resources |
|--|--|--|
| `win64` / `win32` | both | Chinese DLLs and `matepath.exe` embedded, unpacked to `%LOCALAPPDATA%\Notepad5\26.23.6392` on first run |
| `-zh-folder` | Simplified Chinese | `locale\zh-Hans\` and `matepath.exe` beside the exe; nothing written to the user profile |
| `-en-folder` | English | no `locale\` folder; `matepath.exe` beside the exe |

All three support portable mode (a `Notepad5.ini` beside the exe).

### Downloads

`Notepad5-v26.23.6392-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`; each ships `SHA256SUMS.txt`.