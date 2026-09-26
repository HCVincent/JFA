# Surface growth — delivered stage contract

Ground release: understory-ground-v2 (c1afca3), formally closed at 8bedbab. Active branch codex/surface-growth. User authorized implementation after the feasibility discussion.

## Sequence
1. feat-012 DONE: surface atlas samples, ray picking, explicit metric adjacency and real GPU arrival vs independent Dijkstra. Evidence: [foundation validation](evidence/surface-foundation-validation.md).
2. feat-013 DONE: independent SurfaceGarden artwork and interaction. Reuse existing scanned leaves, bark and forest assets; preserve original maps.
3. feat-014 DONE: new visual/performance/reopen evidence plus complete legacy and surface gate.

## Geometry and propagation
The first supported surfaces are a floor smoothly turning up a wall and a closed, tapered/leaning trunk. Both are tessellated from the same surface model used to position vines; they are actual supporting geometry. Each chart has world positions, normal and tangent frames. The atlas index does not imply spatial adjacency. Edges are explicit, metric-weighted, symmetric and nonnegative; the trunk seam wraps only within its chart. Cross-chart portals are explicit physical contacts. Obstacle cells cannot transmit or receive growth.

A dedicated HLSL/RDG relaxation computes arrival on that graph. Existing 2D JFA remains the Euclidean research path, not a proof of curved-surface geodesic distance. Independent CPU Dijkstra validates actual GPU output with absolute error <=0.002 cell-distance units on the predeclared suite. Growth uses the existing fixed-time coverage and edit gates. CPU surface geometry or guide generation does not replace GPU arrival.

Picking selects the nearest positive ray/triangle hit on the same supporting surface. Brush distances and connected cleared components must follow graph adjacency, including seams; no line drawn across unrelated atlas charts. Leaves and stem rings use the local surface frame. Ground-to-wall is continuous; branches must not teleport across chart boundaries.

## Art direction
A ruined woodland wall with a rounded foot, broken crown and damp bark trunk beside it. Main vines climb; secondary branches follow the surface and wrap at differing phases. Leaves orient outward. Preserve warm canopy light/cool fill, layered surrounding foliage, an overview and a close-up for wall/trunk attachments. Generated support meshes use isolated Surface materials: scanned bark and a weathered masonry shader driven by existing scanned ground textures. This stage does not claim arbitrary skeletal meshes or automatic parameterization of every scanned tree.

## Acceptance
Real UE frames for growth, removal/replant, and wall/trunk traversal; GPU arrival/coverage and ancestry checks, no roots in sealed/unconnected regions, numeric cap and repeated slot recycling; exact PCG instance counts; saved scene reopen; all ground-stage regressions. Prior evidence remains historical when source changes until current captures are regenerated. Do not rewrite old fingerprints as if new evidence already existed.

## Planning update — 2026-09-26

Follow the [effects-first roadmap](DEVELOPMENT-ROADMAP.md). Complete this surface stage before direction-guided branching and development effects; defer the plugin migration until the main effects are convincing. Asset authorization paperwork or replacement is a lowest-priority follow-up after effects are complete. Existing source manifests remain intact. Future research is planning backlog, not additional acceptance requirements for feat-013/014.
