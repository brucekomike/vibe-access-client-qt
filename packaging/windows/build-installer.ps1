<#
.SYNOPSIS
    Build the Windows Inno Setup installer (.exe) from a deployed Qt bundle directory.
.EXAMPLE
    .\packaging\windows\build-installer.ps1
.EXAMPLE
    .\packaging\windows\build-installer.ps1 -AppName "Qing Access" -AppPublisher "Qing Audio" -AppURL "https://github.com/Qing-Audio" -OutputBaseFilename "QingAccess-0.1.0-Windows-x64"
#>
param(
    [string]$AppName = "Vibe Access",
    [string]$AppVersion = "0.1.0",
    [string]$AppPublisher = "Vibe Access",
    [string]$AppURL = "https://github.com/brucekomike/vibe-access-client-qt",
    [string]$AppExeName = "vibe-access.exe",
    [string]$AppId = "{{7E5D3A9B-4F12-4A8E-9C3D-2B6F8A1E5D40}",
    [string]$DistDir = "",
    [string]$OutputDir = "",
    [string]$OutputBaseFilename = ""
)

$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$repoRoot = (Resolve-Path (Join-Path $scriptDir "..\..")).Path
$issFile = Join-Path $scriptDir "vibe-access.iss"

if (-not $DistDir) {
    $DistDir = Join-Path $repoRoot "dist-windows"
}
if (-not $OutputDir) {
    $OutputDir = Join-Path $repoRoot "dist-installer"
}
if (-not $OutputBaseFilename) {
    $safeName = $AppName -replace '\s+', ''
    $OutputBaseFilename = "$safeName-$AppVersion-Windows-x64"
}

$exePath = Join-Path $DistDir $AppExeName
if (-not (Test-Path $exePath)) {
    throw "Deployed executable not found: $exePath (run windeployqt into dist-windows first)."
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
    "/DAppId=$AppId",
    "/DDistDir=$DistDir",
    "/DOutputDir=$OutputDir",
    "/DOutputBaseFilename=$OutputBaseFilename",
    $issFile
)

Write-Host "Using ISCC: $iscc"
Write-Host "Building $OutputBaseFilename.exe from $DistDir ..."
& $iscc @args
if ($LASTEXITCODE -ne 0) {
    throw "ISCC failed with exit code $LASTEXITCODE"
}

$installerPath = Join-Path $OutputDir "$OutputBaseFilename.exe"
$item = Get-Item $installerPath
$sha256 = (Get-FileHash -Path $installerPath -Algorithm SHA256).Hash.ToLower()
Write-Host "Created: $installerPath"
Write-Host "Size:    $($item.Length) bytes ($([math]::Round($item.Length / 1MB, 2)) MB)"
Write-Host "SHA-256: $sha256"
