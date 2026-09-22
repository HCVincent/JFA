> Historical stage report: its original artifacts and measurements are preserved at tag understory-v1. Current screenshots/CSVs were regenerated for recovery controls; see recovery-visual-review.md, recovery-performance.md and recovery-validation.md for the current build.

# UNDERSTORY visual review

Reviewed actual UE 5.8.2 / D3D12 frames after the final material regeneration at 2026-09-22 15:04 UTC. Source captures: 15:08:52 macro, 15:09:15 growth, 15:09:36 retreat, 15:10:01 obstacle. All use the saved Understory map at 1920×1080. No image generation or paint-over was used.

- Growth at 1 / 3 / 8 s: thin branches emerge from three roots, leaves arrive behind them, then form a connected layered network. Final root emission is restrained; earlier uniformly bright cyan ribbons were rejected and reduced.
- Retreat at 4.9 / 7.9 / 11 s: the middle capture loses foliage and shrinks stems; the final capture restores the branching vegetation. Decorative mushrooms/ferns/moss intentionally remain.
- Obstacle at 1 / 7 / 16 s: the overview lens shows the open wall gap and the enclosed region. A connected strand reaches the far side through the opening; actual GPU readback separately verifies 33 mature far-side nodes. Decorative moss in the closed region is not growing simulation output.
- Macro at 8 s: rounded PN-tessellated hero mushroom, recognizable leaf veins/serrated masked edges, warm subject against cooler dark foliage, foreground/background defocus and sparse drifting spores.

Corrected during review: wrong Blackberry opacity source (actual master uses ART.R, not color Alpha), inappropriate scan ledges with open undersides, overlapping hero caps, high root placement, tube normal-map tangents, excessive uniform emission. Source A32 assets are untouched; derivatives are separate.

Conclusion: accepted as the first cinematic art-direction upgrade for this interactive exhibit. It is a real-time composed forest-floor study, not proof of final VFX production quality. Remaining artistic limitations are heuristic stem weaving, recognizable repeated foliage/rock assets, a mostly planar substrate, fixed composed views rather than a free-roaming forest, and strong contrast in shadow regions. Functional confidence: high after executed checks; aesthetic/film-final assessment: moderate and subjective.
