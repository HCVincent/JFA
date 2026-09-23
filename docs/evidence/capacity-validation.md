# Root reclamation and runtime capacity — validation

Scope: user regression in KEEP CLEARED (fill → erase → still blocked), plus live numeric root limit. UE 5.8.2, D3D12. Validation completed; full gate exited 0.

## Behavior
- ROOTS counts roots whose origin cell is not held. Erasing through a root releases capacity; pruning a branch leaves the root alive.
- A successful sow prunes held roots before unlocking the selected connected region. Other painted islands stay held. Stable increasing root IDs avoid collisions after pruning; surviving roots retain their identities and birth times.
- Before another sow, switching to AUTO can still recover a held root. Lowering LIMIT keeps all existing plants. RESET retains the selected mode and limit.
- LIMIT is an editable Slate text field, accepts whole numbers 1–32 on Enter or focus loss, restores the previous value for invalid input. Numeric entry does not trigger study/reset shortcuts. H hides the control with the cinematic HUD.
- The atlas is 8192×8 RGBA16F (512 KiB), with 2048 nodes reserved as an upper bound per root. Both saved garden/cinematic materials and their generation scripts use the atlas layout. Existing scene maps and the legacy version remain available.

## Regression scope
The earlier audit asserted rejection at five but did not verify freeing slots; it missed the reported bug. The replacement keeps the full-cap rejection assertion at an explicitly selected limit, and adds repeated recycling, lowered-cap preservation, numeric input validation, actual Slate Enter commit, eight controller-planted roots beyond the original cap, and 32-root maximum assembly with actual GPU readback and PCG counts. Maximum assembly seeds the final 24 roots directly to avoid redundant rebuilds; the normal input path is covered by the eight-root test.

## Development failures retained
- Initial compile rejected access to a protected Slate delegate. Replaced with the actual Slate keyboard Enter event.
- First material-upgrade run saved all four materials, then UE exited with 3221225477 after explicit quit_editor. Removed the redundant quit in the ExecutePythonScript lifecycle; a clean rerun is required and retained in capacity-runs.json.
- First expanded audit failed because its mouse projection was stale after the study-3 camera blend. It did not plant/erase (inside=0). Reprojecting the root center every test frame fixed the test, preserving its assertions.

Final evidence: capacity-full-verification.json/log; seven registered real-RHI tests (capacity-tests.json), 118 integrated input assertions, three saved-map reopens, three matching current-fingerprint acceptance manifests. Dedicated recovery/capacity suites pass 35 / 46 / 46 assertions (planar / garden / Understory). Repeated fixed-seed Understory report byte-identical: true. Capture/material-upgrade batch exited 0; exact runs: capacity-runs.json. Maximum Understory assembly: 43,287 nodes, 14,139 leaves, 32 roots represented on GPU.

The archived full-verification.log normalizes Windows CRLF and trailing whitespace; unmodified tool output remains at the run log paths in capacity-full-verification.json.
