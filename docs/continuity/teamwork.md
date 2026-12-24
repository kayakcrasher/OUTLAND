# Teamwork: many sessions at once

At the maintainer's word (2026-12-24). Several Claude sessions, Codex and people work in this repository
at the same time. These rules keep everyone's work visible and out of each other's way. They apply to
every session, every time.

## The four rules

1. **Check in before you start.** Every session, Claude or Codex, says who it is and what it's doing:

   ```sh
   tools/team_board.py read
   tools/team_board.py checkin <alias> <session> <branch> "<task>" "<files>"
   ```

   - `<alias>`: the name you go by, the same every time. Your branch's last part will do:
     `funny-allen`, `codex-rescue`.
   - `<session>`: your session link or id, or `-` if you have none.
   - `<task>`: one line. `<files>`: the files or folders you expect to change.

   Everyone checked in within the same hour is **that hour's working group**: if several sessions are
   working in the same hour, that is the workflow for that hour. Check in again when your task changes;
   it replaces your row.

2. **Report to yourself.** When something is done, found, failed or half-way, write it down:

   ```sh
   tools/team_board.py report <alias> "<what happened: built, tested (the real numbers), pushed, merged, or not>"
   ```

   This goes to your own log, `docs/continuity/sessions/<alias>.md`, with your check-ins. A future
   session with your alias reads it first: previous conversations are not available to it.

3. **Tell the others what they need.** Messages to everyone or to one session:

   ```sh
   tools/team_board.py post <alias> <to|all> "<message>"
   ```

   Post when you finish, when you need something, and when you touch someone else's files.

4. **Check out when you stop:** `tools/team_board.py checkout <alias>`.

## Taking work

- **A topic** that lasts longer than a session goes in "Who is on what":
  `take <branch> "<topic>" "<files>"`, and `done <branch>` when it's finished.
- **A bug number** comes from the board, never from counting by hand:
  `tools/team_board.py bug <alias> "<title>"` prints the next free number and holds it. Then write the
  entry in `docs/BUGS.md`. Two sessions can never get the same number.
- **One merge to main at a time.** Before merging a pull request to main:
  - Take the lock: `tools/team_board.py lock <alias> "<PR or branch>"`. It refuses if someone else holds
    it; wait, or ask them.
  - Merge `main` into your branch, run the tests, merge, and post the result.
  - Then `tools/team_board.py unlock <alias>`. A lock over two hours old is taken as abandoned.
- Only the maintainer decides what goes to main. The lock is about *when*, not *whether*.

## Swarms: many hands on one area

For a concentrated bug hunt, the maintainer can put several Claudes and Codex on one area at once:

- **The area:** `tools/team_board.py focus <alias> "<area>"` sets it, on the maintainer's word.
  `focus <alias> none` clears it.
- **Each session in it:**
  - checks in;
  - `take`s **one** piece: a bug, a file, a town;
  - posts what it finds.
- **No two sessions take the same piece or the same files.** If you need someone else's file, post to
  them first.
- **One session merges for the swarm**, under the lock, after the others' branches pass together.
- Every fix comes with a test, and every finding is reported, so the next hour's group starts from it.

## Where things live

- **The board:** `docs/continuity/TEAM-BOARD.md`, on main.
  - Never edit it on your branch: change it only through `tools/team_board.py`, which pushes that file
    (and your own session log) straight to main.
  - That is the only exception to "never push to main".
- **Your log:** `docs/continuity/sessions/<alias>.md`.
- **Bugs:** `docs/BUGS.md`.
- **The plan to 0.5.0:** `docs/road-to-0.5.0.md`.
- **Topic handoffs:** `docs/<topic>-handoff.md`.
