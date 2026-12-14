# 15 · World Partition

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Experimental** · [Partition state](../../../packages/azora-world-partition/src/partition.az) · [Cooked cells](../../../packages/azora-world-partition/src/cooked.az) · [Partition checks](../../../tests/world-partition/)

**Baseline.** The engine has authored and generated cells, layer folders, occupancy indices, load/unload radii, per-update limits and cooked render/collision references. A landscape can outlive streamed objects.

**Related work** · [Full ECS with Relations](../ecs-relations/README.md) · [Road System](../roads/README.md) · [Procedural Generation](../procedural-generation/README.md) · [AutoLOD](../autolod/README.md)

**Studio starting point** — `azora-studio/native/src/worldtools.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Partial** · **Studio — Partial** · [Test record and scope](../AUDIT.md)

Engine `streamWorld` uses radius hysteresis, a read limit, loaded-cell lists and authored or generated loaders. These implement bounded reads around a center. There is no demonstrated staged multi-source queue with byte budgets.

Studio `viewport.az` calls `streamWorldAround` with camera position. No cell management map, region pin editor or residency timeline was located.

**Main gap** — Multi-source async residency, budgets and world map.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Load and evict generated cells, reload them, unload a disabled partition and retain the base terrain. [Partition tests](../../../tests/world-partition/) also exercised indexed authored content and a supplemental layer.
- [x] Verify indexed collision against a wall and roof in [world driving](../../../tests/world-driving/). This covers a cooked asset dependency of streaming.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** cell manifests, source prioritization, streaming jobs, activation and reference fix-up.
- [ ] **Partial** — **Studio owns** map view, edit pins, layer selection and residency diagnostics.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `cell_index.az`, `source_rank.az`, `residency.az`, `cell_commit.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover negative cells, overlapping sources, partial reads, failed activation and late job completion. Add a regression test for every fix.

## Data and residency

- [ ] **Partial** — Store grid origin, cell extent, layer, content version, bounds, neighbors, dependency hashes, estimated bytes and persistent object IDs in a world manifest. Use floor division for negative coordinates. Give cross-cell objects one owner and cheap references in adjacent cells.
- [ ] **Partial** — Track requested, reading, decoding, staged, collision-ready, visible, evicting and failed states. Tag work with cell and generation. Cancel superseded work without publishing partial entities. Retain the previous representation until the replacement is ready.
- [ ] **Partial** — Support player, fast vehicle, Studio camera, pinned edit region and Movie Maker shot sources. Combine priority, velocity look-ahead, time to arrival and minimum residency. Apply hysteresis at boundaries. Pin active physics contacts and current edits. Release pins deterministically.
- [ ] **Partial** — Separate file reads, decode, entity fix-up, collider creation, GPU upload and final activation. Limit each queue by elapsed time and bytes. Allocate collision before admitting a player to a newly visible route. Use coarse proxies or a controlled loading state after teleports.
- [ ] **Partial** — Stream terrain bricks, road strips, bridge spans, vegetation, water, lights and AutoLOD pages through shared ownership records. Maintain compact lane links across unloaded cells. Resolve cross-cell relations by persistent ID and restore saved gameplay and fracture deltas on activation.
- [ ] **Partial** — Preserve authored cell files separately from generated caches. Write dirty cells transactionally with a manifest revision. Support recovery from interrupted saves and stale or missing cooked content. Use camera-relative render coordinates and test distant physics precision.

## Studio and acceptance

- [ ] Build a world map with cell selection, load/unload, pinning, layer visibility, dirty status, dependency inspection, cost estimates and region cook. Show current sources, look-ahead, boundary ownership and failed jobs.
- [ ] Drive a loop across positive and negative grid coordinates, stop on a boundary and reverse direction repeatedly. Teleport to a remote cell, then return. Validate no duplicate entities, missing collision, stale callbacks or repeated spawning of saved items.
- [ ] Open a distant cinematic shot while the player remains active. Require both regions to remain resident within the chosen budget or show an actionable budget error. Repeat with a slow reader and corrupt cell.
- [ ] Profile queue age, peak CPU/GPU bytes, failed reads, loaded cells, eviction churn, main-thread publication and memory after ten loops. Compare against a settled cache and flag retained allocations that grow per traversal.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
