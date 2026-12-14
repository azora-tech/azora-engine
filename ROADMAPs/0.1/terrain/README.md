# 02 · Non-Heightfield Terrain

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Experimental** · [Field representation](../../../packages/azora-landscape/src/field.az) · [Surface extraction](../../../packages/azora-landscape/src/surface.az) · [Persistence](../../../packages/azora-landscape/src/volume.az)

**Baseline.** Flex Landscape stores a narrow-band signed distance field (SDF) on a regular grid, negative inside solid ground. Surface nets extract chunks of 16³ cells. The current field has a sample limit. Native Studio already has sculpting, flattening and cave strokes. Heightmaps remain useful for large open areas.

**Related work** · [Full ECS with Relations](../ecs-relations/README.md) · [Road System](../roads/README.md) · [Water Dynamics](../water/README.md) · [World Partition](../world-partition/README.md)

**Studio starting point** — `azora-studio/native/src/landscape.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Partial** · **Studio — Partial** · [Test record and scope](../AUDIT.md)

Engine `Field.brush` edits a dense field and returns a changed region. [Surface extraction](../../../packages/azora-landscape/src/surface.az) and [LOD reduction](../../../packages/azora-landscape/src/lod.az) operate on individual chunks. The probe did not check watertight seams or driven collision.

Studio `plugins.az` routes strokes to `landscape.az`. Its `tool` function interpolates by distance, caps at 16 stamps and resets on large jumps. This working behavior still needs to move behind an Engine operation. `meshReach` updates the affected region.

**Main gap** — Sparse volumes, editable layer stack and collision parity.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Cut an enclosed cavity in a 32³ field while retaining solid material above it. The terrain probe checked the sign at the center and roof and extracted levels from both neighboring chunks.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** field edits, stroke sampling, surface queries, meshing, persistence and collider generation.
- [ ] **Partial** — **Studio owns** brush controls, pointer gestures, layer panel and undo history.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `brush_stamp.az`, `field_ops.az`, `brick_mesh.az`, `surface_query.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover zero radius, empty field, boundary halo, stacked hits and cancelled remesh. Add a regression test for every fix.

## Engine work

- [ ] Introduce sparse editable bricks around active surfaces with a shared boundary sampling rule, neighbor halos and min/max distance bounds. Keep a versioned reader for current `Landscapes/landscape-<id>.azon` assets. Convert in a copy and retain the original until save succeeds.
- [ ] Combine a base field, artist layers, water beds, grading and tunnel cuts in a declared order. For negative-inside fields, union uses `min(a,b)` and subtraction uses `max(a,-b)`. Limit smoothing near protected edges. Recompute narrow-band distances after repeated blends where ray steps or normals become unreliable.
- [ ] Store material weights and surface tags independently of distance. Normalize painted weights, preserve a fallback layer and provide triplanar coordinates for walls and ceilings. Keep artist paint when changing mesh resolution.
- [ ] **Partial** — Rebuild touched bricks and their sampling halo. Share boundary vertices or build transition strips across neighboring resolutions. Constrain adjacent LOD differences, derive gradients from consistent samples and regenerate collision from the same field revision.
- [ ] **Partial** — Expose oriented ray, sweep, nearest-surface, signed-distance and ordered multi-hit queries. Return point, normal, material, owning surface and revision. A plant on the upper surface, a vehicle inside a tunnel and a ray from below the arch must each select the correct layer.
- [ ] Join heightfield and volume regions through a shared transition boundary. Remove covered heightfield triangles and collision together. Answer outside-volume requests through the heightfield. Reserve local volume inserts for deep excavations and tunnel portals.

## Studio tools

- [ ] **Partial** — Add sphere, box, capsule, plane and spline brushes for build, cut, smooth, flatten, terrace, noise and material paint.
- [ ] **Partial** — Expose radius, falloff, strength, spacing, surface-normal lock, world-axis lock, symmetry, masks and snapping.
- [ ] Provide a slice plane, isolated layer preview, hidden-surface selection and overlays for field values, mesh edges, LOD, collision and dirty bricks.
- [x] Interpolate stamps by distance along a stroke.
- [ ] Record touched bricks as a compressed undo delta.

## Acceptance

- [ ] **Partial** — Excavate a curved tunnel across a chunk boundary, sculpt a ledge over its entrance and paint the ceiling.
- [ ] Test from above and below, walk inside and drive through.
- [ ] Repeat after changing LOD, undo/redo, reload and a clean cook.
- [ ] Require closed seams, no stale collision, no full-volume rebuild on a local brush and matching hit order in Studio and Play.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
