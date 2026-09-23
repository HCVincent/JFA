# Surface foundation — feat-012

PASS for the foundation scope only. Artistic scene integration and end-to-end surface interaction are not yet implemented. Product fingerprint: 8b88ac1104a728b2457a57f4e76759813dc9f34a2aa513f2194c81ef5e14e00d.

Build: node scripts/ue.mjs build --serial, exit 0; .harness/runs/2026-09-23T08-29-45-913Z-build-f6a1b43f/output.log.
Tests: node scripts/ue.mjs test, exit 0; all 9 registered real D3D12 tests pass. Report surface-foundation-tests.json; original runtime report .harness/reports/1790152224026-JFA-/index.json; .harness/runs/2026-09-23T08-30-24-026Z-test-dc6d9354/output.log. No NullRHI.

The two new tests validate floor/wall normals and height, periodic seam position/normal equality, orthonormal frames, symmetric graph links, chart isolation, nearest wall/trunk ray hits, negative-ray rejection, explicit portal creation and invalid-size rejection. GPU graph arrival and actual coverage are tested for eight fixtures: disconnected charts, periodic trunk seam, physical portal to wall/trunk, blocked portal, sealed upper-wall band, wall gap, no seeds and late seed. Independent double label-setting Dijkstra supplies the oracle. All finite/reachability and bounded coverage assertions pass; maximum absolute error remains below the preregistered 0.002 cell-distance threshold. Actual errors and GPU timestamps are in surface-foundation-gpu.csv.

Distances refer to the tessellated surface graph, not exact continuous geodesics. The conservative N-1 relaxation bound guarantees convergence for nonnegative graph links but its runtime cost on the final scene must be measured. Graph/frames are not yet used by the old ground exhibits; their three visual acceptance manifests retain the historical ground fingerprint and will correctly fail current full acceptance until regenerated at final integration.

Failures resolved: the old 2.57 GB project PCH stalled compiler startup; two own build process trees were stopped, exact Intermediate PCH backed up and regenerated. Fresh full build succeeded in 101.96 s. Initial coordinate test caught nonidentical seam positions due to noncanonical periodic trig input. Canonical U and double PI fixed it; the original seam tolerance was retained. All tests reran after the fix. A32 and Engine not modified.
