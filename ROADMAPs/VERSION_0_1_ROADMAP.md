# Azora Engine + Studio 0.1 roadmap

**Release window — May 2027** · Planning baseline 14 December 2026 · **3 Beta systems · 18 Experimental systems · 6 deployment platforms**

A creator should be able to sculpt a mountain, route a road through it, paint a forest over the entire valley, drive through the result, and turn the drive into a short film. The same project should produce a playable build with a reactive HUD on desktop, mobile and the web. Editing the mountain a second time is the critical test. The road, collision, plants, water, shadows and saved project must still agree.

This is the release plan for Engine and native Studio. **Baseline** describes source inspected at Engine `b26a473` and Studio `43a64ee`. **Targets** describe work to deliver and verify. Package links identify starting points. New type names, file formats, budgets and milestones are design targets until validated. Each system name opens its implementation checklist. The presence of code or a historical test result does not qualify a release build.

## Current implementation

The [14 December 2026 audit](0.1/AUDIT.md) records separate Engine and native Studio status for all 21 systems, the primary gaps and the tests run. **Beta and Experimental are May targets.** No system has evidence for every release criterion yet.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification. A checked capability inside a larger task does not close that task.

## Engineering rules

**Engine owns reusable behavior. Studio owns editing.** No Studio-specific logic belongs in Engine. No general-purpose Engine implementation belongs in Studio. The dependency points from Studio to public Engine interfaces. The same rules apply to all 21 systems, shared tools and every platform.

Before implementing a checklist, read the [engineering requirements](0.1/engineering/README.md). Split source by responsibility, document public APIs and invariants in code, use the appropriate Azora language features and cover normal, boundary, failure and recovery paths with unit tests. Each feature README assigns ownership, proposes file boundaries and lists specific tests.

## Release map

| ID | System | Target | What a creator must be able to do in May |
|---|---|---|---|
| 01 | [Full ECS with Relations](0.1/ecs-relations/README.md) | Beta | Author, query, inspect and stream typed entity graphs with predictable parallel execution. |
| 02 | [Non-Heightfield Terrain](0.1/terrain/README.md) | Experimental | Sculpt caves, stacked surfaces, arches and portals with editable layers and matching physics. |
| 03 | [Road System](0.1/roads/README.md) | Experimental | Design connected roads, junctions, bridges and tunnels that adapt to landscape edits and exclude vegetation. |
| 04 | [Vehicle System](0.1/vehicles/README.md) | Experimental | Assemble, tune and instrument land, water and air vehicles. |
| 05 | [Life Forge](0.1/life-forge/README.md) | Experimental | Build, rig and animate life forms with arbitrary body plans. |
| 06 | [Foliage and Vegetation Builder](0.1/vegetation/README.md) | Experimental | Create species, paint populations and preview global and local wind. |
| 07 | [Water Dynamics](0.1/water/README.md) | Experimental | Connect rivers, lakes and oceans with usable currents, shores and buoyancy. |
| 08 | [Destructions](0.1/destructions/README.md) | Experimental | Fracture objects into physical clusters and control when their supports fail. |
| 09 | [Strata Materials](0.1/strata-materials/README.md) | Beta | Write layered materials in `.az`, inspect parameters, preview and cook for each target. |
| 10 | [Movie Maker](0.1/movie-maker/README.md) | Experimental | Edit a multi-shot film, render it offline and play a sequence inside a game. |
| 11 | [Gameplay](0.1/gameplay/README.md) | Experimental | Build a playable loop with input, possession, interaction, objectives and checkpoints. |
| 12 | [Sky Atmosphere and Weather](0.1/sky-weather/README.md) | Experimental | Animate a coherent sky, wind, precipitation and surface response. |
| 13 | [Procedural Generation](0.1/procedural-generation/README.md) | Experimental | Write reusable `.az` generators, inspect intermediate data and selectively regenerate cells. |
| 14 | [AI Driven Agent Workflow](0.1/ai-agent-workflow/README.md) | Beta | Use ChatGPT, Gemini and Claude to propose, validate and apply reviewable Studio changes. |
| 15 | [World Partition](0.1/world-partition/README.md) | Experimental | Edit, cook and stream large worlds around multiple sources under memory limits. |
| 16 | [Particle Effects](0.1/particles/README.md) | Experimental | Author, profile and run effects on CPU and GPU. |
| 17 | [Photon Field](0.1/photon-field/README.md) | Experimental | Use dynamic GI, virtual shadow maps, many lights and reflections with hardware tracing on or off. |
| 18 | [AutoLOD](0.1/autolod/README.md) | Experimental | Render dense meshes through a shared hierarchy on PCs with and without mesh shaders. |
| 19 | [Reactive UI Builder](0.1/reactive-ui-builder/README.md) | Experimental | Design responsive interfaces, bind ECS state and ship the same UI across input modes. |
| 20 | [Procedural Audio](0.1/procedural-audio/README.md) | Experimental | Design procedural audio graphs, drive sound from gameplay and render sample-accurate film mixes. |
| 21 | [2D Game Development](0.1/2d/README.md) | Experimental | Build top-down, side-scrolling, isometric and hex games with ECS animation, TileSet and TileMap editors, parallax and 2D lighting. |

**Delivery plan** · [Platform matrix](0.1/platforms/README.md) · [Shared contracts](#shared-contracts) · [Milestones](#milestones) · [Release qualification](#release-qualification) · [Prior plans](#prior-plans)

### What the labels mean

- **Beta** requires a documented public interface, versioned data, migration tests, examples, actionable diagnostics, recovery from failed operations, performance evidence and an end-to-end Studio workflow. Breaking changes after the April freeze need a migration, a regression test and release notes.
- **Experimental** requires a complete, repeatable authoring and runtime workflow in the declared capability profile. Ship a sample, a diagnostic view, a resource limit, a documented fallback or explicit unsupported state, and a regression test. Expose the label in Studio and the manual. Schema evolution remains possible.
- **Release blocking** applies to all listed workflows at their stated level. Data loss, silent corruption, stale graph references, crashes on supported paths and an unusable fallback block qualification. An incomplete workflow stays open in the release report. Any scope change needs an explicit decision before publication.

## Shared contracts

- **One simulation.** Feature packages own small components and `@System` functions. `azora-game` supplies world, time, views and services. Expose a host-neutral evaluation API over [the game schedule](../packages/azora-game/src/game.az). Studio selects the preview policy and calls this API. Edit, paused preview, Play, offline capture and packaged runtime have explicit clocks and write permissions. A paused editor cannot advance gameplay through a render callback.
- **Time and coordinates.** Use metres, seconds, +Y up, camera and vehicle forward along local −Z. Store road station in metres and grade as rise over run. Display percent grade in Studio. Sample simulation at fixed ticks, interpolate presentation and sample film at rational frame times. Record a seed and tick for reproducible effects.
- **Authoring and derived data.** Persist stable asset, entity and sub-element IDs, schema versions and source inputs. Treat generated triangles, acceleration structures, GPU objects and scratch entities as rebuildable. Include source hashes, dependency hashes, generator version, target and precision profile in cook keys. Reject incompatible cache entries.
- **Edits.** Capture one reversible operation per gesture. Track old and new bounds, affected IDs, input revisions and dependency radius. Workers read immutable snapshots. Validate all outputs before publishing a coherent revision at a synchronization point. Discard superseded work, cancel on project close and retire old GPU resources after their last fence.
- **Failure handling.** Retain the last valid result with a visible stale marker. Report the offending asset, entity, source range or control point and a recovery action. Block export of stale required outputs. Reopening or undoing an edit must recover from source without relying on a warm cache.
- **Studio workflow.** Every feature needs a creation command, selection and inspector support, contextual viewport tools or a dedicated editor, undo/redo, save/reopen, validation and a sample that runs outside Studio. Provide keyboard entry for precise values and expose units, defaults and valid ranges.

## Milestones

These are proposed integration checkpoints. The dates assume parallel work on Engine, native Studio, platform ports, tools and qualification. They do not establish staffing or completion estimates.

| Window | Work to integrate | Exit demonstration |
|---|---|---|
| December 2026 | Establish reference builds, architecture checks, hardware inventory and test baselines. Specify asset IDs, relation semantics, time domains, shader bindings and platform capabilities. | Open and save a current project, run existing harnesses, classify failures and capture a reproducible baseline. |
| January 2027 | Prioritize ECS relations, graph persistence, shared preview APIs, asset migrations and changeset publication. Start iOS, Windows graphics, desktop Studio host and web export work immediately. | A headless app and Studio load the same graph. A minimal 2D/3D scene, text, input and sound run through each target's first working path. |
| February | Integrate terrain, road grading, structures, vegetation masks, water, weather, procedural generation, partition and vehicle contact. Validate basic Strata, animation graphs, TileSet and TileMap editing, UI widgets and DSP nodes. | Drive the edited mountain route and play a tiled level. Compare local edits with clean rebuilds, including collision, foliage and audio. |
| March | Connect Life Forge, Gameplay, fracture, particles, Movie Maker, dynamic lighting, AutoLOD and the three AI adapters. Complete all feature authoring paths and portable reductions. | Run the three acceptance projects below. Verify a standalone build, an offline film and the complete 2D fixture set. Collect first comparative profiles. |
| April | Freeze Beta interfaces and writable schemas. Run migration, failure, stress, packaging, backend parity and installed Studio tests. Close gaps before cutting an RC. | Every release-map row links to passing evidence or a named blocker. Rehearse installation on clean hosts, updating and recovery. |
| May | Rebuild candidates from pinned inputs, rerun the device matrix, publish examples, API documentation, supported profiles, known limitations and migration instructions. | Sign off the same candidate artifacts that passed qualification. Record build IDs, checksums and test reports. |

### Critical dependencies

1. **World editing** depends on ECS identity and versioned terrain queries. Publish the surface, contact and exclusion formats before widening road tools. Water and road layers consume an explicit upstream snapshot. Vegetation and procedural decoration consume final coverage.
2. **Rendering** depends on capability negotiation and Strata reflection. Prove a conventional indexed path on each backend before enabling virtual geometry or tracing. Keep mesh shader and ray tracing tests independent.
3. **Interactive media** depends on a shared time model. Keep simulation ticks, animation markers, audio samples and film frames convertible without cumulative rounding. Route 2D and 3D actions through the same event, input and UI services.
4. **Studio** depends on public Engine operations, versioned data and the native toolchain. Implement reusable operations headlessly first. Let tools and assistant proposals reuse Studio's command history. New provider or editor dependencies must stay out of exported games.
5. **Schedule risk** is highest for new platform hosts, the D3D12 runtime, parallel ECS migration and advanced rendering. Review device access and staffing in December. Escalate a missed first-frame or data-compatibility checkpoint immediately and publish the affected scope before the next milestone.

## Release qualification

### Integrated projects

- [ ] **Partial** — **Mountain route.** Extend [Dolomites Drive](../templates/dolomites-drive/) with a river, bridge, tunnel, signalized junction, dense painted vegetation and a streamed village. Drive from clear daylight into rain at night. Edit the slope while the road is selected. Verify updated contacts, grass exclusion, shadows, reflections, wind and engine sound after undo and reload.
- [ ] **Short film and playable sequence.** Author a Life Forge creature, a vehicle arrival, a fractured arch, particles and a procedural soundtrack. Render a three-shot film and reuse a shot during gameplay. Verify frame count, audio alignment, interruption, checkpoint restore and project migration.
- [ ] **Partial** — **2D collection.** Build the four [2D fixtures](0.1/2d/README.md#acceptance) with an interactive menu, settings, HUD, accessible inputs, sound graphs and reusable animation assets. Run the same content on the six deployment targets using their declared profiles.
- [ ] **Cross-project checks.** Exercise the [widget catalog](0.1/reactive-ui-builder/widgets.md), repair a deliberate shader diagnostic using each approved provider workflow and repeat the normal edit/build cycle offline. Include a clean Engine-only build with Studio absent.

### Measurement plan

| Scenario | Proposed target to validate | Evidence |
|---|---|---|
| Desktop route at 1920 × 1080 | p95 frame time ≤ 16.67 ms on the selected reference desktop | CPU and GPU timelines, p99, worst hitch, resident memory and quality settings |
| Portable route at a recorded 1280 × 720 render size | p95 ≤ 33.33 ms under the portable profile | Device model, thermal state, browser version where relevant and effective settings |
| Local road edit | p95 preview < 50 ms, local commit < 250 ms, main-thread publication < 2 ms | [Road fixture](0.1/roads/README.md#road-acceptance-suite), touched cells, superseded jobs and clean-rebuild comparison |
| Streamed traversal | No missed required collision or unbounded growth over ten repeated loops | Live resources, memory after settling, queue age, page faults and unload counts |
| Audio and capture | Zero missed test triggers or underruns in the declared [audio stress run](0.1/procedural-audio/README.md#studio-and-acceptance) | Callback histogram, WAV, sample markers and film frame manifest |

Pin machines and fixtures before using these targets for sign-off. Run a cold start separately, warm the scene for 30 seconds, then record at least five identical 120-second traces per real-time scenario. Keep thermal conditions, power mode, input, camera, seed and build flags in the report. Record individual runs and outliers. Longer tests in feature checklists take precedence.

### Evidence and sign-off

- [ ] **Partial** — Preserve the source revision, compiler, standard library, target, device and seed for each run. Archive machine-readable results and link failing assertions to the smallest reproducer.
- [ ] **Partial** — Run [headless tests](../tests/run.sh), [native qualification](../tests/qualify-native.sh), [Vulkan qualification](../tests/qualify-vulkan.sh) and the [project harness](../tools/harness.sh) where applicable. Add missing per-target and per-feature suites. Run native Studio tests in its repository.
- [ ] **Partial** — Verify asset migration from the current templates, malformed-input diagnostics, interrupted saves, clean cache rebuilds, repeated Play/Stop, resource shutdown and cross-profile fallback. Inspect shipped dependencies and test from paths outside both repositories.
- [ ] **Partial** — Mark a task complete only after implementation and verification. Attach evidence in the owning README or linked test report. Distinguish passed, failed, blocked, untested and unsupported results. A checkbox represents the entire stated behavior, including the edge cases.

## Prior plans

Keep the [native migration plan](NATIVE_MIGRATION_2026_10_04.md), [driving world plan](DRIVING_WORLD_PLAN_2026_11_22.md) and [water, roads and vegetation plan](WATER_ROADS_VEGETATION_PLAN_2026_11_24.md) as dated engineering records. This roadmap defines May scope and the current ownership rules. Reproduce earlier failures on the selected toolchain before carrying them forward as open bugs.
