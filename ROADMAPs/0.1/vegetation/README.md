# 06 · Foliage and Vegetation Builder

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Experimental** · [Foliage data](../../../packages/azora-foliage/src/foliage.az) · [Tiles and GPU instances](../../../packages/azora-foliage/src/gpu.az) · [Wind](../../../packages/azora-weather/src/wind.az)

**Baseline.** Native Studio paints and erases heightfield foliage. The engine already has stamps, procedural groves, road margins and streamed instance tiles. The species editor should feed this placement pipeline.

**Related work** · [Non-Heightfield Terrain](../terrain/README.md) · [Road System](../roads/README.md) · [Sky Atmosphere and Weather](../sky-weather/README.md) · [Procedural Generation](../procedural-generation/README.md) · [AutoLOD](../autolod/README.md)

**Studio starting point** — `azora-studio/native/src/foliagetool.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Partial** · **Studio — Partial** · [Test record and scope](../AUDIT.md)

Engine `populateFoliage` projects candidates onto terrain and calls `foliagePaved`. The [foliage shader](../../../packages/azora-foliage/shaders/foliage.az) animates blades and trees with a wind uniform. Per-plant evaluation of local zones and exact paved polygons was not established.

Studio `foliagetool.az` provides the paint panel and `worldtools.az` places groves. These controls manipulate existing vegetation. No reusable species graph authoring workflow was located.

**Main gap** — Species graph, exact coverage and local wind response.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Persist paint and erase operations and type overrides. [Foliage](../../../tests/foliage/) passed for grass and fir definitions, including the Vulkan qualification run.
- [x] Reject a candidate on a sampled road strip. The road probe also demonstrated that the center of a roundabout is over-filtered at pavement height.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** species evaluation, mesh generation, paint data, scatter, masking and wind deformation.
- [ ] **Partial** — **Studio owns** species canvas, brush palette, authoring controls and rejection overlay.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `branch_gen.az`, `scatter_tile.az`, `exclusion.az`, `wind_pose.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover empty species, exhausted budgets, overlapping wind zones, road removal and border duplication. Add a regression test for every fix.

## Species authoring

- [ ] Define a versioned `.azplant` asset with a rooted generator graph, parameter ranges, stable node IDs, random seed, material slots, root footprint, growth controls, wind and seasonal responses. Keep species definitions independent of individual placements.
- [ ] Generate trunks and branches from taper profiles, curvature, tropism, branching angle, azimuth, fork probability and child count. Generate leaves, needles, fronds or blade clusters from terminal sockets. Enforce depth, vertex and spawn limits with per-node cost estimates.
- [ ] Build bark UVs and tangent frames, leaf cards with coverage-preserving mipmaps, simplified branch meshes and far impostors. Store parent pivot, stiffness, phase and branch level per vertex. Expand bounds for maximum sway. Keep root position and silhouette continuous during LOD transitions.
- [ ] Add a Studio graph editor with live growth, wireframe, seed lock, wind, season and LOD previews. Ship editable broadleaf, conifer, shrub, fern and grass examples made with the editor. Save variants without duplicating unrelated parameters.

## Painting and simulation

- [ ] **Partial** — Support individual placement, area fill, brush paint, erase and replace on heightfields and arbitrary oriented terrain surfaces. Provide radius, spacing, pressure, density, species weights, scale, tilt, clustering, altitude, slope, biome, substrate and water-depth filters. Preview rejection reasons at the cursor.
- [ ] **Partial** — Generate deterministic candidates in cell coordinates with a halo for minimum spacing. Give the canonical tile ownership of border samples. Keep subtractive strokes and manual overrides separate from source scatter. Reproject only affected roots after edits.
- [ ] **Partial** — Apply final road masks from [Road System](../roads/README.md) to every placement path. Preserve the underlying paint. Batch by species, mesh, LOD and material. Bound instance uploads, shadow draws and near-player collision proxies independently.
- [ ] **Partial** — Sample global `Wind` plus oriented `WindZone` fields using a shared clock, gust phase, shape and falloff. Blend directional, radial and vortex forces. Drive trunk sway, branch bending and leaf flutter at separate frequencies. Match deformation in color, depth, motion and shadow passes.
- [ ] Drive seasonal colors and leaf shedding from species curves. Accumulate snow on upward-facing surfaces and reduce it during thaw or gusts. Use nearby particles for detached leaves. Provide static silhouettes and reduced sway on the portable profile.

## Acceptance

- [ ] Paint a mixed forest across four cells and through a future road. Save, rebuild in reverse cell order and compare sorted instance IDs, transforms and suppressions. Undo the road and recover the original eligible instances.
- [ ] Move a local gust across two species against the prevailing wind. Verify stationary roots, continuous zone edges, matching shadows and stable bounds. Record visible count, rejected candidates, upload bytes, overdraw and time per tile.
- [ ] Change a species seed and verify only its dependents rebuild. Test an over-budget graph, a missing texture and cancellation during generation. Preserve the previous valid preview.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
