# Constrained growth validation

2026-09-22: JFA.Growth.ObstaclesAndRetreat passed in UE 5.8.2 / D3D12 RTX 4060 Ti (exit 0). Twelve real GPU graphs initialize and relax cardinal arrival, integrate persistent coverage, then read back. Every arrival cell equals independent priority-queue Dijkstra. Solid wall, gap before/after arrival, finite wall detour, sealed ring and blocked diagonal are asserted. Inhibition reduces seed coverage below 10%, release restores above 90%; empty reset, pause, outside input and 30/144 FPS fixed-clock equivalence passed.

Raw test report: growth-tests.json. Timings: gpu-growth.csv, absolute GPU timestamps enclosing graphs, including staging copies in update graph; these are batched test workloads, not frame costs. Tests use at least N relaxation passes, sufficient for every simple shortest path on an N-cell graph.

Initial HLSL comma-separated resource/scalar declarations triggered the UE 5.8 parameter parser. Separate declarations repaired the shader compilation; no engine modifications.
