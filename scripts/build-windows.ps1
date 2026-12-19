<#
.SYNOPSIS
  Builds ASHI Studio on Windows: compiles, runs tests, stages Qt and FFmpeg,
  and produces dist\ASHI-Studio-Setup.exe with Inno Setup.

.PARAMETER QtDir
  Qt 6 kit root, e.g. C:\Qt\6.7.3\msvc2019_64. Defaults to $env:QT_ROOT_DIR.

.PARAMETER Version
  Application version written into the installer.

.PARAMETER SkipTests
  Skip ctest (for quick local iterations).

.EXAMPLE
  .\scripts\build-windows.ps1 -QtDir C:\Qt\6.7.3\msvc2019_64 -Version 0.1.0
#>
param(
    [string]$QtDir = $env:QT_ROOT_DIR,
    [string]$Version = "0.1.0",
    [switch]$SkipTests
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

if (-not $QtDir) { throw "Pass -QtDir or set QT_ROOT_DIR to the Qt 6 kit root." }
$windeployqt = Join-Path $QtDir "bin\windeployqt.exe"
if (-not (Test-Path $windeployqt)) { throw "windeployqt not found at $windeployqt" }

$build = Join-Path $root "build-win"
$stage = Join-Path $root "stage"
$dist = Join-Path $root "dist"
$ffmpegDir = Join-Path $root "third_party\ffmpeg"

# ---- 1. FFmpeg (LGPL/GPL build from gyan.dev, Windows essentials) -------------
if (-not (Test-Path (Join-Path $ffmpegDir "bin\ffmpeg.exe"))) {
    Write-Host "Downloading FFmpeg..."
    New-Item -ItemType Directory -Force -Path $ffmpegDir | Out-Null
    $zip = Join-Path $env:TEMP "ffmpeg-release-essentials.zip"
    Invoke-WebRequest -Uri "https://www.gyan.dev/ffmpeg/builds/ffmpeg-release-essentials.zip" -OutFile $zip
    $extract = Join-Path $env:TEMP "ffmpeg-extract"
    if (Test-Path $extract) { Remove-Item -Recurse -Force $extract }
    Expand-Archive -Path $zip -DestinationPath $extract
    $inner = Get-ChildItem -Directory $extract | Select-Object -First 1
    Copy-Item -Recurse -Force (Join-Path $inner.FullName "bin") (Join-Path $ffmpegDir "bin")
}

# ---- 2. Configure and build ------------------------------------------------------
cmake -S . -B $build -G "Visual Studio 17 2022" -A x64 "-DCMAKE_PREFIX_PATH=$QtDir"
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }
cmake --build $build --config Release --parallel
if ($LASTEXITCODE -ne 0) { throw "Build failed" }

# ---- 3. Tests (need FFmpeg on PATH for the end-to-end export tests) --------------
if (-not $SkipTests) {
    $env:PATH = "$(Join-Path $ffmpegDir 'bin');$env:PATH"
    ctest --test-dir $build -C Release --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw "Tests failed" }
}

# ---- 4. Stage the runtime -----------------------------------------------------------
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
New-Item -ItemType Directory -Force -Path $stage | Out-Null
Copy-Item (Join-Path $build "Release\ashi-studio.exe") $stage
& $windeployqt --release --no-translations --qmldir (Join-Path $root "qml") (Join-Path $stage "ashi-studio.exe")
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed" }
New-Item -ItemType Directory -Force -Path (Join-Path $stage "tools\ffmpeg\bin") | Out-Null
Copy-Item (Join-Path $ffmpegDir "bin\ffmpeg.exe"), (Join-Path $ffmpegDir "bin\ffprobe.exe") (Join-Path $stage "tools\ffmpeg\bin")

# ---- 5. Installer -------------------------------------------------------------------
$iscc = "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
if (-not (Test-Path $iscc)) { $iscc = "$env:ProgramFiles\Inno Setup 6\ISCC.exe" }
if (-not (Test-Path $iscc)) { throw "Inno Setup 6 not found. Install it with: choco install innosetup" }
New-Item -ItemType Directory -Force -Path $dist | Out-Null
& $iscc "/DAppVersion=$Version" "/DStageDir=$stage" "/DOutDir=$dist" (Join-Path $root "installer\ashi-studio.iss")
if ($LASTEXITCODE -ne 0) { throw "Installer build failed" }

Write-Host "Installer: $(Join-Path $dist 'ASHI-Studio-Setup.exe')" -ForegroundColor Green
