# Runtime capacity — current performance

UE 5.8.2 / D3D12 / RTX 4060 Ti, A32 editor still open. Understory output 1920×1080; unchanged rendering configuration uses 1400×788 internal rendering with TAA upsampling. Fixed 60 Hz simulation is not a 60 FPS claim. Source fingerprint: 421d111906c7f7a786db555994952effb11d6e8980247dd69cd7964ffa770234.

Whole-frame GPU timings use RHIGetGPUFrameCycles; frame >120, positive samples, screenshot overhead retained.

| View | Samples | Median ms | p95 ms | CSV |
|---|---:|---:|---:|---|
| Understory 1 | 421 | 16.636 | 18.168 | cinema-frames-1.csv |
| Understory 2 | 601 | 16.477 | 18.365 | cinema-frames-2.csv |
| Understory 3 | 901 | 12.298 | 13.828 | cinema-frames-3.csv |
| Understory macro | 421 | 16.950 | 18.277 | cinema-camera-1-frames-1.csv |

Core RDG timings exclude world rendering and PCG rebuilds. First 120 recorded samples discarded; non-dirty single-step samples retained. Quantiles use sorted floor((n-1)*q).

| View | Samples | Median ms | p95 ms | CSV |
|---|---:|---:|---:|---|
| runtime-1 | 359 | 0.227 | 0.283 | runtime-gpu-1.csv |
| art-1 | 359 | 0.238 | 0.390 | art-gpu-1.csv |
| cinema-1 | 359 | 0.236 | 0.389 | cinema-gpu-1.csv |
| runtime-2 | 598 | 0.227 | 0.271 | runtime-gpu-2.csv |
| art-2 | 598 | 0.237 | 0.383 | art-gpu-2.csv |
| cinema-2 | 598 | 0.237 | 0.402 | cinema-gpu-2.csv |
| runtime-3 | 479 | 0.228 | 0.298 | runtime-gpu-3.csv |
| art-3 | 838 | 0.235 | 0.274 | art-gpu-3.csv |
| cinema-3 | 838 | 0.233 | 0.262 | cinema-gpu-3.csv |

Atlas memory: 8192×8×8 = 524,288 bytes (512 KiB), versus 64 KiB previously. Maximum 32-root assembly was functionally tested (Understory 43,287 nodes / 14,139 leaves); these preset performance captures are not a 32-root frame-rate benchmark. More roots increase geometry rebuild and drawing cost.
