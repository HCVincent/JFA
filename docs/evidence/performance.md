> Historical stage report: its original artifacts and measurements are preserved at tag understory-v1. Current screenshots/CSVs were regenerated for recovery controls; see recovery-visual-review.md, recovery-performance.md and recovery-validation.md for the current build.

# Measured GPU costs

2026-09-22, UE 5.8.2 CL 56702186, Development Editor game executable, D3D12 SM6. RTX 4060 Ti, driver 591.74 (32.0.15.9174), Ryzen 9 7900X, Windows 10 22H2. Captures execute serially, no second UE test process during profiling. Other user applications were left running; this is not an isolated hardware benchmark.

Viewport 1600×1000. Compute display target 1152×768 RGBA16F. State grid 192×128 (24,576 cells), 3 seeds in studies 1/2 and 1 seed in study 3. Exactly one 1/60 s state step per captured frame. Initial constrained solve uses 636 relaxations plus initialization; full JFA uses init + 8 power-of-two jumps + correction + resolve (11 dispatches); intermediate round 3 debug field uses 5 dispatches. Ordinary frame: one growth dispatch + one display dispatch. Timestamp markers add two non-resource RDG passes while sampling.

| Study | Ordinary samples | Initial setup ms | Growth median / p95 µs | Display median / p95 µs | Whole graph median / p95 µs | Graph max µs |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 478 | 2.269 | 5 / 9 | 189 / 203 | 231 / 388 | 826 |
| 2 | 717 | 2.828 | 5 / 8 | 189 / 204 | 230 / 390 | 786 |
| 3 | 598 | 2.458 | 5 / 8 | 189 / 205 | 228 / 385 | 761 |

## Timing definition

Four D3D12 absolute-time queries surround graph setup, growth and display. Engine source converts timestamp values to microseconds. Results are polled with wait=false; at most 8 pending sets and 2000 total samples. These are intervals on the GPU command stream including relevant barriers/marker overhead. Initial setup also includes upload, all arrival/JFA work and CPU submission gaps; it is not a pure kernel duration. Ordinary setup median is 33–34 µs and p95 189–190 µs, predominantly submission/graph overhead rather than a repeated arrival solve. Display interval includes texture final access transitions. The per-column medians need not sum to the median total.

Raw files runtime-gpu-1/2/3.csv contain all collected samples. Only dirty=1 initialization is excluded from ordinary-frame statistics; no additional outliers are removed. Percentiles use sorted index floor((n-1)*q). Samples end at the last periodic flush, so they do not claim to cover every exit frame. Initial whole-graph times are 2.481, 3.044 and 2.679 ms. No game FPS is inferred: scene rendering, HUD, CPU work and presentation are outside this graph timer, and deterministic capture runs as fast as the process permits.

The earlier isolated algorithm tables gpu-jfa.csv and gpu-growth.csv use blocking test readback and different grid/batch sizes. They are oracle-cost measurements, not substitutes for these runtime timings.

## Memory

Measured RHI stats (runtime-memory-1/2/3.txt) report dedicated video capacity 16,889,413,632 bytes (~16,107 MiB), streaming textures 45,813,760 bytes and nonstreaming textures 103,096,320 bytes in the final obstacle run. These are engine texture statistics, not total process VRAM or an allocation attributed solely to this effect; the 1 GiB texture-pool figure is a budget, not usage.

Analytical persistent effect payload: six buffers total 48 bytes/cell = 1.125 MiB, plus RGBA16F target 6.75 MiB, total 7.875 MiB. This excludes RDG transient scratch, allocator alignment/pool retention, engine scene resources and driver overhead. Actual total process VRAM was not independently measured, so no such number is asserted.

## Reproduction

node scripts/ue.mjs build followed by node scripts/ue.mjs capture generates these CSVs and screenshots. Final instrumentation initially used invalid Compute flags on parameterless timestamp passes; RDG validation rejected it. Flags were corrected to None, as required by UE 5.8, before collecting every value reported above. All nine post-instrumentation PNG hashes exactly match the independently reviewed pre-instrumentation final visuals.
