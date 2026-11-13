$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
if (-not $root) {
    $root = (Resolve-Path "$PSScriptRoot\..").Path
}
$sim = Join-Path $root "sim"
$build = Join-Path $sim "build"
$ninja = "C:\Espressif\tools\ninja\1.12.1\ninja.exe"
$cmake = "C:\Espressif\tools\cmake\4.0.3\bin\cmake.exe"
if (-not (Test-Path $cmake)) {
    $cmake = "cmake"
}

$gen = @()
if (Test-Path $ninja) {
    $gen = @("-G", "Ninja", "-DCMAKE_MAKE_PROGRAM=$ninja")
}

& $cmake -S $sim -B $build @gen `
    -DCMAKE_BUILD_TYPE=RelWithDebInfo `
    -DCMAKE_C_COMPILER=gcc `
    -DCMAKE_CXX_COMPILER=g++
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

$exe = Join-Path $build "deskdeck_sim.exe"
$exePath = [System.IO.Path]::GetFullPath($exe)
Get-Process -Name "deskdeck_sim" -ErrorAction SilentlyContinue |
    Where-Object { $_.Path -and [System.IO.Path]::GetFullPath($_.Path).Equals($exePath, [System.StringComparison]::OrdinalIgnoreCase) } |
    Stop-Process -Force

& $cmake --build $build
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

if (-not (Test-Path $exe)) {
    $exe = Join-Path $build "deskdeck_sim"
}
& $exe
