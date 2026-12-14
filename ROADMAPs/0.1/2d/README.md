# 21 · 2D Game Development

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Experimental** · [Tilemap](../../../packages/azora-tilemap/src/) · [Animation 2D](../../../packages/azora-animation-2d/src/d2.az) · [Animation core](../../../packages/azora-animation-core/src/core.az) · [Physics 2D](../../../packages/azora-physics-2d/src/) · [Tilemap design](../../../proposals/TILEMAP.MD)

**Baseline.** Existing sources cover sprite sheets, flipbooks, animation events, 2D contact queries, layered maps, parallax, isometric and hex coordinates. [Tile ECS](../../../packages/azora-tilemap/src/ecs.az) already separates static cells from behavior-bearing entities. Build on that split. Provide animation sources, sequences, directional variants, state graphs and notifications. Implement the runtime in Azora ECS.

**Related work** · [ECS](../ecs-relations/README.md) · [Gameplay](../gameplay/README.md) · [Reactive UI](../reactive-ui-builder/README.md) · [Strata](../strata-materials/README.md) · [Audio](../procedural-audio/README.md)

**Studio starting point** — `azora-studio/native/src/viewport.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Partial** · **Studio — Partial** · [Test record and scope](../AUDIT.md)

Engine [TileMap](../../../packages/azora-tilemap/README.md) and [Animation Core](../../../packages/azora-animation-core/README.md) now build together. The [native suite](../../../tests/qualify-tilemap-animation.sh) passed 55 TileMap, 18 Animation Core and 6 Physics 2D unit tests on macOS arm64. The [integration project](../../../tests/tilemap-animation/src/main.az) verified tile entity lifecycle, appearance synchronization and sprite sampling after a clip wrap. GPU output and editor workflows remain unverified by this suite.

Studio ships `2d-empty`, `2d-topdown` and `2d-sidescroller` in `native/resources/project-browser/templates`. The viewport handles 2D mode. No dedicated TileSet, TileMap, light authoring or animation graph editor, isometric starter or hex starter was located.

**Main gap** — Dedicated TileSet, TileMap and animation editors, animation graphs and 2D lighting.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Round-trip axial coordinates for six hex layouts on an 11 × 11 grid including negatives and verify all six neighbor distances. The independent hex probe passed.
- [x] Sample a sprite frame at 0.25 seconds from a four-frame sequence at 4 fps. The isolated sprite probe returned the expected index.
- [x] Run the starter motion, pickups and platform checks at 60, 120 and 240 Hz. Studio `native/tests/motion.sh` passed. It exercises starter logic independently of the tile package.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** tile coordinates, asset formats, animation graphs, notifications, physics, lights and drawing.
- [ ] **Partial** — **Studio owns** TileSet and TileMap editors, frame timeline, graph canvas, brush gestures and scene tools.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `atlas_slice.az`, `tile_rules.az`, `hex_pick.az`, `graph_step.az`, `light_cull.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover hex corners, negative chunks, mirrored frames, overlay cancellation, occlusion edges and atlas remaps. Add a regression test for every fix.

## Native regression checks

Run `bash tests/qualify-tilemap-animation.sh` from the Engine root. The independent [grid and clip probes](../PROBES.md#gridprobe) also passed.

- [x] Round-trip tile centers across nine [grid layouts](../../../packages/azora-tilemap/src/coords.az). Verify signed coordinates, fractional staggered rows, anchor changes, culling and bounds after resizing.
- [x] Build a clip, transfer ownership to the player and query crossed markers. [Playback tests](../../../packages/azora-animation-core/src/playbacktests.az) cover growth, equal timestamps, repeat boundaries, ping-pong turns and paused or completed players.

## Project and ECS model

- [ ] **Partial** — Offer top-down, side-scroller, isometric and hex-grid project starters plus a blank 2D scene. Store pixels per world unit, reference resolution, Y-axis convention, camera scaling, physics units, filtering and default sort mode explicitly. Convert coordinates at boundaries once.
- [ ] **Partial** — Use independent components for transform, sprite, tint, atlas region, animation player, graph state, facing, collision, sorting, lighting, camera and audio. Model attachments, ownership, active map and spawn origin through relations. A custom controllable entity can opt in without a character base class.
- [ ] Define input, movement, collision, pose evaluation, notification, attachment update, camera and render extraction order. Keep frame-bound gameplay notifications on fixed ticks and visual interpolation in presentation. A culled character still completes authoritative state transitions.
- [ ] **Partial** — Store static tiles in chunked arrays. Create entities for interactive tiles, moving platforms, doors, pickups, triggers and scripted props. Synchronize visual changes through dirty cell records. Persist interactive state by map, layer, cell and object identity when streaming.

## Sprite import and animation

- [ ] **Partial** — Import individual sprites, texture atlases and frame sequences. Support grid and alpha slicing, trimming, padding, extrusion, pivots, custom anchors, normal/emissive companions and collision outlines. Preserve logical sprite IDs and original untrimmed offsets after atlas repacking.
- [ ] **Partial** — Define extensible animation sources for flipbooks, layered sprites and optional skeletal providers. Each declares sampling, sockets, mirroring, blending and bounds capabilities. Report an unsupported blend before playback. Allow custom sources and state conditions in `.az`.
- [ ] **Partial** — Author reusable sequences with per-frame durations, named ranges, playback speed, reverse, ping-pong, loop, start offsets, root displacement, attachment sockets and timed collision or interaction regions. Edit visual pivot and physical origin independently.
- [ ] Provide a sequence editor with frame strip, exposure controls, onion skinning, event markers, socket trajectories, hit-region overlays, step, scrub, preview speed and a synchronized directional view.
- [ ] **Partial** — Define one-shot notifications and duration windows with enter/update/exit events, typed payloads and registered `.az` consumers. Handle skipped frames, time dilation, seek, loop wrap, reverse, interruption and actor removal. Cancel active windows exactly once on interruption.
- [ ] Bind footsteps to [Procedural Audio](../procedural-audio/README.md), dust to [Particle Effects](../particles/README.md) and action windows to gameplay. Ensure preview scrubbing cannot mutate a play session.

## Animation graphs and directional movement

- [ ] Compile reusable graph assets into immutable evaluation plans with small per-entity state. Include sequence player, selector, cached result, random choice with seed, direction selector, state machine, nested machine, transition conduit and output nodes.
- [ ] Bind typed parameters to ECS velocity, facing, grounded state, interaction state, timers and project-defined values. Resolve conditions by priority and stable tie-break. Provide time remaining, elapsed fraction, state entry/exit and interrupt policy. Detect unreachable states and zero-time cycles.
- [ ] Support 4-, 8- and 16-way facing plus user-defined angular sectors. Preserve the last heading at rest. Apply hysteresis around boundaries, optional mirror rules and normalized phase matching between direction variants. Keep mirrored sockets, normals and collision shapes aligned.
- [ ] Add independent overlay slots and one-shot overrides for gestures, tool use and reactions. Support pause, resume, replace, blend-out and completion events. Use discrete switches for pixel art and optional crossfades where the source allows them.
- [ ] In Studio, draw and debug transitions, inspect live variables and elapsed time, highlight the active branch and explain rejected conditions. Allow instance-specific clip substitution without duplicating the graph. Use the runtime evaluator for preview and diagnostics.

## TileSet editor

- [ ] **Partial** — Create TileSets from a grid atlas or a collection of sprites. Edit margins, spacing, origin, tile size, draw offset, tags, terrain family, weighted variants and custom typed properties. Search by label and brush category.
- [ ] **Partial** — Edit polygon, rectangle, slope, sensor, one-way and empty collision shapes per tile. Add material, friction, navigation cost, walkability, occluder edges, light masks, sound surface and optional interaction prefab.
- [ ] **Partial** — Create animated tiles with duration and frame-specific metadata. Support shared phase, seeded offset and event-driven changes. Keep animated water and grass independent of collision unless explicitly keyed.
- [ ] Author terrain connectivity rules for 4/8-neighbor squares and six-edge hexagons. Expose corners, edge sockets, forbidden neighbors, rotations, mirroring, priority and deterministic variation. Preview missing combinations and ambiguous matches.
- [ ] Reimport an atlas after moving or deleting cells. Show a remap diff, list dependent maps, preserve valid references and replace unresolved IDs with repairable placeholders. Test recovery from a cancelled import.

## TileMap editor

- [ ] **Partial** — Create finite maps and sparse streamed maps. Support square, diamond and staggered isometric, pointy-top and flat-top hexagonal grids. Handle axial, cube and odd/even row or column offset coordinates, negative origins, edge picking and deterministic tie-breaks at corners.
- [ ] **Partial** — Add tile, object, image, collision, navigation, light and grouped layers. Expose lock, isolate, opacity, tint, depth, offset, visibility, parallax, repeat and collision filters. Keep editor-only lock and selection state out of cooked maps.
- [ ] Provide pencil, erase, line, rectangle, ellipse, flood fill, eyedropper, multi-tile stamp, selection move, copy/paste, replace, terrain brush, seeded scatter and preview. Use 60-degree rotation for hex stamps and valid transforms per lattice. Bound fills in infinite empty space.
- [ ] Recompute autotiles in the changed neighborhood across chunk borders. Commit one undo transaction per stroke with before/after cell deltas. Update render batches, merged collision, navigation and occluders from one published revision.
- [ ] **Partial** — Place reusable object templates, camera bounds, paths, spawn markers and triggers with editable component overrides. Support CSV and packed layer compatibility and documented JSON/TMX import for supported layouts. Report unmapped object types, external tileset failures and unsupported properties.

## Cameras, parallax, lighting and rendering

- [ ] **Partial** — Provide orthographic cameras, integer scaling, subpixel smooth mode, zoom, screen shake, follow dead zones, look-ahead, damping, room limits, split view and world-to-screen picking. Apply pixel snapping after camera transforms. Preserve physics precision.
- [ ] **Partial** — Calculate per-axis parallax using layer offset, camera displacement from a defined origin, scroll factor and autonomous velocity. Allow fixed backgrounds, repeating skies, slower distant layers and faster foregrounds. Wrap correctly for negative travel and large teleports.
- [ ] **Partial** — Sort by explicit layer, group, world height or projected foot point with a stable tie-break. Support top-down Y sorting, isometric elevation, occluding roofs, translucent sprites and selectable nearest/linear sampling. Batch compatible visible cells and sprites without breaking transparent order.
- [ ] Implement ambient, point, spot and directional 2D lights with attenuation, color, flicker, normal maps, emissive sprites, receive/cast masks and additive or multiplicative composition. Generate shadow edges from painted occluders and tile collision. Cull lights and shadow geometry per view.
- [ ] Support lit and unlit Strata sprite variants, fog layers, 2D particles, post-processing and mixed 2D/3D placement. Provide a portable unlit or reduced-light profile. Visualize atlas pages, overdraw, batch breaks, light bounds, shadow contours and sort keys.

## Physics, navigation and playable templates

- [ ] **Partial** — Provide dynamic, kinematic and static bodies, collision masks, triggers, ray/shape casts, one-way platforms, moving ground, slope limits, continuous tests for fast movement and contact events. Merge contiguous static shapes while preserving surface tags and internal seam correctness.
- [ ] **Partial** — Implement top-down acceleration and obstacle sliding, side-scroller jump buffering and coyote time, ladders, drop-through platforms and camera transitions as reusable configurable components. Keep level rules in sample project code.
- [ ] **Partial** — Expose grid and hex pathfinding, weighted movement, range rings, line of sight, blocked diagonals and dynamic obstacle updates. Use a valid heuristic per grid. Include isometric projection and inverse selection for elevated cells.

## Acceptance

| Playable fixture | What must work after authoring in Studio, saving and exporting |
|---|---|
| Top-down village | Eight-way movement, directional idle, Y-sorted props, lit interiors, doors, footsteps, a reactive interaction prompt and animated water. |
| Side-scroller | Extend the [2D starter](../../../templates/game-sidescroller-2d/) with a three-depth parallax scene, moving platforms, slopes, jump/land events, a checkpoint and pixel-perfect camera. |
| Isometric town | Pick the correct cell through zoom and pan, walk behind tall props, enter buildings, change floor and verify lighting masks. |
| Hex exploration | Switch pointy and flat fixtures, paint connected terrain across a negative chunk boundary, preview reachable cells and follow the cheapest legal path. |

- [ ] Run all four fixtures with keyboard, controller and touch mappings. Exercise desktop, mobile and browser exports. Compare animation events across 30, 60 and 120 Hz presentation.
- [ ] **Partial** — Round-trip world and grid coordinates for every layout. Test mirrored sockets, one-frame clips, empty maps, invalid atlases, duplicate IDs, boundary clicks, conflicting terrain rules and interrupted frame events.
- [ ] Paint across four cells of the streaming grid, edit one tile and undo. Verify only dependent chunks change. Profile 1,000 animated entities and a million stored tiles with a fixed viewport. Record visible count, batches, allocation rate, light cost and p95 update time.

## Release evidence

- [ ] Archive four playable samples, map and graph source assets, automated tests, captures and device profiles.
- [ ] Document supported import formats, node capabilities, collision conventions, coordinate conversions and renderer reductions.
