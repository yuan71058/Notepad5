# Build Notepad5.exe for one architecture, Chinese + English in one exe.
#
#   .\singlefile_build.ps1 x64                       # embedded in build\bin\SingleFile_x64\
#   .\singlefile_build.ps1 win32                     # embedded in build\bin\SingleFile_win32\
#   .\singlefile_build.ps1 x64   -Layout folder      # folder   in build\bin\Folder_x64\
#   .\singlefile_build.ps1 win32 -Layout folder      # folder   in build\bin\Folder_win32\
#
# Products in build\bin\SingleFile_<arch>\ (embedded):
#   Notepad5.exe        both UI languages, matepath.exe embedded
#   Notepad5.dll        the Chinese resource DLL that gets embedded (locale\zh-Hans)
#   matepath.dll        matepath's Chinese resource DLL that gets embedded
#   matepath.exe        the English-base file browser that gets embedded
#
# Products in build\bin\Folder_<arch>\ (folder):
#   Notepad5.exe        both UI languages, no embedded payload
#   matepath.exe        the file browser, started from here
#   locale\zh-Hans\{Notepad5.dll, matepath.dll}  Chinese resources, read from here
#
# English lives in the exe's own resources; Chinese is a satellite DLL. Embedded:
# carried as RCDATA (202 Notepad5.dll, 203 matepath.dll) and unpacked at startup to
# %LOCALAPPDATA%\Notepad5\<version>\locale\zh-Hans\ . Folder: read from disk, with
# NP2_ENABLE_EMBED_MATEPATH / NP2_ENABLE_EMBED_LOCALE_DLL compiled out.

param(
    [Parameter(Mandatory = $true)]
    [ValidateSet('x64', 'win32')]
    [string]$Arch,

    # embedded: one self-contained exe, Chinese resources and matepath unpacked
    #           to %LOCALAPPDATA%\Notepad5\<version>\ on first use (default).
    # folder:   the classic layout; locale\zh-Hans\*.dll and matepath.exe sit next
    #           to Notepad5.exe and are loaded from there, nothing is unpacked.
    [ValidateSet('embedded', 'folder')]
    [string]$Layout = 'embedded',

    # default: follow the Windows UI language (a package that carries both).
    # zh / en: the exe defaults to that language so the package opens in the
    #          labelled language on any Windows. folder: zh keeps locale\zh-Hans\,
    #          en leaves the folder out entirely. The embedded layout carries
    #          both languages by definition, so it ignores this switch.
    [ValidateSet('default', 'zh', 'en')]
    [string]$UILanguage = 'default'
)

$ErrorActionPreference = 'Stop'

# Native tools report warnings on stderr (ld always warns about the missing
# entry point when linking a resource-only DLL). With ErrorActionPreference
# set to Stop that turns a successful run into a terminating error, so the
# output is captured here and the exit code alone decides the outcome.
function Invoke-Tool([string]$exe, [string[]]$toolArgs) {
    $old = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'
    try {
        & $exe @toolArgs 2>&1 | Out-String
    } finally {
        $ErrorActionPreference = $old
    }
}
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

# The i686 toolchain of MSYS2 loads its own DLLs from its bin folder; without it
# on PATH the compiler dies with no message at all.
$env:PATH = 'E:\path\msys64\mingw32\bin;E:\path\mingw64\bin;' + $env:PATH

$isX64 = ($Arch -eq 'x64')
if ($isX64) {
    $gxx  = 'E:\path\mingw64\bin\x86_64-w64-mingw32-g++.exe'
    $windres = 'E:\path\mingw64\bin\windres.exe'
    $scintillaLib = 'build\bin\Release_x64\obj\libscintilla.a'
    $archDefs = @('-D_WIN64', '-D_WIN32_WINNT=0x0600', '-DWINVER=0x0600')
    $archFlags = @()
    $rcArchDefs = @('-D_WIN64')
} else {
    $gxx  = 'E:\path\msys64\mingw32\bin\i686-w64-mingw32-g++.exe'
    $windres = 'E:\path\msys64\mingw32\bin\windres.exe'
    $scintillaLib = 'build\bin\Release_Win32\obj\libscintilla.a'
    $archDefs = @('-DWIN32', '-D_WIN32_WINNT=0x0600', '-DWINVER=0x0600')
    $archFlags = @('-msse2', '-mfpmath=sse')
    $rcArchDefs = @('-DWIN32')
}

$defs = @('-D_WINDOWS', '-DNOMINMAX', '-DWIN32_LEAN_AND_MEAN', '-DSTRICT_TYPED_ITEMIDS',
          '-DUNICODE', '-D_UNICODE', '-DBOOST_REGEX_STANDALONE', '-DNO_CXX11_REGEX', '-DNDEBUG') + $archDefs
if ($Layout -eq 'folder') {
    # Resources and the file browser stay on disk next to the exe.
    $defs += @('-DNP2_ENABLE_EMBED_MATEPATH=0', '-DNP2_ENABLE_EMBED_LOCALE_DLL=0')
}
if ($Layout -eq 'embedded' -and $UILanguage -ne 'default') {
    throw "embedded carries both languages; use -Layout folder -UILanguage zh|en for a single-language package"
}
switch ($UILanguage) {
    'zh' { $defs += '-DNP2_DEFAULT_UILANGUAGE=2052' }
    'en' { $defs += '-DNP2_DEFAULT_UILANGUAGE=1033' }
}
$cxxf = @('-std=gnu++20', '-municode', '-Wall', '-Wextra', '-Wshadow', '-Wimplicit-fallthrough',
          '-Wformat=2', '-Wundef', '-O2', '-ffast-math', '-fno-rtti', '-fomit-frame-pointer', '-flto') + $archFlags
$rcf  = @('-c', '65001', '-O', 'coff', '-DRC_INVOKED', '-DUNICODE', '-D_UNICODE', '-DNDEBUG') + $rcArchDefs
$ldf  = @('-mwindows', '-municode', '-s', '-O2', '-static', '-Wl,--gc-sections',
          '-ffast-math', '-fno-rtti', '-fomit-frame-pointer', '-flto',
          '-Wl,--major-os-version,6', '-Wl,--minor-os-version,0', '-Wl,--subsystem,windows:6.00') + $archFlags
$libs = @('-lkernel32', '-luser32', '-lgdi32', '-lcomctl32', '-lcomdlg32', '-ladvapi32', '-lshlwapi', '-lwinhttp',
          '-lshell32', '-lole32', '-loleaut32', '-luuid', '-luxtheme', '-limm32')

if (-not (Test-Path $scintillaLib)) { throw "missing $scintillaLib - build scintilla first" }

$outDir = if ($Layout -eq 'folder') {
    "build\bin\Folder_$Arch" + $(if ($UILanguage -eq 'default') { '' } else { "_$UILanguage" })
} else {
    "build\bin\SingleFile_$Arch" + $(if ($UILanguage -eq 'default') { '' } else { "_$UILanguage" })
}
$objDir = "$outDir\obj"
$rspDir = "$outDir\rsp"
Remove-Item $outDir -Recurse -Force -ErrorAction SilentlyContinue
foreach ($d in $outDir, $objDir, $rspDir) { New-Item -ItemType Directory -Path $d -Force | Out-Null }
$outAbs = (Resolve-Path $outDir).Path

function Quote([string]$s) { '"' + $s + '"' }

# Compile a list of sources in parallel; each TU gets a response file so no quoting trouble.
function Compile-All([string[]]$sources, [string[]]$flags, [string]$tag, [int]$parallel = 10) {
    $queue = New-Object System.Collections.Generic.List[object]
    $i = 0
    foreach ($src in $sources) {
        $i++
        $name = "$tag-$i-" + [IO.Path]::GetFileNameWithoutExtension($src)
        $obj = Join-Path (Resolve-Path $objDir) "$name.obj"
        $rsp = Join-Path (Resolve-Path $rspDir) "$name.rsp"
        $lines = @('-c') + @($flags | ForEach-Object { $_ })
        $lines += (Quote ((Resolve-Path $src).Path))
        $lines += ('-o' + (Quote $obj))
        # forward slashes: backslash is an escape character inside a GCC response file
        $lines = $lines | ForEach-Object { $_.Replace('\', '/') }
        [IO.File]::WriteAllText($rsp, ($lines -join "`n"), (New-Object System.Text.UTF8Encoding($false)))
        $queue.Add([pscustomobject]@{ Rsp = $rsp; Obj = $obj; Src = $src })
    }

    $results = $queue | ForEach-Object -ThrottleLimit $parallel -Parallel {
        $r = & $using:gxx "@$($_.Rsp)" 2>&1
        [pscustomobject]@{ Src = $_.Src; Obj = $_.Obj; Exit = $LASTEXITCODE; Log = ($r -join "`n") }
    }
    $bad = @($results | Where-Object { $_.Exit -ne 0 })
    if ($bad.Count -gt 0) {
        $bad | Select-Object -First 3 | ForEach-Object { "[FAIL] $($_.Src)`n$($_.Log)" }
        throw "$($bad.Count) of $($sources.Count) $tag source(s) failed"
    }
    "$($tag): $($sources.Count) objects"
}

function Compile-Rc([string]$rc, [string[]]$extra, [string]$tag, [string]$out) {
    $args = $rcf + $extra + @($rc, '-o', $out)
    $log = Invoke-Tool -exe $windres -toolArgs $args
    if ($LASTEXITCODE -ne 0) { throw "windres failed on $rc`n$log" }
    "${tag}: " + (Get-Item $out).Length + " bytes"
}

# Resource-only satellite DLL, same shape as build\mingw\build_locale.bat.
function New-LocaleDll([string]$res, [string]$dll, [string]$tag) {
    $log = Invoke-Tool -exe $gxx -toolArgs @('-shared', '-nostdlib', '-Wl,--no-insert-timestamp', '-o', $dll, $res)
    if ($LASTEXITCODE -ne 0) { throw "link $tag failed`n$log" }
    "{0}: {1:N0} bytes" -f $tag, (Get-Item $dll).Length
}

# ---- Chinese satellite resources: Notepad5.dll + matepath.dll ----
Compile-Rc 'locale\zh-Hans\Notepad4.rc' @('-I', 'locale\zh-Hans') 'locale-rc-notepad' "$outAbs\locale_notepad_zh.res"
Compile-Rc 'locale\zh-Hans\matepath.rc' @('-I', 'locale\zh-Hans') 'locale-rc-matepath' "$outAbs\locale_matepath_zh.res"
New-LocaleDll "$outAbs\locale_notepad_zh.res" "$outAbs\Notepad5.dll" 'Notepad5.dll'
New-LocaleDll "$outAbs\locale_matepath_zh.res" "$outAbs\matepath.dll" 'matepath.dll'

# ---- matepath: English-base exe (loads locale\zh-Hans\matepath.dll when present) ----
$matepathSrc = @(Get-ChildItem 'matepath\src\*.cpp' | ForEach-Object { $_.FullName })
Compile-All $matepathSrc ($defs + $cxxf) 'matepath'
$mpObj = @(Get-ChildItem "$objDir\matepath-*.obj" | ForEach-Object { $_.FullName })
Compile-Rc 'matepath\src\matepath.rc' @() 'matepath-rc' "$outAbs\matepath_en.res"
$mpExe = "$outAbs\matepath.exe"
$log = Invoke-Tool -exe $gxx -toolArgs (@($mpObj) + @("$outAbs\matepath_en.res") + $ldf + $libs + @('-o', $mpExe))
if ($LASTEXITCODE -ne 0) { throw "link matepath.exe failed`n$log" }
"matepath.exe: {0:N0} bytes" -f (Get-Item $mpExe).Length

# ---- Notepad5: one object set, English resources in the exe, Chinese DLL inside ----
$npSrc = @(Get-ChildItem 'src\*.cpp' | ForEach-Object { $_.FullName }) +
         @(Get-ChildItem 'src\EditLexers\*.cpp' | ForEach-Object { $_.FullName })
$npInc = @('-Isrc', '-Isrc\EditLexers', '-Imd4c', '-Iscintilla\include')
Compile-All $npSrc ($defs + $cxxf + $npInc) 'notepad'
$npObj = @(Get-ChildItem "$objDir\notepad-*.obj" | ForEach-Object { $_.FullName })

# ---- md4c: the Markdown parser behind the preview pane ----
# md4c is plain C99 and casts void* all over the place, so it has to be built as
# C; compiling it with the C++ front end stops at the first malloc() assignment.
# Keeping it in its own tag keeps it out of the notepad-* object glob.
# -Os: the parser is not the hot path of the editor, and it keeps ~20 KB out of
# the exe compared with -O2
$mdSrc = @('md4c\md4c.c', 'md4c\entity.c')
Compile-All $mdSrc ($defs + @('-x', 'c', '-std=gnu11', '-Os', '-fomit-frame-pointer', '-flto', '-Wall', '-Imd4c')) 'md4c'
$mdObj = @(Get-ChildItem "$objDir\md4c-*.obj" | ForEach-Object { $_.FullName })
Compile-Rc 'src\Notepad4.rc' @('-I', 'src') 'notepad-rc' "$outAbs\notepad_en.res"

$embedRc = "$outAbs\embed.rc"
$embedRes = "$outAbs\embed.res"
# forward slashes: backslash is an escape sequence inside a resource string
$lines = @('#include <winresrc.h>',
           ('201 RCDATA "' + $mpExe.Replace('\', '/') + '"'),
           ('202 RCDATA "' + "$outAbs\Notepad5.dll".Replace('\', '/') + '"'),
           ('203 RCDATA "' + "$outAbs\matepath.dll".Replace('\', '/') + '"'))
[IO.File]::WriteAllLines($embedRc, $lines, (New-Object System.Text.UTF8Encoding($false)))
& $windres -c 65001 -O coff -I $outAbs $embedRc -o $embedRes 2>&1 | Out-Null
if ($LASTEXITCODE -ne 0) { throw "windres failed on $embedRc" }

$exe = "$outAbs\Notepad5.exe"
$linkInputs = @($npObj) + @($mdObj) + @("$outAbs\notepad_en.res")
if ($Layout -eq 'embedded') {
    $linkInputs += $embedRes
}
$linkArgs = $linkInputs +
            @('-L', (Split-Path -Parent (Resolve-Path $scintillaLib))) +
            @('-lscintilla') + $libs + $ldf + @('-o', $exe)
$log = Invoke-Tool -exe $gxx -toolArgs $linkArgs
if ($LASTEXITCODE -ne 0) { throw "link Notepad5.exe failed`n$log" }
"Notepad5.exe: {0:N0} bytes" -f (Get-Item $exe).Length

if ($Layout -eq 'folder') {
    # Lay the runtime files out the way the loader expects them: locale\<lang>\
    # next to the exe, matepath.exe beside it. The English-only package has no
    # locale folder at all, so the UI stays on the resources built into the exe.
    if ($UILanguage -ne 'en') {
        $localeDir = Join-Path $outAbs 'locale\zh-Hans'
        New-Item -ItemType Directory -Path $localeDir -Force | Out-Null
        Copy-Item "$outAbs\Notepad5.dll" $localeDir -Force
        Copy-Item "$outAbs\matepath.dll" $localeDir -Force
        "folder layout: locale\zh-Hans\Notepad5.dll, locale\zh-Hans\matepath.dll, matepath.exe"
    } else {
        "folder layout (en): matepath.exe only, no locale folder"
    }
    "default UI language: $(switch ($UILanguage) { 'zh' { '2052 Chinese' } 'en' { '1033 English' } default { 'follow system (1024)' } })"
}

"done: $outDir"


