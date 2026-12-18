$ErrorActionPreference = "Stop"

$srcDir = $PSScriptRoot
$resObj = Join-Path $srcDir "app.res"
$outExe = Join-Path $srcDir "MRW_Trainer.exe"

# Locate zig.exe from PATH first, then fallback to WinGet default package folder
$zigExe = $null
$cmd = Get-Command zig -ErrorAction SilentlyContinue
if ($cmd) {
    $zigExe = $cmd.Source
} else {
    $wingetRoot = Join-Path $env:LOCALAPPDATA "Microsoft\WinGet\Packages"
    if (Test-Path $wingetRoot) {
        $found = Get-ChildItem -Path $wingetRoot -Filter "zig.exe" -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($found) { $zigExe = $found.FullName }
    }
}
if (-not $zigExe) {
    throw "zig.exe not found. Please install Zig (e.g. winget install zig.zig) or add it to PATH."
}

$zigDir = Split-Path -Parent $zigExe
if (Test-Path (Join-Path $zigDir "lib")) {
    $env:ZIG_LIB_DIR = Join-Path $zigDir "lib"
}
$env:ZIG_GLOBAL_CACHE_DIR = Join-Path $srcDir ".zig-cache"
$env:ZIG_LOCAL_CACHE_DIR  = Join-Path $srcDir ".zig-cache-local"

# Compile Win32 manifest resource (Common Controls v6 + DPI aware)
& $zigExe rc (Join-Path $srcDir "app.rc") $resObj
if ($LASTEXITCODE -ne 0) {
    throw "zig rc failed with exit code $LASTEXITCODE"
}

& $zigExe c++ `
    -target x86-windows-gnu `
    -std=c++17 `
    -O2 `
    -s `
    "-Wl,--subsystem,windows" `
    -municode `
    -static `
    (Join-Path $srcDir "main.cpp") `
    $resObj `
    -lcomctl32 -lgdi32 -luser32 -lkernel32 `
    -o $outExe

if ($LASTEXITCODE -ne 0) {
    throw "zig c++ failed with exit code $LASTEXITCODE"
}
Write-Output "Built $outExe successfully!"
