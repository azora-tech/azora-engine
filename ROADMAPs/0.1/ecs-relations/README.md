# 01 · Full ECS with Relations

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Beta** · [ECS](../../../packages/azora-ecs/src/ecs.az) · [Events](../../../packages/azora-ecs/src/events.az) · [Jobs](../../../packages/azora-jobs/src/) · [Earlier ECS design](../../../proposals/ECS.MD)

**Baseline.** `World` has generational entities, sparse component stores, parent slots and child counts. Queries, change filters, resources, events, access checks, command buffering and `SystemPlan` provide useful starting points. Parent removal currently searches entity slots for children. General typed relations, indexed reverse lookup and parallel scheduling need a single tested contract.

**Design goal.** Combine flexible relation pairs and graph queries with statically checked component access. Azora should express typed many-to-many edges, payload filters, ordered children and cross-cell links in one query model. Measure the cost of each capability independently.

**Related work** · [World Partition](../world-partition/README.md) · [Gameplay](../gameplay/README.md) · [Reactive UI Builder](../reactive-ui-builder/README.md)

**Studio starting point** — `azora-studio/native/src/scene.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Partial** · **Studio — Partial** · [Test record and scope](../AUDIT.md)

Engine `World.setParent` prevents ancestor cycles. It maintains parent slots and counts. Deleting a parent still scans the entity table. The indexed relation graph and typed edge joins remain open.

Studio `commands.az` uses parents for duplicate, delete and child reparenting. `panels.az` presents the hierarchy. No schema-driven relation or schedule inspector was located.

**Main gap** — Typed relations, inverse indices and parallel graph scheduling.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Replace, remove and despawn owned components with exactly one drop per value. [Ownership tests](../../../tests/owned-ecs/) passed alongside [headless ECS](../../../tests/headless-ecs/).
- [x] Execute filtered queries, projections and ordered phases. Both query fixtures passed in two execution modes. [Scheduled ECS](../../../tests/scheduled-ecs/) verified phase order and fixed-step consumption.
- [x] Reject self-parenting and a three-entity cycle, then detach a child before recycling its parent slot. The parent probe passed.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** entity identity, component storage, relation indices, query plans, observers and scheduling.
- [ ] **Partial** — **Studio owns** graph inspector, selection, relation picker and schedule visualization.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `entity_pool.az`, `sparse_store.az`, `relation_index.az`, `relation_policy.az`, `query_plan.az`, `scheduler.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover stale generations, cycles, duplicate edges, aliasing joins and deterministic worker merges. Add a regression test for every fix.

## Storage, identity and lifecycle

- [ ] **Partial** — Keep entity handles local to their world. Validate world ownership and generation on lookup, mutation, command playback and deserialization. Resolve persistent references through a world-local ID map. Never serialize a pointer or a reusable slot as identity.
- [ ] **Partial** — Register component and relation schemas with stable symbols, size, alignment, move, drop, clone policy, reflection and version. Keep compact numeric IDs in hot loops. Support zero-sized tags, unique resources, dense table columns for frequently iterated sets and sparse stores for high-churn or rare components.
- [ ] Group dense columns into aligned chunks. Cache archetype transitions and per-query matching layouts. Migrate a row once per structural batch, update swapped row locations and drop each removed value exactly once. Allow sparse membership changes without relocating unrelated dense columns. Separate transient frame storage from long-lived pools.
- [ ] **Partial** — Compile typed `@query` terms into a plan. Cover required, optional, excluded, any-of, singleton, resource, added, changed and removed data. Select the smallest useful candidate set. Cache layout matches independently of row revisions. Make unchanged hot iterations allocation-free after warm-up.
- [ ] **Partial** — Define last-seen ticks per reader, including skipped systems, wraparound and removal records. Separate buffered events with independent cursors from lifecycle observers. Dispatch observers after consistent commit, queue nested writes for the next barrier and diagnose feedback loops.

## Relation semantics

A logical edge has a source, relation type, target and optional typed payload. A schema defines outgoing and incoming cardinality, duplicate handling, order, cycle policy, ownership, target deletion and streaming behavior. Keep one authoritative edge record with maintained forward and reverse indices. Store exclusive links inline where profitable and high-cardinality adjacency in packed ranges. Avoid creating a distinct table layout for every unique target.

| Proposed relation | Cardinality and policy | Consumer and invariant |
|---|---|---|
| `ChildOf` | One parent, ordered inverse, acyclic, detach by default | Scene transforms and UI. Preserve `setParent`, `getParent` and `removeParent` as adapters. |
| `Owns` | Many children, one owning source per child, acyclic | Dispose owned rig controls or UI subtrees exactly once. Reject conflicting ownership. |
| `ConnectsTo` | Many-to-many, directed, cycles allowed | Lane turns carry priority, cost and permitted vehicle classes. A roundabout must remain traversable. |
| `Occupies` | Exclusive on driver and seat | Validate a seat change atomically. A contested request has one winner. |
| `DependsOn` | Many-to-many, acyclic within a build graph | Find affected terrain, roads, plant tiles and material variants through reverse traversal. |
| `BoundTo` | Persistent, optionally unresolved while streamed out | Movie tracks and gameplay references reconnect to the original persistent ID when its cell returns. |

- [ ] **Partial** — Provide insert, replace, detach, reorder, incoming/outgoing iteration, wildcard target matching, existence tests, payload updates, bounded ancestor/descendant traversal and joins sharing a target variable. Distinguish one result per matching edge from one result per source. Expose depth limits and visited sets on cyclic graphs.
- [ ] **Partial** — Validate a transaction against its final graph before applying either index. Handle self-links, duplicates, stale endpoints, cycles, prohibited deletion and multi-edge conflicts. Define detach, cascade, restrict and unresolved-reference behavior separately. Unloading a cell is distinct from deleting its contents.
- [ ] Support cloning a subtree by allocating all destinations, remapping internal links and applying an explicit external-reference policy. Roll back failed imports. Rebuild inverse indices on load. Save edge order and payloads once.
- [ ] Verify a query that finds wet road lanes that connect to any open lane in a loaded cell, filters the turn payload by vehicle class, and returns source lane, target lane and cost. The plan should touch indexed neighbors and explain its chosen starting set.

## Scheduler and Studio

- [ ] **Partial** — Infer read/write sets for component columns, resources, relation topology, edge payloads, indirect target access and event streams. Reject aliasing mutable joins when two sources can write one target. Offer a deterministic reduction or a serialized pass. Treat opaque mutable world access as exclusive.
- [ ] **Partial** — Build a dependency graph from phases, sets, explicit ordering and hazards. Report cycles with source locations. Run independent systems and disjoint chunks on workers. Keep main-thread platform and render submissions pinned. Merge deferred commands by phase, system order, chunk order and local sequence, independent of worker completion.
- [ ] **Partial** — Define where structural changes become visible. Invalidate borrowed rows at barriers. Provide a serial reference executor and single-worker browser path. Expose schedule dependencies, blocked parallelism, query matches, archetype churn, relation fan-out, allocations and timings in Studio.
- [ ] **Partial** — Add a relation inspector with incoming and outgoing links, target picker, payload editor, ordered reparenting, unresolved targets and cycle diagnostics. Support multi-selection, undo and scene diff. Migrate legacy hierarchies through the same validated commands.

## Beta proof and comparative benchmarks

- [ ] **Partial** — Extend [headless](../../../tests/headless-ecs/), [ownership](../../../tests/owned-ecs/) and [schedule](../../../tests/scheduled-ecs/) tests. Compare randomized operations with a simple reference graph. Include one million mutations, slot reuse, deep trees, wide hubs, cycles, drops, invalid joins and unload/reload. Assert both indices and lifecycle counts after each batch.
- [ ] Replay identical input with 1, 2 and 8 workers where available. Hash canonical component data, ordered edges and emitted commands after each tick. Require equal results for deterministic systems, including cancellation and conflicting seat claims. Document floating-point reductions separately.
- [ ] Pin two current independent ECS implementations for comparative runs, one optimized for relation pairs and one for typed relationships. Record versions and build hashes in benchmark artifacts. Repeat with the latest stable versions at RC and retain the original baselines.
- [ ] Test 10k, 100k and 1M entities. Measure spawn/despawn, add/remove, dense position updates, 1% changed rows, sparse multi-component joins, reparenting, reverse lookups, depth traversal, many-to-many edits and mixed scheduled frames. Vary target density and skew. Separate cold plan construction, steady-state iteration and deferred flush.
- [ ] Use identical input traces, equivalent observable work, release optimizations, hardware, thread counts and checksums. Report median and p95 ns/entity or ns/edge, throughput, peak bytes per entity and edge, allocations and scaling. Disclose adapters and unsupported comparisons. Include the current Azora implementation as a regression baseline.
- [ ] **Performance objective** — beat both comparison baselines on the predeclared mixed relation workload and avoid a regression above 5% on Azora's existing dense iteration workload. Publish per-case results including losses, variance and reproduction commands. A comparative claim requires repeatable measurements. The Beta gate requires the evidence, correctness suite and a documented disposition for missed budgets.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
