# Windows build for SeedFusion-NSP-Tool.exe (NS1 NSP/NSZ/XCI/XCZ -> SeedFusion game folder).
# Usage: .\build.ps1 ; copies the exe to ..\pc-converter\.
$ErrorActionPreference = "Stop"
$root = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$src  = Join-Path $root "source"
$out  = Join-Path $PSScriptRoot "build"
New-Item -ItemType Directory -Force $out | Out-Null
$gcc = if ($env:CC) { $env:CC } else { "gcc" }
$devkit = "D:\Program Files\devkitPro"
if (Test-Path "$devkit\msys64\mingw64\bin\gcc.exe") {
    $gcc = "$devkit\msys64\mingw64\bin\gcc.exe"
    $env:PATH = "$devkit\msys64\mingw64\bin;" + $env:PATH
}
$inc = @("-I", $src, "-I", (Join-Path $src "compat"))
foreach ($p in @("$devkit\portlibs\switch2\include", "$devkit\portlibs\switch\include")) {
    if (Test-Path $p) { $inc += @("-I", $p) }
}
$sources = @(
    "compat\nsofile.c", "compat\a64.c", "aoc.c", "nup.c", "crypto.c", "pkg.c", "ncz.c", "nsp.c",
    "stage.c", "wb.c", "dlcpkg.c", "dlc_game.c", "fixes.c", "compat_words.c", "convert.c", "util.c",
    (Join-Path $PSScriptRoot "pc_nsp_main.c"),
    (Join-Path $root "tools\pc-dlc-helper\pc_dlc_shim.c")
)
$objs = @()
foreach ($rel in $sources) {
    $full = if ([IO.Path]::IsPathRooted($rel)) { $rel } else { Join-Path $src $rel }
    $obj = Join-Path $out ([IO.Path]::GetFileNameWithoutExtension($full) + ".o")
    & $gcc -std=gnu11 -O2 @inc -c $full -o $obj
    if ($LASTEXITCODE -ne 0) { throw "compile failed: $rel" }
    $objs += $obj
}
$exe = Join-Path $out "SeedFusion-NSP-Tool.exe"
& $gcc '-o' $exe @objs '-Wl,-Bstatic' '-lzstd' '-Wl,-Bdynamic' '-static-libgcc' '-municode' '-mconsole'
if ($LASTEXITCODE -ne 0) { throw "link failed" }
Copy-Item $exe (Join-Path $PSScriptRoot "..\pc-converter\SeedFusion-NSP-Tool.exe") -Force
Write-Host "built: $exe"
