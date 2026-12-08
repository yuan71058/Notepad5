# Build the single-file Notepad5.exe for one architecture and both languages.
#
#   .\singlefile_build.ps1 x64
#   .\singlefile_build.ps1 win32
#
# Products in build\bin\SingleFile_<arch>\ :
#   Notepad5_zh-Hans.exe   Chinese UI, matepath.exe embedded
#   Notepad5_en.exe        English UI, matepath.exe embedded
#   matepath_zh-Hans.exe   the unpacked copies (embedded into the exe above)
#   matepath_en.exe
#
# The C/C++ objects do not depend on the UI language, so they are compiled once
# per architecture and linked twice with a different .res file.

param(
    [Parameter(Mandatory = $true)]
    [ValidateSet('x64', 'win32')]
    [string]$Arch
)

$ErrorActionPreference = 'Stop'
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
$cxxf = @('-std=gnu++20', '-municode', '-Wall', '-Wextra', '-Wshadow', '-Wimplicit-fallthrough',
          '-Wformat=2', '-Wundef', '-O2', '-ffast-math', '-fno-rtti', '-fomit-frame-pointer', '-flto') + $archFlags
$rcf  = @('-c', '65001', '-O', 'coff', '-DRC_INVOKED', '-DUNICODE', '-D_UNICODE', '-DNDEBUG') + $rcArchDefs
$ldf  = @('-mwindows', '-municode', '-s', '-O2', '-static', '-Wl,--gc-sections',
          '-ffast-math', '-fno-rtti', '-fomit-frame-pointer', '-flto',
          '-Wl,--major-os-version,6', '-Wl,--minor-os-version,0', '-Wl,--subsystem,windows:6.00') + $archFlags
$libs = @('-lkernel32', '-luser32', '-lgdi32', '-lcomctl32', '-lcomdlg32', '-ladvapi32', '-lshlwapi',
          '-lshell32', '-lole32', '-loleaut32', '-luuid', '-luxtheme', '-limm32')

if (-not (Test-Path $scintillaLib)) { throw "missing $scintillaLib - build scintilla first" }

$outDir = "build\bin\SingleFile_$Arch"
$objDir = "$outDir\obj"
$rspDir = "$outDir\rsp"
Remove-Item $outDir -Recurse -Force -ErrorAction SilentlyContinue
foreach ($d in $outDir, $objDir, $rspDir) { New-Item -ItemType Directory -Path $d -Force | Out-Null }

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
    $log = & $windres @args 2>&1
    if ($LASTEXITCODE -ne 0) { throw "windres failed on $rc`n$log" }
    "${tag}: " + (Get-Item $out).Length + " bytes"
}

# ---- matepath: one object set, two languages ----
$matepathSrc = @(Get-ChildItem 'matepath\src\*.cpp' | ForEach-Object { $_.FullName })
Compile-All $matepathSrc ($defs + $cxxf) 'matepath'

$mpObj = @(Get-ChildItem "$objDir\matepath-*.obj" | ForEach-Object { $_.FullName })
Compile-Rc 'matepath\src\matepath.rc' @() 'matepath-rc-en' ((Resolve-Path $outDir).Path + '\matepath_en.res')
Compile-Rc 'locale\zh-Hans\matepath.rc' @('-I', 'locale\zh-Hans') 'matepath-rc-zh' ((Resolve-Path $outDir).Path + '\matepath_zh.res')

foreach ($lang in @(@('en', 'matepath_en.res'), @('zh-Hans', 'matepath_zh-Hans.res'))) {
    $tag = $lang[0]
    $resName = if ($tag -eq 'en') { 'matepath_en.res' } else { 'matepath_zh.res' }
    $exe = Join-Path (Resolve-Path $outDir) "matepath_$tag.exe"
    $linkArgs = @($mpObj) + @((Join-Path (Resolve-Path $outDir) $resName)) + $ldf + $libs + @('-o', $exe)
    $log = & $gxx @linkArgs 2>&1
    if ($LASTEXITCODE -ne 0) { throw "link matepath_$tag failed`n$log" }
    "matepath_{0}.exe: {1:N0} bytes" -f $tag, (Get-Item $exe).Length
}

# ---- Notepad5: one object set, two languages, matepath embedded per language ----
$npSrc = @(Get-ChildItem 'src\*.cpp' | ForEach-Object { $_.FullName }) +
         @(Get-ChildItem 'src\EditLexers\*.cpp' | ForEach-Object { $_.FullName })
$npInc = @('-Isrc', '-Isrc\EditLexers', '-Iscintilla\include')
Compile-All $npSrc ($defs + $cxxf + $npInc) 'notepad'

$npObj = @(Get-ChildItem "$objDir\notepad-*.obj" | ForEach-Object { $_.FullName })
$outAbs = (Resolve-Path $outDir).Path
Compile-Rc 'src\Notepad4.rc' @('-I', 'src') 'notepad-rc-en' "$outAbs\notepad_en.res"
Compile-Rc 'locale\zh-Hans\Notepad4.rc' @('-I', 'locale\zh-Hans') 'notepad-rc-zh' "$outAbs\notepad_zh.res"

foreach ($tag in @('en', 'zh-Hans')) {
    $resName = if ($tag -eq 'en') { 'notepad_en.res' } else { 'notepad_zh.res' }
    $mpExe = Join-Path $outAbs ("matepath_" + ($(if ($tag -eq 'en') { 'en' } else { 'zh-Hans' })) + '.exe')
    $embedRc = Join-Path $outAbs "embed_$tag.rc"
    $embedRes = Join-Path $outAbs "embed_$tag.res"
    # forward slashes: backslash is an escape sequence inside a resource string
    $mpExeSlash = $mpExe.Replace('\', '/')
    $lines = @('#include <winresrc.h>', ('201 RCDATA "' + $mpExeSlash + '"'))
    [IO.File]::WriteAllLines($embedRc, $lines, (New-Object System.Text.UTF8Encoding($false)))
    & $windres -c 65001 -O coff -I $outAbs $embedRc -o $embedRes 2>&1 | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "windres failed on $embedRc" }

    $exe = Join-Path $outAbs "Notepad5_$tag.exe"
    $linkArgs = @($npObj) + @((Join-Path $outAbs $resName), $embedRes) +
                @('-L', (Split-Path -Parent (Resolve-Path $scintillaLib))) +
                @('-lscintilla') + $libs + $ldf + @('-o', $exe)
    $log = & $gxx @linkArgs 2>&1
    if ($LASTEXITCODE -ne 0) { throw "link Notepad5_$tag failed`n$log" }
    "Notepad5_{0}.exe: {1:N0} bytes" -f $tag, (Get-Item $exe).Length
}

"done: $outDir"
