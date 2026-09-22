# Legacy regression on the cinematic branch

All three original and three old garden studies were rendered again on current C++/Config/assets. Original 11 and garden 28 input assertions passed; both maps reopened successfully. Seven real-D3D12 Automation tests passed. Exact results and caveats are in cinematic-validation.md; image hashes/deltas in cinematic-legacy-comparison.json. The current images replace the previous evidence images only after successful captures; the old images remain in tag vine-garden-v1.

Current non-dirty core RDG graph time; these are not whole-scene frame costs:

| CSV | Samples | Median ms | p95 ms |
|---|---:|---:|---:|
| runtime-gpu-1.csv | 478 | 0.229 | 0.284 |
| runtime-gpu-2.csv | 717 | 0.230 | 0.278 |
| runtime-gpu-3.csv | 598 | 0.229 | 0.287 |
| art-gpu-1.csv | 478 | 0.235 | 0.294 |
| art-gpu-2.csv | 717 | 0.235 | 0.290 |
| art-gpu-3.csv | 957 | 0.233 | 0.277 |

Raw CSVs are included. Visual differences in six old-garden images are extremely small but nonzero; no exact-identity claim is made for those. Original nine + garden obstacle three are byte-identical.
