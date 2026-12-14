# 10 · Movie Maker

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Experimental** · [Cinematics design](../../../proposals/CINEMATICS.MD) · [Animation](../../../packages/azora-animation-3d/src/) · [Life Forge](../../../packages/azora-life-forge/src/) · [Audio](../../../packages/azora-audio/src/)

**Baseline.** The engine has pose, animation, speech, camera, audio and render building blocks. The timeline proposal is a design reference. The deliverable is a sequence editor and player shared between film export and gameplay.

**Related work** · [Life Forge](../life-forge/README.md) · [Gameplay](../gameplay/README.md) · [World Partition](../world-partition/README.md) · [Procedural Audio](../procedural-audio/README.md)

**Studio starting point** — `azora-studio/native/src/play.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Foundation** · **Studio — Foundation** · [Test record and scope](../AUDIT.md)

Engine [Animation Core](../../../packages/azora-animation-core/README.md) builds and passes 18 native unit tests. The player selects the earliest crossed event and timelines coordinate multiple players. Master shot evaluation and offline film rendering remain open.

Studio `forge.az` has a rig timeline and `play.az` controls game sessions. No master shot timeline, camera track editor, render queue or game sequence controller was located.

**Main gap** — Master sequence editor, player and offline film export.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Advance multiple players on a scaled timeline and verify event selection across repeat and ping-pong boundaries. The [native tests](../../../packages/azora-animation-core/src/playbacktests.az) cover pause, resume, seek, stop, storage growth and completion.

- [x] Evaluate individual rig poses and restore facial edits through the Life Forge path. [Forge](../../../tests/forge/) passed for that prerequisite only.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** sequence data, clock conversion, binding resolution, evaluation, playback and offline rendering.
- [ ] **Studio owns** timeline, shot browser, trim controls and render queue interface.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `frame_time.az`, `track_eval.az`, `event_range.az`, `shot_render.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover fractional rates, nested cycles, missing actors, seeks, loop boundaries and cancelled renders. Add a regression test for every fix.

## Sequence model and evaluation

- [ ] Store a versioned master sequence containing tracks, clips, nested shots, takes, markers, stable binding IDs, frame rate as a rational number and an integer tick resolution. Detect nesting cycles. Resolve bindings through the current world and support per-instance overrides.
- [ ] **Partial** — Sample transforms, cameras, lens parameters, focus distance, exposure, light, material, weather, rig clips, facial keys, speech, sound, particles and gameplay events. Define hold, linear and cubic curves with editable tangents. Use quaternion rotation interpolation and explicit layer priorities.
- [ ] **Partial** — Separate evaluating a pose at time T from firing events crossed in a playback interval. Use half-open ranges, specify reverse and loop behavior and suppress irreversible events during scrubbing. Cache simulation checkpoints and resimulate fixed ticks to seek through water, cloth, particles and fracture.
- [ ] Add camera rigs for rail, crane, orbit, target tracking and handheld noise. Support focal length, sensor size, depth of field, focus pulls, overscan, safe frames and aspect masks. Reset temporal rendering histories on hard cuts and seek.

## Studio and delivery

- [ ] Build a multi-track timeline with trim, split, slip, ripple, snap, range selection, key groups, curve editor, waveform, camera thumbnails, track lock/mute/solo and synchronized viewport playback. Treat a grouped retime as one undoable command.
- [ ] **Film mode.** Open a sequence directly without spawning a player. Queue shots with output directory, resolution, frame range, subframe samples, shutter interval, warm-up, color transform and audio sample rate. Preload cells and assets. Fail visibly on missing bindings or incomplete streaming.
- [ ] **Partial** — Produce numbered lossless frames, a synchronized PCM WAV and a manifest of frame times, settings and hashes. Support a playable encoded movie through an available encoder. Resume interrupted jobs from validated frames. Record exactly one mixed audio timeline regardless of temporal sample count.
- [ ] **Partial** — **Game mode.** Expose play, pause, skip, seek, finish and cancel to `.az` systems. Capture prior camera, input, actor and audio ownership. Define restore or keep-final-state per track. Release temporary actors and cell pins even when a sequence is interrupted.

## Acceptance

- [ ] Render a 30-second, three-shot film at 24 fps with 48 kHz audio. Require 720 frames and 1,440,000 samples per channel. Repeat at a fractional frame rate and validate timing using rational accumulation. Interrupt and resume a render and compare the frame manifest.
- [ ] Reuse the middle shot as an in-game cinematic. Skip at a cut, loop, cancel and unload a bound actor. Verify event counts and restored controls. Compare the same camera and pose at the same tick in Studio and the packaged player.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
