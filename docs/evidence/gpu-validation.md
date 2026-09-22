# GPU validation — initial JFA stage

2026-09-22: node scripts/ue.mjs test --filter JFA.GPU, exit 0. One Automation test executes 18 actual RDG graphs (9 inputs × standard/JFA+1) with GPU staging buffer readback. CPU oracle is direct exhaustive nearest search. CSV gpu-jfa.csv and report gpu-tests.json preserve all measurements.
Analytic cases pass 1e-4 texel tolerance. Largest observed absolute error in this corpus is about 7.63e-6 texel, float rounding. The three deterministic random inputs happened to have no approximation errors beyond float rounding; this does not make JFA exact. JFA+1 did not worsen any pixel. Empty, invalid/duplicate/tied seeds, 1x1, 1x19, NPOT, and repeated differing allocations passed. Distance, nearest coordinate/ID and gradient were checked.
GPU timestamps: 149–183 microseconds after first graph (174 microseconds); include init, jumps, resolve, copies and submission gaps. This is a synchronous diagnostic measurement, not pure shader execution or an interactive frame-time claim. CPU wall time includes resource setup and blocking; first invocation 19.597 ms versus subsequent 0.514–0.828 ms. No readback is intended in normal rendering.
Timestamp units confirmed from local D3D12Query.cpp (TimestampMicroseconds) and D3D12Submission.cpp conversion by 1,000,000/frequency.
## Final integrated validation

Final full verify passed six real-D3D12 Automation tests plus eleven live input assertions and saved-asset reopen. Fresh reports: final-tests.json, gpu-jfa-final.csv, gpu-growth-final.csv, input-audit.txt. The initial measurements above remain preserved as historical stage evidence; final runtime performance is separately measured in performance.md.

Growth validation includes exact per-cell cardinal arrival for solid wall, gap, finite wall, closed ring, blocked diagonal and actual 96×64 / 192×128 demo layouts. Independent CPU Dijkstra is the oracle. Runtime input audit also reads the live coverage buffer after simulated UE right-button hold/release. Physical Windows keyboard tests and the mouse-automation limitation are explicitly documented in demo-validation.md. Visual state and obstacle behavior are reviewed in visual-review.md.
