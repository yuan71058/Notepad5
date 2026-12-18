# Notepad5 v26.27.6392 发布说明 / Release Notes

2026-12-18 · 中文在前，English follows.

## 中文说明

v26.26 多标签改动的两处修正：单文件打开也显示标签栏；真实鼠标双击标签栏空白处可以新建空白标签。

x64 与 win32 各三套：单文件（中英合一）、中文目录版、英文目录版，共 6 个包，同一份源码。

### 本版改动

- **只打开一个文件也显示标签栏**：此前标签栏要第二个标签出现才显示，单文件窗口看不到标签栏、也没有空白区可双击；现在标签栏始终显示（单文件也带标签页），双击空白处随时新建标签。
- **修正双击标签栏空白处不新建标签**：系统标签控件对最后一个标签右侧空白区的命中测试返回「透明」，真实鼠标点击被转给父窗口，子类收不到双击消息（此前只有直接发消息的自动化测试能通过）；现在标签栏子类把自己的整个客户区认领为可点击区域，真实双击空白处即可新建空白标签。双击标签本身关闭标签的行为不变。
- 其余同 v26.26.6392：在新标签页打开新文件、切换标签记住光标、启动恢复上次会话（含未保存内容），四项开关都在「设置 → 其他设置」，可随时关闭。

### 三套包的区别

| 包 | 界面语言 | 资源位置 |
|--|--|--|
| `win64` / `win32` | 中英合一 | 中文 DLL 与 `matepath.exe` 内嵌，首次运行释放到 `%LOCALAPPDATA%\Notepad5\26.27.6392` |
| `-zh-folder` | 简体中文 | `locale\zh-Hans\` 与 `matepath.exe` 在 exe 旁边，不写用户目录 |
| `-en-folder` | 英文 | 不带 `locale\` 目录，`matepath.exe` 在 exe 旁边 |

三套都支持便携模式（exe 同级放 `Notepad5.ini`）。

### 体积与许可

x64 单文件约 5.4 MB，x86 单文件约 5.6 MB。BSD 3-Clause 沿用上游，Scintilla 5.6.9、md4c（MIT）、Lucide（ISC）的全文都在随包的 `License.txt` 里。

### 下载

`Notepad5-v26.27.6392-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`，每包附 `SHA256SUMS.txt`。

---

## English

Two fixes for the v26.26 multi-tab changes: the tab strip now shows with a single file open, and a real mouse double-click on its empty area creates a blank tab.

Six packages per release, same source: x64 and win32, each as a bilingual single file, a Chinese folder build and an English folder build.

### What changed

- **Tab strip visible with one file**: previously it only appeared once a second tab existed, so a single-file window had no strip and no empty area to double-click; it is now always shown, and double-clicking the blank area adds a tab at any time.
- **Fix: double-clicking the empty tab strip did not create a tab**: the system tab control reports the area right of the last tab as transparent in hit testing, so real mouse clicks were routed to the parent window and the subclass never saw the double-click message (only direct-message automated tests had passed). The tab subclass now claims its whole client area for hit testing, so a real double-click opens a blank tab. Double-clicking a tab itself still closes it.
- Everything else as in v26.26.6392: open new files in a new tab, remember caret per tab, restore the last session at startup (unsaved content included); all four switches live in *Settings → Other Settings*.

### The three builds

| Package | UI language | Where the resources live |
|--|--|--|
| `win64` / `win32` | bilingual | Chinese DLLs and `matepath.exe` embedded, unpacked to `%LOCALAPPDATA%\Notepad5\26.27.6392` on first use |
| `-zh-folder` | Simplified Chinese | `locale\zh-Hans\` and `matepath.exe` beside the exe, nothing written to `%LOCALAPPDATA%` |
| `-en-folder` | English | no `locale\` folder, `matepath.exe` beside the exe |

All three support portable mode (put `Notepad5.ini` next to the exe).

### Size and licence

x64 single-file about 5.4 MB, x86 about 5.6 MB. BSD 3-Clause as upstream; full texts of Scintilla 5.6.9, md4c (MIT) and Lucide (ISC) are in the bundled `License.txt`.

### Downloads

`Notepad5-v26.27.6392-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`, each with `SHA256SUMS.txt`.