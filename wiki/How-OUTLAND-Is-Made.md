# How OUTLAND Is Made

Who does what, and how work gets from an idea into the game.
New here as an AI session? Read [[Notes for New Sessions|Notes-for-New-Sessions]] too.

> **Source audit:** 2026-12-25, `main` at `4fbec312`, version 0.4.6. Figures were read from the source
> and the published map. Status words follow the [[Documentation Standard|Documentation-Standard]].
> The source code wins when this page is out of date.

## Who does what

| Who | Does |
|---|---|
| **The maintainer** | Sets the direction, owns the story and names, playtests, and decides what goes into `main` and what is released |
| **Claude sessions** | Build features, fix bugs and test, each on its own `claude/...` branch |
| **Codex** | Mostly models and vehicles, on `codex/...` branches |
| **Contributors** | Anyone: see `CONTRIBUTING.md` |

The working method has a name, **GRINDcoding**: people direct, AI helps build, and nothing counts as done
until it has been tested (`docs/continuity/GRINDCODING.md`).

## From idea to game

1. **Ask.** The maintainer asks for something, or a bug is logged in `docs/BUGS.md`.
2. **Check in.** The session says on the team board what it is doing and which files it will touch.
3. **Build** on its own branch, in its own folders. A new feature sits behind an on/off switch in
   `CMakeLists.txt` that starts **off**.
4. **Test.** New rules get tests that need no window. The whole suite is run, and the change is tried in the
   running game.
5. **Document** it in `docs/<topic>.md` or `docs/<topic>-handoff.md`, including what is not done.
6. **Ask to merge.** Only the maintainer says yes. The feature is then switched on.
7. **Merge** under a lock, one session at a time, after testing together with the latest `main`.
8. **Build.** Each push to `main` that changes the game makes new Android, Windows and web builds.

There are 43 of these feature switches today, all on.

## Keeping many sessions in step

AI sessions do not remember each other's conversations, so the repository is the shared memory:

- **The team board** (`docs/continuity/TEAM-BOARD.md`): who is working on what, messages, and the merge
  lock. It is only changed through `tools/team_board.py`.
- **Session logs** (`docs/continuity/sessions/`): what each session did, with real test numbers.
- **Continuity documents** (`docs/continuity/`): the project's direction, decisions and roadmap.
- **`AGENTS.md`:** the rules every session follows, such as which files are off limits.

## Building it yourself

On Ubuntu 24.04, once:

```sh
sudo scripts/setup_dev_env.sh
```

Then build and test:

```sh
cmake -S . -B build/dev -DOUTLAND_DEV_TOOLS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/dev -j2
ctest --test-dir build/dev --output-on-failure
```

The phone, Windows and web builds are made with `tools/build_android.sh`, `tools/build_windows.sh` and
`tools/build_web.sh`. What each one needs is in `docs/multiplatform-build.md`.

## Testing

- **Unit tests** (`tests/unit`) check one set of rules, such as fishing pay.
- **Integration tests** (`tests/integration`) load the real map and check things together, such as driving
  every road.
- **Playing:** sessions run the game in software and take screenshots. The maintainer plays on an Android
  phone and a Windows laptop.
- **GitHub builds the game but does not run the 207 tests.** Its checks cover the packages: that the APK and
  web files are complete, and the browser start-up. The full suite is run by the session before it merges.

## Art, sound and world

- The project is replacing downloaded models with **its own**, made by Python scripts in `tools/`, so a
  model can be rebuilt or adjusted by changing its script.
- New models are low-poly GLB files. Every asset must be original or clearly licensed.
- The map is edited in the **Creative Builder**, part of the development build for Windows
  (`docs/creative-builder.md`).
- Text in the world is in Esperanto. Places, characters and history belong to the wiki, and are not made up
  by sessions.

## Releases

Released so far: 0.3.0 and 0.4.0 (December 14 and 15, 2026), 0.4.5 (December 22) and 0.4.6 (December 24),
all marked as pre-releases on GitHub.

The plan is 0.4.7, 0.4.8, 0.4.9, then **0.5.0**, the first version meant to be properly playable. Each step
is a round of bug hunting, with fixes before features (`docs/road-to-0.5.0.md`). A release is published only
when the maintainer says so.

## Source References

- [Rules for every session](https://github.com/kayakcrasher/OUTLAND/blob/main/AGENTS.md)
- [Teamwork and the team board](https://github.com/kayakcrasher/OUTLAND/blob/main/docs/continuity/teamwork.md)
- [The road to 0.5.0](https://github.com/kayakcrasher/OUTLAND/blob/main/docs/road-to-0.5.0.md)
- [Known bugs](https://github.com/kayakcrasher/OUTLAND/blob/main/docs/BUGS.md)
- [Platform build workflow](https://github.com/kayakcrasher/OUTLAND/blob/main/.github/workflows/platform-builds.yml)
