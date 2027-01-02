param(
    [switch]$OneFile = $false,
    [switch]$CheckOnly = $false,  # only check the version and the libraries, build nothing
    [string]$Python = ""          # the Python to build with; the newest installed one if empty
)

$ErrorActionPreference = "Stop"

$ScriptDir       = Split-Path -Parent $MyInvocation.MyCommand.Path
$EntryScript     = Join-Path $ScriptDir "carlnx_installer.py"
$AssetsDir       = Join-Path $ScriptDir "assets"
$DistDir         = Join-Path $ScriptDir "dist"
$WorkDir         = Join-Path $ScriptDir "build"
$StagedAssetsDir = Join-Path $WorkDir "staged_assets"
$VersionFile     = Join-Path $ScriptDir "version_info.txt"
$IconFile        = Join-Path $AssetsDir "ganton.ico"
$Requirements    = Join-Path $ScriptDir "requirements-windows.txt"

# The version is the installer's own APP_VERSION, as in build_linux.sh
$VersionLine = Select-String -LiteralPath $EntryScript -Pattern '^    APP_VERSION = "(v(\d+)\.(\d+)\.(\d+)[^"]*)"$'
if (@($VersionLine).Count -ne 1) {
    throw "No APP_VERSION found in $EntryScript"
}
$Version       = $VersionLine.Matches[0].Groups[1].Value
$VersionNumber = ($VersionLine.Matches[0].Groups[2..4].Value + "0") -join "."

$DistFolderName  = "ProjectGanton_Installer_$Version"
$ExeBaseName     = if ($OneFile) { "ProjectGanton_Installer_$Version" } else { "ProjectGanton_Installer" }
$ZipPath         = Join-Path $DistDir "ProjectGanton_Installer_${Version}_win64.zip"

if (-not (Test-Path -LiteralPath $EntryScript -PathType Leaf)) {
    throw "Installer entry script not found: $EntryScript"
}
if (-not (Test-Path -LiteralPath $AssetsDir -PathType Container)) {
    throw "Assets directory not found: $AssetsDir"
}
if (-not (Test-Path -LiteralPath $VersionFile -PathType Leaf)) {
    throw "Version info file not found: $VersionFile"
}
if (-not (Test-Path -LiteralPath $IconFile -PathType Leaf)) {
    throw "Icon not found: $IconFile"
}

# Ensure public build runs with dev profile disabled
$env:CARLNX_DEV_PROFILE = "0"

# Prefer native Windows Python launcher (avoids devkitPro/MSYS2 python shadowing PATH)
$PythonCmd = $Python
if ($PythonCmd) {
    Write-Host "[Ganton] Using $PythonCmd"
} elseif (Get-Command py -ErrorAction SilentlyContinue) {
    $PythonCmd = "py"
} else {
    $WinPy = Get-Command python -All -ErrorAction SilentlyContinue |
        Where-Object { $_.Source -notmatch 'msys2|devkitPro' } |
        Select-Object -First 1
    $PythonCmd = if ($WinPy) { $WinPy.Source } else { "python" }
}

New-Item -ItemType Directory -Path $WorkDir -Force | Out-Null
New-Item -ItemType Directory -Path $DistDir -Force | Out-Null

# The same libraries every time: another version would change the program without a change in the source
$CheckPy = @'
import sys
from importlib.metadata import PackageNotFoundError, version

wrong = []
for line in open(sys.argv[1], encoding="utf-8"):
    name, _, wanted = line.partition("#")[0].strip().partition("==")
    if name:
        try:
            found = version(name)
        except PackageNotFoundError:
            found = "nothing"
        if found != wanted:
            wrong.append(f"  {name}: {wanted} is needed, {found} is installed")
print(f"  Python {sys.version.split()[0]}, " + (f"{len(wrong)} wrong libraries:" if wrong else "all libraries as listed"))
print("\n".join(wrong))
sys.exit(bool(wrong))
'@
$CheckScriptPath = Join-Path $WorkDir "_check_libraries.py"
Set-Content -LiteralPath $CheckScriptPath -Value $CheckPy -Encoding UTF8
Write-Host "[Ganton] Installer $Version, file version $VersionNumber" -ForegroundColor Cyan
& $PythonCmd $CheckScriptPath $Requirements
if ($LASTEXITCODE -ne 0) {
    throw "Install the listed libraries first: $PythonCmd -m pip install -r `"$Requirements`""
}

# version_info.txt has @VERSION@ and @VERSION_TUPLE@ in place of the numbers. Written without a byte order mark.
$StagedVersionFile = Join-Path $WorkDir "version_info.txt"
$VersionText = [IO.File]::ReadAllText($VersionFile).Replace("@VERSION@", $VersionNumber).Replace("@VERSION_TUPLE@", $VersionNumber.Replace(".", ", "))
[IO.File]::WriteAllText($StagedVersionFile, $VersionText)

if ($CheckOnly) {
    Write-Host "[Ganton] Check complete, nothing was built" -ForegroundColor Green
    exit 0
}

# Stage optimized assets in build/staged_assets (keeps repo assets untouched in git)
Write-Host "[Ganton] Staging optimized assets in $StagedAssetsDir..." -ForegroundColor Cyan
$env:CARLNX_STAGE_SRC = $AssetsDir
$env:CARLNX_STAGE_DST = $StagedAssetsDir

$StagePy = @'
import os
import shutil
from PIL import Image

src_dir = os.environ["CARLNX_STAGE_SRC"]
dst_dir = os.environ["CARLNX_STAGE_DST"]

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
'@

$StageScriptPath = Join-Path $WorkDir "_stage_assets.py"
Set-Content -LiteralPath $StageScriptPath -Value $StagePy -Encoding UTF8
& $PythonCmd $StageScriptPath
if ($LASTEXITCODE -ne 0) {
    throw "Asset staging failed with exit code $LASTEXITCODE."
}

# Clean previous build outputs
foreach ($OldPath in @(
    (Join-Path $DistDir $ExeBaseName),
    (Join-Path $DistDir $DistFolderName),
    (Join-Path $DistDir "ProjectGanton_Installer_$Version.exe"),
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
    "--version-file", $StagedVersionFile,
    "--icon", $IconFile,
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

$PyArgs += $EntryScript

$ModeLabel = if ($OneFile) { "onefile" } else { "onedir" }
Write-Host "[Ganton] Building $ExeBaseName ($ModeLabel) using $PythonCmd..." -ForegroundColor Green
& $PythonCmd @PyArgs
if ($LASTEXITCODE -ne 0) {
    throw "PyInstaller build failed with exit code $LASTEXITCODE."
}

# The finished program must pass its own tests, as in build_linux.sh. Start-Process waits for a windowed program; & doesn't.
function Invoke-SelfTest([string]$Program) {
    $Report = Join-Path $WorkDir "self-test.json"
    Remove-Item -LiteralPath $Report -ErrorAction SilentlyContinue
    $Test = Start-Process -FilePath $Program -ArgumentList "--self-test", "`"$Report`"" -Wait -PassThru
    if ($Test.ExitCode -ne 0) {
        if (Test-Path -LiteralPath $Report) { Get-Content -LiteralPath $Report | Write-Host }
        throw "The self-test failed with exit code $($Test.ExitCode)."
    }
    Write-Host "[Ganton] Self-test passed" -ForegroundColor Green
}

if ($OneFile) {
    $OutExe = Join-Path $DistDir "$ExeBaseName.exe"
    if (-not (Test-Path -LiteralPath $OutExe -PathType Leaf)) {
        throw "Expected output executable not found: $OutExe"
    }
    Invoke-SelfTest $OutExe
    $ExeSizeMB = [Math]::Round((Get-Item -LiteralPath $OutExe).Length / 1MB, 2)
    $ExeHash   = (Get-FileHash -LiteralPath $OutExe -Algorithm SHA256).Hash.ToLowerInvariant()
    Write-Host "[Ganton] Build complete: $OutExe ($ExeSizeMB MB)" -ForegroundColor Green
    Write-Host "[Ganton] EXE SHA-256: $ExeHash" -ForegroundColor Green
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
    Invoke-SelfTest $OutExe

    Write-Host "[Ganton] Creating clean zip archive: $ZipPath..." -ForegroundColor Cyan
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

    Write-Host "[Ganton] Build complete: $FinalOutDir ($DirMB MB unpacked, $ExeBaseName.exe $ExeSizeMB MB)" -ForegroundColor Green
    Write-Host "[Ganton] EXE SHA-256: $ExeHash" -ForegroundColor Green
    Write-Host "[Ganton] ZIP Package: $ZipPath ($ZipMB MB, $ZipBytes bytes)" -ForegroundColor Green
    Write-Host "[Ganton] ZIP SHA-256: $ZipHash" -ForegroundColor Green
}
