$ErrorActionPreference = "Stop"

$ScriptDir   = Split-Path -Parent $MyInvocation.MyCommand.Path
$EntryScript = Join-Path $ScriptDir "carlnx_installer.py"
$AssetsDir   = Join-Path $ScriptDir "assets"
$Ps2Dir      = Join-Path $ScriptDir "ps2_effects"
$DistDir     = Join-Path $ScriptDir "dist"
$WorkDir     = Join-Path $ScriptDir "build"
$ExeName     = "CarlNX_Installer_v0.4.1"

if (-not (Test-Path -LiteralPath $EntryScript -PathType Leaf)) {
    throw "Installer entry script not found: $EntryScript"
}
if (-not (Test-Path -LiteralPath $AssetsDir -PathType Container)) {
    throw "Assets directory not found: $AssetsDir"
}

# Ensure public build runs with dev profile disabled
$env:CARLNX_DEV_PROFILE = "0"

$PyArgs = @(
    "-m", "PyInstaller",
    "--noconfirm",
    "--onefile",
    "--windowed",
    "--noupx",
    "--name", $ExeName,
    "--distpath", $DistDir,
    "--workpath", $WorkDir,
    "--specpath", $ScriptDir,
    "--collect-all", "customtkinter",
    "--exclude-module", "numpy",
    "--add-data", "$AssetsDir;assets"
)

if (Test-Path -LiteralPath $Ps2Dir -PathType Container) {
    $HasPs2Files = Get-ChildItem -LiteralPath $Ps2Dir -Recurse -File -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($null -ne $HasPs2Files) {
        Write-Host "[CarlNX] Bundling optional ps2_effects/ directory..." -ForegroundColor Cyan
        $PyArgs += @("--add-data", "$Ps2Dir;ps2_effects")
    } else {
        Write-Host "[CarlNX] ps2_effects/ is empty; skipping bundle." -ForegroundColor Yellow
    }
} else {
    Write-Host "[CarlNX] ps2_effects/ not found; skipping bundle." -ForegroundColor Yellow
}

$PyArgs += $EntryScript

# Prefer native Windows Python launcher (avoids devkitPro/MSYS2 python shadowing PATH)
$PythonCmd = $null
if (Get-Command py -ErrorAction SilentlyContinue) {
    $PythonCmd = "py"
} else {
    $WinPy = Get-Command python -All -ErrorAction SilentlyContinue |
        Where-Object { $_.Source -notmatch 'msys2|devkitPro' } |
        Select-Object -First 1
    $PythonCmd = if ($WinPy) { $WinPy.Source } else { "python" }
}

Write-Host "[CarlNX] Building $ExeName.exe using $PythonCmd..." -ForegroundColor Green
& $PythonCmd @PyArgs
if ($LASTEXITCODE -ne 0) {
    throw "PyInstaller build failed with exit code $LASTEXITCODE."
}

$OutExe = Join-Path $DistDir "$ExeName.exe"
if (-not (Test-Path -LiteralPath $OutExe -PathType Leaf)) {
    throw "Expected output executable not found: $OutExe"
}

$SizeMB = [Math]::Round((Get-Item -LiteralPath $OutExe).Length / 1MB, 2)
Write-Host "[CarlNX] Build complete: $OutExe ($SizeMB MB)" -ForegroundColor Green
