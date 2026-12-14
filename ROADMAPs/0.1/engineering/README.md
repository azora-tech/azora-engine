# Engineering requirements for 0.1

[Engine + Studio roadmap](../../VERSION_0_1_ROADMAP.md) · Applies to every feature, tool, sample and platform

## Implementation audit · 14 December 2026

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification. [Test record](../AUDIT.md)

Engine-only project tests and Studio integration tests both ran. Source review still found preview dispatch in Engine, a Studio-specific shader command and reusable landscape stroke interpolation in Studio. No complete dependency or test-coverage gate was established.

- [x] Run the existing dual-mode ECS and UI checks and the native ownership, scheduler and persistence tests.
- [x] Run native Studio service qualification in an isolated build with address and undefined-behavior checks.

## Dependency direction

**Studio calls Engine. Engine never calls Studio.** Keep Studio-specific logic out of Engine and all reusable engine behavior out of Studio. The editor is a client of the same public libraries available to games, tests and build tools.

| Owner | Belongs here | Boundary test |
|---|---|---|
| Engine runtime | ECS data and systems, deterministic operations, queries, simulation, rendering, sound, UI widgets and asset readers | A standalone game runs without the Studio checkout, services, preferences or editor state. |
| Engine tools | Reusable validators, converters, compilers, asset writers and offline cookers | A headless invocation produces the same data as a request from Studio. Exclude unused tools from runtime packages. |
| Studio | Panels, inspectors, menus, viewport interactions, selection, gestures, drag handles, editor commands, undo history, provider integrations, preview policy and project sessions | Removing a panel removes only a way to invoke a public operation. |
| Project | Specific game rules, authored assets, scripts, action bindings and examples | Engine and Studio work with a second project without first-project names, paths or conditions. |

### Applying the boundary

- [ ] **Partial** — Define a typed, host-independent operation in Engine with inputs, validation, structured errors, output, revision and affected region. Accept time, world and services explicitly. A command may return a reusable delta. Studio decides how to present, group and undo edits.
- [ ] **Partial** — Keep editor focus, selection, brush cursors, panels, dialogs, menu labels, provider state and launch preferences in Studio. Keep domain types, units, validation rules and serialization in Engine. Map neutral metadata into controls on the Studio side.
- [ ] **Partial** — Store layout, graph node canvas positions and view preferences in separate authoring data where they have no runtime meaning. A cooked game loads the evaluated asset and required runtime metadata only.
- [ ] **Partial** — Put reusable algorithms discovered during Studio work into their owning Engine package immediately. Implement a headless test there. Bind Studio to the tested operation. Never maintain a second evaluator, generator, widget kit, physics solver or file-format implementation.
- [ ] **Partial** — Keep shared libraries free of imports, callbacks, compile flags, paths and environment assumptions that require Studio. Host-neutral services may be injected through public contracts. Keep UI renderers and reusable gizmo math generic.
- [ ] **Partial** — Build Engine and its command-line tools without a Studio checkout. Reject reverse package dependencies in CI. Inspect source imports, link inputs and package contents. Compare results of a headless operation and its Studio gesture on the same asset. Review new Studio algorithms for duplication.

### Existing seams to inspect first

These migration tasks track existing coupling and the checks required to remove it.

- [ ] **Partial** — Review [game scheduling](../../../packages/azora-game/src/game.az), including `dispatchEditor`, `EditorCamera` and editor flags. Move host policy to Studio. Retain neutral view inputs, preview capabilities and phase execution in Engine. Preserve scene and script compatibility through adapters during migration.
- [ ] Replace the Studio-specific invocation in [shader cooking](../../../tools/shader-cook.sh) with a generic project, output, scope and target contract. Move selection of preview targets, output paths and user messages to Studio.
- [ ] **Partial** — Review `azora-studio/native/src/landscape.az`. Keep pointer interaction and tool state there. Consolidate reusable targeting, stamp sampling, chunk invalidation and mesh generation in [Landscape](../../../packages/azora-landscape/src/). Verify parity with scripted terrain edits.
- [ ] **Partial** — Audit component annotations, inspector descriptors, serialized field names and UI dependencies. Preserve neutral schema and migration data. Move editor-only icon, menu and panel choices to Studio registrations.
- [ ] Exercise the same separation for sound graphs, animation graphs, TileSets, TileMaps and reactive widgets. Headless construction, validation and evaluation must work without creating a Studio document.

## Small source files and documented code

- [ ] **Partial** — Give each file one clear responsibility. Use short domain names within a package, such as `lane_graph.az`, `junction_patch.az` and `grade_solver.az`. Separate data, algorithms, persistence, system adapters, platform bindings and tests. Keep public entry modules small.
- [ ] **Partial** — Prefer roughly 100–300 lines for handwritten cohesive files. Review files approaching 500 lines for independent responsibilities. These are review prompts. Split on ownership and testability, avoid arbitrary fragments and isolate generated tables or bindings from handwritten code.
- [ ] **Partial** — When touching large modules, first add characterization tests. Extract a behavior with its tests, preserve public imports and measure any change to hot paths. Start with [ECS](../../../packages/azora-ecs/src/ecs.az), [roads](../../../packages/azora-roads/src/roads.az) and [particles](../../../packages/azora-particle-effects/src/particles.az). Avoid expanding catch-all utility files.
- [ ] **Partial** — Add `/** … */` documentation to public modules, types, cases, fields, functions, components and systems. Describe purpose, units, defaults, valid ranges, ownership, side effects, errors, phase, thread restrictions and cost where relevant. Include a small compiled example for each public workflow.
- [ ] **Partial** — Explain non-obvious invariants beside the implementation. Document coordinate conversions, ordering requirements, cache invalidation, numeric tolerances and lifetime assumptions. Keep sample code, API docs, schemas and migration notes in the same change.

## Use Azora deliberately

| Need | Preferred language and runtime tools |
|---|---|
| Precise data model | Typed packs, enums and variants, explicit optional values, exhaustive `when` branches and named parameters with documented defaults |
| Shared behavior | `spec` and `impl` contracts for replaceable providers, generics for reusable typed algorithms, extension functions and constrained APIs where they simplify use |
| Ownership | Immutable bindings, read and mutable borrows, explicit transfer and cleanup, scoped resource lifetimes and documented FFI boundaries |
| Data-driven simulation | `@Component`, `@System`, typed `@query` terms, relations, events, resources and inferred access sets |
| Tooling and code generation | Annotations, reflection and compile-time evaluation for schemas, bindings and validation when supported by the pinned compiler |
| Presentation | Reactive state and dependency tracking for UI, typed GPU modules for shader logic and feature-gated accelerated execution |
| Correctness and efficiency | Contracts for internal invariants, recoverable errors for external data, measured data layout, bounded jobs and capability-based fallbacks |

- [ ] **Partial** — Select language features for the problem at hand. Verify availability on each required compiler target. Document any missing compiler capability, minimal reproducer and temporary compatible implementation. Remove duplicate manual glue when a tested native facility covers it.
- [ ] **Partial** — Keep dynamic dispatch, reflection and allocations out of measured inner loops where specialization or cached plans help. Profile before specializing. Validate ownership and drop behavior when moving data between jobs, world storage and device queues.

## Verification policy

Aim for a unit test for every independently observable behavior and every known edge case. Keep a test inventory for each public operation and state transition. Record any path that cannot be exercised directly, the reason and the equivalent integration check.

| Test group | Cases to cover whenever applicable |
|---|---|
| Values | Typical values, empty, zero, one, minimum, maximum, just inside/outside, negative, overflow, NaN, infinity, degenerate geometry and precision loss |
| Structure | Missing or duplicate IDs, cycles, wrong type, stale handle, incompatible schema, empty and huge collections, malformed or truncated input |
| State | Every legal transition and forbidden transition, repeat calls, re-entry, cancellation, undo/redo, pause, seek, restart, shutdown and retry |
| Ownership | Copy, move, drop, partial construction, resource exhaustion, early returns, queue overflow, late completion and double release |
| Concurrency | Serial reference, different worker counts and orderings, simultaneous conflicting writes, stale generation and lost device or service |
| Portability | Backend parity, feature disabled, reduced quality, offline operation, unsupported capabilities and platform lifecycle changes |
| Persistence | Save/reopen, round-trip, previous schema, interrupted writes, missing dependencies, failed migration, rollback and clean rebuild |

- [ ] **Partial** — Keep pure tests fast and deterministic. Use table-driven fixtures, seeded randomized inputs, property checks, reference models, round trips and failure injection. Save failing seeds and reduce them to permanent regression cases. Cover each bug with a failing test before the fix.
- [ ] **Partial** — Test private algorithms through their smallest stable contract. Exercise each error branch and verify unchanged state after a rejected operation. Record expected errors, events, ordering and cleanup counts. Avoid success-only snapshots.
- [ ] **Partial** — Run applicable [headless cases](../../../tests/run.sh) under interpreted and native execution, [native projects](../../../tests/qualify-native.sh) and the [harness](../../../tools/harness.sh). Keep Studio interaction tests in Studio. Use integration tests for rendering, real devices, audio timing and end-to-end editing.
- [ ] Report covered behaviors, branch gaps, flaky cases, sanitizer results and performance regressions per package. Require explicit evidence for safety-critical invariants such as stale IDs, atomic save, rollback and resource lifetime. A coverage percentage alone cannot qualify a feature.
