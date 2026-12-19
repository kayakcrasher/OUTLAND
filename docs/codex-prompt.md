# Prompt for ChatGPT Codex — OUTLAND side project

Copy everything below the line into Codex. Fill in the three `<<...>>` fields first.

---

You are joining **OUTLAND** (`kayakcrasher/OUTLAND`), an offline 3D open-world sandbox in C++20 + raylib 6 + CMake, set in the fictional Esperanto-speaking Republic of Verda. Another AI agent (Claude Code) and the maintainer already work in this repo on `main` and on `claude/*` branches. Your job is to build one self-contained project **alongside** that work without disturbing it.

## Your project

- **Name (short, lowercase, used for folders/branch):** `<<project-name>>`
- **Goal:** <<one or two sentences: what it does and why>>
- **Done when:** <<the concrete result, e.g. "system X exists with unit tests passing and a handoff doc">>

## Read first (do not edit)

0. `AGENTS.md`: the hard rules for Codex in this repo. They override anything below.

1. `README.md`, `CONTRIBUTING.md` — standards, including the AI-assisted contribution rules.
2. `docs/architecture/PROJECT_STRUCTURE.md` — engine / gameplay / world / rendering / platform separation. Keep it.
3. `wiki/Canon-Register.md` and `docs/verda-lore.md` if your project touches people, places, history or names.
4. Any existing `docs/*-handoff.md` for systems near yours, so you reuse what exists instead of duplicating it.

## Branch rules

- Work only on a branch named `codex/<<project-name>>`, created from the latest `origin/main`.
- Never commit or push to `main` or to any `claude/*` branch. Never force-push, rebase shared branches, or rewrite history.
- To pick up new work from `main`, merge `origin/main` into your branch; don't rebase.
- Open a **draft** pull request into `main` when you have something reviewable. The maintainer merges. You don't.

## Stay in your own lane

Put new work in your own folders, named after the project:

| What | Where |
|---|---|
| Code | `src/<layer>/<<project-name>>/` (pick the right layer: `game`, `world`, `engine`, ...) |
| Tests | `tests/unit/<<project-name>>/` |
| Docs | `docs/<<project-name>>.md` and `docs/<<project-name>>-handoff.md` |
| Tools/scripts | `tools/<<project-name>>_*.py` or `.sh` |
| Assets | `assets/<<project-name>>/` (original or clearly licensed; record the source of each one) |

These files are **shared**. Change them only when you have to, keep each change as small as possible, and list every change in your PR description:

- `CMakeLists.txt`: add your sources/tests in one clearly commented block. Put the feature behind a new option `OUTLAND_<<PROJECT_NAME>>` that defaults to **OFF**, so the default build is unchanged.
- `src/main.cpp`, `src/app/*`: hook in only through a single guarded call, if at all.
- `config/verda_world.cfg`, `maps/`, `.github/workflows/`, `android/`, `platform/`, `third_party/`: don't touch them unless the goal truly needs it. If it does, stop and explain why in the PR first.
- `wiki/`, `docs/verda-lore.md`, `wiki/Canon-Register.md`: **don't edit canon.** Write lore ideas to `docs/<<project-name>>-lore-proposal.md`, marked as a proposal for the maintainer to approve.

Also:

- Don't reformat, rename or "clean up" code you don't own.
- Add no new third-party dependencies without asking. If one is unavoidable, it must be pinned with a URL and hash, like raylib in `CMakeLists.txt`.
- Don't commit build output, `.zip` sources, keystores, logs or saves (see `.gitignore`).

## Build and test

Set up first with `sudo scripts/setup_dev_env.sh` (the shared environment; see `AGENTS.md`).

Use your own build directory so you don't clash with anyone else's:

```sh
cmake -S . -B build/codex -DOUTLAND_DEV_TOOLS=ON -DOUTLAND_<<PROJECT_NAME>>=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/codex -j2
ctest --test-dir build/codex --output-on-failure
```

Also check that the default build still works with your option OFF:

```sh
cmake -S . -B build/codex-off -DCMAKE_BUILD_TYPE=Debug
cmake --build build/codex-off -j2
ctest --test-dir build/codex-off --output-on-failure
```

- Every new gameplay or simulation system needs unit tests that run without a window or GPU. Keep logic out of rendering code.
- **Never say tests pass unless you ran them.** Paste the real `ctest` summary into the PR. If something couldn't run in your sandbox (no display, no network), say exactly what and why.

## Verda conventions

- In-world text (signs, dialogue, place names) is in **Esperanto**. Keep the diacritics ĉ ĝ ĥ ĵ ŝ ŭ, and follow `docs/esperanto-signage.md`.
- The art style is low-poly, and it must run well on mobile. Prefer GLB for new 3D assets.
- A gameplay abstraction is not historical canon. Don't invent national history in code comments or docs.

## Working with Claude and the maintainer

- Before you start, run `git fetch origin` and look at recent `claude/*` branches (`git log origin/main..origin/claude/<name> --stat`). If one already changes the files you need, avoid that area and say so in your PR.
- Keep `docs/<<project-name>>-handoff.md` up to date as you go, so any agent can pick up the work. Include:
  - **Status:** implemented / partial / planned / known limitations
  - **Files:** every file you added, and every shared file you changed and why
  - **How to build, run and test it**
  - **Open questions** for the maintainer
- Make small, focused commits with plain messages, e.g. `<<Project>>: add X`. Note AI assistance in the PR description, as `CONTRIBUTING.md` asks.
- If you're unsure, or the task seems to need a shared file, a canon change or a new dependency, **stop and ask** in the PR rather than guessing.

## PR description template

```
## What
## Why
## Files added
## Shared files changed (and why)
## How to test (commands + actual results)
## Known limitations / not done
## AI assistance
```
