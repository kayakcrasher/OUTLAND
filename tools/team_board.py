#!/usr/bin/env python3
"""The team board (docs/continuity/TEAM-BOARD.md): read it, or post to it, on main.

    tools/team_board.py read
    tools/team_board.py take <branch> <topic> <files>
    tools/team_board.py post <from> <to> <message>
    tools/team_board.py done <branch>

Each change is a commit on the newest main that holds this one file only. It is made without a
checkout: your branch, index and working files are not touched.
"""
import datetime
import os
import random
import subprocess
import sys
import tempfile
import time
from pathlib import Path

BOARD = "docs/continuity/TEAM-BOARD.md"
TABLE, MESSAGES = "|---|---|---|---|\n", "Newest first.\n"
TRIES = 12
ROOT = Path(__file__).resolve().parents[1]


def git(*args, text=None, env=None, check=True):
    run = subprocess.run(["git", *args], input=text, env={**os.environ, **(env or {})}, encoding="utf-8", capture_output=True, cwd=ROOT)
    if check and run.returncode:
        sys.exit(f"git {args[0]} failed: {run.stderr.strip()}")
    return run


def newest():
    """The newest main's commit. Fetched to a name of this run's own, so that two posts at once in
    one clone do not trip over each other."""
    ref = f"refs/team-board/{os.getpid()}"
    git("fetch", "-q", "--no-write-fetch-head", "--refmap=", "origin", f"+refs/heads/main:{ref}")
    commit = git("rev-parse", ref).stdout.strip()
    git("update-ref", "-d", ref)
    return commit


def cell(text):
    return " ".join(text.split()).replace("|", "\\|")


def without(text, branch):
    head, rest = text.split(TABLE, 1)
    rows, tail = rest.split("\n## Messages", 1)
    kept = [r for r in rows.splitlines(keepends=True) if not r.startswith(f"| `{cell(branch)}` |")]
    return head + TABLE + "".join(kept) + "\n## Messages" + tail


def change(text, command, args):
    now = datetime.datetime.now(datetime.timezone.utc)
    if command == "take":
        branch, topic, files = map(cell, args)
        return without(text, args[0]).replace(TABLE, f"{TABLE}| `{branch}` | {topic} | {files} | {now:%Y-%m-%d} |\n", 1)
    if command == "done":
        return without(text, args[0])
    sender, to, message = args
    # (Never a heading or a table of its own: it must not break the board.)
    lines = "\n".join("> " + line.rstrip() if line.strip() else ">" for line in message.strip().splitlines())
    return text.replace(MESSAGES, f"{MESSAGES}\n**{now:%Y-%m-%d %H:%M} UTC, {cell(sender)} → {cell(to)}**\n\n{lines}\n", 1)


def main():
    counts = {"read": 0, "take": 3, "post": 3, "done": 1}
    command, args = (sys.argv[1] if len(sys.argv) > 1 else ""), sys.argv[2:]
    if command not in counts or len(args) != counts[command] or not all(a.strip() for a in args):
        sys.exit(__doc__)
    if command == "read":
        print(git("show", f"{newest()}:{BOARD}").stdout)
        return
    for _ in range(TRIES):
        base = newest()
        old = git("show", f"{base}:{BOARD}").stdout
        new = change(old, command, args)
        if new == old:
            print("Nothing to change.")
            return
        with tempfile.TemporaryDirectory() as folder:
            index = {"GIT_INDEX_FILE": str(Path(folder) / "index")}
            blob = git("hash-object", "-w", "--stdin", text=new).stdout.strip()
            git("read-tree", base, env=index)
            git("update-index", "--cacheinfo", f"100644,{blob},{BOARD}", env=index)
            tree = git("write-tree", env=index).stdout.strip()
        commit = git("commit-tree", tree, "-p", base, "-m", f"Team board: {cell(args[0])} ({command})").stdout.strip()
        pushed = git("push", "-q", "origin", f"{commit}:refs/heads/main", check=False)
        if pushed.returncode == 0:
            print("Posted.")
            return
        time.sleep(random.uniform(.3, 2.5))
        # Someone pushed in between: take the new copy and do it again. Anything else is an error.
        if "fetch first" not in pushed.stderr and "non-fast-forward" not in pushed.stderr and "cannot lock ref" not in pushed.stderr:
            sys.exit(f"Not posted: {pushed.stderr.strip()}")
    sys.exit("Not posted: main kept moving. Try again.")


if __name__ == "__main__":
    main()
