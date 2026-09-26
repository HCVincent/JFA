# SurfaceGarden — completed and verified

2026-09-26. Branch codex/surface-growth. feat-000..014 DONE; no active feature. Surface implementation commit 89b945d; final documentation/verification checkpoint follows it and is tagged surface-garden-v1. No push.

## Open the result

Double-click run-surface.cmd, or open /Game/Maps/SurfaceGarden and Play. SYLVA / ASCENT has an overview, wall close-up and trunk close-up (C); LMB plants directly on floor/wall/trunk; RMB clears; B toggles automatic organic recovery / keep-cleared; LIMIT accepts 1–32; clearing a root releases capacity for repeated planting. 1/2/3 select growth, removal/recovery and obstacle studies. H hides HUD, Space pauses, R resets.

Original Mycelium, VineGarden and Understory maps/materials are preserved; tags understory-ground-v2 (c1afca3), understory-v1 (cb3a14e), vine-garden-v1 (4c85743) remain. New map and Surface materials are isolated. No new external asset download was needed.

## Authoritative validation

Product fingerprint 3c2f69eb79af274bcff8c97e12549628feb5c4e518fcfe5d95b1edb7079a2946. Final node scripts/verify.mjs exit 0 at 2026-09-26T12:57:24Z: nine real D3D12 Automation tests, 144 input assertions, four map reopens, four current-fingerprint acceptance manifests. See docs/evidence/surface-full-verification.json, surface-final-tests.json and surface-final-*.txt. Full source/test/evidence scope reviewed in surface-completion-audit.json.

Nine main surface frames, wall/trunk close-ups and five input frames inspected. Original planar/garden 18 images byte-identical; Understory nine regenerated and reviewed. GPU graph 128×96 max error 0.000220478 vs independent double Dijkstra (budget 0.002). Measured overview whole-frame GPU median 11.905 ms/p95 13.350 on RTX4060Ti; raw CSV and limitations in surface-performance.md. No arbitrary scanned-mesh or native-resolution performance claim.

Final task .harness/surface-full-release.result.json confirms completion. No task-launched UE editor remains after verification; processes named in older logs are historical. Earlier preclose exit 1 was final state check only; another final attempt was interrupted before completion (surface-final-interruption.json), neither counted as full success.

## Maintenance / next scope

Run startup workflow before new code. Do not recreate saved SurfaceGarden merely to reopen it; surface-reopen validates saved geometry and PCG without regeneration. surface-create is an explicit scene generation operation. Camera capture 1 1 / 1 2 overwrites Saved main scenario1 outputs; archived main images under docs/evidence are authoritative.

Next effects-first roadmap direction: direction fields and surface-constrained Space Colonization; register a bounded feature when starting, WIP=1. Main effect improvements precede plugin migration; asset paperwork/replacement remains lowest-priority post-effects follow-up. Current task stops at the completed surface stage.

Environment note: bundled Node can run UE tasks through .harness/run-task.cjs with direct-file output to avoid inactive REPL pipe stalls. Use detached runner for persistence across tool-session reset. Never restart on a mere polling timeout; confirm terminal result or process absence first.
