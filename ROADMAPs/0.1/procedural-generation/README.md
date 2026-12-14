# 13 · Procedural Generation

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Experimental** · [World recipes](../../../packages/azora-procedural/src/procedural.az) · [Noise](../../../packages/azora-procedural/src/noise.az) · [Procedural design](../../../proposals/PROCEDURAL.MD)

**Baseline.** `WorldRecipe` and `WorldPlan` already describe settlement layout, roads, buildings and forest generation. The goal is a procedural workflow in which project authors write reusable generators in `.az` and inspect the resulting data in Studio.

**Related work** · [Full ECS with Relations](../ecs-relations/README.md) · [Non-Heightfield Terrain](../terrain/README.md) · [Road System](../roads/README.md) · [Foliage and Vegetation Builder](../vegetation/README.md) · [World Partition](../world-partition/README.md)

**Studio starting point** — `azora-studio/native/src/worldtools.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Partial** · **Studio — Foundation** · [Test record and scope](../AUDIT.md)

Engine `planWorld`, `generateWorldCell` and `cellScene` implement a specific recipe. The functions generate terrain, roads, buildings and forest records. An extensible port model, dependency-based recomputation and per-node budgets remain open.

Studio `viewport.az` requests streaming of the resulting world. No project generator graph editor, intermediate data table or selective regeneration diff was located.

**Main gap** — Typed project generator graphs and editable output provenance.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Generate a seeded settlement plan, emit streets and buildings and invalidate the recipe cache after a change. [World partition](../../../tests/world-partition/) reproduced town and building counts. It did not compare complete content hashes.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** generator interfaces, graph validation, seeds, spatial queries, execution and cooking.
- [ ] **Studio owns** node layout, script navigation, point inspection and regeneration review.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `node_schema.az`, `seed_key.az`, `region_eval.az`, `output_diff.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover cycles, missing attributes, duplicate outputs, cancellation and cell ordering. Add a regression test for every fix.

## Script and graph contract

- [ ] Define a typed generator interface with explicit input and output ports, parameter schema, stable node ID, deterministic random stream, requested bounds, neighborhood radius, quality profile, cancellation token and emission budget. Compile project `.az` scripts through the same toolchain as gameplay.
- [ ] Support point sets, transforms, scalar and vector attributes, splines, surface samples, volumes, masks and instance requests. Include units and coordinate space in port metadata. Validate missing fields, incompatible connections and graph cycles before evaluation.
- [ ] **Partial** — Supply reusable operations for sample surface, distribute by density, minimum spacing, project to terrain, filter by slope/material/water, subtract road coverage, align to spline, choose by weight, attach attributes, merge, spawn and bake. Permit a script to combine these without opening Studio.
- [ ] **Partial** — Derive each random substream from project seed, graph ID, node ID, spatial key and candidate ID. Avoid process-local hashes and iteration order. Sample neighbors through a halo and assign output ownership to one cell. Preserve border results when cells load out of order.
- [ ] **Partial** — Use explicit input revisions to invalidate the smallest affected subgraph and footprint. Cache immutable intermediates. Distinguish upstream planning from downstream decoration so a road generator cannot recursively depend on plants excluded by its own output.

## Authoring and runtime

- [ ] Add a graph canvas backed by the same typed operations, a script template, exposed property pins, source navigation, per-node preview, attribute table, density heatmap and a step-by-step explanation of why a point was rejected.
- [ ] **Partial** — Provide live, bake and runtime modes. Bake persistent output IDs and provenance with the graph hash. Preserve manually moved or deleted instances through override records. Let users detach an item, clear overrides or regenerate selected cells with a diff preview.
- [ ] Budget candidates, output bytes, runtime milliseconds and nested generation depth. Cancel stale jobs. Run untrusted project code only after project trust is established. Keep generated world writes staged until validation succeeds. Use cooked results where runtime generation is unavailable.

## Acceptance

- [ ] Ship a `.az` sample that places roadside trees, rejects slopes, respects tunnel and bridge clearances and creates signs at legal intervals. Run from script and Studio using the same parameters.
- [ ] Compare sorted output hashes across serial and parallel evaluation, reversed cell order, reload and clean cook. Move 50 m of road and verify only dependent cells and neighboring halos change.
- [ ] Introduce a cycle, a missing attribute, excessive output and a compile failure. Keep the last valid world. Capture per-node candidate counts, rejection reasons, cache hits, execution time and bytes emitted.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
