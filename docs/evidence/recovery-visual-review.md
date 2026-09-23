> Historical stage at cb4bafc. Current capacity/reclamation evidence: capacity-validation.md, capacity-performance.md, capacity-visual-review.md. Shared capture/CSV filenames now refer to the latest stage; use the historical commit for the original files.

# Recovery-controls visual review

Actual UE5.8.2 D3D12 screenshots, no generated concept images. Current source: e7e974bb71573ab08401fc6bba04ee0e5bc894fc7698ddb53de9a08b9be59656. Final capture batch ended 2026-09-22T16:57:39.164Z; commands were recovery-input for each map, capture, art-capture, cinema-capture, and cinema-capture 1 1.

Reviewed all eight recovery frames: before, removed, held, replant-young, replant-mature, organic-a, organic-b, held-again. The central dense plant patch visibly clears, remains empty after release, sprouts locally and fills again on planting. The second cleared island remains absent while the center regrows. The two automatic-recovery frames are sampled at the same age and show different partial branch development. HUD mode labels and B shortcut are legible without overlapping the time display. Fixed seed 1729 preserves test reproducibility; interactive strokes advance the random stream.

Reviewed all nine current Understory study frames: growth at 1/3/8 s, timed retreat at 4.9/7.9/11 s, obstacle passage at 1/7/16 s. Roots progress to foliage, the original retreat/recovery still works, and the obstacle route reaches the far side through the opening. Both garden and cinematic captures log VINE_PASSAGE PASS, 33 mature far-side nodes with clear/connected true. Reviewed regenerated legacy garden mature view, planar retreat view and cinematic mature macro as regression samples. No black frames, fallback materials or new composition defects observed.

The static ecological set dressing (fern, mushrooms, moss, logs) remains visible inside a cleared dynamic vine patch by design. Randomness changes growth timing and response rates rather than replacing the mature topology. Early stems retain the prior teal growth treatment. This update does not claim a new art-quality milestone or offline-film rendering.
