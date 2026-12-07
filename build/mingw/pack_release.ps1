<#
.SYNOPSIS
    Build the Notepad5 release packages in build\release from build\bin\Release_x64.

.DESCRIPTION
    Produces, per architecture, three folders + zips:
      Notepad5-<ver>-<arch>-en        English only, no locale DLLs
      Notepad5-<ver>-<arch>-zh-Hans   single UI language (locale\zh-Hans)
      Notepad5-<ver>-<arch>-i18n      all 11 locale DLL sets

    -Arch win64 (default) packs build\bin\Release_x64, win32 packs
    build\bin\Release_Win32, all packs both.

    Doc texts live in build\mingw\pack_docs\README-en.md and README-zh.md as UTF-8,
    because Windows PowerShell 5.1 parses .ps1 files as ANSI and would mangle
    non-ASCII literals. For the same reason the Chinese doc file name is built
    from code points instead of a literal.

.EXAMPLE
    .\pack_release.ps1
    .\pack_release.ps1 -Arch all
    .\pack_release.ps1 -NoZip
#>
param(
    [string]$Version = 'v26.12.6393',
    [ValidateSet('win64', 'win32', 'all')]
    [string]$Arch = 'win64',
    [switch]$NoZip
)

$ErrorActionPreference = 'Stop'

$repo = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)   # ...\notepad4-main
$out = Join-Path $repo 'build\release'
$docs = Join-Path $PSScriptRoot 'pack_docs'
$sevenZip = 'C:\Program Files\7-Zip\7z.exe'

$utf8 = New-Object System.Text.UTF8Encoding($false)
# U+8BF4 U+660E = "shuo ming" -> the Chinese doc name, kept ASCII in this file
$docZhName = ([string][char]0x8BF4 + [string][char]0x660E + '.md')

function New-Package {
    param([string]$Name, [string]$Bin, [string[]]$Locales, [string]$DocSource, [string]$DocName, [int]$UiLanguage = 0)

    $dir = Join-Path $out $Name
    if (Test-Path $dir) { Remove-Item $dir -Recurse -Force }
    New-Item -ItemType Directory -Path $dir -Force | Out-Null
    Copy-Item (Join-Path $Bin 'Notepad5.exe') $dir -Force
    Copy-Item (Join-Path $Bin 'matepath.exe') $dir -Force
    Copy-Item (Join-Path $repo 'License.txt') $dir -Force

    # A single-language package must show that language on any Windows UI language:
    # the UI language otherwise defaults to the system one (GetUserDefaultUILanguage),
    # so a Chinese package opened on an English Windows came up in English.
    if ($UiLanguage -ne 0) {
        $ini = "[Settings2]`r`nUILanguage=$UiLanguage`r`n"
        [System.IO.File]::WriteAllText((Join-Path $dir 'Notepad5.ini'), $ini, (New-Object System.Text.UnicodeEncoding($false, $true)))
    }

    New-Item -ItemType Directory -Path (Join-Path $dir 'optional') -Force | Out-Null
    Copy-Item (Join-Path $repo 'doc\Notepad5.ini') (Join-Path $dir 'optional\Notepad5.ini') -Force
    Copy-Item (Join-Path $repo 'doc\Notepad5 DarkTheme.ini') (Join-Path $dir 'optional\Notepad5 DarkTheme.ini') -Force

    foreach ($lang in $Locales) {
        $dst = Join-Path $dir "locale\$lang"
        New-Item -ItemType Directory -Path $dst -Force | Out-Null
        Get-ChildItem (Join-Path $Bin "locale\$lang") -Filter '*.dll' | ForEach-Object { Copy-Item $_.FullName $dst -Force }
    }

    $text = [System.IO.File]::ReadAllText((Join-Path $docs $DocSource), $utf8).Replace('{VER}', $Version)
    [System.IO.File]::WriteAllText((Join-Path $dir $DocName), $text, $utf8)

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
        Push-Location $dir
        try { & $sevenZip a -tzip -mx=9 -bso0 -bsp0 $zip * | Out-Null } finally { Pop-Location }
    }
    $zipSize = if (Test-Path (Join-Path $out "$Name.zip")) { (Get-Item (Join-Path $out "$Name.zip")).Length } else { 0 }
    "  {0,-40} files={1,-4} zip={2}" -f $Name, (Get-ChildItem $dir -Recurse -File).Count, $zipSize
}

function Pack-Arch {
    param([string]$ArchName, [string]$BinFolder)

    $bin = Join-Path $repo "build\bin\$BinFolder"
    foreach ($p in (Join-Path $bin 'Notepad5.exe'), (Join-Path $bin 'matepath.exe'), (Join-Path $repo 'License.txt'),
                    (Join-Path $docs 'README-en.md'), (Join-Path $docs 'README-zh.md')) {
        if (-not (Test-Path $p)) { throw "missing pack input: $p" }
    }
    if (-not (Test-Path (Join-Path $bin 'locale\zh-Hans\Notepad5.dll'))) {
        throw "missing locale DLLs in $bin - run build_locale.bat Release $ArchName first"
    }

    $all = Get-ChildItem (Join-Path $bin 'locale') -Directory | Select-Object -ExpandProperty Name
    New-Package "Notepad5-$Version-$ArchName-en"      $bin @()          'README-en.md' 'README.md'
    New-Package "Notepad5-$Version-$ArchName-zh-Hans" $bin @('zh-Hans') 'README-zh.md' $docZhName 2052
    New-Package "Notepad5-$Version-$ArchName-i18n"    $bin $all         'README-zh.md' $docZhName
}

New-Item -ItemType Directory -Path $out -Force | Out-Null
switch ($Arch) {
    'win32' { Pack-Arch 'win32' 'Release_Win32' }
    'all'   { Pack-Arch 'win64' 'Release_x64'; Pack-Arch 'win32' 'Release_Win32' }
    default { Pack-Arch 'win64' 'Release_x64' }
}
