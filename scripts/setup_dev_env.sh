#!/usr/bin/env bash
# OUTLAND shared development environment.
#
# The one setup that every contributor and every AI agent (Codex, Claude Code) uses, so all of
# them build and test OUTLAND the same way. It is safe to run again: steps that are already done are skipped.
#
#   sudo scripts/setup_dev_env.sh          # Ubuntu/Debian 24.04 (the dev container runs this)
#
# What it installs:
#   - compilers and build tools: g++, cmake, pkg-config, ccache, git, python3
#   - X11/OpenGL/ALSA headers that raylib's desktop backend needs
#   - raylib 6.0 at the exact commit CMakeLists.txt pins for cross builds, as a shared library
#     in /usr/local (so plain `pkg-config raylib` finds it and no PKG_CONFIG_PATH is needed)
#
# Then build and test with:
#   cmake -S . -B build/dev-raylib6 -DOUTLAND_DEV_TOOLS=ON -DCMAKE_BUILD_TYPE=Debug
#   cmake --build build/dev-raylib6 -j"$(nproc)"
#   ctest --test-dir build/dev-raylib6 --output-on-failure
set -euo pipefail

# Keep in step with the FetchContent pin in CMakeLists.txt.
RAYLIB_COMMIT=dbc56a87da87d973a9c5baa4e7438a9d20121d28
PREFIX=${OUTLAND_RAYLIB_PREFIX:-/usr/local}

SUDO=""
if [ "$(id -u)" -ne 0 ]; then SUDO="sudo"; fi

packages=(
    build-essential cmake pkg-config ccache git python3 python3-pil ca-certificates
    libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl-dev libasound2-dev
)
missing=()
for p in "${packages[@]}"; do
    dpkg -s "$p" >/dev/null 2>&1 || missing+=("$p")
done
if [ "${#missing[@]}" -gt 0 ]; then
    echo "==> Installing: ${missing[*]}"
    $SUDO apt-get update -q
    DEBIAN_FRONTEND=noninteractive $SUDO apt-get install -y -q --no-install-recommends "${missing[@]}"
fi

stamp="$PREFIX/share/outland-raylib-commit"
if [ -f "$stamp" ] && [ "$(cat "$stamp")" = "$RAYLIB_COMMIT" ] && pkg-config --exists 'raylib >= 6.0'; then
    echo "==> raylib $(pkg-config --modversion raylib) already installed ($RAYLIB_COMMIT)"
else
    echo "==> Building raylib $RAYLIB_COMMIT"
    work=$(mktemp -d)
    trap 'rm -rf "$work"' EXIT
    git -C "$work" init -q src
    git -C "$work/src" remote add origin https://github.com/raysan5/raylib
    git -C "$work/src" fetch -q --depth 1 origin "$RAYLIB_COMMIT"
    git -C "$work/src" checkout -q FETCH_HEAD
    cmake -S "$work/src" -B "$work/build" -DCMAKE_BUILD_TYPE=Release -DBUILD_EXAMPLES=OFF \
        -DBUILD_SHARED_LIBS=ON -DGLFW_BUILD_WAYLAND=OFF -DCMAKE_INSTALL_PREFIX="$PREFIX"
    cmake --build "$work/build" -j"$(nproc)"
    $SUDO cmake --install "$work/build"
    echo "$RAYLIB_COMMIT" | $SUDO tee "$stamp" >/dev/null
    $SUDO ldconfig || true
fi

echo "==> Ready: $(cmake --version | head -1), $(g++ --version | head -1), raylib $(pkg-config --modversion raylib)"
