# Windows 构建 SeedFusion-DLC-Tool.exe
# 需要：mingw-w64 gcc（devkitPro 的 msys64/mingw64/bin 里自带）和 zstd 开发文件。
# 用法：在 PowerShell 里运行 .\build.ps1；成功后把 exe 复制到 .\..\pc-converter\。
$ErrorActionPreference = "Stop"

$root = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$src  = Join-Path $root "source"
$out  = Join-Path $PSScriptRoot "build"
New-Item -ItemType Directory -Force $out | Out-Null

$gcc = if ($env:CC) { $env:CC } else { "gcc" }
$pathAdd = @()
$devkit = "D:\Program Files\devkitPro"
if (Test-Path "$devkit\msys64\mingw64\bin\gcc.exe") {
    $gcc = "$devkit\msys64\mingw64\bin\gcc.exe"
    $pathAdd += "$devkit\msys64\mingw64\bin"
}
if ($pathAdd) { $env:PATH = ($pathAdd -join ";") + ";" + $env:PATH }

$inc = @("-I", $src, "-I", (Join-Path $src "compat"))
foreach ($p in @("$devkit\portlibs\switch2\include", "$devkit\portlibs\switch\include")) {
    if (Test-Path $p) { $inc += @("-I", $p) }
}

$sources = @(
    "compat\nsofile.c", "compat\a64.c", "aoc.c", "nup.c", "crypto.c", "pkg.c",
    "stage.c", "wb.c", "dlcpkg.c", "dlc_game.c", "util.c", "ncz.c",
    (Join-Path $PSScriptRoot "pc_dlc_main.c"),
    (Join-Path $PSScriptRoot "pc_dlc_shim.c")
)

$objs = @()
foreach ($rel in $sources) {
    $full = if ([IO.Path]::IsPathRooted($rel)) { $rel } else { Join-Path $src $rel }
    $name = [IO.Path]::GetFileNameWithoutExtension($full) + ".o"
    $obj = Join-Path $out $name
    & $gcc -std=gnu11 -O2 @inc -c $full -o $obj
    if ($LASTEXITCODE -ne 0) { throw "compile failed: $rel" }
    $objs += $obj
}

$exe = Join-Path $out "SeedFusion-DLC-Tool.exe"
& $gcc '-o' $exe @objs '-Wl,-Bstatic' '-lzstd' '-Wl,-Bdynamic' '-static-libgcc' '-municode' '-mconsole'
if ($LASTEXITCODE -ne 0) { throw "link failed" }
Copy-Item $exe (Join-Path $PSScriptRoot "..\pc-converter\SeedFusion-DLC-Tool.exe") -Force
Write-Host "built: $exe"