<#
.SYNOPSIS
    Build the single-file Notepad5 release packages in build\release.

.DESCRIPTION
    v26.16 onwards every package holds one self-contained Notepad5.exe that carries
    both Chinese and English: English resources are compiled into the exe, the
    Chinese satellite DLLs (Notepad5.dll, matepath.dll) and matepath.exe are
    embedded as RCDATA and unpacked on first use.

    Produces one zip per architecture:
      Notepad5-<ver>-win64
      Notepad5-<ver>-win32

    -Arch win64 (default) packs build\bin\SingleFile_x64, win32 packs
    build\bin\SingleFile_win32, all packs both. Run build\singlefile_build.ps1
    for each architecture first.

    Doc texts live in build\mingw\pack_docs\README-en.md and README-zh.md as UTF-8,
    because Windows PowerShell 5.1 parses .ps1 files as ANSI and would mangle
    non-ASCII literals.

.EXAMPLE
    .\pack_release.ps1
    .\pack_release.ps1 -Arch all
    .\pack_release.ps1 -NoZip
#>
param(
    [string]$Version = 'v26.16.6392',
    [ValidateSet('win64', 'win32', 'all')]
    [string]$Arch = 'win64',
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
    param([string]$Name, [string]$Exe)

    $dir = Join-Path $out $Name
    if (Test-Path $dir) { Remove-Item $dir -Recurse -Force }
    New-Item -ItemType Directory -Path $dir -Force | Out-Null
    # One exe, both languages, matepath inside: no companion files at all.
    Copy-Item $Exe (Join-Path $dir 'Notepad5.exe') -Force
    Copy-Item (Join-Path $repo 'License.txt') $dir -Force

    foreach ($doc in @(@('README-zh.md', $docZhName), @('README-en.md', 'README.md'))) {
        $text = [System.IO.File]::ReadAllText((Join-Path $docs $doc[0]), $utf8).Replace('{VER}', $Version)
        [System.IO.File]::WriteAllText((Join-Path $dir $doc[1]), $text, $utf8)
    }

    # A copy of the exe run from this folder writes Notepad5.ini here; it must never ship.
    Get-ChildItem $dir -Filter 'Notepad5.ini' -File -ErrorAction SilentlyContinue | Remove-Item -Force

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
        Get-ChildItem $dir -Filter 'Notepad5.ini' -File -ErrorAction SilentlyContinue | Remove-Item -Force
        # Zip stores each entry's mtime, so doc files rewritten on every run would
        # change the archive hash even when nothing else did. Pin them.
        Get-ChildItem $dir -File | ForEach-Object { $_.LastWriteTime = $packStamp }
        Push-Location $dir
        # -mcu=on keeps the Chinese doc name as UTF-8 inside the zip; a settings
        # file left behind by a test run must never be archived.
        try { & $sevenZip a -tzip -mx=9 -bso0 -bsp0 -mcu=on -mtc=off -mta=off -x'!Notepad5.ini' $zip * | Out-Null } finally { Pop-Location }
    }
    $zipSize = if (Test-Path (Join-Path $out "$Name.zip")) { (Get-Item (Join-Path $out "$Name.zip")).Length } else { 0 }
    "  {0,-40} files={1,-4} zip={2}" -f $Name, (Get-ChildItem $dir -Recurse -File).Count, $zipSize
}

function Pack-Arch {
    param([string]$ArchName, [string]$BinFolder)

    $exe = Join-Path $repo "build\bin\$BinFolder\Notepad5.exe"
    foreach ($p in $exe, (Join-Path $repo 'License.txt'),
                    (Join-Path $docs 'README-en.md'), (Join-Path $docs 'README-zh.md')) {
        if (-not (Test-Path $p)) { throw "missing pack input: $p" }
    }

    New-Package "Notepad5-$Version-$ArchName" $exe
}

New-Item -ItemType Directory -Path $out -Force | Out-Null
switch ($Arch) {
    'win32' { Pack-Arch 'win32' 'SingleFile_win32' }
    'all'   { Pack-Arch 'win64' 'SingleFile_x64'; Pack-Arch 'win32' 'SingleFile_win32' }
    default { Pack-Arch 'win64' 'SingleFile_x64' }
}
