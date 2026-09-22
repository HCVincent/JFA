# Entity plants validation

Confidence: high for the measured behavior and saved scene; visual quality remains an art direction judgment.

Actual UE 5.8.2 Win64 Development build passed. Seven registered Automation tests passed on real D3D12, including the new delayed seed birth test against independent Dijkstra minima. Report: art-tests.json. Twenty-eight art input assertions passed, covering perspective screen/world/cell roundtrip, planting, stable existing topology and clock, rejected outside clicks, GPU coverage/plant texture growth, inhibition/recovery, ancestry, exact PCG counts, pause/reset/debug/resize. These use simulated events through the actual UE input system; they are not a claim of physical mouse testing. Results: art-input.txt.

Real passage capture independently reads the plant texture and checks clear obstacle cells, connected visible ancestry and mature far-side nodes. All three captured scenes and saved-map reopen passed; the original input audit passed its 11 assertions and all nine original screenshots are byte-identical to the prior baseline. Commands, exit codes and log paths are in art-runtime-runs.json. Visual and performance conclusions are in art-visual-review.md and art-performance.md.

Implementation: C++ generates tapered continuous stems and a PCG point source. An actual PCG Static Mesh Spawner selects two imported leaf meshes and packs each attachment index into per-instance custom data. An RDG shader samples coverage along each ancestor chain into a state texture; material masks/WPO shrink stems radially and leaves around their petioles. Seed birth ticks prevent late roots appearing fully grown immediately. Guide geometry uses clearance-aware CPU routing; it does not replace the GPU arrival/growth solver.

The scene limits planting to five roots to stay inside its fixed 8192-node state budget. A32 source assets remain read-only, with selected copies recorded in art-assets-manifest.json. No Fab download is needed for this sample.

Final integrated command node scripts/verify.mjs exited 0 and printed PASS full product verification. Both acceptance manifests match current source/assets; see final-verification.json.
