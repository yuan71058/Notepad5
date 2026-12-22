# Notepad5 检查更新（自动更新）说明

本文档说明「帮助 → 检查更新(&U)...」的配置、更新清单格式、发布流程和排查方法。实现位于 `src/UpdateChecker.cpp` / `src/UpdateChecker.h`，入口命令为 `src/resource.h` 的 `IDM_HELP_CHECK_UPDATE`（在 `src/Notepad4.cpp` 中处理）。

## 1. 功能入口与行为

- 菜单位置：**帮助 → 检查更新(&U)...**。
- 对话框阶段：
  1. 检查中：依次请求更新清单，取消即结束。
  2. 已是最新版本：显示当前版本号，只保留「关闭」。
  3. 发现新版本：显示远程版本、当前版本、包大小、更新说明，可点击「下载」或「取消」。
  4. 下载中：显示进度条，可取消；下载完成后进入「准备安装」状态。
  5. 准备完成：点击「重启并更新」，程序退出后由独立脚本替换运行文件并重新启动。
  6. 检查或下载失败：显示错误原因，可点击「重试」。
- 当前版本来自 `src/VersionRev.h`（`VERSION_FILEVERSION`，例如 `26.29.6496`）。
- 检查更新不会修改任何设置或用户数据；替换前会检查 `Notepad5.exe` 所在目录是否可写，不可写时在退出前提示（不会自动提权）。

## 2. 更新源与清单地址

程序内置的清单地址定义在 `src/UpdateChecker.cpp` 的 `kUpdateManifestUrls`，按顺序尝试，成功解析出一个合法清单后立即停止：

1. `https://ghgo.de5.net/raw.githubusercontent.com/yuan71058/Notepad5/main/latest.json`
2. `https://gh-proxy.com/raw.githubusercontent.com/yuan71058/Notepad5/main/latest.json`
3. `https://www.gh-proxy.cn/github/raw.githubusercontent.com/yuan71058/Notepad5/main/latest.json`
4. `https://gh.nxnow.top/raw.githubusercontent.com/yuan71058/Notepad5/main/latest.json`
5. `https://raw.githubusercontent.com/yuan71058/Notepad5/main/latest.json`
6. `https://ghgo.de5.net/github.com/yuan71058/Notepad5/releases/latest/download/latest.json`
7. `https://github.com/yuan71058/Notepad5/releases/latest/download/latest.json`
8. `https://gitee.com/yuan71058/notepad4/raw/main/latest.json`（Gitee 备源）

说明：

- `latest.json` 放在 **`yuan71058/Notepad5` 仓库根目录的 `main` 分支**，同时建议作为每个 GitHub Release 的附件上传一份，供第 6、7 条回退地址使用。
- 对 `raw.githubusercontent.com` 与 `gitee.com/` 的清单地址会自动追加 `?t=<Unix 时间戳>`（或 `&t=...`）避免 CDN 缓存旧清单；第 6、7 条 Release 地址不追加。
- 清单响应体上限 512 KiB，按 UTF-8 解析，允许带 BOM。
- 调试 / 测试可用环境变量 `NOTEPAD5_UPDATE_MANIFEST_URL` 覆盖全部内置地址（只使用该地址，不再遍历内置列表）：
  ```powershell
  $env:NOTEPAD5_UPDATE_MANIFEST_URL = 'http://127.0.0.1:8765/latest.json'
  .\Notepad5.exe
  ```
  该变量只应在本地测试时设置，正式用户环境不要设置。只支持 `http://` / `https://`，不支持 `file://`。

## 3. `latest.json` 格式

仓库根目录的 `latest.json` 需要列出发布的全部 6 个包（x64 / win32 × `single` / `folder-zh` / `folder-en`）。示例（发布新版本时替换版本号、URL、SHA-256 和大小）：

```json
{
  "app": "notepad5",
  "version": "26.29.6496",
  "channel": "stable",
  "tag": "v26.29.6496",
  "notes": "本次更新说明，支持多行文本",
  "assets": [
    {
      "name": "Notepad5-v26.29.6496-win64.zip",
      "platform": "win-x64",
      "variant": "single",
      "url": "https://github.com/yuan71058/Notepad5/releases/download/v26.29.6496/Notepad5-v26.29.6496-win64.zip",
      "sha256": "64 位十六进制 SHA-256（小写或大写均可）",
      "size": 1868445
    },
    {
      "name": "Notepad5-v26.29.6496-win64-zh-folder.zip",
      "platform": "win-x64",
      "variant": "folder-zh",
      "url": "https://github.com/yuan71058/Notepad5/releases/download/v26.29.6496/Notepad5-v26.29.6496-win64-zh-folder.zip",
      "sha256": "64 位十六进制 SHA-256",
      "size": 1869379
    },
    {
      "name": "Notepad5-v26.29.6496-win64-en-folder.zip",
      "platform": "win-x64",
      "variant": "folder-en",
      "url": "https://github.com/yuan71058/Notepad5/releases/download/v26.29.6496/Notepad5-v26.29.6496-win64-en-folder.zip",
      "sha256": "64 位十六进制 SHA-256",
      "size": 1773402
    },
    {
      "name": "Notepad5-v26.29.6496-win32.zip",
      "platform": "win-x86",
      "variant": "single",
      "url": "https://github.com/yuan71058/Notepad5/releases/download/v26.29.6496/Notepad5-v26.29.6496-win32.zip",
      "sha256": "64 位十六进制 SHA-256",
      "size": 2005842
    },
    {
      "name": "Notepad5-v26.29.6496-win32-zh-folder.zip",
      "platform": "win-x86",
      "variant": "folder-zh",
      "url": "https://github.com/yuan71058/Notepad5/releases/download/v26.29.6496/Notepad5-v26.29.6496-win32-zh-folder.zip",
      "sha256": "64 位十六进制 SHA-256",
      "size": 2006328
    },
    {
      "name": "Notepad5-v26.29.6496-win32-en-folder.zip",
      "platform": "win-x86",
      "variant": "folder-en",
      "url": "https://github.com/yuan71058/Notepad5/releases/download/v26.29.6496/Notepad5-v26.29.6496-win32-en-folder.zip",
      "sha256": "64 位十六进制 SHA-256",
      "size": 1910261
    }
  ]
}
```

字段说明：

| 字段 | 必填 | 说明 |
| --- | :---: | --- |
| `version` | 是 | 远程版本号。按点分隔的数字段比较，最多比较 4 段，非数字字符会被跳过，可带前导 `v`；例如 `1.10.0 > 1.9.0`。远程版本不高于本地版本时显示「已是最新版本」。 |
| `notes` | 否 | 发现新版本时展示的更新说明；缺省显示本地化的「没有更新说明」。 |
| `app` / `channel` / `tag` | 否 | 当前版本仅解析并保留，不参与版本比较或资源筛选，建议填写便于识别。 |
| `assets` | 是 | 资产数组；至少需要一个能匹配当前架构与当前构建形态的条目。 |
| `assets[].name` | 是 | 用于筛选和保存的本地文件名。必须包含 `notepad5`，扩展名必须是 `.zip` 或 `.exe`。 |
| `assets[].platform` | 建议 | 当前架构匹配值为 **`win-x64`**（x64 构建）和 **`win-x86`**（win32 构建）；填相反的架构会被直接跳过。注意不是 `win64` / `win32`。 |
| `assets[].variant` | 建议 | 构建形态：`single`（单文件版）、`folder-zh`（中文目录版）、`folder-en`（英文目录版），大小写不敏感。程序只选择与当前运行文件形态一致的资产。 |
| `assets[].url` | 是 | 安装包 HTTP/HTTPS 直链。GitHub 链接会自动展开镜像候选；Gitee 或其他域名直接下载。 |
| `assets[].sha256` | 是 | 必须是 64 位十六进制 SHA-256，可带 `sha256:` 前缀（大小写不敏感）；缺失或格式不合法会直接报错，不会下载。 |
| `assets[].size` | 建议 | 字节数。用于对话框显示包大小和判断 `.part` 是否已完整；最终完整性以 SHA-256 为准。 |

资产选择规则（`SelectAsset`）：

1. 当前运行形态（`GetCurrentVariant`）在编译时确定：
   - 单文件版（定义了 `NP2_ENABLE_EMBED_LOCALE_DLL`）→ `single`；
   - 目录英文版（`NP2_DEFAULT_UILANGUAGE == 1033`）→ `folder-en`；
   - 其余目录版（含中文目录版）→ `folder-zh`。
2. 只考虑文件名含 `notepad5` 且扩展名为 `.zip` 或 `.exe` 的条目。
3. `variant` 存在时必须与当前形态完全一致，否则跳过。
4. `variant` 缺省时按旧清单兼容推断：文件名含 `folder` 且含 `-zh` → `folder-zh`；含 `folder` 且含 `-en` → `folder-en`；含 `folder` 但不含语言后缀 → 跳过；不含 `folder` 且不含 `-zh` / `-en` → `single`；其余跳过。**目录版要用带 `variant` 的新清单**，旧清单只有单文件条目时目录版会提示找不到可用安装包。
5. 架构与平台匹配：文件名含当前架构 `win64`（x64）或 `win32`（win32）得 4 分，含对端架构直接排除；`platform` 等于当前架构 `win-x64` / `win-x86` 得 3 分，等于对端平台直接排除。
6. `.zip` 得 2 分，`.exe` 得 1 分；取最高分条目。必须存在非空 `url` 且 `sha256` 合法。

因此清单应同时列出 x64 / win32 的 6 个资产，每种架构下分别用 `single` / `folder-zh` / `folder-en` 三个 `variant` 区分。

## 4. 检查、下载与替换流程

### 4.1 获取清单与版本比较

- 使用 WinHTTP 逐个请求第 2 节的清单地址，单次响应超过 512 KiB 或 JSON 解析失败会记录失败并尝试下一个地址；全部失败时提示网络错误或解析错误。
- 版本比较只取数字段，例如当前本地版本 `26.29.6496` 与清单 `26.29.6496` 相等时视为最新；清单版本更高才进入资产选择。

### 4.2 下载与镜像回退

- 临时目录：`%TEMP%\Notepad5-update\`（`GetTempPathW()` + `Notepad5-update`）。
- 下载文件：`%TEMP%\Notepad5-update\<按 assets[].name 清理非法字符后的文件名>`，未完成部分为同名 `.part`。
- 如果目标文件已存在且 SHA-256 与清单一致，直接跳过下载（支持重复点击/重试）。
- 如果 `.part` 大小等于清单 `size` 且 SHA-256 一致，直接改名为目标文件；如果 `.part` 已大于等于清单 `size`，删除 `.part` 重新下载。
- 下载时若 `.part` 已有内容，发送 `Range: bytes=<offset>-` 续传；若服务端不支持断点续传返回完整响应，仍会按实际响应处理。
- 下载候选顺序（`BuildDownloadCandidates`）：
  - 如果 `url` 包含 `github.com/` 或 `githubusercontent.com/`，先依次尝试 `kUpdateMirrors` 中的镜像（每个镜像尝试 `镜像前缀 + 完整原始 URL` 和 `镜像前缀 + 去协议 URL` 两种形式），最后再试原始 URL。
  - 非 GitHub 链接（例如 Gitee 附件）不套镜像，直接请求原始 URL。
  - 内置镜像前缀：`https://ghgo.de5.net`、`https://gh-proxy.com`、`https://www.gh-proxy.cn/github`、`https://fastgit.cc`、`https://gh.07150721.xyz`、`https://gh.nxnow.top`、`https://ghproxy.net`。
- 每个候选下载成功（HTTP 2xx 且 Content-Length 完整）后计算临时 `.part` 的 SHA-256：
  - 校验失败：删除 `.part`，尝试下一个候选镜像；
  - 校验通过：将 `.part` 重命名为最终文件并进入「准备安装」状态。
- 用户取消下载时保留 `.part`，下次重试可以续传。

### 4.3 自替换与重启

点击「重启并更新」后（`LaunchUpdateScript`）：

1. 先探测程序目录写权限（创建并删除临时文件 `Notepad5.update.<PID>.tmp`），不可写则报错并停留对话框，不退出程序。
2. 在 `%TEMP%\Notepad5-update\` 写入隐藏 PowerShell 脚本 `apply-update.ps1`，并启动 `powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -WindowStyle Hidden -File ...`，传入安装包路径、`Notepad5.exe` 路径、父进程 PID、日志路径 `apply-update.log`，以及构建形态 `-Variant single|folder-zh|folder-en`。
3. 脚本等待 Notepad5 主进程退出（最多等待 60 秒；超时后若进程仍名为 `Notepad5` 会强制结束）。

**单文件版（`Variant = single`）**：

4. 如果安装包是 `.zip`，读取压缩包根部的 `Notepad5.exe`（不区分大小写）；如果是 `.exe` 则直接使用。
5. 在目标目录生成 `Notepad5.new.<脚本PID>.tmp`，最多尝试 10 次：复制新版 exe 到 staged 文件；把原 `Notepad5.exe` 改名为 `Notepad5.exe.bak`；把 staged 文件改名为 `Notepad5.exe`；失败时尝试用 `.bak` 回滚。
6. 替换成功后启动新的 `Notepad5.exe`，等待约 800 ms 后删除 `.bak` 和已下载安装包。单文件版只替换 `Notepad5.exe`，同目录的文档、`Notepad5.ini` 等文件不动。

**目录版（`Variant = folder-*`）**：

4. 要求安装包必须是 `.zip`。先逐条目校验 zip 内路径（拒绝绝对路径、含 `..` 的路径和目录条目，落入目标目录之外的路径会直接报错），把所有文件解压到 `%TEMP%\Notepad5-update\work-<guid>\`。
5. 校验必需文件：所有目录版包必须含根部的 `Notepad5.exe` 与 `matepath.exe`；`folder-zh` 还必须含 `locale\zh-Hans\Notepad5.dll`。缺少必需文件时终止，不会改动目标目录。
6. 在目标目录创建备份目录 `Notepad5.update-backup.<脚本PID>`，按 zip 条目逐个处理目标目录中的文件：先把旧文件按相对路径移到备份目录，再复制新文件到目标位置。任一步失败时把本次已处理的文件按逆序从备份还原（新增文件删除），最多重试 10 次。
7. 全部替换成功后启动新的 `Notepad5.exe`，等待约 800 ms 后删除备份目录和已下载安装包；脚本里 `finally` 清理临时解压目录 `work-<guid>`。
8. 目录版更新会替换 zip 中包含的全部运行文件（`Notepad5.exe`、`matepath.exe`、`locale\zh-Hans\*.dll` 及包内 `README.md` / `说明.md` 等文档）；**不会修改**未出现在 zip 中的用户文件，包括 `Notepad5.ini`、`matepath.ini` 及用户自己放在目录里的其他文件。
9. 如果脚本中发生异常：记录日志到 `apply-update.log`，并尝试重新启动当前 `Notepad5.exe`（若仍存在）；`apply-update.log` 保留在 `%TEMP%\Notepad5-update\` 便于排查。

## 5. 发布新版本时如何更新清单

1. 修改 `src/VersionRev.h` 的版本号并重新构建全部变体：
   ```powershell
   powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 x64
   powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 x64 -Layout folder -UILanguage zh
   powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 x64 -Layout folder -UILanguage en
   powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 win32
   powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 win32 -Layout folder -UILanguage zh
   powershell -ExecutionPolicy Bypass -File build\singlefile_build.ps1 win32 -Layout folder -UILanguage en
   ```
2. 准备本版本发布说明 `doc\release-notes-v<版本>.md`，然后运行发布打包脚本：
   ```powershell
   powershell -ExecutionPolicy Bypass -File build\mingw\pack_release.ps1 -Version v26.29.6496 -Arch all -Layout langs
   ```
   产物在 `build\release\`：6 个 zip（win64/win32 × 单文件/中文目录/英文目录）与发布说明。单文件/目录版 zip 的 `Notepad5.exe` 都放在压缩包根部（不能多套一层目录）；目录版还需要 `matepath.exe`，中文目录版还需要 `locale\zh-Hans\Notepad5.dll`。
3. 将 6 个 zip 上传到 GitHub Release 的 `v<版本>` 附件，以及（如需镜像）Gitee Release 附件；同时把仓库根目录的 `latest.json` 作为 Release 附件上传一份，以支持 Release 回退地址。
4. 计算 6 个 zip 的 SHA-256 和大小，更新仓库根目录 `latest.json` 的 `version`、`tag`、`notes` 以及 6 条 `assets`（`platform` 为 `win-x64` / `win-x86`，`variant` 为 `single` / `folder-zh` / `folder-en`）：
   ```powershell
   Get-ChildItem build\release\Notepad5-v26.29.6496-*.zip | ForEach-Object {
     $h = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLower()
     "{0}|{1}|{2}" -f $_.Name, $h, $_.Length
   }
   ```
5. 校对 `latest.json` 是合法 JSON，提交并推送到 Gitee `origin/main` 与 GitHub `main`；确认 raw 地址返回 200 且内容为新版本。
6. 发布完成前不要提前更新 `latest.json` 的 `version`，否则客户端会看到「有更新」但下载链接 404。

## 6. 本地调试与验证

- 检查当前版本是否为最新：直接点「帮助 → 检查更新」，内置清单当前版本与 `VersionRev.h` 一致时应显示「当前已是最新版本（26.29.6496）」。
- 模拟更新：在本地启动一个 HTTP 服务提供 `latest.json` 与测试 zip（单文件 zip 根目录放可运行的 `Notepad5.exe`；中文目录 zip 根目录放 `Notepad5.exe`、`matepath.exe` 和 `locale\zh-Hans\Notepad5.dll`、`matepath.dll`；英文目录 zip 根目录放 `Notepad5.exe`、`matepath.exe`），把清单 `version` 设为 `99.0.0`、`platform` 设为 `win-x64`、`variant` 设为对应值，`sha256`/`size` 填测试 zip 真实值，然后：
  ```powershell
  $env:NOTEPAD5_UPDATE_MANIFEST_URL = 'http://127.0.0.1:8765/latest.json'
  .\Notepad5.exe
  ```
  点击「检查更新」验证下载进度、SHA-256 校验、替换、备份清理和重启；结束后删除环境变量。分别用单文件版、中文目录版、英文目录版各跑一遍，确认选中的包与日志里的 `variant=` 一致。
- 测试目录版时，在目标目录预置 `Notepad5.ini`、自定义文本文件，并给待替换的 exe/DLL 追加标记字节；更新后确认运行文件哈希与包内一致、`Notepad5.ini`/自定义文件仍在、备份目录 `Notepad5.update-backup.*` 已清理。
- 测试只读目录：把 exe 放到无写权限目录（或 `C:\Program Files\...` 普通用户），点击更新应在退出前提示权限不足。
- 检查替换日志：`%TEMP%\Notepad5-update\apply-update.log`，其中 `start ... variant=<形态>` 记录本次选择的形态，`folder replace attempt ... failed` 记录目录版重试/回滚，`replace ok` 与 `success` 表示完成。

## 7. 常见问题排查

| 现象 | 排查方向 |
| --- | --- |
| 提示网络错误 / 检查更新失败 | 内置 raw 镜像与 Gitee 备源是否可访问；确认 `main` 分支根目录有 `latest.json`；如果设置了 `NOTEPAD5_UPDATE_MANIFEST_URL`，确认测试地址可访问。 |
| 提示找不到可用安装包（`NO_ASSET`） | 清单 `assets` 是否为空；`name` 是否含 `notepad5`；扩展名是否 `.zip`/`.exe`；当前程序形态与 `variant` 是否一致（单文件版要 `single`，中文目录版要 `folder-zh`，英文目录版要 `folder-en`；旧清单没有 `variant` 时目录版不会匹配）；`platform` 是否为 `win-x64`（x64）或 `win-x86`（win32）；`url` 是否为空。 |
| 提示清单没有 SHA-256 | `assets[].sha256` 必须是 64 位十六进制（可带 `sha256:` 前缀）；不能为空或少于 64 位。 |
| 下载失败 / HTTP 404 | 对应版本的 6 个 zip 是否已经上传到 Release 且文件名与 `latest.json` 中完全一致；tag 是否为 `v<version>`（例如 `v26.29.6496`）；`url` 中的 owner/repo 拼写是否正确。 |
| SHA-256 校验失败 | 镜像缓存了旧包或 zip 在计算哈希后被重新打包；删除 `%TEMP%\Notepad5-update\` 后重试，并重新上传包与更新 `latest.json` 哈希。 |
| 总是提示有新版本 | `latest.json` 的 `version` 是否高于当前程序 `VersionRev.h`；数字段比较规则下 `26.29.6496 > 26.28.6496`，确认版本号已正确发布。 |
| 点击更新提示无法写入 / 安装失败 | `Notepad5.exe` 所在目录无写权限；把程序放到可写目录或以管理员身份运行；查看 `apply-update.log` 中的 `replace attempt` / `folder replace attempt` / `error` 记录。目录版可确认 zip 是否含必需文件、是否被杀毒软件或其他进程占用。 |
| 断点续传残留 | `%TEMP%\Notepad5-update\*.part` 会在大小达到清单值或校验失败时自动清理，也可手动删除整个目录。 |

## 8. 安全说明

- 清单和安装包通过 HTTPS 获取，下载完成后强制校验清单中的 SHA-256；校验失败的文件会被删除并换下一个候选地址，不会执行。
- 信任边界在更新清单来源（仓库 `main` 分支与 Release 附件）：清单本身没有签名，能修改仓库或 Release 的人就能修改 `sha256` 与 `url`。
- 自替换脚本由程序内嵌字符串生成，放在 `%TEMP%\Notepad5-update\apply-update.ps1`，以隐藏窗口运行 PowerShell；不要设置来源不可信的 `NOTEPAD5_UPDATE_MANIFEST_URL`，也不要把测试清单指向生产环境。
- 目录版解压时逐条目校验相对路径，拒绝绝对路径与 `..` 路径穿越；替换前校验必需运行文件存在。
- 更新保留配置：单文件版只替换 `Notepad5.exe`；目录版只替换 zip 中列出的文件，不触碰 `Notepad5.ini`、`matepath.ini` 及 zip 之外的用户文件。目录版替换前建立 `Notepad5.update-backup.<PID>` 备份，失败时逆序回滚，成功后清理备份。