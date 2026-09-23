> Historical stage at cb4bafc. Current capacity/reclamation evidence: capacity-validation.md, capacity-performance.md, capacity-visual-review.md. Shared capture/CSV filenames now refer to the latest stage; use the historical commit for the original files.

# Current-build performance after recovery controls

UE 5.8.2 / actual D3D12 / RTX 4060 Ti, A32 editor still open. Understory outputs 1920×1080; the unchanged scalability path uses 1400×788 internal rendering and TAA upsampling (previous actual GPU profile: cinematic-gpu-profile.log). This is not a native-1080 benchmark. Legacy captures output 1600×1000. All captures use a fixed 60 Hz simulation step, not a claim of 60 FPS.

Whole-frame GPU times come from RHIGetGPUFrameCycles; first 120 frames and invalid zero samples excluded. Screenshot-frame overhead remains in the samples.

| View | Samples | Median ms | p95 ms | Raw CSV |
|---|---:|---:|---:|---|
| Understory 1 | 421 | 17.095 | 18.413 | cinema-frames-1.csv |
| Understory 2 | 601 | 16.826 | 18.405 | cinema-frames-2.csv |
| Understory 3 | 901 | 13.129 | 14.387 | cinema-frames-3.csv |
| Understory macro | 421 | 18.140 | 19.530 | cinema-camera-1-frames-1.csv |

Core RDG graph timestamps below exclude world rendering, foliage, Lumen and PCG rebuilds. Discard first 120 recorded samples, then retain only non-dirty single-step graphs. These fixed demonstration captures do not benchmark an actively dragged brush.

| Graph | Samples | Median ms | p95 ms | Raw CSV |
|---|---:|---:|---:|---|
| runtime-1 | 359 | 0.228 | 0.390 | runtime-gpu-1.csv |
| art-1 | 359 | 0.239 | 0.415 | art-gpu-1.csv |
| cinema-1 | 359 | 0.236 | 0.425 | cinema-gpu-1.csv |
| runtime-2 | 598 | 0.229 | 0.377 | runtime-gpu-2.csv |
| art-2 | 599 | 0.238 | 0.414 | art-gpu-2.csv |
| cinema-2 | 598 | 0.236 | 0.425 | cinema-gpu-2.csv |
| runtime-3 | 479 | 0.227 | 0.379 | runtime-gpu-3.csv |
| art-3 | 838 | 0.237 | 0.411 | art-gpu-3.csv |
| cinema-3 | 838 | 0.235 | 0.418 | cinema-gpu-3.csv |

Additional persistent edit buffer: 192×128×16 = 393,216 bytes (0.375 MiB), with dirty-only uploads; this is the buffer size, not total renderer memory. No claim of a performance improvement versus the previous stage: measurements are taken in a shared workstation workload.
