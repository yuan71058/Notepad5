# Notepad5 v26.26.6392 发布说明 / Release Notes

2026-12-18 · 中文在前，English follows.

## 中文说明

这一版把「多标签」补成了日常顺手的样子：从资源管理器双击文件直接进新标签、标签栏空白处双击开新标签、切标签回到刚才的光标位置、关窗不保存下次也能原样恢复（含未保存内容和未命名文档）。

x64 与 win32 各三套：单文件（中英合一）、中文目录版、英文目录版，共 6 个包，同一份源码。

### 本版改动

- **在新标签页打开新文件**（「设置 → 其他设置 → 在新标签页打开新文件」，默认开启，可关闭，ini `[Settings2] OpenInNewTab`）：资源管理器双击、命令行参数、拖入文件或第二个实例打开的文件，进入已运行窗口的新标签，不再像 Notepad4 那样每个文件弹一个新窗口；已在该窗口标签里打开的文件会直接切到那个标签，不重复打开。取消勾选后恢复旧行为；命令行 `-n` 始终强制新窗口，重启（`文件 → 重新启动`）和新窗口命令不受影响。窗口里已有未保存的标签时，打开新文件／新建空白标签不再先弹「是否保存当前文档」——当前标签仍在原处保留。
- **双击标签栏空白处新建标签**（「设置 → 其他设置 → 双击标签栏空白处新建标签」，默认开启，可关闭，ini `[Settings] TabBarDoubleClickNewTab`）：双击最后一个标签右侧的空白条带开一个空白文档；点在标签本身仍是原有的双击关闭。
- **切换标签记住光标位置**（「设置 → 其他设置 → 切换标签时记住光标位置」，默认开启，可关闭，ini `[Settings] RememberCaretPosition`）：每个标签记录光标位置、选区、首个可见行和水平滚动偏移，切走再切回精确回到刚才的位置（此前 Scintilla 的视图状态是全局的，切回后光标回到文件开头）。
- **启动时恢复上次会话，含未保存内容**（「设置 → 其他设置 → 启动时恢复上次会话（含未保存内容）」，默认开启，可关闭，ini `[Settings] RestoreSession`）：关闭窗口不再逐个标签弹保存提示，所有标签——包括改过但没保存的内容和未命名文档——写入 `Session` 目录（`session.txt` 记录路径、编码、换行、光标、脏标记和每个脏标签的文本缓冲 `tab_*.bin`），下次启动原样恢复并保持「已修改」标记；恢复后按原编码保存（GBK 等 ANSI 文档不会变成 UTF-8），光标与滚动位置一并恢复。取消勾选则回到旧行为：启动只开一个空白文档，关窗时逐个标签提示保存；关闭该选项时也不会把未保存内容写进会话缓存。同一时间已有另一个 Notepad5 窗口在运行时，第二个窗口不会复制会话。
- **设置项位置**：以上四项都在「设置 → 其他设置」菜单里，勾选状态即开关，随时可关；四项均默认开启，旧配置文件里没有这些键时也按新默认值生效。

### 三套包的区别

| 包 | 界面语言 | 资源位置 |
|--|--|--|
| `win64` / `win32` | 中英合一 | 中文 DLL 与 `matepath.exe` 内嵌，首次运行释放到 `%LOCALAPPDATA%\Notepad5\26.26.6392` |
| `-zh-folder` | 简体中文 | `locale\zh-Hans\` 与 `matepath.exe` 在 exe 旁边，不写用户目录 |
| `-en-folder` | 英文 | 不带 `locale\` 目录，`matepath.exe` 在 exe 旁边 |

三套都支持便携模式（exe 同级放 `Notepad5.ini`）。

### 体积与许可

x64 单文件约 5.4 MB，x86 单文件约 5.6 MB（本版相对上一版约 +11 KB）。BSD 3-Clause 沿用上游，Scintilla 5.6.9、md4c（MIT）、Lucide（ISC）的全文都在随包的 `License.txt` 里。

### 下载

`Notepad5-v26.26.6392-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`，每包附 `SHA256SUMS.txt`。

---

## English

This release rounds out multi-tab editing: files opened from Explorer land in a new tab, double-clicking the empty tab strip opens a tab, switching tabs returns to the exact caret position, and closing the window keeps unsaved tabs for the next start (unsaved buffers and untitled documents included).

Six packages per release, same source: x64 and win32, each as a bilingual single file, a Chinese folder build and an English folder build.

### What changed

- **Open new files in a new tab** (*Settings → Other Settings → Open New Files in New Tabs*, on by default, switchable, ini `[Settings2] OpenInNewTab`): files opened by double-clicking in Explorer, from the command line, by dropping them or from a second instance go into a new tab of the running window instead of popping a new window per file like Notepad4. A file already open in a tab is brought to front instead of being duplicated. Unticking restores the old behaviour; `-n` always forces a separate window, and *Restart* / *New Window* are unaffected. Opening into a new tab or a blank tab no longer asks to save the current document first — that tab simply stays open.
- **Double-click the tab bar's empty area for a new tab** (*Settings → Other Settings → Double-click Tab Bar Empty Area to New Tab*, on by default, switchable, ini `[Settings] TabBarDoubleClickNewTab`): double-clicking the strip to the right of the last tab opens a blank document; double-clicking a tab itself still closes it.
- **Remember caret position per tab** (*Settings → Other Settings → Remember Caret Position per Tab*, on by default, switchable, ini `[Settings] RememberCaretPosition`): each tab stores its caret, selection, first visible line and horizontal scroll offset, so switching away and back lands exactly where you left off (previously Scintilla's view state was global, so the caret jumped back to the start of the file).
- **Restore last session, unsaved content included** (*Settings → Other Settings → Restore Last Session (with Unsaved Content) at Startup*, on by default, switchable, ini `[Settings] RestoreSession`): closing the window no longer prompts tab by tab; every tab — modified buffers and untitled documents included — is written to the `Session` folder (`session.txt` holds path, encoding, line ends, caret, dirty flag; each dirty tab gets a `tab_*.bin` buffer) and restored on the next start still marked modified. Saving writes back in the original encoding (ANSI/GBK files do not turn into UTF-8), and caret and scroll positions are restored too. Unticking restores the old behaviour: one blank document at startup and a save prompt for every dirty tab on exit; with the option off no unsaved content is stored in the session cache. When another Notepad5 window is already running, a second window does not duplicate the session.
- **Where the switches live**: all four are checkable entries in *Settings → Other Settings*, on by default; an older ini without these keys picks up the new defaults.

### The three builds

| Package | UI language | Where the resources live |
|--|--|--|
| `win64` / `win32` | bilingual | Chinese DLLs and `matepath.exe` embedded, unpacked to `%LOCALAPPDATA%\Notepad5\26.26.6392` on first use |
| `-zh-folder` | Simplified Chinese | `locale\zh-Hans\` and `matepath.exe` beside the exe, nothing written to `%LOCALAPPDATA%` |
| `-en-folder` | English | no `locale\` folder, `matepath.exe` beside the exe |

All three support portable mode (put `Notepad5.ini` next to the exe).

### Size and licence

x64 single-file about 5.4 MB, x86 about 5.6 MB (about +11 KB over the previous release). BSD 3-Clause as upstream; full texts of Scintilla 5.6.9, md4c (MIT) and Lucide (ISC) are in the bundled `License.txt`.

### Downloads

`Notepad5-v26.26.6392-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`, each with `SHA256SUMS.txt`.