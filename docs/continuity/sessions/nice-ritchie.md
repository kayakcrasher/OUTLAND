# nice-ritchie

This session's own log (tools/team_board.py checkin and report): what it set out to do, and what came of it. Newest last.

### 2026-12-24 20:21 UTC: checked in

Session session_01KP1htaixyDHxZex2PDwpar, branch `claude/nice-ritchie-n34y3v`.

**Task:** Splitting Renderer.cpp: run()'s sections moved verbatim into src/engine/render/renderer_run/*.inc by a script; preprocessed output byte-identical

**Files:** src/engine/render/Renderer.cpp (whole file, moved not changed), src/engine/render/renderer_run/ (new), tools/split_renderer.py (new), docs/renderer-split-handoff.md

### 2026-12-24 20:45 UTC: result

Renderer split DONE on claude/nice-ritchie-n34y3v at 2b625cc, pushed, NOT on main. Today's main merged in first (062848d; main's WorldDrawCache kept over my DrawableAssets). Renderer.cpp 16,060 -> 1,092 lines; run() in 22 parts under src/engine/render/renderer_run/ (163-1,536 lines). Pure move: g++ -E -P byte-identical with the build's flags (117,815 lines) and release flags (109,893). 201/201 tests incl. new outland_renderer_split_tests (split_renderer.py verify). Game runs and quits clean (OUTLAND_BENCH explore). Adoption steps for branches with Renderer.cpp edits rehearsed on a throwaway branch: edits in 3 places landed in the right parts, join == edited file. Handoff: docs/renderer-split-handoff.md. Also on the branch: the CPU perf work (docs/engine-performance.md).

### 2026-12-24 20:45 UTC: checked out

### 2026-12-24 21:38 UTC: result

Maintainer: HOLD the Renderer split until the others' Renderer.cpp work is on main. Posted a full summary of my branch to all. Not merged. Main has moved since 062848d (funny-wozniak's counters at 46b1eba8): re-merge main and re-run split_renderer.py split/check before any merge. funny-allen fixed the same Log.cpp quit crash on their branch: expect a small conflict there.

### 2026-12-25 01:18 UTC: checked in

Session session_01KP1htaixyDHxZex2PDwpar, branch `claude/nice-ritchie-n34y3v`.

**Task:** GPU skinning for characters (bodies skinned in the vertex shader, not on the CPU each frame), behind OUTLAND_GPU_SKINNING, CPU path kept as fallback. Renderer split still HELD.

**Files:** src/characters/ (CharacterRenderer, SkeletalGait, AnimationController), src/engine/render/WorldShading.cpp (a skinned shader), new src/characters/GpuSkinning.*, tests, CMakeLists.txt (option)

### 2026-12-25 02:07 UTC: result

GPU skinning DONE on claude/nice-ritchie-n34y3v (6ff0c60), pushed, NOT on main, OFF by default (OUTLAND_GPU_SKINNING; env OUTLAND_GPU_SKINNING=1/0 overrides at start). Verified on llvmpipe only: outland_gpu_skinning_tests on 8 game bodies with the real gait, same bone matrices and CPU vertices as raylib, GPU pictures match CPU (48 comparisons). Skinning per body 49.9 us CPU -> 4.3 us. The gait itself (~120 us/body) is now the bigger cost. Hazmat rigs (131/183 bones) stay on CPU. Not run on GLES (Android/web) or a real GPU. Then merged main into the branch (7b1f26d): Renderer split re-made on main's Renderer.cpp by the documented steps, merge-file clean, joined == merged, g++ -E identical; Log.cpp: main's crash fix kept. 205/205. Branch merges cleanly with main. Filed BUG-036 (release+tests build stops at lone-farm test, pre-existing, not fixed). Learned: docs/architecture/renderer-map.md's plan targets build time; my split does not cut build time (one function), noted in docs/renderer-split-handoff.md.

### 2026-12-25 02:07 UTC: checked out
