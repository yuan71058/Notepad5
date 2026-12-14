# Notepad5 v26.22.6392 发布说明 / Release Notes

2026-12-14 · 中文在前，English follows.

## 中文说明

这一版补两处用起来就会碰到的细节：**标签可以用鼠标中间键、双击关掉**，以及**启动时打开什么**可以自己选——默认开一个空白文档，想接上次的活就勾一个开关。

x64 与 win32 各三套：单文件（中英合一）、中文目录版、英文目录版，共 6 个包，同一份源码。

### 本版改动

- **双击 / 中键关闭标签**：指针在标签上双击，或按鼠标中键，直接关掉那个标签；有未保存内容照常提示。点 `×` 不会误伤相邻标签（连点 500 ms 内不再响应双击关闭）。
- **启动行为可选**：「设置 → 其他设置 → 启动时恢复上次的文档」。默认**不勾**，启动就是一个空白文档；勾上后下次启动恢复上次关闭时的全部标签，并回到当时的活动标签。
- 关窗时仍会写会话记录，所以打开开关后**下一次启动立刻生效**，不用先跑一轮。
- **右键「打开链接」按需出现**：光标下的词或选中的文字确实是链接、本地路径、文件夹、邮箱或 `www.` 时才有这一项，纯文字上右键直接从「撤销」开始。

### 三套包的区别

| 包 | 界面语言 | 资源位置 |
|--|--|--|
| `win64` / `win32` | 中英合一 | 中文 DLL 与 `matepath.exe` 内嵌，首次运行释放到 `%LOCALAPPDATA%\Notepad5\26.22.6392` |
| `-zh-folder` | 简体中文 | `locale\zh-Hans\` 与 `matepath.exe` 在 exe 旁边，不写用户目录 |
| `-en-folder` | 英文 | 不带 `locale\` 目录，`matepath.exe` 在 exe 旁边 |

三套都支持便携模式（exe 同级放 `Notepad5.ini`）。

### 体积与许可

x64 单文件 5,394,944 字节，x86 单文件 5,596,160 字节。BSD 3-Clause 沿用上游，Scintilla 5.6.9、md4c（MIT）、Lucide（ISC）的全文都在随包的 `License.txt` 里。

### 下载

`Notepad5-v26.22.6392-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`，每包附 `SHA256SUMS.txt`。

---

## English

This release fills in two everyday details: **tabs can be closed with a middle click or a double click**, and **what a start opens** is now a choice — a blank document by default, or the last session if you tick the switch.

Three packages per architecture (x64 / win32): single-file (both languages), Chinese folder, English folder — six packages from one source.

### What's new

- **Close a tab with a double click or the middle button**: the tab under the pointer closes, and a dirty document still prompts. The `×` never closes a neighbour by accident (double-click closing is ignored for 500 ms after a mouse close).
- **Startup behaviour is a setting**: *Settings → Other Settings → Restore Last Session at Startup*. Unticked by default, so a start is a blank document; ticked, the next start brings back every tab that was open when the last window closed, with the same active tab.
- The session file is still written on exit, so turning the switch on **takes effect on the very next start**.
- **"Open Link" appears only when it can act**: the row is there when the word under the caret or the selection really is a link, local path, folder, e-mail address or `www.` name; right-clicking plain text starts at Undo.

### The three packages

| Package | UI language | Resources |
|--|--|--|
| `win64` / `win32` | both | Chinese DLLs and `matepath.exe` embedded, unpacked to `%LOCALAPPDATA%\Notepad5\26.22.6392` on first run |
| `-zh-folder` | Simplified Chinese | `locale\zh-Hans\` and `matepath.exe` beside the exe; nothing written to the user profile |
| `-en-folder` | English | no `locale\` folder; `matepath.exe` beside the exe |

All three support portable mode (a `Notepad5.ini` beside the exe).

### Size and licence

x64 single-file 5,394,944 bytes, x86 single-file 5,596,160 bytes. BSD 3-Clause inherited from upstream; the full texts of Scintilla 5.6.9, md4c (MIT) and Lucide (ISC) ship in `License.txt`.

### Downloads

`Notepad5-v26.22.6392-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`; each ships `SHA256SUMS.txt`.