<#
.SYNOPSIS
    Build the Notepad5 release packages in build\release.

.DESCRIPTION
    v26.16 onwards every package holds both Chinese and English. Two layouts are
    supported, and both can be produced in one run:

      embedded - one self-contained Notepad5.exe; English resources compiled in,
                 the Chinese satellite DLLs (Notepad5.dll, matepath.dll) and
                 matepath.exe embedded as RCDATA and unpacked into
                 %LOCALAPPDATA%\Notepad5\$Version\ on first use.
      folder   - Notepad5.exe plus matepath.exe and locale\zh-Hans\{Notepad5.dll,
                 matepath.dll} beside it, read from the program folder; nothing is
                 unpacked at all.

    Produces one zip per architecture and layout:
      Notepad5-<ver>-win64             Notepad5-<ver>-win64-folder
      Notepad5-<ver>-win32             Notepad5-<ver>-win32-folder

    -Arch win64 (default) packs build\bin\SingleFile_x64, win32 packs
    build\bin\SingleFile_win32, all packs both. -Layout folder takes
    build\bin\Folder_<arch> instead, both produces both layouts. Run
    build\singlefile_build.ps1 (with the matching -Layout) for each architecture
    first.

    Doc texts live in build\mingw\pack_docs\README-en.md and README-zh.md as UTF-8,
    because Windows PowerShell 5.1 parses .ps1 files as ANSI and would mangle
    non-ASCII literals.

.EXAMPLE
    .\pack_release.ps1
    .\pack_release.ps1 -Arch all
    .\pack_release.ps1 -Arch all -Layout both
    .\pack_release.ps1 -NoZip
#>
param(
    [string]$Version = 'v26.19.6392',
    [ValidateSet('win64', 'win32', 'all')]
    [string]$Arch = 'win64',
    # embedded / folder carry both UI languages; the -zh / -en suffixes build one
    # language per package (Chinese single-file, English single-file, Chinese
    # folder, English folder). 'langs' packs all four language packages at once.
    [ValidateSet('embedded', 'folder', 'folder-zh', 'folder-en',
                 'embedded-zh', 'embedded-en', 'both', 'all', 'langs')]
    [string]$Layout = 'embedded',
    [switch]$NoZip
)

$ErrorActionPreference = 'Stop'

$repo = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)   # ...\notepad4-main
$out = Join-Path $repo 'build\release'
$docs = Join-Path $PSScriptRoot 'pack_docs'
$sevenZip = 'C:\Program Files\7-Zip\7z.exe'
# Fixed timestamp for every file inside the package: a repack that changes nothing
# must produce byte-identical zips (same SHA-256 in the release notes).
$packStamp = [datetime]::new(2026, 12, 8, 8, 0, 0)

$utf8 = New-Object System.Text.UTF8Encoding($false)
# U+8BF4 U+660E = "shuo ming" -> the Chinese doc name, kept ASCII in this file
$docZhName = ([string][char]0x8BF4 + [string][char]0x660E + '.md')

function New-Package {
    param([string]$Name, [string]$Exe, [switch]$FolderLayout, [ValidateSet('both', 'zh', 'en')][string]$Locale = 'both')

    $dir = Join-Path $out $Name
    if (Test-Path $dir) { Remove-Item $dir -Recurse -Force }
    New-Item -ItemType Directory -Path $dir -Force | Out-Null
    Copy-Item $Exe (Join-Path $dir 'Notepad5.exe') -Force
    Copy-Item (Join-Path $repo 'License.txt') $dir -Force

    if ($FolderLayout) {
        # Everything the loader reads from disk, laid out as it expects.
        $binDir = Split-Path -Parent $Exe
        Copy-Item (Join-Path $binDir 'matepath.exe') $dir -Force
        if ($Locale -ne 'en') {
            $localeDir = Join-Path $dir 'locale\zh-Hans'
            New-Item -ItemType Directory -Path $localeDir -Force | Out-Null
            Copy-Item (Join-Path $binDir 'locale\zh-Hans\Notepad5.dll') $localeDir -Force
            Copy-Item (Join-Path $binDir 'locale\zh-Hans\matepath.dll') $localeDir -Force
        }
    }

    foreach ($doc in @(@('README-zh.md', $docZhName), @('README-en.md', 'README.md'))) {
        $text = [System.IO.File]::ReadAllText((Join-Path $docs $doc[0]), $utf8).Replace('{VER}', $Version)
        if ($FolderLayout) {
            $note = if ($doc[1] -eq 'README.md') {
                switch ($Locale) {
                    'zh' { "> This is the **Chinese folder package**: ``locale\zh-Hans\Notepad5.dll``, ``locale\zh-Hans\matepath.dll`` and ``matepath.exe`` sit next to ``Notepad5.exe`` and are read from there. The UI opens in Simplified Chinese on any Windows (Settings > Language can still switch to English). Nothing is unpacked to ``%LOCALAPPDATA%``. Move the whole folder, not just the exe.`n" }
                    'en' { "> This is the **English folder package**: it carries no ``locale`` folder, so the UI opens in English on any Windows (Settings > Language still offers Chinese, which then needs the DLL that this package does not ship). ``matepath.exe`` sits next to ``Notepad5.exe`` and nothing is unpacked to ``%LOCALAPPDATA%``. Move the whole folder, not just the exe.`n" }
                    default { "> This is the folder package: ``locale\zh-Hans\Notepad5.dll``, ``locale\zh-Hans\matepath.dll`` and ``matepath.exe`` sit next to ``Notepad5.exe`` and are read from there. Nothing is unpacked to ``%LOCALAPPDATA%``. Move the whole folder, not just the exe.`n" }
                }
            } else {
                switch ($Locale) {
                    'zh' { "> 本包是**中文目录版**：界面 DLL（``locale\zh-Hans\Notepad5.dll``、``locale\zh-Hans\matepath.dll``）和 ``matepath.exe`` 直接放在 ``Notepad5.exe`` 旁边、从程序目录读取；在任何语言的 Windows 上打开都是简体中文（设置 → 语言里仍可切到 English）。不会再释放到 ``%LOCALAPPDATA%``。搬家时请整个文件夹一起搬，不要只拿 exe。`n" }
                    'en' { "> 本包是**英文目录版**：不带 ``locale`` 目录，在任何语言的 Windows 上打开都是英文（设置 → 语言里仍列出中文，但本包没有中文 DLL，选了也只会回落到英文）。``matepath.exe`` 与 ``Notepad5.exe`` 同目录，不会再释放到 ``%LOCALAPPDATA%``。搬家时请整个文件夹一起搬，不要只拿 exe。`n" }
                    default { "> 本包是目录版：界面 DLL（``locale\zh-Hans\Notepad5.dll``、``locale\zh-Hans\matepath.dll``）和 ``matepath.exe`` 直接放在 ``Notepad5.exe`` 旁边、从程序目录读取，不会再释放到 ``%LOCALAPPDATA%``。搬家时请整个文件夹一起搬，不要只拿 exe。`n" }
                }
            }
        } else {
            $note = if ($doc[1] -eq 'README.md') {
                switch ($Locale) {
                    'zh' { "> This is the **Chinese single-file package**: one ``Notepad5.exe``, Chinese satellite DLLs and ``matepath.exe`` embedded; on first use they are unpacked to ``%LOCALAPPDATA%\Notepad5\$Version``. The UI opens in Simplified Chinese on any Windows (Settings > Language can still switch to English).`n" }
                    'en' { "> This is the **English single-file package**: one ``Notepad5.exe`` with English resources only and ``matepath.exe`` embedded, unpacked to ``%LOCALAPPDATA%\Notepad5\$Version`` on first use. It opens in English on any Windows and carries no Chinese DLL, so the language menu only offers English.`n" }
                }
            } else {
                switch ($Locale) {
                    'zh' { "> 本包是**中文单文件版**：只有一个 ``Notepad5.exe``，中文界面 DLL 与 ``matepath.exe`` 内嵌其中，首次运行释放到 ``%LOCALAPPDATA%\Notepad5\$Version``；在任何语言的 Windows 上打开都是简体中文（设置 → 语言里仍可切到 English）。`n" }
                    'en' { "> 本包是**英文单文件版**：只有一个 ``Notepad5.exe``，只带英文资源，``matepath.exe`` 内嵌，首次运行释放到 ``%LOCALAPPDATA%\Notepad5\$Version``；在任何语言的 Windows 上打开都是英文，包内没有中文 DLL，语言菜单里只剩英文。`n" }
                }
            }
        }
        if ($note) {
            $head = ($text -split "`n", 2)[0]
            $tail = ($text -split "`n", 2)[1]
            $text = $head + "`n`n" + $note + $tail
        }
        [System.IO.File]::WriteAllText((Join-Path $dir $doc[1]), $text, $utf8)
    }

    # A copy of the exe run from this folder writes Notepad5.ini / matepath.ini here;
    # they must never ship.
    Get-ChildItem $dir -Recurse -File -Include 'Notepad5.ini', 'matepath.ini' -ErrorAction SilentlyContinue | Remove-Item -Force

    # manifest over everything except itself
    $lines = Get-ChildItem $dir -Recurse -File | Where-Object { $_.Name -ne 'SHA256SUMS.txt' } | Sort-Object FullName | ForEach-Object {
        $rel = $_.FullName.Substring($dir.Length + 1) -replace '\\', '/'
        "{0}  {1}" -f (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLower(), $rel
    }
    [System.IO.File]::WriteAllLines((Join-Path $dir 'SHA256SUMS.txt'), $lines, $utf8)

    if (-not $NoZip) {
        if (-not (Test-Path $sevenZip)) { throw "7-Zip not found: $sevenZip" }
        $zip = Join-Path $out "$Name.zip"
        if (Test-Path $zip) { Remove-Item $zip -Force }
        Get-ChildItem $dir -Recurse -File -Include 'Notepad5.ini', 'matepath.ini' -ErrorAction SilentlyContinue | Remove-Item -Force
        # Zip stores each entry's mtime, so doc files rewritten on every run would
        # change the archive hash even when nothing else did. Pin them.
        Get-ChildItem $dir -Recurse -File | ForEach-Object { $_.LastWriteTime = $packStamp }
        Get-ChildItem $dir -Recurse -Directory | ForEach-Object { $_.LastWriteTime = $packStamp }
        Push-Location $dir
        # -mcu=on keeps the Chinese doc name as UTF-8 inside the zip; a settings
        # file left behind by a test run must never be archived.
        try { & $sevenZip a -tzip -mx=9 -bso0 -bsp0 -mcu=on -mtc=off -mta=off -x'!Notepad5.ini' -x'!matepath.ini' $zip * | Out-Null } finally { Pop-Location }
    }
    $zipSize = if (Test-Path (Join-Path $out "$Name.zip")) { (Get-Item (Join-Path $out "$Name.zip")).Length } else { 0 }
    "  {0,-40} files={1,-4} zip={2}" -f $Name, (Get-ChildItem $dir -Recurse -File).Count, $zipSize
}

function Pack-Arch {
    param([string]$ArchName, [string]$LayoutName)

    $scriptArch = $ArchName -replace 'win64','x64' -replace 'win32','win32'
    $binFolder = switch ($LayoutName) {
        'folder' { "Folder_$scriptArch" }
        'folder-zh' { "Folder_${scriptArch}_zh" }
        'folder-en' { "Folder_${scriptArch}_en" }
        'embedded-zh' { "SingleFile_${scriptArch}_zh" }
        'embedded-en' { "SingleFile_${scriptArch}_en" }
        default { "SingleFile_$scriptArch" }
    }
    $exe = Join-Path $repo "build\bin\$binFolder\Notepad5.exe"
    foreach ($p in $exe, (Join-Path $repo 'License.txt'),
                    (Join-Path $docs 'README-en.md'), (Join-Path $docs 'README-zh.md')) {
        if (-not (Test-Path $p)) { throw "missing pack input: $p" }
    }

    # A package must never carry a binary older than the sources it claims to be
    # built from: that is how the 12-10 release shipped an exe without the tab
    # style-table fix, because only the folder layout had been recompiled.
    $newestSrc = Get-ChildItem (Join-Path $repo 'src'), (Join-Path $repo 'matepath\src'), (Join-Path $repo 'locale') -Recurse -File -Include '*.cpp', '*.h', '*.rc' -ErrorAction SilentlyContinue |
        Sort-Object LastWriteTime -Descending | Select-Object -First 1
    $exeTime = (Get-Item $exe).LastWriteTime
    if ($newestSrc -and $exeTime -lt $newestSrc.LastWriteTime) {
        $scriptArch = $ArchName -replace 'win64','x64' -replace 'win32','win32'
        $hint = switch ($LayoutName) {
            'folder' { "build\singlefile_build.ps1 $scriptArch -Layout folder" }
            'folder-zh' { "build\singlefile_build.ps1 $scriptArch -Layout folder -UILanguage zh" }
            'folder-en' { "build\singlefile_build.ps1 $scriptArch -Layout folder -UILanguage en" }
            'embedded-zh' { "build\singlefile_build.ps1 $scriptArch -Layout embedded -UILanguage zh" }
            'embedded-en' { "build\singlefile_build.ps1 $scriptArch -Layout embedded -UILanguage en" }
            default { "build\singlefile_build.ps1 $scriptArch" }
        }
        throw ("$exe is older ({0:yyyy-MM-dd HH:mm}) than {1} ({2:yyyy-MM-dd HH:mm}) - rebuild it: $hint" -f `
            $exeTime, $newestSrc.Name, $newestSrc.LastWriteTime)
    }

    $dirSuffix = switch ($LayoutName) {
        'folder' { @('', 'folder') }
        'folder-zh' { @('_zh', 'zh-folder') }
        'folder-en' { @('_en', 'en-folder') }
        'embedded-zh' { @('_zh', 'zh-single') }
        'embedded-en' { @('_en', 'en-single') }
        default { @('', '') }
    }
    $folder = $LayoutName -like 'folder*'
    $locale = switch ($LayoutName) {
        'folder-zh' { 'zh' }
        'folder-en' { 'en' }
        'embedded-zh' { 'zh' }
        'embedded-en' { 'en' }
        default { 'both' }
    }
    $nameSuffix = if ($dirSuffix[1]) { "-$($dirSuffix[1])" } else { '' }
    New-Package "Notepad5-$Version-$ArchName$nameSuffix" $exe -FolderLayout:$folder -Locale $locale
}

New-Item -ItemType Directory -Path $out -Force | Out-Null
$layouts = switch ($Layout) {
    'both' { @('embedded', 'folder') }
    # singlefile_build.ps1 only produces embedded and folder trees; the zh/en
    # splits are historical and have no build output, so 'all' means the two.
    'all' { @('embedded', 'folder') }
    # one package per language: Chinese and English single-file, then the same
    # two for the folder layout.
    'langs' { @('embedded-zh', 'embedded-en', 'folder-zh', 'folder-en') }
    default { @($Layout) }
}
$archs = switch ($Arch) { 'win32' { @('win32') } 'all' { @('win64', 'win32') } default { @('win64') } }
foreach ($l in $layouts) {
    foreach ($a in $archs) {
        Pack-Arch $a $l
    }
}
