<#
.SYNOPSIS
    Build the Notepad5 release packages in build\release.

.DESCRIPTION
    The single-file package is bilingual: English resources are compiled into the
    exe, the Chinese satellite DLLs (Notepad5.dll, matepath.dll) and matepath.exe
    are embedded as RCDATA and unpacked into %LOCALAPPDATA%\Notepad5\<version>\ on
    first use. The folder packages pin one language each: zh keeps
    locale\zh-Hans\{Notepad5.dll, matepath.dll} beside the exe, en ships no locale
    folder at all, so both stay single-language on any Windows.

    Produces one zip per architecture and layout:
      Notepad5-<ver>-win64              N-<ver>-win64-zh-folder   N-<ver>-win64-en-folder
      Notepad5-<ver>-win32              N-<ver>-win32-zh-folder   N-<ver>-win32-en-folder

    -Layout langs (the shipping set) emits all three per architecture. -Arch
    win64 (default) / win32 / all. The matching build\singlefile_build.ps1 run
    must come first for every architecture. When doc\release-notes-<ver>.md
    exists it is copied into build\release as 发布说明-<ver>.md, next to the zips.

    Doc texts live in build\mingw\pack_docs\README-en.md and README-zh.md as UTF-8,
    because Windows PowerShell 5.1 parses .ps1 files as ANSI and would mangle
    non-ASCII literals.

.EXAMPLE
    .\pack_release.ps1
    .\pack_release.ps1 -Arch all
    .\pack_release.ps1 -Arch all -Layout both
    .\pack_release.ps1 -NoZip
    .\pack_release.ps1 -Version v26.21.6392 -Arch all -Layout langs   # packs and pushes the tag
    .\pack_release.ps1 -NoTag                                         # local trial pack, no tag
#>
param(
    [string]$Version = 'v26.19.6392',
    [ValidateSet('win64', 'win32', 'all')]
    [string]$Arch = 'win64',
    # embedded: one exe holding both UI languages (Chinese satellite DLLs and
    #           matepath unpacked at run time). folder: classic layout, and the
    #           -zh / -en variants pin that single language. 'langs' packs the
    #           bilingual single-file plus the two language folders.
    [ValidateSet('embedded', 'folder', 'folder-zh', 'folder-en', 'both', 'all', 'langs')]
    [string]$Layout = 'embedded',
    # A release is published together with its version tag, on both remotes.
    # -NoTag skips that for local trial packs; -Retag moves an existing tag.
    [switch]$NoTag,
    [switch]$Retag,
    [switch]$NoZip
)

$ErrorActionPreference = 'Stop'

$repo = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)   # ...\notepad4-main
$out = Join-Path $repo 'build\release'
$docs = Join-Path $PSScriptRoot 'pack_docs'
$sevenZip = 'C:\Program Files\7-Zip\7z.exe'
# Timestamp for every entry inside the package. Derived from the packaged exe's
# own build time instead of a hard-coded constant: a repack that changes nothing
# still yields byte-identical zips (so the same SHA-256), while Explorer shows a
# date that matches the binary instead of looking like a stale build.
function Get-PackStamp {
    param([string]$Exe)
    $t = (Get-Item $Exe).LastWriteTime
    # zip stores mod times at 2-second granularity, pin the odd second too
    return $t.AddTicks(-($t.Ticks % (2 * [TimeSpan]::TicksPerSecond)))
}

$utf8 = New-Object System.Text.UTF8Encoding($false)
# The folder the exe unpacks into carries the bare version, without the leading v
$verPlain = $Version -replace "^v", ""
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
            # The single-file package is bilingual by design: Chinese lives in the
            # embedded satellite DLLs, English in the exe itself, and the UI
            # language follows the system unless Settings > Language says otherwise.
            $note = if ($doc[1] -eq 'README.md') {
                "> This is the **single-file package**: one ``Notepad5.exe`` carrying **both** UI languages — English in the exe's own resources, Simplified Chinese in the satellite DLLs embedded alongside ``matepath.exe``, unpacked to ``%LOCALAPPDATA%\Notepad5\$verPlain`` on first use. The UI follows the Windows language on first run and can be switched any time in Settings > Language. Nothing else needs to be copied next to the exe.`n"
            } else {
                "> 本包是**单文件版**：只有一个 ``Notepad5.exe``，**中英文都集成在里面**——英文在 exe 自身的资源里，简体中文在那两只内嵌的界面 DLL 里（``matepath.exe`` 一并内嵌），首次运行释放到 ``%LOCALAPPDATA%\Notepad5\$verPlain``。界面语言首次跟随 Windows 语言，之后可在「设置 → 语言」里随时切换。exe 旁边不需要再放任何文件。`n"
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
        # change the archive hash even when nothing else did. Pin them to the exe's
        # own build time, which is stable for identical binaries.
        $packStamp = Get-PackStamp $Exe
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
            default { "build\singlefile_build.ps1 $scriptArch" }
        }
        throw ("$exe is older ({0:yyyy-MM-dd HH:mm}) than {1} ({2:yyyy-MM-dd HH:mm}) - rebuild it: $hint" -f `
            $exeTime, $newestSrc.Name, $newestSrc.LastWriteTime)
    }

    $dirSuffix = switch ($LayoutName) {
        'folder' { @('', 'folder') }
        'folder-zh' { @('_zh', 'zh-folder') }
        'folder-en' { @('_en', 'en-folder') }
        default { @('', '') }
    }
    $folder = $LayoutName -like 'folder*'
    $locale = switch ($LayoutName) {
        'folder-zh' { 'zh' }
        'folder-en' { 'en' }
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
    # the shipping set: one bilingual single-file plus the Chinese and English folders
    'langs' { @('embedded', 'folder-zh', 'folder-en') }
    default { @($Layout) }
}
$archs = switch ($Arch) { 'win32' { @('win32') } 'all' { @('win64', 'win32') } default { @('win64') } }
foreach ($l in $layouts) {
    foreach ($a in $archs) {
        Pack-Arch $a $l
    }
}

# The release notes belong in build\release, next to the zips the user opens.
$notesSrc = Join-Path $repo "doc\release-notes-$Version.md"
if (Test-Path $notesSrc) {
    $notesName = ([string][char]0x53D1 + [string][char]0x5E03 + [string][char]0x8BF4 +
                  [string][char]0x660E + "-$Version.md")
    Copy-Item $notesSrc (Join-Path $out $notesName) -Force
    $notesName
}

# Tag the release at HEAD and push it to both remotes, so a version number in
# the zip names always has a matching tag in the repositories. The tag is
# annotated and carries the packaged layouts; an existing tag is left untouched
# unless -Retag was asked for, since a repack of the same version must not
# rewrite what has already been published.
if (-not $NoTag) {
    Push-Location $repo
    try {
        $existing = git tag -l $Version
        if ($existing -and -not $Retag) {
            "tag $Version already exists - left in place (use -Retag to move it)"
        } else {
            if ($existing) {
                git tag -d $Version | Out-Null
            }
            $head = (git rev-parse --short HEAD).Trim()
            $subject = "Notepad5 $Version"
            $body = "packed from $head`nlayouts: $($layouts -join ', ')`narchitectures: $($archs -join ', ')"
            git tag -a $Version -m $subject -m $body
            foreach ($remote in @('origin', 'github')) {
                if (git remote | Select-String -SimpleMatch $remote) {
                    git push $remote $Version
                    if ($LASTEXITCODE -ne 0) { throw "failed to push tag $Version to $remote" }
                }
            }
            "tag $Version pushed to origin and github"
        }
    } finally {
        Pop-Location
    }
}
