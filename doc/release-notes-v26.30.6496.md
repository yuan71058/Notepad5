# Notepad5 v26.30.6496 发布说明 / Release Notes

2026-12-24 · 中文在前，English follows.

## 中文说明

工具栏在窄窗口下自动折行，不再把右侧图标挤出隐藏；标签栏鼠标悬停显示完整文件路径；同步修正自动更新清单来源与镜像列表。

x64 与 win32 各三套：单文件（中英合一）、中文目录版、英文目录版，共 6 个包，同一份源码。

### 本版改动

- **工具栏随窗口变窄自动折行**：工具栏启用 `TBSTYLE_WRAPABLE`，ReBar band 改为可变高度（`RBBS_VARIABLEHEIGHT`），由 `ToolbarSyncHeight()` 按折行后的工具栏高度同步 band 高度；窗口变窄时图标折成多行完整显示，拉宽后恢复单行，编辑区位置随工具栏高度同步调整。
- **标签悬停显示完整文件路径**：标签栏改用自建 Tooltip，鼠标停在标签上时在标签左下方显示该标签的完整路径（活动标签取当前文件路径，未命名标签显示「无标题」）；鼠标移开、按下或标签更新时自动隐藏。
- **自动更新配置修正**：移除已不可达的镜像 `gh.nxnow.top`、`fastgit.cc`，把返回 400 的 `ghgo.de5.net` Release 清单回退地址换成可用的 `gh-proxy.com` 地址，并补充 `ghproxy.net` 清单源；`latest.json` 同步更新为 `26.30.6496` 的 6 条资产与 SHA-256。
- **文档同步**：更新 `readme.md`、`readme.en.md`、`CODE_WIKI.md`、`doc/check-for-updates.md` 的版本号、下载包名、镜像列表与功能说明。
- 版本号更新为 `26.30.6496`（`VERSION_HASH 9698dc6`）。

### 三套包的区别

| 包 | 界面语言 | 资源位置 |
|--|--|--|
| `win64` / `win32` | 中英合一 | 中文 DLL 与 `matepath.exe` 内嵌，首次运行释放到 `%LOCALAPPDATA%\Notepad5\26.30.6496` |
| `-zh-folder` | 简体中文 | `locale\zh-Hans\` 与 `matepath.exe` 在 exe 旁边，不写用户目录 |
| `-en-folder` | 英文 | 不带 `locale\` 目录，`matepath.exe` 在 exe 旁边 |

三套都支持便携模式（exe 同级放 `Notepad5.ini`），也都支持「帮助 → 检查更新」自动更新，更新时选择与当前形态一致的包。

### 下载

`Notepad5-v26.30.6496-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`，每包附 `SHA256SUMS.txt`。更新清单为仓库根目录的 `latest.json`。

---

## English

The toolbar now wraps onto extra rows on narrow windows instead of pushing icons out of view, hovering a tab shows its full file path, and the auto-update manifest sources and mirror list are corrected.

Six packages per release, same source: x64 and win32, each as a bilingual single file, a Chinese folder build and an English folder build.

### What changed

- **Toolbar wraps with the window width**: the toolbar enables `TBSTYLE_WRAPABLE` and the ReBar band is variable-height (`RBBS_VARIABLEHEIGHT`); `ToolbarSyncHeight()` syncs the band height with the wrapped toolbar height. Icons fold onto extra rows on narrow windows and return to one row when widened, with the editor area following the toolbar height.
- **Full path on tab hover**: the tab strip now uses a custom tooltip that shows the tab's complete path under its lower-left corner while hovering (the active tab uses the current file path, untitled tabs show "Untitled"); it hides when the mouse leaves, a button is pressed or tabs are updated.
- **Auto-update configuration fixes**: removed the unreachable mirrors `gh.nxnow.top` and `fastgit.cc`, replaced the `ghgo.de5.net` release-manifest fallback that returned 400 with the working `gh-proxy.com` URL, and added `ghproxy.net` as a manifest source; `latest.json` now lists the six `26.30.6496` assets with fresh SHA-256 values.
- **Documentation**: updated `readme.md`, `readme.en.md`, `CODE_WIKI.md` and `doc/check-for-updates.md` with the new version, package names, mirror list and feature notes.
- Version bumped to `26.30.6496` (`VERSION_HASH 9698dc6`).

### The three builds

| Package | UI language | Where the resources live |
|--|--|--|
| `win64` / `win32` | bilingual | Chinese DLLs and `matepath.exe` embedded, unpacked to `%LOCALAPPDATA%\Notepad5\26.30.6496` on first use |
| `-zh-folder` | Simplified Chinese | `locale\zh-Hans\` and `matepath.exe` beside the exe, nothing written to `%LOCALAPPDATA%` |
| `-en-folder` | English | no `locale\` folder, `matepath.exe` beside the exe |

All three support portable mode (put `Notepad5.ini` next to the exe) and Help → Check for Updates, selecting the package that matches the running build shape.

### Downloads

`Notepad5-v26.30.6496-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`, each with `SHA256SUMS.txt`. The update manifest is `latest.json` in the repository root.