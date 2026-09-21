# Implementation notes

## Two different distances

JFA stores int4 seed x/y/id/padding and propagates candidates across power-of-two jumps, each pass reading a different buffer from its output. The resolved float4 is Euclidean distance, normalized gradient x/y and ID. An optional extra jump=1 correction is measured against the standard sequence. ExactNearest enumerates seeds independently. Equal squared distances use ID, then y, then x to break ties. Invalid seeds are ignored; no-seed distance is finite 1e20, gradient zero, ID -1.

Constrained arrival is a separate four-neighbor unit-cost graph. Seeds begin at zero, blocked and unreached cells at 1e20. Every Jacobi pass minimizes self and accessible cardinal neighbors plus one. This is a Manhattan/geodesic metric, not Euclidean path length; it intentionally prevents diagonal corner cutting. A shortest simple path contains at most N-1 edges. Small oracle tests run N rounds. The demo uses twice the maximum component-root eccentricity, found by CPU BFS solely as a safe iteration bound: d(u,v) <= d(u,r)+d(r,v) <= 2e(r). CPU distances are not uploaded as the arrival solution. True GPU readback at both demo grid sizes checks the bounded solve against independent Dijkstra.

## Persistent growth

At each fixed 1/60 second step, target coverage is saturate(0.9*(time-arrival/speed)). The state exponentially approaches this target and local radial inhibition subtracts coverage continuously, clamped to [0,1]. Blocked and unreachable cells are explicitly zero. Releasing inhibition permits recovery. The demo speed is 24 cells/s at 192 width, scaled with grid width. FixedClock retains backlog when the per-frame eight-step limit is hit; it does not silently discard simulation time. Pause accumulates no elapsed simulation time. New manual seeds deliberately restart the experiment; individual seed birth times are not implemented.

## Presentation and GPU lifetime

The game-thread actor snapshots input and parameters once per frame. Render-thread shared ownership keeps extracted pooled buffers alive; RDG references never cross frames. EndPlay flushes outstanding work before releasing its render state. Resize/reset recreates all fields. Persistent buffers are obstacle, arrival, coverage, JFA resolved, exact-debug distance and intermediate JFA resolved. Exact CPU distance serves only the explicit error debug view. Material samples a UAV-rendered RGBA16F target, transitioned to shader-resource access before scene rendering.

The display is procedural art: warped nested Voronoi ridges form thick veins, secondary branches and fine hairs. Coverage controls reveal/erosion, while warm growing edges, cooler mature filaments and low-amplitude pulses communicate state. This is not a biological hyphal-agent model and no claim is made that individual displayed strands are shortest-path trajectories. The arrival and coverage fields enforce reachability; the vein pattern is a rendering layer.

Normal frames do not read buffers back or block on GPU completion. Timestamp pairs are polled without waiting, with at most eight pending pairs and 2000 recorded samples per play session. Test-only readback helpers explicitly stall and are not called by gameplay. Runtime graph timestamps include submission gaps and display compute; they are not isolated shader instruction costs or total UE frame times.

## Scope

The exhibit uses a fixed world-space 1200×800 plane, a saved presentation camera, 1152×768 display texture and selectable 192×128 / 96×64 simulation. It does not claim arbitrary 3D obstacle support. The bounded solve is recomputed when seeds or preset change. Four-neighbor arrival has directional bias; higher-quality continuous geodesics would require a separately validated solver. JFA remains approximate even when this fixed test corpus happens to match exact distances within float rounding.
