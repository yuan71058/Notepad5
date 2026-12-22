# Notepad5 v26.29.6496 发布说明 / Release Notes

2026-12-22 · 中文在前，English follows.

## 中文说明

「检查更新」新增目录版自动更新支持：目录版会下载对应的目录版 zip，整包解压替换运行文件并保留用户配置；`latest.json` 同步补全 6 个资产。

x64 与 win32 各三套：单文件（中英合一）、中文目录版、英文目录版，共 6 个包，同一份源码。

### 本版改动

- **目录版自动更新**：清单资产新增 `variant` 字段（`single` / `folder-zh` / `folder-en`），程序按当前构建形态选择对应安装包；旧清单没有 `variant` 时仍按文件名规则兼容单文件版。x64 / win32 的 6 个包全部列入 `latest.json`。
- **目录版整包解压替换**：校验 zip 路径（拒绝绝对路径与 `..` 穿越）和必需文件（`Notepad5.exe`、`matepath.exe`，中文目录版还需 `locale\zh-Hans\Notepad5.dll`）后整包解压；用 `Notepad5.update-backup.<PID>` 备份旧文件并逐个替换，任一步失败按逆序回滚，最多重试 10 次。
- **保留用户配置**：目录版更新只替换 zip 内的文件，不触碰 `Notepad5.ini`、`matepath.ini` 和用户自己放在目录里的其他文件；单文件版仍只替换 `Notepad5.exe`。
- **文档同步**：更新 `doc/check-for-updates.md`、`readme.md`、`readme.en.md` 与 `CODE_WIKI.md`，补充 `variant` 规则、目录版替换流程、发布步骤与排查说明。
- 版本号更新为 `26.29.6496`（`VERSION_HASH f67bde2`），并更新 `latest.json` 的 6 条资产及 SHA-256。

### 三套包的区别

| 包 | 界面语言 | 资源位置 |
|--|--|--|
| `win64` / `win32` | 中英合一 | 中文 DLL 与 `matepath.exe` 内嵌，首次运行释放到 `%LOCALAPPDATA%\Notepad5\26.29.6496` |
| `-zh-folder` | 简体中文 | `locale\zh-Hans\` 与 `matepath.exe` 在 exe 旁边，不写用户目录 |
| `-en-folder` | 英文 | 不带 `locale\` 目录，`matepath.exe` 在 exe 旁边 |

三套都支持便携模式（exe 同级放 `Notepad5.ini`），也都支持「帮助 → 检查更新」自动更新，更新时选择与当前形态一致的包。

### 下载

`Notepad5-v26.29.6496-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`，每包附 `SHA256SUMS.txt`。更新清单为仓库根目录的 `latest.json`。

---

## English

Adds automatic updates for the folder builds: folder packages download the matching folder zip, replace the runtime files as a full package while preserving user configuration, and `latest.json` now lists all six assets.

Six packages per release, same source: x64 and win32, each as a bilingual single file, a Chinese folder build and an English folder build.

### What changed

- **Folder auto-update**: manifest assets gained a `variant` field (`single` / `folder-zh` / `folder-en`) and the updater picks the package matching the running build shape; manifests without `variant` still fall back to the legacy filename rules for single-file assets. All six x64 / win32 packages are listed in `latest.json`.
- **Full-package replacement for folders**: zip entry paths are validated (absolute paths and `..` traversal rejected) and required files checked (`Notepad5.exe`, `matepath.exe`, plus `locale\zh-Hans\Notepad5.dll` for `folder-zh`), then the package is unpacked; old files are backed up under `Notepad5.update-backup.<PID>` and replaced one by one, rolling back in reverse order on failure with up to 10 attempts.
- **User settings preserved**: folder updates only replace files present in the zip and never touch `Notepad5.ini`, `matepath.ini` or other user files in the folder; single-file updates still replace only `Notepad5.exe`.
- **Documentation**: updated `doc/check-for-updates.md`, `readme.md`, `readme.en.md` and `CODE_WIKI.md` with the `variant` rules, folder replacement flow, release steps and troubleshooting.
- Version bumped to `26.29.6496` (`VERSION_HASH f67bde2`), with `latest.json` assets and SHA-256 values updated for all six packages.

### The three builds

| Package | UI language | Where the resources live |
|--|--|--|
| `win64` / `win32` | bilingual | Chinese DLLs and `matepath.exe` embedded, unpacked to `%LOCALAPPDATA%\Notepad5\26.29.6496` on first use |
| `-zh-folder` | Simplified Chinese | `locale\zh-Hans\` and `matepath.exe` beside the exe, nothing written to `%LOCALAPPDATA%` |
| `-en-folder` | English | no `locale\` folder, `matepath.exe` beside the exe |

All three support portable mode (put `Notepad5.ini` next to the exe) and Help → Check for Updates, selecting the package that matches the running build shape.

### Downloads

`Notepad5-v26.29.6496-win64.zip` / `-win64-zh-folder.zip` / `-win64-en-folder.zip` / `-win32.zip` / `-win32-zh-folder.zip` / `-win32-en-folder.zip`, each with `SHA256SUMS.txt`. The update manifest is `latest.json` in the repository root.