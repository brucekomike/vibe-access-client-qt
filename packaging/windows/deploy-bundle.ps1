<#
.SYNOPSIS
    Assemble a self-contained Windows runtime bundle (dist-windows/) with Qt 6, QML imports,
    OpenSSL 3 DLLs, TLS plugins, and MSVC VC143 CRT runtime DLLs so end users need nothing preinstalled.
.EXAMPLE
    .\packaging\windows\deploy-bundle.ps1
.EXAMPLE
    .\packaging\windows\deploy-bundle.ps1 -BuildDir build-release -DistDir dist-windows -QtRoot C:\Qt\6.8.3\msvc2022_64 -OpenSSLRoot C:\Qt\Tools\OpenSSLv3\Win_x64
#>
param(
    [string]$BuildDir = "",
    [string]$DistDir = "",
    [string]$ExeName = "vibe-access.exe",
    [string]$QtRoot = "C:\Qt\6.8.3\msvc2022_64",
    [string]$OpenSSLRoot = "C:\Qt\Tools\OpenSSLv3\Win_x64",
    [string]$VcRedistDir = ""
)

$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$repoRoot = (Resolve-Path (Join-Path $scriptDir "..\..")).Path

if (-not $BuildDir) {
    $BuildDir = Join-Path $repoRoot "build-release"
}
if (-not $DistDir) {
    $DistDir = Join-Path $repoRoot "dist-windows"
}

$exeSrc = Join-Path $BuildDir $ExeName
if (-not (Test-Path $exeSrc)) {
    throw "Built executable not found: $exeSrc"
}

$windeployqt = Join-Path $QtRoot "bin\windeployqt.exe"
if (-not (Test-Path $windeployqt)) {
    throw "windeployqt.exe not found at $windeployqt"
}

$qmlDir = Join-Path $repoRoot "src\app\qml"
if (-not (Test-Path $qmlDir)) {
    throw "QML directory not found: $qmlDir"
}

# Start from a clean output directory so stale DLLs do not accumulate.
if (Test-Path $DistDir) {
    Remove-Item -Recurse -Force $DistDir
}
New-Item -ItemType Directory -Force -Path $DistDir | Out-Null
Copy-Item -Path $exeSrc -Destination (Join-Path $DistDir $ExeName) -Force

Write-Host "Running windeployqt into $DistDir ..."
& $windeployqt --release --no-translations --qmldir $qmlDir (Join-Path $DistDir $ExeName)
if ($LASTEXITCODE -ne 0) {
    throw "windeployqt failed with exit code $LASTEXITCODE"
}

# Copy OpenSSL 3 runtime DLLs required by vibe_core (Ed25519) and optional Qt OpenSSL TLS backend.
$opensslBin = Join-Path $OpenSSLRoot "bin"
foreach ($dll in @("libcrypto-3-x64.dll", "libssl-3-x64.dll")) {
    $src = Join-Path $opensslBin $dll
    if (-not (Test-Path $src)) {
        throw "Required OpenSSL DLL not found: $src"
    }
    Copy-Item -Path $src -Destination (Join-Path $DistDir $dll) -Force
}

# Ensure OpenSSL TLS backend plugin is deployed alongside Schannel/certonly backends.
$tlsDst = Join-Path $DistDir "tls"
New-Item -ItemType Directory -Force -Path $tlsDst | Out-Null
foreach ($plugin in @("qcertonlybackend.dll", "qschannelbackend.dll", "qopensslbackend.dll")) {
    $src = Join-Path $QtRoot "plugins\tls\$plugin"
    if (Test-Path $src) {
        Copy-Item -Path $src -Destination (Join-Path $tlsDst $plugin) -Force
    }
}

# Locate and copy MSVC 2022 (VC143) x64 CRT runtime DLLs (app-local deployment).
if (-not $VcRedistDir) {
    $redistCandidates = @(
        "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Redist\MSVC",
        "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Redist\MSVC",
        "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Redist\MSVC",
        "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Redist\MSVC"
    )
    foreach ($base in $redistCandidates) {
        if (Test-Path $base) {
            $crt = Get-ChildItem -Path $base -Directory -ErrorAction SilentlyContinue |
                Sort-Object Name -Descending |
                ForEach-Object { Join-Path $_.FullName "x64\Microsoft.VC143.CRT" } |
                Where-Object { Test-Path $_ } |
                Select-Object -First 1
            if ($crt) {
                $VcRedistDir = $crt
                break
            }
        }
    }
}

if (-not $VcRedistDir -or -not (Test-Path $VcRedistDir)) {
    throw "VC143 x64 CRT directory not found. Pass -VcRedistDir explicitly."
}

Write-Host "Copying VC143 CRT DLLs from $VcRedistDir ..."
Get-ChildItem -Path $VcRedistDir -Filter "*.dll" | ForEach-Object {
    Copy-Item -Path $_.FullName -Destination (Join-Path $DistDir $_.Name) -Force
}

# Verify critical runtime files exist.
$requiredFiles = @(
    $ExeName,
    "Qt6Core.dll",
    "Qt6Gui.dll",
    "Qt6Network.dll",
    "Qt6Qml.dll",
    "Qt6Quick.dll",
    "Qt6QuickControls2.dll",
    "libcrypto-3-x64.dll",
    "libssl-3-x64.dll",
    "vcruntime140.dll",
    "vcruntime140_1.dll",
    "msvcp140.dll",
    "platforms\qwindows.dll",
    "tls\qschannelbackend.dll"
)
foreach ($rel in $requiredFiles) {
    $full = Join-Path $DistDir $rel
    if (-not (Test-Path $full)) {
        throw "Missing required runtime file in bundle: $rel"
    }
}

$files = Get-ChildItem -Path $DistDir -Recurse -File
$totalBytes = ($files | Measure-Object -Property Length -Sum).Sum
Write-Host "Bundle ready: $DistDir"
Write-Host "Files:   $($files.Count)"
Write-Host "Size:    $totalBytes bytes ($([math]::Round($totalBytes / 1MB, 2)) MB)"
