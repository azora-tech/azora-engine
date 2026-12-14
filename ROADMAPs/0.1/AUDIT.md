# Azora 0.1 implementation audit

[Roadmap](../VERSION_0_1_ROADMAP.md) · [Engineering requirements](engineering/README.md) · [Platforms](platforms/README.md) · [Widget inventory](reactive-ui-builder/widgets.md)

**14 December 2026** · Engine baseline `b26a473` · Native Studio `43a64ee` · Language checkout `c32211119` · macOS arm64, Apple M1 Max

The audit covers the 21 release workflows in the current Engine packages, native Studio sources, starter projects and tests. The older editor prototype, proposals and archived plans do not establish native product support. No workflow has evidence for every May acceptance criterion.

The TileMap and Animation Core results include working-tree fixes applied after the baseline audit. Other systems retain their original evidence.

## Reading the results

- **Partial** means a part of the requested workflow is implemented. **Foundation** means related lower-level functionality exists, while the named product workflow is still absent. **Missing** means no dedicated implementation was found in the inspected sources. A missing Studio tool can coexist with a working Engine runtime.
- A checked box records the precise behavior described on that line. A box marked **Partial** stays open until the rest of that line works. A plain empty box represents outstanding implementation, or an unverified check in an acceptance or release section. Tests and source observations are distinguished in each README.
- The checked capabilities isolate demonstrable parts of larger requirements. They are not independent units of effort. Counting checkboxes would overstate progress. Beta and Experimental describe requested release targets.
- Studio evidence refers to files under `azora-studio/native/src/` unless noted otherwise. Engine owns reusable behavior. Editor-only UI, helper code or template logic cannot qualify an Engine API.

## System inventory

Counts refer only to the 21 feature READMEs. They include verified sub-capabilities, implementation tasks and release checks. The separate widget, platform and engineering lists are excluded.

| System and detailed checklist | Engine | Native Studio | Checked | Partial | Open | Primary remaining work |
|---|---|---|---:|---:|---:|---|
| [01 · Full ECS with Relations](ecs-relations/README.md) | Partial | Partial | 3 | 17 | 10 | Typed relations, inverse indices and parallel graph scheduling |
| [02 · Non-Heightfield Terrain](terrain/README.md) | Partial | Partial | 2 | 11 | 11 | Sparse volumes, editable layer stack and collision parity |
| [03 · Road System](roads/README.md) | Partial | Partial | 3 | 18 | 15 | Lane graph, tunnel excavation and reversible local updates |
| [04 · Vehicle System](vehicles/README.md) | Partial | Partial | 4 | 18 | 10 | Editable physical assemblies, curves and instrumentation |
| [05 · Life Forge](life-forge/README.md) | Partial | Partial | 3 | 17 | 9 | Arbitrary body plans, weight authoring and retargeting |
| [06 · Foliage and Vegetation Builder](vegetation/README.md) | Partial | Partial | 2 | 10 | 10 | Species graph, exact coverage and local wind response |
| [07 · Water Dynamics](water/README.md) | Partial | Foundation | 1 | 9 | 10 | River and lake simulation, generic buoyancy and authoring |
| [08 · Destructions](destructions/README.md) | Partial | Missing | 1 | 7 | 11 | Bonded fracture collections, support solving and editor tools |
| [09 · Strata Materials](strata-materials/README.md) | Foundation | Foundation | 1 | 15 | 6 | Public layered shader API, migration and profile parity |
| [10 · Movie Maker](movie-maker/README.md) | Foundation | Foundation | 2 | 9 | 9 | Master sequence editor, player and offline film export |
| [11 · Gameplay](gameplay/README.md) | Partial | Partial | 2 | 13 | 6 | Reusable session rules, action mapping and checkpoint restore |
| [12 · Sky Atmosphere and Weather](sky-weather/README.md) | Partial | Partial | 2 | 13 | 5 | Regional blending and shelter-aware wetness and snow |
| [13 · Procedural Generation](procedural-generation/README.md) | Partial | Foundation | 1 | 9 | 10 | Typed project generator graphs and editable output provenance |
| [14 · AI Driven Agent Workflow](ai-agent-workflow/README.md) | Partial | Partial | 2 | 16 | 6 | Three-provider interface and reviewable file changes |
| [15 · World Partition](world-partition/README.md) | Partial | Partial | 2 | 12 | 6 | Multi-source async residency, budgets and world map |
| [16 · Particle Effects](particles/README.md) | Partial | Foundation | 2 | 12 | 6 | Effect assets, workflow editor and bounded cross-profile behavior |
| [17 · Photon Field](photon-field/README.md) | Partial | Partial | 2 | 11 | 9 | Scalable local lighting, full GI and dual tracing paths |
| [18 · AutoLOD](autolod/README.md) | Foundation | Missing | 0 | 0 | 20 | General mesh cooker, cluster streaming and both PC paths |
| [19 · Reactive UI Builder](reactive-ui-builder/README.md) | Partial | Missing | 2 | 12 | 10 | Visual document builder, complete widget library and binding editor |
| [20 · Procedural Audio](procedural-audio/README.md) | Foundation | Missing | 2 | 8 | 16 | DSP graph compiler, sample transport and sound graph editor |
| [21 · 2D Game Development](2d/README.md) | Partial | Partial | 5 | 26 | 18 | Dedicated editors, animation graphs and 2D lighting |
| **All 21 systems** | | | 44 | 263 | 213 | |

## Findings that change implementation priorities

1. **Road coverage hides a valid island.** The Dolomites roundabout geometry leaves its center open. At the rim height and zero margin, [foliagePaved](../../packages/azora-foliage/src/gpu.az#L268) rejected the center. The sampled asphalt and a point 5 m below it behaved as intended. This is a geometric predicate test. It does not certify every painted or rendered instance.
2. **Water data and simulation differ.** River and lake types exist. Both [public queries](../../packages/azora-water/src/query.az) iterate ocean storage. A bare lake and river gave no hit, then adding an ocean produced that ocean's ID. Hull buoyancy currently samples height. No current was returned by the inspected surface query.
3. **Editor separation remains incomplete.** Shared stroke interpolation lives in Studio `landscape.az`. Starter movement and pickup rules run from `starter.course`. Engine still exposes [editor scheduling](../../packages/azora-game/src/game.az#L177) and a [Studio-specific shader invocation](../../tools/shader-cook.sh#L7). See the [migration checks](engineering/README.md#existing-seams-to-inspect-first).

## Test record

| Execution | Result | Coverage and limits |
|---|---|---|
| [Dual-mode suite](../../tests/run.sh) | 8 passed, 0 failed | Four constructor, keyed UI and query cases in interpreted and native modes. |
| [Native qualification](../../tests/qualify-native.sh) | Headless and foundation passed | Headless ECS, ownership, scheduling, constructor UI, scene IO, dock layout, material graph and photon checks. |
| [Project harness](../../tools/harness.sh) | 13 projects passed | The exact list is below. Project-only shader scope was used for these tests. |
| [Vulkan qualification](../../tests/qualify-vulkan.sh) | Passed with GPU access | Five harness projects, scene game at 120 Hz physics and a nonblank 640 × 384 third-person frame. Initial sandbox device creation failed. The successful run used Vulkan 1.4 through the macOS compatibility driver. |
| Native Studio `tests/qualify.sh` | Passed | Rebuilt service and host tests from a temporary copy with sanitizer flags. Checked persistence, processes, ownership, edits, undo/redo, save/reopen, inspect/build/play and diagnostics. |
| Native Studio `tests/motion.sh` and `tests/racing.sh` | Passed | Starter motion checks at 60/120/240 Hz and three laps of the racing fixture. |
| Native Studio `tests/forge.sh` | Passed | 324 frames with the existing desktop binary, an isolated starter and a local assistant fixture. Saved scene assertions covered rig edits, grouped changes, a vehicle and a primitive. This was not a clean desktop rebuild or a live provider test. |
| [Targeted native probes](PROBES.md) | Eight executed | Parent cycles and reuse, enclosed terrain, road filtering, water query selection, six hex layouts, sprite sampling, nine grid layouts and clip events. Road filtering still revealed an extra rejection. |
| [TileMap and Animation Core](../../tests/qualify-tilemap-animation.sh) | 79 native unit tests passed, 0 failed | 55 TileMap, 18 Animation Core and 6 Physics 2D. All 18 source files passed type checking. The [native project](../../tests/tilemap-animation/src/main.az) also passed ECS lifecycle and clip-to-sprite checks. No viewport or GPU image comparison was performed. |

The initial grid build failed on inferred numeric types. [Coordinate calculations](../../packages/azora-tilemap/src/coords.az) now use double precision and the nine-layout probe passes. The initial clip build failed on array allocation and ownership transfers. [Playback](../../packages/azora-animation-core/src/core.az) now transfers owned storage and borrows it for queries. The clip probe delivered the marker, wrapped and sampled the expected sprite.

### Reproduction

Use the sibling native release compiler and matching standard library. Run the following from the Engine root. The Vulkan check requires a configured driver and graphics access. Studio's GUI fixture requires an existing native desktop build.

```sh
export AZORA_COMPILER_BIN="$PWD/../azora-lang/build/release/azora"
export AZORA_NATIVE_COMPILER="$AZORA_COMPILER_BIN"
export AZORA_STDLIB="$PWD/../azora-lang/std"
bash tests/run.sh
bash tests/qualify-tilemap-animation.sh
AZORA_SHADER_SCOPE=project bash tests/qualify-native.sh headless
AZORA_SHADER_SCOPE=project bash tests/qualify-native.sh foundation
for project in audio-dsp foliage weather-parts world-driving world-partition forge \
  vehicle-impacts vehicle-stability sport-vehicles vehicle-switch-sound \
  scene-environment local-lights embedded-keys
do
  AZORA_SHADER_SCOPE=project bash tools/harness.sh "tests/$project"
done
bash tests/qualify-vulkan.sh
cd ../azora-studio
bash native/tests/qualify.sh
bash native/tests/motion.sh
bash native/tests/racing.sh
bash native/tests/forge.sh
```

| Local artifact | SHA-256 |
|---|---|
| Native release compiler | `422156c7a22febca7d13a71bf2d3e6465c59a6a233a72cbb43b17f6104fcb2df` |
| Studio desktop binary | `7d93235a90f8787d6def8d10cb0c71b8b61bba913d81409f0be5dec440f260d0` |

**Outside this run.** Native Windows and Linux execution, physical mobile devices, browser delivery, native D3D12, live AI providers, sustained performance, real audio device stress and full release migration were not qualified. The results describe this source snapshot and local test environment only.
