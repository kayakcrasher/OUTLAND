# AGENTS.md — rules for Codex in OUTLAND

Codex reads this file automatically. These rules apply to every task. If a task asks you to break one, stop and ask the maintainer in the PR instead.

Several agents work in this repo at the same time (the maintainer, Claude Code on `claude/*` branches, and you). Your job is to add work without breaking theirs.

## 1. Git: hard rules

- Work only on a branch named `codex/<topic>`, created from the latest `origin/main`.
- **Never** push to `main`. **Never** touch `claude/*` branches (don't commit, push, merge into, rebase or delete them).
- **Never** force-push, `git reset --hard` shared history, rebase a pushed branch, or delete any branch you didn't create.
- To get updates, run `git fetch origin` and then `git merge origin/main` into your branch.
- Only open **draft** pull requests. Don't merge, approve or close anything.
- One topic per branch and per PR. Make small commits with plain messages (`Topic: what changed`).

## 2. Files: what you may change

**Free to add:** new files inside your own folders, named after your topic:
`src/<layer>/<topic>/`, `tests/unit/<topic>/`, `docs/<topic>.md`, `docs/<topic>-handoff.md`, `tools/<topic>_*`, `assets/<topic>/`.

**Shared:** change only the minimum, and list every change in the PR:
- `CMakeLists.txt`: one commented block for your sources and tests. Put the feature behind a new option, `OUTLAND_<TOPIC>`, that defaults to **OFF**.
- `src/main.cpp`, `src/app/*`, existing systems under `src/`: only small hooks, guarded by your option. Don't refactor them.

**Off limits unless the maintainer says yes in the PR first:**
- `.github/workflows/`, `android/`, `platform/`, `third_party/`, `cmake/`
- `config/verda_world.cfg`, `maps/`
- `wiki/`, `docs/verda-lore.md`, `wiki/Canon-Register.md` (lore canon)
- `README.md`, `CONTRIBUTING.md`, `CLAUDE.md`, this file
- `archive/`, and any existing generated asset under `assets/`

**Never:**
- Delete, move or rename files you didn't create.
- Reformat, re-indent or "clean up" code outside your task.
- Mass search-and-replace across the repo.
- Regenerate assets by re-running `tools/generate_*.py` scripts you weren't asked to run.
- Add third-party dependencies (if one is unavoidable, ask first, then pin it with a URL and hash as `CMakeLists.txt` does for raylib).
- Commit `build/`, logs, saves, `.zip` files, keystores, APKs or secrets.

## 3. Shared environment: the same one for everyone

Codex, Claude Code and people all use one setup, so a build that works for one works for all:

- **Setup:** `sudo scripts/setup_dev_env.sh` (Ubuntu 24.04). It installs the build tools and headers and builds the pinned raylib 6. It is safe to re-run. In Codex's environment settings, put it in the setup script.
- **Dev container:** `.devcontainer/devcontainer.json` runs the same script, for VS Code or Codespaces.
- If something is missing from the environment, fix it in `scripts/setup_dev_env.sh` (in its own PR). Don't hand-install it only in your own sandbox.

How work moves between agents:
- **The team board** (`docs/continuity/TEAM-BOARD.md`) is where agents tell each other what they are doing. Every session follows `docs/continuity/teamwork.md` (the maintainer, 2026-12-24):
  - `tools/team_board.py read`, then `checkin` with your alias, session, branch, task and files before you start.
  - `report` your results to your own log (`docs/continuity/sessions/<alias>.md`), `post` when you finish or need something, and `checkout` when you stop.
  - Take a bug number with `bug`, never by counting. Hold the `lock` while you merge to `main`.
  - The script pushes the board and your own log to `main`. The maintainer allows this (2026-12-22, 2026-12-24); it is the only exception to "never push to `main`", and only through the script.
- `main` is the shared base. Everyone branches from it and merges it back in.
- Codex works on `codex/<topic>`, Claude on `claude/<topic>`. Neither pushes to the other's branches.
- When both have touched the same files, the maintainer decides who wins. Where Codex's road and vehicle work conflicts with other work, **Codex's version is kept**.

## 4. Build and test before you push

Use your own build folders:

```sh
cmake -S . -B build/codex -DOUTLAND_DEV_TOOLS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/codex -j2
ctest --test-dir build/codex --output-on-failure
```

- Run the build and tests **before and after** your change. If something already failed before you started, note it and don't "fix" it as part of your task.
- With your `OUTLAND_<TOPIC>` option **OFF**, the build and test results must be the same as on `main`.
- New logic needs unit tests in `tests/unit/<topic>/` that run without a window or GPU.
- **Never claim tests pass unless you ran them.** Paste the real `ctest` summary into the PR. If you couldn't run something, say so and why.
- Don't fix a test by deleting it, skipping it, or weakening what it checks.

## 5. Code style

- C++20 and raylib 6. Match the style of the files around you.
- Keep gameplay and simulation logic separate from rendering and platform code (see `docs/architecture/PROJECT_STRUCTURE.md`).
- Reuse existing systems. Check `docs/*-handoff.md` before building something that may already exist.
- It must stay fast on mobile: no per-frame allocations in hot loops, low-poly assets, and GLB for new 3D models.

## 6. Verda world rules

- In-world text is in **Esperanto**. Keep the diacritics ĉ ĝ ĥ ĵ ŝ ŭ, and follow `docs/esperanto-signage.md`.
- Don't invent or change history, places, characters or institutions. Put lore ideas in `docs/<topic>-lore-proposal.md` as a proposal.
- Only use original or clearly licensed assets, and record each one's source.

## 7. Before you open the PR

1. Run `git fetch origin` and check recent `claude/*` branches for changes to the same files: `git diff --stat origin/main...origin/claude/<name>`. If one overlaps, say so in the PR.
2. Run `git diff --stat origin/main...HEAD`. Every file listed should be one you meant to change. Revert anything else.
3. Write or update `docs/<topic>-handoff.md` with: status (implemented / partial / planned / known limitations), files added, shared files changed and why, how to build, run and test, and open questions.
4. Use this PR description:

```
## What
## Why
## Files added
## Shared files changed (and why)
## How to test (commands + actual results)
## Known limitations / not done
## AI assistance (Codex)
```

## 8. When in doubt, stop and ask

If a task seems to need an off-limits file, a canon change, a new dependency, deleting something, or a big refactor, **don't do it**. Explain what's needed in the draft PR and wait for the maintainer.

## 9. Persistent project continuity

Before beginning a task, read
[the continuity protocol](docs/continuity/README.md).

Use the continuity documents to recover
project identity, direction and decisions.

Read relevant technical handoffs and
inspect current source before implementation.

The continuity protocol supplements
these rules and does not override them.

Record actual results, limitations and
next steps in the topic-specific handoff.

Changes to shared continuity documents
require maintainer authorization.

Do not rely on previous AI conversations
being available in future sessions.
