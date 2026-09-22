> Historical stage report: its original artifacts and measurements are preserved at tag understory-v1. Current screenshots/CSVs were regenerated for recovery controls; see recovery-visual-review.md, recovery-performance.md and recovery-validation.md for the current build.

# Vine garden GPU measurements

UE 5.8.2, D3D12 SM6, RTX 4060 Ti. Captures ran serially at 1600×1000 with a 192×128 simulation grid. The user's A32 editor remained open; these numbers are effect-graph timestamps under the current desktop workload, not isolated game FPS.

| Study | Ordinary samples | Initial graph µs | Growth median µs | Display + plant median µs | Graph median / p95 / max µs |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1 | 478 | 2566 | 6 | 194 | 240 / 439 / 1142 |
| 2 | 717 | 3372 | 5 | 195 | 238 / 450 / 2279 |
| 3 | 957 | 2849 | 5 | 195 | 236 / 422 / 1232 |

Raw data: art-gpu-1.csv, art-gpu-2.csv, art-gpu-3.csv. Ordinary samples exclude only dirty=1 initialization. Percentiles use sorted floor((N-1)*q). The display interval includes the original debug/display kernel, the additional connected plant-state kernel and final transitions. Timers do not include mesh rendering, shadow maps, HUD, presentation or CPU PCG regeneration. No FPS or total process VRAM is inferred.

The default living scene builds 3,237 nodes, 50,832 stem triangles and 631 real PCG leaf instances; the passage scene builds 1,355 nodes, 21,296 triangles and 225 leaves. The additional RGBA16F state texture is 8192×1 = 64 KiB payload. Node records are 16 bytes each and are currently uploaded every frame. These figures exclude allocation padding, material/mesh resources and the imported textures. Geometry/PCG reconstruction happens on reset, resize or planting, not every frame. PCG CPU regeneration time was not separately profiled.
