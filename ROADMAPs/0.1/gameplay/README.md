# 11 · Gameplay

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Experimental** · [Game schedule](../../../packages/azora-game/src/game.az) · [Input](../../../packages/azora-input/src/) · [ECS template](../../../templates/game-ecs/) · [Third person](../../../templates/third-person/)

**Baseline.** The project already has a game loop, scene systems, input and playable templates. The next step is a reusable set of gameplay components and authoring tools. The proposed reference loop is a checkpoint drive with an on-foot start.

**Related work** · [Full ECS with Relations](../ecs-relations/README.md) · [Vehicle System](../vehicles/README.md) · [Movie Maker](../movie-maker/README.md) · [Reactive UI Builder](../reactive-ui-builder/README.md)

**Studio starting point** — `azora-studio/native/src/play.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Partial** · **Studio — Partial** · [Test record and scope](../AUDIT.md)

Engine supplies input, scheduling, motion helpers and vehicle pilots. The tested `movePlayer`, `resetCourse` and `senseCourse` belong to the Studio starter project module `starter.course`. The reusable part still needs extraction into Engine.

Studio `play.az` manages a separate game process, pause, stop and frame presentation. `worldtools.az` places a vehicle start. Project-specific pickups and routes leave the generic objective and persistence workflows open.

**Main gap** — Reusable session rules, action mapping and checkpoint restore.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Exercise motion, pickups and platform routes at 60, 120 and 240 Hz in the native Studio motion test. Its racing test also completed three laps.
- [x] Verify held and edge-triggered input with [embedded keys](../../../tests/embedded-keys/). The Vulkan run executed [the scene game](../../../tests/scene-game/) at the fixture's requested physics rate.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** reusable controller, interaction, possession, input and checkpoint primitives.
- [ ] **Partial** — **Studio owns** Play session handling, trigger gizmos and debug panels. Project scripts own level rules.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `action_map.az`, `possession.az`, `interaction.az`, `save_state.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover stale seats, contested entry, lost focus, simultaneous triggers and corrupt saves. Add a regression test for every fix.

## Core loop

- [ ] **Partial** — Define a session resource, player identity, controllable actor, camera owner, interaction target and level state. Represent start, playing, paused, cinematic, completed and restart transitions explicitly. Keep game rules in project `.az` systems.
- [ ] **Partial** — Author action maps for move, look, interact, confirm, pause, accelerate and brake. Support keyboard, mouse, gamepad and touch with dead zones, remapping, press/release and held states. Resolve input priority across editor, modal UI, gameplay and cinematics. Clear captured actions after focus loss.
- [ ] **Partial** — Support a grounded character with walk, run, jump, slope and step limits, moving platforms and camera obstruction. Use fixed-step queries for contacts. Provide possession and seat relations for entering, switching and leaving vehicles. Check exit clearance and restore the previous controller atomically.
- [ ] **Partial** — Add interaction prompts based on range, facing, visibility and availability. Expose trigger enter/exit, checkpoint, timer, pickup and objective events. Track idempotent completion so duplicate contacts cannot double-award progress.
- [ ] Serialize checkpoint state by persistent IDs with schema versions, seed, active objective, possessed vehicle and relevant world deltas. Restore streamed dependencies before control returns. Validate missing references and recover from a failed load without overwriting the previous save.

## Studio

- [ ] **Partial** — Add player-start placement, action-map editor, trigger volume gizmos, interaction preview, objective ordering and checkpoint inspection. Expose event traces, current input owner, camera stack, contact normals and a single-step fixed clock.
- [ ] **Partial** — Support Play from Here in a disposable world. Rebuild project systems before play, surface compile errors with source navigation and restore the edit world on stop. Allow explicit import of selected tuning changes.
- [ ] **Partial** — Ship a documented template containing a playable goal, a failure/retry path, a reactive HUD and an optional Movie Maker sequence. Keep it independent of the driving showcase's asset IDs.

## Acceptance

- [ ] Start on foot, enter a vehicle, cross a partition boundary, activate a checkpoint, watch or skip a shot, complete a route and restart. Replay with keyboard, controller and touch. Confirm held inputs and audio do not leak across transitions.
- [ ] Save, unload the occupied vehicle's cell, reload, recover the seat and continue. Try an invalid spawn, missing action and corrupt checkpoint. Verify useful errors and a recoverable session.
- [ ] Run at different render cadences with identical fixed input. Compare event order and objective state. Track time spent in input, controller queries and gameplay systems and count live subscriptions after repeated Play/Stop.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
