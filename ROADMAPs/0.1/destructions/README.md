# 08 · Destructions

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Experimental** · [Fracture components](../../../packages/azora-physics-3d/src/fracture.az) · [Render integration](../../../packages/azora-render/src/destruction.az) · [Destruction design](../../../proposals/DESTRUCTION.MD)

**Baseline.** The engine records `Impact3D`, exposes breakable facings and crumple zones, and can represent triangular fracture cells. The 0.1 goal is hierarchical rigid-body fracture with editable physical support.

**Related work** · [Full ECS with Relations](../ecs-relations/README.md) · [World Partition](../world-partition/README.md) · [Particle Effects](../particles/README.md) · [Procedural Audio](../procedural-audio/README.md)

**Studio starting point** — `azora-studio/native/src/viewport.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Partial** · **Studio — Missing** · [Test record and scope](../AUDIT.md)

Engine `fractureSurface` detaches source triangles and `dentSurface` edits a private mesh copy. This verifies surface fracture and deformation. A closed volumetric collection with bonds, support islands and saved broken topology remains absent.

Studio `viewport.az` draws scene geometry. The native panels and commands contain no dedicated fracture cooker, bond brush or cluster debugger.

**Main gap** — Bonded fracture collections, support solving and editor tools.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Apply a thresholded impact, isolate the damaged mesh instance, avoid duplicate fragments, expire debris and reset damage. [Vehicle impacts](../../../tests/vehicle-impacts/) passed.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** fracture cooking, connectivity, damage distribution, rigid-body activation and persistence.
- [ ] **Studio owns** cut manipulation, exploded preview, bond painting and playback controls.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `cell_cut.az`, `bond_graph.az`, `cluster_split.az`, `debris_pool.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover open meshes, zero volume, coincident cuts, last support removal and body limits. Add a regression test for every fix.

## Fracture asset and tools

- [ ] Cook a versioned collection from a closed source mesh with stable piece IDs, local transforms, parent clusters, volume, center of mass, inertia, convex collision, interior faces, material groups and adjacency. Report non-manifold edges, open inputs, tiny slivers and zero-volume cells before cooking.
- [ ] Add seeded Voronoi, planar slicing and radial patterns. Support nested cuts in selected pieces, artist-defined weak regions and minimum piece volume. Cap cut surfaces, generate interior UVs and preserve exterior material IDs.
- [ ] Derive bonds from shared faces. Store contact area, normal, rest frame, strength, accumulated damage and break threshold. Support anchored pieces and authored support groups. Provide an exploded view, hierarchy tree, bond overlay, strength brush, anchor picker and collision preview in Studio.

## Runtime

- [ ] **Partial** — Simulate an intact cluster as a single body. Map physics contacts to nearby bonds, accumulate strain by material and distribute through adjacency with a bounded traversal. Support directional impact and scripted force fields. Make damage accumulation independent of render frequency.
- [ ] Break failed bonds at a fixed barrier. Find connected components, retain support on anchored islands and create dynamic bodies for detached groups. Transfer linear and angular velocity from the parent using the child's center offset. Account for impulses once. Replace colliders and visible transforms together.
- [ ] Emit break, sleep and removal events with IDs, position, impulse and material. Feed dust, audio, particles and gameplay from these events. Record persistent broken bonds and settled transforms for partition reload and checkpoint restore.
- [ ] **Partial** — Cap active bodies, new pieces per tick and collision complexity. Sleep settled debris and merge small cosmetic pieces into instances or particles. Preserve gameplay-relevant blockers. Support a pre-broken state transition for portable budgets.

## Acceptance

- [ ] Fracture a pillar, a wall with a doorway and a supported floor. Apply sub-threshold contacts, remove one support and then the remaining support. Confirm only disconnected groups fall and no duplicate collider remains.
- [ ] Compare total volume and mass before and after the split against a declared tolerance. Check finite velocities, bounded energy and deterministic topology under a recorded contact trace.
- [ ] Save mid-collapse, reload and leave/re-enter the cell. Verify piece identity and broken bonds. Stress the body cap and graph size limit. Record solver time, broadphase pairs, active clusters and deferred activations.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
