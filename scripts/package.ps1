param(
    [string]$QtDir = $env:QT_DIR,
    [string]$Configuration = "Release",
    [string]$CMakeExe = "cmake",
    [string]$DistDir = "dist\MyTradingView"
)

$ErrorActionPreference = "Stop"

if (-not $QtDir -or -not (Test-Path (Join-Path $QtDir "bin\windeployqt.exe"))) {
    throw "Qt not found: pass -QtDir <Qt install dir> containing bin\windeployqt.exe, or set QT_DIR."
}
$cmakeAvailable = (Get-Command $CMakeExe -ErrorAction SilentlyContinue) -or (Test-Path $CMakeExe)
if (-not $cmakeAvailable) {
    throw "CMake not found: pass -CMakeExe <cmake.exe> or add it to PATH."
}

$root = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $root "build"
$exe = Join-Path $buildDir "$Configuration\MyTradingView.exe"

if (-not (Test-Path (Join-Path $buildDir "CMakeCache.txt"))) {
    & $CMakeExe -S $root -B $buildDir -G "Visual Studio 17 2022" -A x64 "-DCMAKE_PREFIX_PATH=$QtDir"
    if ($LASTEXITCODE -ne 0) {
        throw "CMake configure failed"
    }
}

& $CMakeExe --build $buildDir --config $Configuration
if ($LASTEXITCODE -ne 0) {
    throw "Build failed"
}

$dist = Join-Path $root $DistDir
if (Test-Path $dist) {
    Remove-Item -Recurse -Force $dist
}
New-Item -ItemType Directory -Path $dist -Force | Out-Null
Copy-Item $exe $dist

& (Join-Path $QtDir "bin\windeployqt.exe") "--$($Configuration.ToLower())" --no-translations --qmldir (Join-Path $root "qml") (Join-Path $dist "MyTradingView.exe")
if ($LASTEXITCODE -ne 0) {
    throw "windeployqt failed"
}

Write-Host "Package ready: $dist"
