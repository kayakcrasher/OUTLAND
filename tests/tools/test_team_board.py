#!/usr/bin/env python3
"""tools/team_board.py's changes to the board, offline (no git, no network): every command on a copy
of a board, and the rules - an hour's working group, the one merge lock, bug numbers never handed out twice."""
import datetime
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import team_board as tb

failures = 0
def check(ok, what):
    global failures
    if not ok:
        print("FAILED:", what); failures += 1

UTC = datetime.timezone.utc
t0 = datetime.datetime(2026, 12, 24, 20, 0, tzinfo=UTC)
board = """# Team board

Intro.

## Who is on what

| Branch | Topic | Files | Since |
|---|---|---|---|
| `claude/a` | Something | x.cpp | 2026-12-24 |

## Messages

Newest first.

**2026-12-24 19:00 UTC, claude/a → all**

> Hello.
"""
tb._bugs_cache = "### BUG-020 — x\n### BUG-021 — y\n"

# The old commands still work, and the new sections appear on the first change.
b, log, out = tb.change(board, "take", ["claude/b", "Other", "y.cpp"], t0)
for heading in (tb.WORKING, tb.MERGING, tb.FOCUS, tb.BUGS, "## Who is on what", "## Messages"):
    check(heading in b, "section " + heading.strip())
check("| `claude/b` | Other | y.cpp |" in b and "| `claude/a` |" in b, "take")
check("Next free: BUG-022" in b, "the next bug number follows docs/BUGS.md")
b, _, _ = tb.change(b, "post", ["claude/b", "all", "Hi there"], t0)
check("> Hi there" in b, "post")
b, _, _ = tb.change(b, "done", ["claude/a"], t0)
check("| `claude/a` |" not in b, "done")

# Check in, report, check out.
b, log, _ = tb.change(b, "checkin", ["Funny Allen", "session_1", "claude/funny-allen", "BUG-014", "VerdaWorldKit.cpp"], t0)
check("| funny-allen | session_1 | `claude/funny-allen` | BUG-014 | VerdaWorldKit.cpp | 2026-12-24 20:00 |" in b, "checkin row")
check(log and "checked in" in log and "BUG-014" in log, "checkin log")
b, _, _ = tb.change(b, "checkin", ["codex-x", "-", "codex/x", "BUG-013", "interiors"], t0 + datetime.timedelta(minutes=20))
check(len(tb.working_rows(b)) == 2, "two in this hour's group")
b, _, _ = tb.change(b, "checkin", ["funny-allen", "session_1", "claude/funny-allen", "BUG-020", "Renderer.cpp"], t0 + datetime.timedelta(minutes=30))
check(len(tb.working_rows(b)) == 2 and "BUG-020" in b, "checking in again replaces the row")
seen = tb.mark_earlier(b, t0 + datetime.timedelta(minutes=85))   # (20:20 is over the hour by 21:25; 20:30 is not)
check(sum("*(earlier)*" in r for r in tb.working_rows(seen)) == 1, "an hour on, the older check-in is marked earlier")
b2, log, _ = tb.change(b, "report", ["funny-allen", "Fixed BUG-014; 196/196."], t0)
check(b2 == tb.ensure(b) and "result" in log and "196/196" in log, "report: the log only")
b, log, _ = tb.change(b, "checkout", ["codex-x"], t0)
check(len(tb.working_rows(b)) == 1 and "checked out" in log, "checkout")

# Bug numbers: never the same one twice.
b, _, first = tb.change(b, "bug", ["funny-allen", "Trees in the road"], t0)
b, _, second = tb.change(b, "bug", ["codex-x", "Door won't open"], t0)
check(first == "BUG-022" and second == "BUG-023", f"bug numbers {first} {second}")
check("BUG-022: Trees in the road (funny-allen" in b and "Next free: BUG-024" in b, "held numbers listed")

# The merge lock: one at a time; the holder unlocks; an old lock can be taken over.
b, _, _ = tb.change(b, "lock", ["funny-allen", "PR #30"], t0)
try:
    tb.change(b, "lock", ["happy-mayer", "PR #31"], t0 + datetime.timedelta(minutes=10)); check(False, "a second lock")
except SystemExit:
    pass
try:
    tb.change(b, "unlock", ["happy-mayer"], t0); check(False, "someone else's unlock")
except SystemExit:
    pass
b3, _, _ = tb.change(b, "lock", ["happy-mayer", "PR #31"], t0 + datetime.timedelta(hours=3))
check("**happy-mayer**" in b3 and "Taken over from funny-allen" in b3, "an abandoned lock is taken over")
b, _, _ = tb.change(b, "unlock", ["funny-allen"], t0)
check("Nobody is merging to main." in b, "unlock")

# Focus.
b, _, _ = tb.change(b, "focus", ["funny-allen", "Marŝtono and the bridge"], t0)
check("**Marŝtono and the bridge**" in b, "focus set")
b, _, _ = tb.change(b, "focus", ["funny-allen", "none"], t0)
check("No focus area." in b, "focus cleared")
check(b.index(tb.WORKING) < b.index("## Who is on what") < b.index("## Messages"), "the sections' order")

if failures:
    sys.exit(f"{failures} failed")
print("team board: ok")
