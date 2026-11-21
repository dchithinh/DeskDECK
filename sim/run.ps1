$paramTest = $args -contains '-Test'
$paramBinary = $args -contains '-Binary'
$storageFormat = if ($paramBinary) { 0 } else { 1 }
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
    -DCMAKE_CXX_COMPILER=g++ `
    "-DDECK_STORAGE_FORMAT_JSON=$storageFormat"
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

$exe = Join-Path $build "deskdeck_sim.exe"
$exePath = [System.IO.Path]::GetFullPath($exe)
Get-Process -Name "deskdeck_sim" -ErrorAction SilentlyContinue |
    Where-Object { $_.Path -and [System.IO.Path]::GetFullPath($_.Path).Equals($exePath, [System.StringComparison]::OrdinalIgnoreCase) } |
    Stop-Process -Force

if ($paramTest) {
    if ($paramBinary) {
        & $cmake --build $build --target test_focus_backend test_focus_binary
    } else {
        & $cmake --build $build --target test_focus_backend test_camera_backend test_camera_decode test_camera_stream test_pipeline test_focus_layout test_camera_ui test_display_sleep test_time_sync test_wifi_backend test_wifi_ui test_weather_backend test_weather_fetch test_weather_ui test_idle_settings test_idle_ui
    }
} else {
    & $cmake --build $build
}
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

if ($paramTest) {
    $testNames = if ($paramBinary) { @('test_focus_backend', 'test_focus_binary') } else { @('test_display_sleep', 'test_focus_backend', 'test_camera_backend', 'test_camera_decode', 'test_camera_stream', 'test_pipeline', 'test_focus_layout', 'test_camera_ui', 'test_time_sync', 'test_wifi_backend', 'test_wifi_ui', 'test_weather_backend', 'test_weather_fetch', 'test_weather_ui', 'test_idle_settings', 'test_idle_ui') }
    foreach ($name in $testNames) {
        $testExe = Join-Path $build "$name.exe"
        $testDir = Join-Path $build "$name-data"
        New-Item -ItemType Directory -Force -Path $testDir | Out-Null
        Push-Location $testDir
        try {
            & $testExe
            if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
        } finally {
            Pop-Location
        }
    }
    exit 0
}

if (-not (Test-Path $exe)) {
    $exe = Join-Path $build "deskdeck_sim"
}
& $exe
