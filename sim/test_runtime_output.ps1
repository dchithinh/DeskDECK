$ErrorActionPreference = "Stop"

$sim = $PSScriptRoot
$build = Join-Path $sim "build"
$cmake = "C:\Espressif\tools\cmake\4.0.3\bin\cmake.exe"
if (-not (Test-Path $cmake)) {
    $cmake = "cmake"
}

$wrongOutput = Join-Path $sim "_wrong-runtime-output"
& $cmake -S $sim -B $build "-DCMAKE_RUNTIME_OUTPUT_DIRECTORY=$wrongOutput"
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

$cache = Get-Content -Raw -LiteralPath (Join-Path $build "CMakeCache.txt")
$match = [regex]::Match($cache, '(?m)^CMAKE_RUNTIME_OUTPUT_DIRECTORY:[^=]*=(.+)$')
if (-not $match.Success) {
    throw "CMAKE_RUNTIME_OUTPUT_DIRECTORY is not configured"
}

$actual = [System.IO.Path]::GetFullPath($match.Groups[1].Value.Trim())
$expected = [System.IO.Path]::GetFullPath($build)
if (-not $actual.Equals($expected, [System.StringComparison]::OrdinalIgnoreCase)) {
    throw "Simulator output is '$actual'; expected '$expected' so run.ps1 launches the binary it just built"
}

Write-Output "[PASS] Simulator runtime output is $actual"
