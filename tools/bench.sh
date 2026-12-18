#!/usr/bin/env bash
# Repeatable OUTLAND frame benchmark (see include/outland/engine/render/FrameBench.hpp).
#
#   tools/bench.sh [build-dir] [explore|royale] [runs]
#
# Every run starts from an empty save folder, so the same island state is measured each time.
# Set DISPLAY for a real screen; with no DISPLAY, Xvfb (software OpenGL) is started if installed,
# which measures the CPU side only. Extra settings: OUTLAND_BENCH_SECONDS, OUTLAND_BENCH_WARMUP,
# OUTLAND_RENDER_SCALE (fix the 3D resolution instead of letting it follow the frame rate).
set -euo pipefail
build=${1:-build/rel}
mode=${2:-explore}
runs=${3:-3}
exe="$build/outland"
[ -x "$exe" ] || { echo "no executable at $exe (build first)" >&2; exit 1; }

xvfb_pid=
if [ -z "${DISPLAY:-}" ] && command -v Xvfb >/dev/null; then
    export DISPLAY=:97
    Xvfb "$DISPLAY" -screen 0 1600x900x24 >/dev/null 2>&1 & xvfb_pid=$!
    sleep 1
fi
cleanup() { [ -n "$xvfb_pid" ] && kill "$xvfb_pid" 2>/dev/null || true; }
trap cleanup EXIT

out=$(mktemp -d "${TMPDIR:-/tmp}/outland-bench.XXXXXX")
for run in $(seq 1 "$runs"); do
    save="$out/save-$run"; mkdir -p "$save"
    ( cd "$build" && OUTLAND_SAVE_DIR="$save" OUTLAND_BENCH="$mode" \
        OUTLAND_BENCH_SECONDS="${OUTLAND_BENCH_SECONDS:-20}" OUTLAND_BENCH_WARMUP="${OUTLAND_BENCH_WARMUP:-10}" \
        timeout 300 ./outland >"$out/run-$run.log" 2>&1 ) || true
    if [ -f "$save/outland_bench.txt" ]; then
        echo "== run $run"; cat "$save/outland_bench.txt"
    else
        echo "== run $run: no report (see $out/run-$run.log)"; tail -5 "$out/run-$run.log"
    fi
done
echo "logs: $out"
