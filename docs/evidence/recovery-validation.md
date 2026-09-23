> Historical stage at cb4bafc. Current capacity/reclamation evidence: capacity-validation.md, capacity-performance.md, capacity-visual-review.md. Shared capture/CSV filenames now refer to the latest stage; use the historical commit for the original files.

# Persistent removal and organic recovery

Current-build dedicated D3D12 recovery audits passed in all three maps: 22 planar + 28 garden + 28 Understory = 78 assertions. Full integrated gate also passed with exit 0; details below.

Controls: B switches AUTO RECOVER / KEEP CLEARED. RMB paints a continuous local removal stroke. In KEEP CLEARED, release does not unlock cells. LMB in a held component adds a root and schedules local regrowth from the clicked position; separate held components stay empty. Switching B back to AUTO releases all held cells. R resets roots/edit state but preserves the selected mode. Paused RMB does not paint. The five-root garden capacity is unchanged and now has visible feedback; a rejected plant does not release a hole.

Automatic regrowth uses one new random seed per stroke, smooth spatial patches, 0.05–0.45 s delay after last visit, and 2.6–4.8 /s response rates. A subsequent target ramp avoids instantaneous restoration. Randomness changes timing and speed, not the mature branch geometry; no per-frame re-randomization. -JFARecoverySeed=1729 makes the audit repeatable. No asset, map or engine edits required.

The added GPU permission map only caps the original constrained growth target. Existing obstacle rejection and full parent-chain visibility still apply. At 192×128 it adds a 393,216-byte persistent float4 buffer; copies occur only when the edit map changes. Runtime is still real D3D12.

A code review found a legacy planar edge case: planting outside a held region resets the planar clock. The edit map now survives with its times rebased to the new clock; a new regression checks that the other hole stays held. No failing test or acceptance threshold was removed.

Previous stage retained at annotated tag understory-v1 (cb3a14e), in addition to vine-garden-v1.

Current source fingerprint: e7e974bb71573ab08401fc6bba04ee0e5bc894fc7698ddb53de9a08b9be59656. Dedicated run paths and completion time: recovery-runs.json. Raw assertions: recovery-planar-input.txt, recovery-garden-input.txt, recovery-cinema-input.txt. In Understory, five seconds after releasing a held removal, center coverage was 0.000000 (six-decimal report), outside coverage 0.999999, and replant reached 0.998235 while the other island remained 0.000000. Two strokes sampled at the same recovery age produced a sum absolute coverage difference of 0.890870 across five cells; the second stroke had a 0.417264 spatial range. Both later reached >0.99 coverage. These are actual GPU readbacks, not CPU predictions.

Full gate: node scripts/verify.mjs, exit 0. Seven registered real-D3D12 Automation tests; original 11 + garden 28 + Understory 33 + recovery 28 = 100 integrated input assertions. All three saved maps reopened successfully without regeneration. Combined with the separate planar/garden recovery runs, 150 scene-specific assertions passed (do not double-count the repeated Understory recovery run). Current-fingerprint acceptance manifests all passed. Raw test report recovery-tests.json, complete log recovery-full-verification.log, run records recovery-full-verification.json. The repeated fixed-seed Understory recovery assertion report is byte-identical: true.
