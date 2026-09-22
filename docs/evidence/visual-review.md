> Historical stage report: its original artifacts and measurements are preserved at tag understory-v1. Current screenshots/CSVs were regenerated for recovery controls; see recovery-visual-review.md, recovery-performance.md and recovery-validation.md for the current build.

# Visual review — actual UE frames

Reviewed all nine 1600×1000 D3D12 screenshots on 2026-09-22. Reproduce with node scripts/ue.mjs capture. Images are emitted by FScreenshotRequest from the saved /Game/Maps/Mycelium game viewport with its HUD; no image-generation or CPU renderer substitutes.

| Study | Frames | Observations |
| --- | --- | --- |
| Growth | scenario-1-0/1/2.png at 1, 3, 8 s | Three local sprouts; irregular fine branches at warm advancing edges; cool mature network joins and fills the field. Bright and dim vein scales remain distinct. |
| Retreat | scenario-2-0/1/2.png at 4.9, 7.9, 11 s | Continuous central inhibition from 5 to 8 s removes mature coverage, leaves an eroded branching boundary, then regrows after release. Thin amber ring is an input indicator. |
| Obstacles | scenario-3-0/1/2.png at 1, 4, 10 s | At 4 s front emerges through the upper gap while the far side remains mostly bare. At 10 s it wraps the finite wall and spreads outside the sealed ring; the ring interior has no filament growth. |

## Defects found and fixed

Initial material graph had a disconnected ComponentMask: only HUD rendered. The connection is fixed and asserted in the asset generator. Initial camera left excessive empty framing; ortho width reduced from 1450 to 1140. Initial root glow obscured detail and doubled in world size on half-resolution grids; it now uses resolution-normalized distance, lower amplitude and coverage gating. Inhibitor outline was too thick and bright; narrowed and dimmed. An exponential warm-tip term had nonzero output at zero coverage, revealing ghost veins across uncolonized regions; it now explicitly gates on coverage. Pulse amplitude reduced from ±14% to ±8%, density variation breaks uniform mature brightness.

Final stills have no black/missing material, checkerboard substitution, clipped HUD, saturated white root discs or bloom that erases vein structure. No abrupt pattern changes appear between reviewed deterministic states. Still captures cannot prove absence of every temporal artifact; no continuous video review is claimed. The design deliberately uses a flat experimental plate and graph-geodesic growth, whose large-scale directional bias remains visible. It is a stylized network, not a biological morphology simulation.

Baseline keyboard-debug captures debug-id.png and debug-intermediate.png demonstrate ID regions and incomplete jump rounds. interactive-inhibition-baseline.png records a real A-key agent suppression before final visual polish.
