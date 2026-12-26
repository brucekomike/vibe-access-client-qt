<#
.SYNOPSIS
    Build the single-file, installation-free monolithic Windows executable (.exe)
    wrapping the self-contained dist-windows/ bundle (Qt 6 + QML + OpenSSL + VC143 CRT).
.EXAMPLE
    .\packaging\windows\build-portable-exe.ps1
.EXAMPLE
    .\packaging\windows\build-portable-exe.ps1 -AppName "Qing Access" -AppPublisher "Qing Audio" -AppURL "https://github.com/Qing-Audio"
#>
param(
    [string]$AppName = "Vibe Access",
    [string]$AppVersion = "0.1.0",
    [string]$AppPublisher = "Vibe Access",
    [string]$AppURL = "https://github.com/brucekomike/vibe-access-client-qt",
    [string]$AppExeName = "vibe-access.exe",
    [string]$DistDir = "",
    [string]$OutputDir = "",
    [string]$OutputBaseFilename = ""
)

$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$repoRoot = (Resolve-Path (Join-Path $scriptDir "..\..")).Path
$issFile = Join-Path $scriptDir "vibe-access-portable.iss"

if (-not $DistDir) {
    $DistDir = Join-Path $repoRoot "dist-windows"
}
if (-not $OutputDir) {
    $OutputDir = Join-Path $repoRoot "dist-installer"
}

$safeName = $AppName -replace '\s+', ''
if (-not $OutputBaseFilename) {
    $OutputBaseFilename = "$safeName-$AppVersion-Windows-x64-Portable"
}
$cacheFolder = "$safeName-Portable"

$exePath = Join-Path $DistDir $AppExeName
if (-not (Test-Path $exePath)) {
    throw "Deployed executable not found: $exePath (run packaging\windows\deploy-bundle.ps1 first)."
}

$isccCandidates = @(
    (Get-Command ISCC.exe -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source -ErrorAction SilentlyContinue),
    "C:\Program Files (x86)\Inno Setup 6\ISCC.exe",
    "C:\Program Files\Inno Setup 6\ISCC.exe",
    (Join-Path $env:LOCALAPPDATA "Programs\Inno Setup 6\ISCC.exe")
) | Where-Object { $_ -and (Test-Path $_) }

$iscc = $isccCandidates | Select-Object -First 1
if (-not $iscc) {
    throw "Inno Setup compiler (ISCC.exe) not found. Install via: winget install JRSoftware.InnoSetup"
}

New-Item -ItemType Directory -Force -Path $OutputDir | Out-Null

$args = @(
    "/DAppName=$AppName",
    "/DAppVersion=$AppVersion",
    "/DAppPublisher=$AppPublisher",
    "/DAppURL=$AppURL",
    "/DAppExeName=$AppExeName",
    "/DAppCacheFolder=$cacheFolder",
    "/DDistDir=$DistDir",
    "/DOutputDir=$OutputDir",
    "/DOutputBaseFilename=$OutputBaseFilename",
    $issFile
)

Write-Host "Using ISCC: $iscc"
Write-Host "Building monolithic portable EXE $OutputBaseFilename.exe from $DistDir ..."
& $iscc @args
if ($LASTEXITCODE -ne 0) {
    throw "ISCC failed with exit code $LASTEXITCODE"
}

$portablePath = Join-Path $OutputDir "$OutputBaseFilename.exe"
$item = Get-Item $portablePath
$sha256 = (Get-FileHash -Path $portablePath -Algorithm SHA256).Hash.ToLower()
Write-Host "Created: $portablePath"
Write-Host "Size:    $($item.Length) bytes ($([math]::Round($item.Length / 1MB, 2)) MB)"
Write-Host "SHA-256: $sha256"
