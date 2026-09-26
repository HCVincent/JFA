# SurfaceGarden — implementation complete, final acceptance closing

2026-09-26; branch codex/surface-growth. feat-000..013 done, feat-014 alone in-progress. Product fingerprint 3c2f69eb79af274bcff8c97e12549628feb5c4e518fcfe5d95b1edb7079a2946.

New map /Game/Maps/SurfaceGarden (SYLVA / ASCENT), run-surface.cmd builds and opens it; C overview/wall/tree, B recovery mode, LMB plant/RMB clear, LIMIT 1–32. Original three maps and ground tags preserved. Code in VineSurface.cpp, JFASurface, MyceliumDemo/Render; new Surface material assets.

All product checks already executed: build, 9 actual D3D12 tests, 144 input assertions across full gate, 4 saved-map reopens; nine surface main frames plus wall/tree closeups; 27 old-scene captures. 18 old planar/garden PNGs byte-identical, Understory current images reviewed. Current 4 manifests created from actual captures. surface-preclose-verification.json records exit 1 at ONLY final feature-state check (013/014 still open then), not a product failure or full PASS.

Next: commit feat-013 checkpoint with feat-014 in-progress; add complete required evidence for 014, close status and rerun node scripts/verify.mjs without lowering checks. Record final full result, update state/docs to complete, commit final checkpoint and verify clean status. Goal remains active until finished. Current task processes have ended; check any later run result/PID before rerunning.

Use bundled Node via node_repl. Long task runner .harness/run-task.cjs redirects logs to file, avoids inactive REPL pipe stalls. Current preclose result .harness/surface-full-preclose.result.json. Main camera files preserved in Saved/JFA/final-surface-main; surface-capture 1 1 or 1 2 overwrites temporary main scene1 output, use docs/evidence archived main images.

Read surface-validation.md, surface-visual-review.md, surface-performance.md and surface-run-index.json for evidence and exact run paths. Future direction field / surface-constrained Space Colonization remains roadmap backlog after this bounded stage; no extra feature silently marked complete.
