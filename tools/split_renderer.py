#!/usr/bin/env python3
"""Split Renderer::run() into parts, or join it back: a move, never a rewrite.

Renderer::run() (src/engine/render/Renderer.cpp) is one function of over 15,000 lines: its setup,
then the frame loop. This tool cuts it at fixed places into files under
src/engine/render/renderer_run/, and leaves an #include of each at the very spot its text came from.
The compiler sees exactly the same function: `g++ -E -P` of the split file is byte-identical to the
joined one (`check` proves it).

    tools/split_renderer.py split     Renderer.cpp in one piece -> Renderer.cpp + renderer_run/*.inc
    tools/split_renderer.py join      the reverse: every part put back in place, the .inc files removed
    tools/split_renderer.py check     split, join again and compare; then compare the preprocessed
                                      split and joined files (needs g++ and raylib's headers)
    tools/split_renderer.py verify    read-only: the split on disk is exactly the tool's split (a test)
    tools/split_renderer.py points    list the places run() could be cut (statements at the top
                                      level of run() and of its frame loop), with line numbers

A branch with its own edits in Renderer.cpp from before the split (docs/renderer-split-handoff.md):
join, merge, split. The cuts are found by the lines in PARTS below, not by line numbers, so the
split works on anyone's copy as long as those lines are still there. If one is missing or no longer
at the top level, the tool stops and says which; nothing is written.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RENDERER = ROOT / "src/engine/render/Renderer.cpp"
PARTS_DIR = RENDERER.parent / "renderer_run"
INCLUDE = re.compile(r'^\s*#include "renderer_run/([0-9a-z_]+\.inc)"\s*$')
HEADER_END = "// ---- (the text of run() starts on the next line) ----"

# Each part starts at the line holding its anchor (for a section title, at the "// ====" or
# "// ----" rule just above it) and runs to the next part's start. The last part ends at END.
# (name, where, anchor): where is "setup" (top level of run()) or "frame" (top level of the frame loop).
PARTS = [
    ("01_setup_world",         "setup", "// The ballparks' tree lines (planted on every island; a map saved with them keeps its own)."),
    ("02_setup_league",        "setup", "// La Verda Basballigo (game::sports): the county clubs' league, their parks and buses, the"),
    ("03_setup_explore",       "setup", "// Explore: the Stela Turo penthouse, for sale; once bought, home (sleep there, wake there)."),
    ("04_setup_vehicles",      "setup", "// Over the parking garage a car rides its decks and ramps: the highest floor of it within a"),
    ("05_setup_late",          "setup", "// The tank: about 25 km of driving in Explore (a bigger engine drinks more); Marnafto fills it."),
    ("10_home_screen",         "frame", "// HOME SCREEN"),
    ("11_pause_menu",          "frame", "// PAUSE MENU AND RETURN HOME"),
    ("12_input",               "frame", "// INPUT"),
    ("13_policio_armory",      "frame", "// THE POLICIO'S DESK AND ARMORY, AND THE GANGS' GUN MEN (game::career::Armory)"),
    ("14_motor_trade",         "frame", "// THE MOTOR TRADE (game::autos): Marnafto's pumps, the Meĥanikejo bays, the car lot"),
    ("15_police_car_lights",   "frame", "// LIGHTS / L in a police car: the light bar and siren on or off (they stay on if you get out)."),
    ("20_movement",            "frame", "// DEV LAB"),
    ("23_camera",              "frame", "// CAMERA POSITION"),
    ("24_guns",                "frame", "// First-person gun: at the hip, or with the sight line on the eye when aiming. Its muzzle"),
    ("25_lan_and_world",       "frame", "// LAN play: what the others did since the last frame."),
    ("30_draw_setup",          "frame", "// DRAW"),
    ("31_draw_world",          "frame", "// VERDA TERRAIN"),
    ("32_player_body",         "frame", "// PLAYER BODY"),
    ("33_hud",                 "frame", "// HUD"),
    ("34_hud_mafio",           "frame", "// La Mafio: gang tags over Krimuloj near by, whose turf this is, the news, the poker table."),
    ("35_menu",                "frame", "// MENU (pause, settings, controls, save, quit); N still mutes."),
    ("36_hud_compass",         "frame", "// The compass's marks, to lead the player: the job or orders and the waypoint set on the map"),
]
# Where the last part ends (this line stays in Renderer.cpp).
END = "last_submit_seconds=static_cast<float>(GetTime()-frame_start);"
LOOP = "while (!WindowShouldClose()) {"
RUN = "void Renderer::run() {"
RULE = re.compile(r"^\s*// (=|-){5,}\s*$")


def fail(message):
    sys.exit(f"split_renderer: {message}")


def depths(lines):
    """Brace depth at the start of each line (strings, characters and comments skipped)."""
    out, depth, block = [], 0, False
    for line in lines:
        out.append(depth)
        i, n = 0, len(line)
        while i < n:
            c = line[i]
            if block:
                if line.startswith("*/", i): block = False; i += 2; continue
                i += 1; continue
            if line.startswith("//", i): break
            if line.startswith("/*", i): block = True; i += 2; continue
            if c == 'R' and line.startswith('R"', i):
                m = re.match(r'R"([^(\s]*)\(', line[i:])
                if m:
                    close = ")" + m.group(1) + '"'
                    j = line.find(close, i + len(m.group(0)))
                    if j < 0: fail(f"a raw string spans lines near: {line.strip()[:60]}")
                    i = j + len(close); continue
            if c in "\"'":
                j = i + 1
                while j < n and line[j] != c:
                    j += 2 if line[j] == "\\" else 1
                i = j + 1; continue
            if c == "{": depth += 1
            elif c == "}": depth -= 1
            i += 1
    return out


def find(lines, text, start=0, end=None):
    hits = [k for k in range(start, end if end is not None else len(lines)) if lines[k].strip() == text]
    return hits


def bounds(lines):
    run = find(lines, RUN)
    if len(run) != 1: fail(f"'{RUN}' found {len(run)} times (want 1)")
    loop = find(lines, LOOP, run[0])
    if not loop: fail(f"the frame loop '{LOOP}' was not found in run()")
    return run[0], loop[0]


def cuts(lines):
    """Each part's first and last line (0-based, inclusive), checked."""
    run, loop = bounds(lines)
    d = depths(lines)
    starts = []
    for name, where, anchor in PARTS:
        hits = find(lines, anchor, run)
        if len(hits) != 1:
            fail(f"part {name}: its anchor line is found {len(hits)} times, want once:\n    {anchor}")
        k = hits[0]
        if k > 0 and RULE.match(lines[k - 1]): k -= 1
        # (A section wrapped whole in #ifdef ... #endif: the cut goes above its #ifdef.)
        while k > 0 and re.match(r"\s*#\s*if", lines[k - 1]): k -= 1
        want = d[run] + 1 if where == "setup" else d[loop] + 1
        if (where == "setup") != (k < loop):
            fail(f"part {name} ({where}) starts on the wrong side of the frame loop")
        if d[k] != want:
            fail(f"part {name}: its anchor is no longer at the top level of {'run()' if where == 'setup' else 'the frame loop'}")
        starts.append(k)
    if starts != sorted(starts): fail("the parts' anchors are no longer in order")
    end = find(lines, END, loop)
    if len(end) != 1: fail(f"the end line is found {len(end)} times, want once:\n    {END}")
    out = []
    for i, (name, where, _) in enumerate(PARTS):
        first = starts[i]
        last = (starts[i + 1] if i + 1 < len(PARTS) else end[0]) - 1
        if where == "setup" and i + 1 < len(PARTS) and PARTS[i + 1][1] == "frame":
            last = loop - 1   # (the loop's own line stays in Renderer.cpp)
        top = d[first]
        part_depths = depths(lines[first:last + 1] + [""])
        if min(part_depths) < 0 or part_depths[-1] != 0:
            fail(f"part {name} (lines {first + 1}-{last + 1}) does not close its own braces")
        level = 0
        for line in lines[first:last + 1]:
            if re.match(r"\s*#\s*if", line): level += 1
            elif re.match(r"\s*#\s*endif", line): level -= 1
            if level < 0: break
        if level != 0:
            fail(f"part {name} (lines {first + 1}-{last + 1}) cuts through an #if ... #endif")
        out.append((name, first, last, top))
    return out


def header(name, first):
    return [
        f"// Renderer::run(), part {name}: #included by src/engine/render/Renderer.cpp at that spot only.\n",
        "// Not a header: it is the function's own text, moved here so the file is readable. Edit it as\n",
        "// part of run(); tools/split_renderer.py and docs/renderer-split-handoff.md explain the split.\n",
        HEADER_END + "\n",
    ]


def split_text(lines):
    """Renderer.cpp's lines in one piece -> (its split lines, {part file name: text}), with the
    part sizes."""
    if any(INCLUDE.match(l) for l in lines): fail("Renderer.cpp is already split (run 'join' first)")
    out, files, sizes, at = [], {}, [], 0
    for name, first, last, _ in cuts(lines):
        out += lines[at:first]
        indent = re.match(r"\s*", lines[first]).group(0) or "    "
        out.append(f'{indent}#include "renderer_run/{name}.inc"\n')
        files[f"{name}.inc"] = "".join(header(name, first) + lines[first:last + 1])
        sizes.append((name, last - first + 1))
        at = last + 1
    out += lines[at:]
    return out, files, sizes


def join_text(lines, read):
    """Split lines -> the lines in one piece (read(name) gives a part's text), and the parts used."""
    out, used = [], []
    for line in lines:
        m = INCLUDE.match(line)
        if not m: out.append(line); continue
        text = read(m.group(1)).splitlines(keepends=True)
        marker = [k for k, l in enumerate(text) if l.rstrip("\n") == HEADER_END]
        if len(marker) != 1: fail(f"{m.group(1)}: its header's last line is missing or doubled")
        out += text[marker[0] + 1:]
        used.append(m.group(1))
    if not used: fail("Renderer.cpp is not split")
    return out, used


def split():
    lines = RENDERER.read_text(encoding="utf-8").splitlines(keepends=True)
    out, files, sizes = split_text(lines)
    PARTS_DIR.mkdir(exist_ok=True)
    for stale in PARTS_DIR.glob("*.inc"):
        if stale.name not in files: stale.unlink()
    for name, text in files.items(): (PARTS_DIR / name).write_text(text, encoding="utf-8")
    RENDERER.write_text("".join(out), encoding="utf-8")
    for name, size in sizes: print(f"{name}.inc: {size} lines")
    print(f"Renderer.cpp: {len(out)} lines")


def join():
    lines = RENDERER.read_text(encoding="utf-8").splitlines(keepends=True)
    out, used = join_text(lines, lambda name: (PARTS_DIR / name).read_text(encoding="utf-8"))
    RENDERER.write_text("".join(out), encoding="utf-8")
    for name in used: (PARTS_DIR / name).unlink()
    if PARTS_DIR.exists() and not any(PARTS_DIR.iterdir()): PARTS_DIR.rmdir()
    print(f"Renderer.cpp: {len(out)} lines, {len(used)} parts put back")


def verify():
    """Reads only: the split on disk is exactly what splitting its own joined text gives (every cut
    line still there and at the top level, no part edited outside its text, no stray .inc)."""
    lines = RENDERER.read_text(encoding="utf-8").splitlines(keepends=True)
    if not any(INCLUDE.match(l) for l in lines):
        cuts(lines)
        print("OK: Renderer.cpp is in one piece, and every cut line is in place"); return
    joined, used = join_text(lines, lambda name: (PARTS_DIR / name).read_text(encoding="utf-8"))
    again, files, _ = split_text(joined)
    if again != lines: fail("Renderer.cpp is not what splitting its joined text gives (an #include moved, or a cut line changed)")
    on_disk = {p.name for p in PARTS_DIR.glob("*.inc")}
    if on_disk != set(files): fail(f"renderer_run/ holds {sorted(on_disk ^ set(files))} unexpectedly")
    for name, text in files.items():
        if (PARTS_DIR / name).read_text(encoding="utf-8") != text: fail(f"{name}: its header was changed")
    print(f"OK: Renderer.cpp and its {len(files)} parts are an exact split of run()")


def points():
    lines = RENDERER.read_text(encoding="utf-8").splitlines()
    run, loop = bounds(lines)
    d = depths(lines)
    for k in range(run + 1, len(lines)):
        if d[k] < d[run] + 1: break
        where = "setup" if k < loop else "frame"
        want = d[run] + 1 if where == "setup" else d[loop] + 1
        if d[k] == want and lines[k].strip().startswith("//") and not RULE.match(lines[k]) and (k == 0 or not lines[k - 1].strip().startswith("//") or RULE.match(lines[k - 1])):
            print(f"{k + 1:6} {where:5} {lines[k].strip()[:100]}")


def build_flags():
    """Renderer.cpp's -D and -I flags as a build compiles it (the newest compile_commands.json under
    build/), else the include folders and OUTLAND_DEV_TOOLS alone."""
    import json, shlex
    best = None
    for path in (ROOT / "build").glob("*/compile_commands.json"):
        if best is None or path.stat().st_mtime > best.stat().st_mtime: best = path
    if best:
        for entry in json.loads(best.read_text()):
            if entry["file"].endswith("src/engine/render/Renderer.cpp"):
                words = shlex.split(entry.get("command") or " ".join(entry["arguments"]))
                flags, i = [], 0
                while i < len(words):
                    w = words[i]
                    if w in ("-I", "-D", "-isystem"): flags += [w, words[i + 1]]; i += 2; continue
                    if w.startswith(("-I", "-D", "-isystem", "-std=")): flags.append(w)
                    i += 1
                return flags, str(best)
    flags = [f"-I{ROOT / 'include'}", "-DOUTLAND_DEV_TOOLS", "-std=c++20"]
    flags += subprocess.run(["pkg-config", "--cflags", "raylib"], capture_output=True, text=True).stdout.split()
    return flags, "defaults"


def preprocess(source, workdir, flags):
    run = subprocess.run(["g++", "-E", "-P", *flags, str(source)], capture_output=True, text=True, cwd=workdir)
    if run.returncode: fail(f"g++ -E failed:\n{run.stderr[:2000]}")
    return run.stdout


def check():
    original = RENDERER.read_text(encoding="utf-8")
    was_split = any(INCLUDE.match(l) for l in original.splitlines())
    saved = {p.name: p.read_text(encoding="utf-8") for p in PARTS_DIR.glob("*.inc")} if PARTS_DIR.exists() else {}
    try:
        if was_split: join()
        joined = RENDERER.read_text(encoding="utf-8")
        flags, source = build_flags()
        # As the build has it, and without the DEV tools (the release build).
        variants = [("as built", flags), ("release", [f for f in flags if not f.startswith("-DOUTLAND_DEV_TOOLS")] + ["-UOUTLAND_DEV_TOOLS"])]
        with tempfile.TemporaryDirectory() as tmp:
            before = [preprocess(RENDERER, tmp, f) for _, f in variants]
            split()
            after = [preprocess(RENDERER, tmp, f) for _, f in variants]
            join()
            again = RENDERER.read_text(encoding="utf-8")
        if again != joined: fail("split then join did not give the same file back")
        for (name, _), a, b in zip(variants, before, after):
            if a != b: fail(f"the preprocessed split file differs from the joined one ({name})")
            print(f"OK ({name}, flags from {source}): g++ -E -P gives the same {len(a.splitlines())} lines split or joined")
        print("OK: split and join are exact inverses")
    finally:
        RENDERER.write_text(original, encoding="utf-8")
        if PARTS_DIR.exists():
            for p in PARTS_DIR.glob("*.inc"): p.unlink()
        if saved:
            PARTS_DIR.mkdir(exist_ok=True)
            for name, text in saved.items(): (PARTS_DIR / name).write_text(text, encoding="utf-8")
        elif PARTS_DIR.exists() and not any(PARTS_DIR.iterdir()):
            PARTS_DIR.rmdir()


if __name__ == "__main__":
    command = sys.argv[1] if len(sys.argv) > 1 else ""
    {"split": split, "join": join, "check": check, "verify": verify, "points": points}.get(command, lambda: sys.exit(__doc__))()
