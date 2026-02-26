$ErrorActionPreference = "Stop"

$ProjectDir = $PSScriptRoot
$BuildDir = Join-Path $ProjectDir "build"
$InstallDir = Join-Path $env:USERPROFILE ".local\bin"
$ConfigDir = Join-Path $env:USERPROFILE ".config\kspad"

Write-Host "=== kspad installer ===" -ForegroundColor Cyan

# 1. Check dependencies
foreach ($dep in @("g++", "cmake", "make")) {
    if (-not (Get-Command $dep -ErrorAction SilentlyContinue)) {
        Write-Host "Installing $dep via scoop..." -ForegroundColor Yellow
        scoop install $dep
    }
}

# 2. Build
Write-Host "`nBuilding..." -ForegroundColor Cyan
cmake -B $BuildDir -G "MinGW Makefiles" -DCMAKE_MAKE_PROGRAM=make -S $ProjectDir
cmake --build $BuildDir

if (-not (Test-Path (Join-Path $BuildDir "kspad.exe"))) {
    Write-Error "Build failed."
    exit 1
}

# 3. Install binaries
Write-Host "`nInstalling to $InstallDir..." -ForegroundColor Cyan
New-Item -ItemType Directory -Path $InstallDir -Force | Out-Null
Copy-Item (Join-Path $BuildDir "kspad.exe")  $InstallDir -Force
Copy-Item (Join-Path $BuildDir "kspadc.exe") $InstallDir -Force

# 4. Add to PATH if needed
$userPath = [Environment]::GetEnvironmentVariable("Path", "User")
if ($userPath -notlike "*$InstallDir*") {
    [Environment]::SetEnvironmentVariable("Path", "$userPath;$InstallDir", "User")
    $env:Path += ";$InstallDir"
    Write-Host "Added $InstallDir to PATH." -ForegroundColor Green
}

# 5. Create config if it doesn't exist
if (-not (Test-Path (Join-Path $ConfigDir "config.json"))) {
    New-Item -ItemType Directory -Path $ConfigDir -Force | Out-Null
    Copy-Item (Join-Path $ProjectDir "config.example.json") (Join-Path $ConfigDir "config.json")
    Write-Host "Created default config at $ConfigDir\config.json" -ForegroundColor Green
} else {
    Write-Host "Config already exists at $ConfigDir\config.json, skipping." -ForegroundColor Yellow
}

Write-Host "`n=== Installation complete ===" -ForegroundColor Green
Write-Host "  kspad.exe  -> $InstallDir\kspad.exe"
Write-Host "  kspadc.exe -> $InstallDir\kspadc.exe"
Write-Host "`nRun 'komorebi-restart' or 'kspad' to start the daemon." -ForegroundColor Cyan
