> Historical stage report: its original artifacts and measurements are preserved at tag understory-v1. Current screenshots/CSVs were regenerated for recovery controls; see recovery-visual-review.md, recovery-performance.md and recovery-validation.md for the current build.

# UNDERSTORY performance — actual D3D12

UE 5.8.2, NVIDIA GeForce RTX 4060 Ti adapter 0, 1920×1080, TAA, camera-specific Lumen software GI/reflections, virtual shadow maps, volumetric fog and depth of field. Hardware ray tracing is disabled. A32 editor remained open; these are this machine's measurements, not an isolated hardware benchmark or a 60 FPS guarantee.

| View / study | GPU median ms | GPU p95 ms | Maximum ms | Valid samples |
|---|---:|---:|---:|---:|
| scenario1 | 17.557 | 18.918 | 20.080 | 421 |
| scenario2 | 16.988 | 18.615 | 19.596 | 601 |
| scenario3 | 13.457 | 14.388 | 19.232 | 901 |
| macro | 18.566 | 20.080 | 20.838 | 421 |

Whole-frame values come from RHIGetGPUFrameCycles converted through FPlatformTime::ToMilliseconds. Exclude first 120 warmup frames and invalid zeros; retained screenshot frames are not selectively removed. The engine_delta_ms column is real Tick delta, while the simulation advances a fixed 1/60 during evidence capture. These are different quantities. Raw CSVs and cinematic-frame-stats.json are included.

Core RDG graph (setup + growth + display; does not include the full world, materials, PCG rendering or Lumen):

| Study | Non-dirty graph median ms | p95 ms | Maximum setup ms |
|---|---:|---:|---:|
| 1 | 0.374 | 0.469 | 2.519 |
| 2 | 0.374 | 0.477 | 2.931 |
| 3 | 0.368 | 0.479 | 2.526 |

Study 1 builds 3240 state nodes, 203520 stem triangles and 1207 PCG leaf instances. The 507 saved scene actors include decorative vegetation/rocks, lights/cameras and 48 drifting spores. Runtime growth remains limited to five roots. The macro shot's shallow depth of field and dense foreground foliage add cost.

GPU profiler confirmation (cinematic-gpu-profile.log, process exit 0): actual LumenScreenProbeGather, LumenReflections, Lumen card capture and Nanite/non-Nanite virtual-shadow passes executed. The startup profile is used to confirm active render paths, not as the steady-state timing benchmark.

Resolution clarification: the viewport/output is 1920×1080, while the current UE scalability configuration renders the main view at 1400×788 and performs high-quality TAA upsampling to 1920×1080 (padded buffers 1400×792). The timings above apply to that configuration, not native 1080p. No native-4K/offline path-tracing performance claim is made.
