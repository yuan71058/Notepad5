# Notepad5 v26.28.6496 发布说明 / Release Notes

2026-12-22 · 中文在前，English follows.

## 中文说明

新增「帮助 → 检查更新」，并合入上游 r6496 的 HTML/CSS 关键字表、Scintilla 5.7.0 小补丁与暗色模式白闪等修复。

x64 与 win32 各三套：单文件（中英合一）、中文目录版、英文目录版，共 6 个包，同一份源码。

### 本版改动

- **新增「帮助 → 检查更新(&U)...」自动更新**：从 Notepad5 仓库的 `latest.json` 读取更新清单，多镜像获取；按数字段比较版本（当前版本 `26.28.6496`）；自动选择当前架构的单文件包；支持断点续传、取消、重试；强制 SHA-256 校验；校验通过后由独立脚本等待退出、备份替换 `Notepad5.exe`，失败自动回滚并重启。程序目录不可写时会提前拦截提示。
- **同步 HTML / CSS 关键字表**：更新到 2026-12 的 CSS 属性表和 HTML 属性表，补充 `customelementregistry`、`switch`、`display-visibility`、`pointer-timeline` 等新属性高亮。
- **Scintilla 升级到 5.7.0**：包含 `LexAutoIt3` 折叠判断修正、DirectWrite 文字测量简化等少量改动；保留本地自定义 `CellBuffer` 换行处理。
- **暗色模式修复**：主窗口背景笔刷与启动/最大化白闪修复；Rebar 与状态栏改用 `WM_ERASEBKGND` 绘制背景；对话框 `WM_DRAWITEM` 颜色映射优化；暗色主题刷新只处理本程序窗口，避免误处理 IME 窗口。
- **编码识别修复**：GBK 双语 conf 不再被误判为 Windows-1254；ANSI 校验通过时 MLang 只接受 CJK 双字节候选。
- 版本号更新为 `26.28.6496`（`VERSION_HASH f67bde2`），并设置 `latest.json` 更新清单与发布包 SHA-256。

### 三套包的区别

| 包 | 界面语言 | 资源位置 |
|--|--|--|
| `win64` / `win32` | 中英合一 | 中文 DLL 与 `matepath.exe` 内嵌，首次运行释放到 `%LOCALAPPDATA%\Notepad5\26.28.6496` |
| `-zh-folder` | 简体中文 | `locale\zh-Hans\` 与 `matepath.exe` 在 exe 旁边，不写用户目录 |
| `-en-folder` | 英文 | 不带 `locale\` 目录，`matepath.exe` 在 exe 旁边 |

三套都支持便携模式（exe 同级放 `Notepad5.ini`）。

### 体积与许可

x64 单文件约 5.4 MB，x86 单文件约 5.7 MB。BSD 3-Clause 沿用上游，Scintilla 5.7.0、md4c（MIT）、Lucide（ISC）的全文都在随包的 `License.txt` 里。

### 下载

`Notepad5-v26.28.6496-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`，每包附 `SHA256SUMS.txt`。更新清单为仓库根目录的 `latest.json`。

---

## English

Adds **Help → Check for Updates**, and merges selected upstream r6496 updates: the 2026-12 HTML/CSS keyword tables, the small Scintilla 5.7.0 patch, and dark-mode white-flash and background fixes.

Six packages per release, same source: x64 and win32, each as a bilingual single file, a Chinese folder build and an English folder build.

### What changed

- **New Help → Check for Updates**: fetches `latest.json` from the Notepad5 repository through multiple mirrors; compares version numbers numerically (current version `26.28.6496`); selects the single-file package for the running architecture; supports resumable downloads, cancel and retry; enforces SHA-256 verification; after verification a detached script waits for exit, backs up and replaces `Notepad5.exe`, rolls back on failure and restarts. A read-only program folder is rejected before exit.
- **HTML / CSS keyword updates**: refreshed to the 2026-12 CSS property list and HTML attribute list, adding highlighting for `customelementregistry`, `switch`, `display-visibility`, `pointer-timeline` and related keywords.
- **Scintilla 5.7.0**: small update including the `LexAutoIt3` folding length fix and DirectWrite measurement simplification; the local `CellBuffer` line-ending customisation is preserved.
- **Dark-mode fixes**: main-window background brush fixes startup/maximize white flashes; Rebar and status bar now erase their background via `WM_ERASEBKGND`; `WM_DRAWITEM` dialog colour mapping was refined; dark-theme refresh now only touches this application's windows instead of IME windows.
- **Encoding detection fix**: GBK bilingual `.conf` files are no longer misdetected as Windows-1254; when ANSI validation passes, MLang only accepts CJK double-byte candidates.
- Version bumped to `26.28.6496` (`VERSION_HASH f67bde2`), with the `latest.json` update manifest and release package SHA-256 values configured.

### The three builds

| Package | UI language | Where the resources live |
|--|--|--|
| `win64` / `win32` | bilingual | Chinese DLLs and `matepath.exe` embedded, unpacked to `%LOCALAPPDATA%\Notepad5\26.28.6496` on first use |
| `-zh-folder` | Simplified Chinese | `locale\zh-Hans\` and `matepath.exe` beside the exe, nothing written to `%LOCALAPPDATA%` |
| `-en-folder` | English | no `locale\` folder, `matepath.exe` beside the exe |

All three support portable mode (put `Notepad5.ini` next to the exe).

### Size and licence

x64 single-file about 5.4 MB, x86 about 5.7 MB. BSD 3-Clause as upstream; full texts of Scintilla 5.7.0, md4c (MIT) and Lucide (ISC) are in the bundled `License.txt`.

### Downloads

`Notepad5-v26.28.6496-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`, each with `SHA256SUMS.txt`. The update manifest is `latest.json` in the repository root.