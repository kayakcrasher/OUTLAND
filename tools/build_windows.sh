#!/usr/bin/env bash
# Build OUTLAND for 64-bit Windows from Linux (MinGW-w64) and package it as a zip:
#   OUTLAND/OUTLAND.exe, OUTLAND/assets, OUTLAND/maps, OUTLAND/README.txt
# Needs: cmake >= 3.25, python3 (Pillow), zip, and the MinGW-w64 posix compilers
# (Ubuntu: apt install g++-mingw-w64-x86-64-posix gcc-mingw-w64-x86-64-posix).
# OUTLAND_RAYLIB_SOURCE may point at a raylib 6 checkout for offline builds.
# --dev builds the separate "OUTLAND Dev" download: the same game with the map builder (F1 DEV
# tools, the Creative Builder) switched on, zipped as OUTLAND-Dev-windows-x64.zip.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
dev=OFF name=OUTLAND-windows-x64 folder=OUTLAND
if [[ ${1:-} == --dev ]]; then dev=ON name=OUTLAND-Dev-windows-x64 folder=OUTLAND-Dev; fi
build=${OUTLAND_WINDOWS_BUILD:-$root/build/${name#OUTLAND-}}
for command in cmake python3 zip x86_64-w64-mingw32-g++-posix x86_64-w64-mingw32-strip; do
    command -v "$command" >/dev/null || { echo "Missing host tool: $command" >&2; exit 1; }
done
extra=()
if [[ -n ${OUTLAND_RAYLIB_SOURCE:-} ]]; then extra+=("-DFETCHCONTENT_SOURCE_DIR_RAYLIB=$OUTLAND_RAYLIB_SOURCE"); fi
cmake -S "$root" -B "$build/native" -DCMAKE_TOOLCHAIN_FILE="$root/cmake/mingw-w64-x86_64.cmake" \
    -DCMAKE_BUILD_TYPE=Release -DOUTLAND_DEV_TOOLS=$dev -DOUTLAND_BUILD_TESTS=OFF "${extra[@]}"
cmake --build "$build/native" --target outland -j"${OUTLAND_JOBS:-4}"
package="$build/package/$folder"
rm -rf "$build/package"
python3 "$root/tools/stage_runtime_assets.py" "$package"
cp "$build/native/OUTLAND.exe" "$package/OUTLAND.exe"
x86_64-w64-mingw32-strip "$package/OUTLAND.exe"
version=$(sed -n 's/^ *VERSION \([0-9.]*\)/\1/p' "$root/CMakeLists.txt" | head -1)
cat > "$package/README.txt" <<TEXT
OUTLAND $version for Windows (64-bit)

Unzip this folder anywhere (keep OUTLAND.exe next to its assets and maps folders) and run
OUTLAND.exe. Windows SmartScreen may warn that the app is unrecognised: choose
"More info" then "Run anyway".

Saves, settings and the log (outland.log) are in %APPDATA%\\OUTLAND.
Needs a graphics card with OpenGL 3.3 (any from the last ten years).
TEXT
if [[ $dev == ON ]]; then cat >> "$package/README.txt" <<'TEXT'

THIS IS THE DEV BUILD: the map builder is on. On the home screen choose
CREATIVE BUILDER (DEV). Fly with W A S D; LEFT CLICK removes what the crosshair is on,
RIGHT CLICK places, I inspects. CTRL+S saves (it also saves itself), F1 is the DEV tools.
F6 writes verda_edits.txt in this folder: a short text list of what you added, moved and
deleted. Send that file to be committed and your edits become part of everybody's Verda.
See docs/map-edits.md in the project.
TEXT
fi
rm -f "$build/$name.zip"
(cd "$build/package" && zip -qr -9 "$build/$name.zip" "$folder")
echo "$build/$name.zip"
