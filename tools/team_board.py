#!/usr/bin/env python3
"""The team board (docs/continuity/TEAM-BOARD.md): read it, or change it, on main.

Every session - each Claude, Codex, a person - checks in when it starts work and reports what came of
it. Everyone checked in within the same hour is that hour's working group (docs/continuity/teamwork.md).

    tools/team_board.py read
    tools/team_board.py checkin <alias> <session> <branch> <task> <files>
    tools/team_board.py report <alias> <result>
    tools/team_board.py checkout <alias>
    tools/team_board.py take <branch> <topic> <files>
    tools/team_board.py done <branch>
    tools/team_board.py post <from> <to> <message>
    tools/team_board.py bug <alias> <title>          (prints the next free BUG number, and holds it)
    tools/team_board.py lock <alias> <why>           (the one merge to main at a time)
    tools/team_board.py unlock <alias>
    tools/team_board.py focus <alias> <area>         (a swarm's area, on the maintainer's word; "none" clears it)

<alias>: the name a session goes by, the same every time (its branch's last part will do:
"funny-allen", "codex-street-furniture"). <session>: its link or id ("-" if it has none).

Each change is one commit on the newest main that holds the board (and, for checkin and report, the
session's own log, docs/continuity/sessions/<alias>.md) only. It is made without a checkout: your
branch, index and working files are not touched.
"""
import datetime
import os
import random
import re
import subprocess
import sys
import tempfile
import time
from pathlib import Path

BOARD = "docs/continuity/TEAM-BOARD.md"
SESSIONS = "docs/continuity/sessions"
TABLE, MESSAGES = "|---|---|---|---|\n", "Newest first.\n"
NOW_TABLE = "|:---|:---|:---|:---|:---|:---|\n"   # (not ending in TABLE: the two must never match)
TRIES = 12
HOUR = datetime.timedelta(hours=1)
STALE_LOCK = datetime.timedelta(hours=2)
ROOT = Path(__file__).resolve().parents[1]

# The sections the board keeps above "Who is on what"; added on the first change if a board lacks them.
WORKING = "## Working now\n"
WORKING_BODY = ("Everyone checked in within the last hour is this hour's working group. Check in when you start,\n"
                "check out when you stop; `read` marks anyone checked in over an hour ago as *(earlier)*.\n\n"
                "| Alias | Session | Branch | Task | Files | Since (UTC) |\n" + NOW_TABLE)
MERGING = "## Merging to main\n"
FOCUS = "## Focus\n"
BUGS = "## Bug numbers\n"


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


def alias_of(text):
    alias = re.sub(r"[^a-z0-9_.-]+", "-", text.strip().lower()).strip("-.")
    if not alias:
        sys.exit("An alias needs letters or digits.")
    return alias


# ------------------------------------------------------------------ the board's sections
def ensure(text):
    """The board with the newer sections in place (before "## Who is on what")."""
    anchor = "## Who is on what"
    if anchor not in text:
        sys.exit(f"{BOARD} has no '{anchor}' section: not changed.")
    missing = ""
    if WORKING not in text:
        missing += WORKING + "\n" + WORKING_BODY + "\n"
    if MERGING not in text:
        missing += MERGING + "\nNobody is merging to main.\n\n"
    if FOCUS not in text:
        missing += FOCUS + "\nNo focus area.\n\n"
    if BUGS not in text:
        top = max([int(n) for n in re.findall(r"BUG-(\d+)", text + bugs_text())] or [0])
        missing += BUGS + f"\nNext free: BUG-{top + 1:03d}\n\n"
    return text.replace(anchor, missing + anchor, 1) if missing else text


_bugs_cache = None


def bugs_text():
    """docs/BUGS.md on the main being changed (set by main()), for the highest number used."""
    return _bugs_cache or ""


def section(text, heading):
    """(start, end) of a section's body: after its heading line, up to the next "## " heading."""
    start = text.index(heading) + len(heading)
    nxt = text.find("\n## ", start)
    return start, (nxt + 1 if nxt != -1 else len(text))


def set_body(text, heading, body):
    start, end = section(text, heading)
    return text[:start] + "\n" + body.rstrip("\n") + "\n\n" + text[end:]


def working_rows(text):
    start, end = section(text, WORKING)
    body = text[start:end]
    if NOW_TABLE not in body:
        return []
    return [r for r in body.split(NOW_TABLE, 1)[1].splitlines() if r.startswith("| ")]


def set_working(text, rows):
    return set_body(text, WORKING, WORKING_BODY + "".join(r + "\n" for r in rows))


def without(text, branch):
    head, rest = text.split(TABLE, 1)
    rows, tail = rest.split("\n## Messages", 1)
    kept = [r for r in rows.splitlines(keepends=True) if not r.startswith(f"| `{cell(branch)}` |")]
    return head + TABLE + "".join(kept) + "\n## Messages" + tail


def message(text, now, sender, to, words):
    # (Never a heading or a table of its own: it must not break the board.)
    lines = "\n".join("> " + line.rstrip() if line.strip() else ">" for line in words.strip().splitlines())
    return text.replace(MESSAGES, f"{MESSAGES}\n**{now:%Y-%m-%d %H:%M} UTC, {cell(sender)} → {cell(to)}**\n\n{lines}\n", 1)


def lock_holder(text):
    start, end = section(text, MERGING)
    found = re.search(r"\*\*(.+?)\*\* since (\d{4}-\d{2}-\d{2} \d{2}:\d{2}) UTC", text[start:end])
    if not found:
        return None, None
    return found.group(1), datetime.datetime.strptime(found.group(2), "%Y-%m-%d %H:%M").replace(tzinfo=datetime.timezone.utc)


def change(text, command, args, now):
    """The board after one command, and (for checkin and report) a line for the session's own log."""
    text = ensure(text)
    log = None
    if command == "take":
        branch, topic, files = map(cell, args)
        return without(text, args[0]).replace(TABLE, f"{TABLE}| `{branch}` | {topic} | {files} | {now:%Y-%m-%d} |\n", 1), None, None
    if command == "done":
        return without(text, args[0]), None, None
    if command == "post":
        return message(text, now, *args), None, None
    alias = alias_of(args[0])
    if command == "checkin":
        _, session, branch, task, files = args
        rows = [r for r in working_rows(text) if not r.startswith(f"| {alias} |")]
        rows.insert(0, f"| {alias} | {cell(session)} | `{cell(branch)}` | {cell(task)} | {cell(files)} | {now:%Y-%m-%d %H:%M} |")
        log = f"### {now:%Y-%m-%d %H:%M} UTC: checked in\n\nSession {session}, branch `{branch}`.\n\n**Task:** {task}\n\n**Files:** {files}\n"
        return set_working(text, rows), log, None
    if command == "checkout":
        rows = [r for r in working_rows(text) if not r.startswith(f"| {alias} |")]
        return set_working(text, rows), f"### {now:%Y-%m-%d %H:%M} UTC: checked out\n", None
    if command == "report":
        log = f"### {now:%Y-%m-%d %H:%M} UTC: result\n\n{args[1].strip()}\n"
        return text, log, None
    if command == "bug":
        start, end = section(text, BUGS)
        found = re.search(r"Next free: BUG-(\d+)", text[start:end])
        top = max([int(n) for n in re.findall(r"BUG-(\d+)", bugs_text())] or [0])
        number = max(int(found.group(1)) if found else 1, top + 1)
        held = [line for line in text[start:end].strip().splitlines() if line.startswith("- BUG-")][:19]
        body = f"Next free: BUG-{number + 1:03d}\n\nHeld (newest first; write each in docs/BUGS.md):\n" + \
               f"- BUG-{number:03d}: {cell(args[1])} ({alias}, {now:%Y-%m-%d %H:%M} UTC)\n" + "".join(h + "\n" for h in held)
        return set_body(text, BUGS, body), None, f"BUG-{number:03d}"
    if command == "lock":
        holder, since = lock_holder(text)
        if holder and holder != alias and now - since < STALE_LOCK:
            sys.exit(f"Not locked: {holder} has been merging to main since {since:%H:%M} UTC. Wait, or ask them on the board.")
        body = f"**{alias}** since {now:%Y-%m-%d %H:%M} UTC: {cell(args[1])}\n\nNobody else merges to main until it is unlocked (a lock over two hours old is taken as abandoned)."
        if holder and holder != alias:
            body += f"\n\n(Taken over from {holder}'s lock of {since:%Y-%m-%d %H:%M} UTC, over two hours old.)"
        return set_body(text, MERGING, body), None, None
    if command == "unlock":
        holder, _ = lock_holder(text)
        if holder and holder != alias:
            sys.exit(f"Not unlocked: the lock is {holder}'s.")
        return set_body(text, MERGING, "Nobody is merging to main."), None, None
    if command == "focus":
        area = args[1].strip()
        body = "No focus area." if area.lower() == "none" else \
            f"**{cell(area)}** (set by {alias}, {now:%Y-%m-%d %H:%M} UTC, on the maintainer's word).\n\n" \
            "Every session in it: check in, `take` one piece of it, and post what you find."
        return set_body(text, FOCUS, body), None, None
    raise ValueError(command)


def mark_earlier(text, now):
    """For reading: anyone checked in over an hour ago is marked *(earlier)*."""
    rows = working_rows(text)
    if not rows:
        return text
    out = []
    for row in rows:
        stamp = re.search(r"\| (\d{4}-\d{2}-\d{2} \d{2}:\d{2}) \|$", row)
        old = stamp and now - datetime.datetime.strptime(stamp.group(1), "%Y-%m-%d %H:%M").replace(tzinfo=datetime.timezone.utc) > HOUR
        out.append(row[:-1] + "*(earlier)* |" if old else row)
    return set_working(text, out)


def main():
    global _bugs_cache
    counts = {"read": 0, "take": 3, "post": 3, "done": 1, "checkin": 5, "checkout": 1, "report": 2, "bug": 2, "lock": 2, "unlock": 1, "focus": 2}
    command, args = (sys.argv[1] if len(sys.argv) > 1 else ""), sys.argv[2:]
    if command not in counts or len(args) != counts[command] or not all(a.strip() for a in args):
        sys.exit(__doc__)
    now = datetime.datetime.now(datetime.timezone.utc).replace(second=0, microsecond=0)
    if command == "read":
        base = newest()
        print(mark_earlier(git("show", f"{base}:{BOARD}").stdout, now))
        return
    for _ in range(TRIES):
        base = newest()
        old = git("show", f"{base}:{BOARD}").stdout
        _bugs_cache = git("show", f"{base}:docs/BUGS.md", check=False).stdout
        new, log, printed = change(old, command, args, now)
        files = {}
        if new != old:
            files[BOARD] = new
        if log:
            path = f"{SESSIONS}/{alias_of(args[0])}.md"
            before = git("show", f"{base}:{path}", check=False)
            start = before.stdout if before.returncode == 0 else \
                f"# {alias_of(args[0])}\n\nThis session's own log (tools/team_board.py checkin and report): what it set out to do, and what came of it. Newest last.\n"
            files[path] = start.rstrip("\n") + "\n\n" + log
        if not files:
            print("Nothing to change.")
            return
        with tempfile.TemporaryDirectory() as folder:
            index = {"GIT_INDEX_FILE": str(Path(folder) / "index")}
            git("read-tree", base, env=index)
            for path, content in files.items():
                blob = git("hash-object", "-w", "--stdin", text=content).stdout.strip()
                git("update-index", "--add", "--cacheinfo", f"100644,{blob},{path}", env=index)
            tree = git("write-tree", env=index).stdout.strip()
        commit = git("commit-tree", tree, "-p", base, "-m", f"Team board: {cell(args[0])} ({command})").stdout.strip()
        pushed = git("push", "-q", "origin", f"{commit}:refs/heads/main", check=False)
        if pushed.returncode == 0:
            print(printed or "Posted.")
            return
        time.sleep(random.uniform(.3, 2.5))
        # Someone pushed in between: take the new copy and do it again. Anything else is an error.
        if "fetch first" not in pushed.stderr and "non-fast-forward" not in pushed.stderr and "cannot lock ref" not in pushed.stderr:
            sys.exit(f"Not posted: {pushed.stderr.strip()}")
    sys.exit("Not posted: main kept moving. Try again.")


if __name__ == "__main__":
    main()
