# Session Handoff — root recycling and runtime capacity complete

Latest requests: KEEP CLEARED could not plant after reaching the cap and erasing; expose the root limit as a runtime editable parameter. Both implemented and verified. All 12 features done.

Runtime: upper-right ROOTS shows occupied roots; LIMIT accepts integers 1–32, Enter/focus loss commits. Garden default is 5. Lowering preserves all existing plants and blocks additions until occupancy is below the selected limit. R retains the selected limit and B mode. Numeric focus suppresses gameplay keyboard shortcuts. H hides the cinematic HUD/control. Invalid input restores the last valid number.

Reclamation: a held root-origin cell releases its slot, while branch-only pruning keeps its living root. Held roots remain available for AUTO recovery until a successful sow prunes them before opening the clicked painted component. New seeds use increasing IDs between resets. Other painted islands remain held. GPU arrival and full ancestor connectivity remain authoritative. Atlas now 8192×8 RGBA16F, at most 2048 nodes/root × 32; four living-stem/leaf materials upgraded in project only.

Full verification: node scripts/verify.mjs exited 0; 7 registered D3D12 tests; 118 integrated input assertions; all 3 map reopens; all 3 source-fingerprint acceptance manifests. Dedicated capacity suites pass planar 35, garden 46, cinema 46; repeated fixed-seed cinema report byte-identical. Maximum Understory stress assembled 43,287 nodes and 14,139 PCG leaves; all 32 roots represented in actual GPU readback. Eight roots were planted through controller input; final 24 maximum-stress roots are batch seeded to avoid redundant rebuilds. Source fingerprint 421d111906c7f7a786db555994952effb11d6e8980247dd69cd7964ffa770234.

Evidence: docs/evidence/capacity-validation.md, capacity-visual-review.md, capacity-performance.md/json, capacity-full-verification.json/log, capacity-tests.json, capacity-runs.json, and per-map capacity-*-input.txt. Ten interaction frames, all garden/cinema preset frames and mature macro reviewed; nine original planar frames byte-identical to previous HEAD 585d4b3. Historical recovery reports explicitly point to cb4bafc for old shared capture/CSV files. Whole-frame preset GPU medians 16.636 / 16.477 / 12.298 ms, macro 16.950 ms, shared workstation. These are not maximum-capacity benchmarks. 1920×1080 output / unchanged 1400×788 internal TAA upsampling.

Development failures and fixes are recorded in capacity-validation.md; no hidden failed tests or lowered thresholds. One explicit quit_editor caused a shutdown access violation after saving materials; normal ExecutePythonScript lifecycle rerun exited 0. Initial audit used stale screen projection during camera blend; corrected projection, same assertions now pass.

Current branch codex/cinematic-understory. Preserved tags understory-v1 → cb3a14e, vine-garden-v1 → 4c85743; previous recovery stage cb4bafc / 585d4b3 remains in history. No push. A32 / Engine untouched.

Running interactive Understory: UnrealEditor PID32340, launched at 2026-09-23 02:30 UTC, camera 2 overview, initial study 1, default AUTO RECOVER. Press B for KEEP CLEARED. Saved/Logs/JFA.log confirms MYCELIUM_BEGIN and PCG 1207 expected=1207. A32 editor PID10468 left untouched. No unattended validation processes remain. Current user task is complete; next action is user testing via LIMIT and B/RMB/LMB.

Tools: UE5.8.2 at D:/UE5/UE_5.8. PowerShell exec has CET issues; bundled Node through node_repl child_process works. Full gate log .harness/capacity-full-gate.log; capture/material batch .harness/capacity-evidence.log, exact run metadata linked in evidence. Native desktop screenshot/input had prior failures; this turn verified actual UE screenshots and Slate/controller events without relying on native automation.

## Stage transition
User declared ground stage complete and authorized next wall/trunk stage. Ground closeout recorded in docs/evidence/ground-stage-closeout.json; tag understory-ground-v2 at c1afca3. Fresh process query: JFA PID32340 has ended; only A32 PID10468 remains.
