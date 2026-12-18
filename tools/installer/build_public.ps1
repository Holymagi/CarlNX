param(
    [switch]$OneFile = $false
)

$ErrorActionPreference = "Stop"

$Version         = "v0.5.0"
$ScriptDir       = Split-Path -Parent $MyInvocation.MyCommand.Path
$RepoRoot        = (Resolve-Path (Join-Path $ScriptDir "..\..")).Path
$EntryScript     = Join-Path $ScriptDir "carlnx_installer.py"
$AssetsDir       = Join-Path $ScriptDir "assets"
$Ps2Dir          = Join-Path $ScriptDir "ps2_effects"
$DistDir         = Join-Path $ScriptDir "dist"
$WorkDir         = Join-Path $ScriptDir "build"
$StagedAssetsDir = Join-Path $WorkDir "staged_assets"
$VersionFile     = Join-Path $ScriptDir "version_info.txt"
$RepoIconJpg     = Join-Path $RepoRoot "port\switch\icon.jpg"

$DistFolderName  = "CarlNX_Installer_$Version"
$ExeBaseName     = if ($OneFile) { "CarlNX_Installer_$Version" } else { "CarlNX_Installer" }
$ZipPath         = Join-Path $DistDir "CarlNX_Installer_${Version}_win64.zip"

if (-not (Test-Path -LiteralPath $EntryScript -PathType Leaf)) {
    throw "Installer entry script not found: $EntryScript"
}
if (-not (Test-Path -LiteralPath $AssetsDir -PathType Container)) {
    throw "Assets directory not found: $AssetsDir"
}
if (-not (Test-Path -LiteralPath $VersionFile -PathType Leaf)) {
    throw "Version info file not found: $VersionFile"
}
if (-not (Test-Path -LiteralPath $RepoIconJpg -PathType Leaf)) {
    throw "Icon source not found: $RepoIconJpg"
}

# Ensure public build runs with dev profile disabled
$env:CARLNX_DEV_PROFILE = "0"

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

New-Item -ItemType Directory -Path $WorkDir -Force | Out-Null
New-Item -ItemType Directory -Path $DistDir -Force | Out-Null

# Stage optimized assets in build/staged_assets (keeps repo assets untouched in git)
Write-Host "[CarlNX] Staging optimized assets in $StagedAssetsDir..." -ForegroundColor Cyan
$env:CARLNX_STAGE_SRC = $AssetsDir
$env:CARLNX_STAGE_DST = $StagedAssetsDir
$env:CARLNX_ICON_SRC  = $RepoIconJpg

$StagePy = @'
import os
import shutil
from PIL import Image

src_dir = os.environ["CARLNX_STAGE_SRC"]
dst_dir = os.environ["CARLNX_STAGE_DST"]
icon_src = os.environ["CARLNX_ICON_SRC"]

if os.path.exists(dst_dir):
    shutil.rmtree(dst_dir)
os.makedirs(dst_dir, exist_ok=True)

splash_names = {"splash_eax.jpeg", "splash_nvidia_qr.jpeg"}
resample = getattr(Image, "Resampling", Image).LANCZOS

for name in sorted(os.listdir(src_dir)):
    src_path = os.path.join(src_dir, name)
    dst_path = os.path.join(dst_dir, name)
    if not os.path.isfile(src_path):
        continue
    if name in splash_names:
        with Image.open(src_path) as img:
            resized = img.convert("RGB").resize((1024, 1024), resample)
            resized.save(dst_path, format="JPEG", quality=90, subsampling=0, optimize=True)
        orig_kb = os.path.getsize(src_path) / 1024.0
        new_kb = os.path.getsize(dst_path) / 1024.0
        print(f"  staged {name}: {orig_kb:.1f} KB -> {new_kb:.1f} KB (1024x1024)")
    else:
        shutil.copy2(src_path, dst_path)

ico_dst = os.path.join(dst_dir, "carlnx.ico")
with Image.open(icon_src) as icon_img:
    icon_rgba = icon_img.convert("RGBA")
    icon_rgba.save(
        ico_dst,
        format="ICO",
        sizes=[(16, 16), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)],
    )
print(f"  generated carlnx.ico: {os.path.getsize(ico_dst) / 1024.0:.1f} KB")
'@

$StageScriptPath = Join-Path $WorkDir "_stage_assets.py"
Set-Content -LiteralPath $StageScriptPath -Value $StagePy -Encoding UTF8
& $PythonCmd $StageScriptPath
if ($LASTEXITCODE -ne 0) {
    throw "Asset staging failed with exit code $LASTEXITCODE."
}

$StagedIcon = Join-Path $StagedAssetsDir "carlnx.ico"
if (-not (Test-Path -LiteralPath $StagedIcon -PathType Leaf)) {
    throw "Staged icon not found: $StagedIcon"
}

# Clean previous build outputs
foreach ($OldPath in @(
    (Join-Path $DistDir $ExeBaseName),
    (Join-Path $DistDir $DistFolderName),
    (Join-Path $DistDir "CarlNX_Installer_$Version.exe"),
    $ZipPath
)) {
    if (Test-Path -LiteralPath $OldPath) {
        Remove-Item -LiteralPath $OldPath -Recurse -Force
    }
}

$PyArgs = @(
    "-m", "PyInstaller",
    "--noconfirm",
    "--clean",
    "--windowed",
    "--noupx",
    "--name", $ExeBaseName,
    "--distpath", $DistDir,
    "--workpath", $WorkDir,
    "--specpath", $WorkDir,
    "--version-file", $VersionFile,
    "--icon", $StagedIcon,
    "--collect-all", "customtkinter",
    "--exclude-module", "numpy",
    "--exclude-module", "ssl",
    "--exclude-module", "_ssl",
    "--exclude-module", "PIL._avif",
    "--exclude-module", "PIL._webp",
    "--exclude-module", "PIL._imagingcms",
    "--exclude-module", "unittest",
    "--exclude-module", "pydoc",
    "--exclude-module", "doctest",
    "--add-data", "$StagedAssetsDir;assets"
)

if ($OneFile) {
    $PyArgs += "--onefile"
} else {
    $PyArgs += @("--onedir", "--contents-directory", "_internal")
}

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

$ModeLabel = if ($OneFile) { "onefile" } else { "onedir" }
Write-Host "[CarlNX] Building $ExeBaseName ($ModeLabel) using $PythonCmd..." -ForegroundColor Green
& $PythonCmd @PyArgs
if ($LASTEXITCODE -ne 0) {
    throw "PyInstaller build failed with exit code $LASTEXITCODE."
}

if ($OneFile) {
    $OutExe = Join-Path $DistDir "$ExeBaseName.exe"
    if (-not (Test-Path -LiteralPath $OutExe -PathType Leaf)) {
        throw "Expected output executable not found: $OutExe"
    }
    $ExeSizeMB = [Math]::Round((Get-Item -LiteralPath $OutExe).Length / 1MB, 2)
    $ExeHash   = (Get-FileHash -LiteralPath $OutExe -Algorithm SHA256).Hash.ToLowerInvariant()
    Write-Host "[CarlNX] Build complete: $OutExe ($ExeSizeMB MB)" -ForegroundColor Green
    Write-Host "[CarlNX] EXE SHA-256: $ExeHash" -ForegroundColor Green
} else {
    $RawOutDir   = Join-Path $DistDir $ExeBaseName
    $FinalOutDir = Join-Path $DistDir $DistFolderName
    if (-not (Test-Path -LiteralPath $RawOutDir -PathType Container)) {
        throw "Expected onedir output folder not found: $RawOutDir"
    }
    Move-Item -LiteralPath $RawOutDir -Destination $FinalOutDir

    $OutExe = Join-Path $FinalOutDir "$ExeBaseName.exe"
    if (-not (Test-Path -LiteralPath $OutExe -PathType Leaf)) {
        throw "Expected output executable not found: $OutExe"
    }

    Write-Host "[CarlNX] Creating clean zip archive: $ZipPath..." -ForegroundColor Cyan
    $env:CARLNX_ZIP_SRC_DIR = $FinalOutDir
    $env:CARLNX_ZIP_ROOT    = $DistDir
    $env:CARLNX_ZIP_OUT     = $ZipPath

    $ZipPy = @'
import os
import zipfile

src_dir = os.environ["CARLNX_ZIP_SRC_DIR"]
root_dir = os.environ["CARLNX_ZIP_ROOT"]
zip_out = os.environ["CARLNX_ZIP_OUT"]

file_count = 0
with zipfile.ZipFile(zip_out, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
    for cur_root, dirs, files in os.walk(src_dir):
        dirs.sort()
        files.sort()
        for fname in files:
            full_path = os.path.join(cur_root, fname)
            arc_name = os.path.relpath(full_path, root_dir).replace("\\", "/")
            zf.write(full_path, arc_name)
            file_count += 1
print(f"  archived {file_count} files -> {zip_out}")
'@

    $ZipScriptPath = Join-Path $WorkDir "_make_zip.py"
    Set-Content -LiteralPath $ZipScriptPath -Value $ZipPy -Encoding UTF8
    & $PythonCmd $ZipScriptPath
    if ($LASTEXITCODE -ne 0) {
        throw "Zip packaging failed with exit code $LASTEXITCODE."
    }

    $DirBytes  = (Get-ChildItem -LiteralPath $FinalOutDir -Recurse -File | Measure-Object -Property Length -Sum).Sum
    $DirMB     = [Math]::Round($DirBytes / 1MB, 2)
    $ExeSizeMB = [Math]::Round((Get-Item -LiteralPath $OutExe).Length / 1MB, 2)
    $ExeHash   = (Get-FileHash -LiteralPath $OutExe -Algorithm SHA256).Hash.ToLowerInvariant()
    $ZipBytes  = (Get-Item -LiteralPath $ZipPath).Length
    $ZipMB     = [Math]::Round($ZipBytes / 1MB, 2)
    $ZipHash   = (Get-FileHash -LiteralPath $ZipPath -Algorithm SHA256).Hash.ToLowerInvariant()

    Write-Host "[CarlNX] Build complete: $FinalOutDir ($DirMB MB unpacked, $ExeBaseName.exe $ExeSizeMB MB)" -ForegroundColor Green
    Write-Host "[CarlNX] EXE SHA-256: $ExeHash" -ForegroundColor Green
    Write-Host "[CarlNX] ZIP Package: $ZipPath ($ZipMB MB, $ZipBytes bytes)" -ForegroundColor Green
    Write-Host "[CarlNX] ZIP SHA-256: $ZipHash" -ForegroundColor Green
}
