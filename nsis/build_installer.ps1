# Build the single x64 auto-language NSIS installer for void Image Viewer.
# Usage: .\build_installer.ps1 [-VsVersion vs2026] [-BuildConfig Release]
# Output: ..\release\<VERSION>\voidImageViewer-Setup.exe

param(
    [string]$VsVersion = "vs2026",
    [string]$BuildConfig = "Release"
)

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $ScriptDir

$makensis = $null
$cmd = Get-Command makensis.exe -ErrorAction SilentlyContinue
if ($cmd) {
    $makensis = $cmd.Source
} else {
    foreach ($p in @(
        "C:\Program Files (x86)\NSIS\makensis.exe",
        "C:\Program Files\NSIS\makensis.exe"
    )) {
        if (Test-Path $p) { $makensis = $p; break }
    }
}
if (-not $makensis) {
    Write-Host "Error: makensis.exe not found in PATH or Program Files." -ForegroundColor Red
    exit 1
}

if (-not (Test-Path "version.nsh")) {
    Write-Host "Error: version.nsh not found!" -ForegroundColor Red
    exit 1
}

$verLine = Select-String -Path "version.nsh" -Pattern '!define VERSION "([^"]+)"' | Select-Object -First 1
if (-not $verLine) {
    Write-Host "Error: VERSION define not found in version.nsh!" -ForegroundColor Red
    exit 1
}
$Version = $verLine.Matches[0].Groups[1].Value

$ExePath = "..\$VsVersion\x64\$BuildConfig\voidImageViewer.exe"
if (-not (Test-Path $ExePath)) {
    Write-Host "Error: $ExePath not found! Build Release|x64 first." -ForegroundColor Red
    exit 1
}

$OutDir = "..\release\$Version"
if (-not (Test-Path $OutDir)) {
    New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
}

Write-Host "Building x64 installer -> $OutDir\voidImageViewer-Setup.exe" -ForegroundColor Cyan
& $makensis /V2 "/DVS_VERSION=$VsVersion" "/DBUILD_CONFIG=$BuildConfig" "installer.nsi"
if ($LASTEXITCODE -ne 0) {
    Write-Host "Installer build failed!" -ForegroundColor Red
    exit 1
}

Write-Host "Installer built: $OutDir\voidImageViewer-Setup.exe" -ForegroundColor Green
