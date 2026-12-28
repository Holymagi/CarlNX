#!/bin/sh
# The PC installer for Linux: dist/CarlNX_Installer_<version>_linux-x86_64.AppImage and .tar.gz, as build_public.ps1 makes
# it for Windows. Needs podman, or docker with CONTAINER=docker. It builds in Ubuntu 22.04, because the program needs a C
# library at least as new as the one it was built with.
set -e
cd "$(dirname "$0")/../.."
image=docker.io/library/ubuntu@sha256:45e9ddc6895604674618a409ca9f73d301da8fdb75fe330e8e9a27b3b219e4ad
if [ "$1" != inside ]; then
    exec "${CONTAINER:-podman}" run --rm -v "$PWD:$PWD" -w "$PWD" "$image" sh tools/installer/build_linux.sh inside
fi

export DEBIAN_FRONTEND=noninteractive PIP_ROOT_USER_ACTION=ignore CARLNX_DEV_PROFILE=0
apt-get -qq update
apt-get -qq install -y --no-install-recommends python3-pip python3-tk libpython3.10 binutils squashfs-tools xvfb xdg-utils fontconfig fonts-dejavu-core ca-certificates curl >/dev/null
python3 -m pip install -q customtkinter==5.2.2 pillow==11.3.0 pyinstaller==6.11.1

here=tools/installer
version=$(sed -n 's/^    APP_VERSION = "\(.*\)"$/\1/p' "$here/carlnx_installer.py")
name=CarlNX_Installer
folder=${name}_$version
file=$here/dist/${folder}_linux-x86_64
out=$here/build/linux
rm -rf "${out:?}"
mkdir -p "$out/assets" "$here/dist"

# The same assets as build_public.ps1: the splash pictures at 1024x1024, and the window's icon
python3 - "$here/assets" "$out/assets" port/switch/icon.jpg <<'END'
import os
import shutil
import sys

from PIL import Image

source, staged, icon = sys.argv[1:]
for name in sorted(os.listdir(source)):
    if name in ("splash_eax.jpeg", "splash_nvidia_qr.jpeg"):
        with Image.open(os.path.join(source, name)) as image:
            image.convert("RGB").resize((1024, 1024), Image.Resampling.LANCZOS).save(
                os.path.join(staged, name), format="JPEG", quality=90, subsampling=0, optimize=True)
    else:
        shutil.copy2(os.path.join(source, name), staged)
with Image.open(icon) as image:
    image.convert("RGB").save(os.path.join(staged, "carlnx.png"))
END

set --
for one in numpy ssl _ssl PIL._avif PIL._webp PIL._imagingcms unittest pydoc doctest; do set -- "$@" --exclude-module "$one"; done
python3 -m PyInstaller --noconfirm --clean --windowed --noupx --onedir --name "$name" --collect-all customtkinter --hidden-import PIL._tkinter_finder \
    --distpath "$out/all" --workpath "$out/work" --specpath "$out/work" --add-data "$PWD/$out/assets:assets" "$@" "$here/carlnx_installer.py"
mv "$out/all/$name" "$out/all/$folder"

self_test() { # its program and arguments
    if ! xvfb-run -a "$@" --self-test "$out/self-test.json"; then cat "$out/self-test.json"; exit 1; fi
}

# Without the font libraries: the desktop's own read its font settings, which are newer than these
set --
for one in fontconfig freetype png16 expat brotlicommon brotlidec uuid z; do set -- "$@" --exclude="lib$one.so.*"; done
tar -C "$out/all" --owner=0 --group=0 "$@" -czf "$file.tar.gz" "$folder"
tar -C "$out" -xzf "$file.tar.gz"
self_test "$out/$folder/$name"

# An AppImage is its runtime with the program's folder behind it, as a squashfs image
app=$out/AppDir
mkdir -p "$app"
cp -r "$out/$folder" "$app/program"
cp "$out/assets/carlnx.png" "$app/carlnx-installer.png"
ln -s carlnx-installer.png "$app/.DirIcon"
cat > "$app/carlnx-installer.desktop" <<END
[Desktop Entry]
Type=Application
Name=CarlNX Installer
Comment=Copies your own PC game files to the SD card for CarlNX
Comment[id]=Menyalin file game PC milikmu ke SD Card untuk CarlNX
Exec=$name
Icon=carlnx-installer
Categories=Game;Utility;
Terminal=false
END
cat > "$app/AppRun" <<END
#!/bin/sh
exec "\$(dirname "\$(readlink -f "\$0")")/program/$name" "\$@"
END
chmod +x "$app/AppRun"
curl -fsSL -o "$out/runtime" https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64
echo "2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d  $out/runtime" | sha256sum -c --quiet
mksquashfs "$app" "$out/image" -root-owned -noappend -comp zstd -quiet -no-progress
cat "$out/runtime" "$out/image" > "$file.AppImage"
chmod +x "$file.AppImage"
self_test "$file.AppImage" --appimage-extract-and-run
sha256sum "$file".*
