# 16 · Particle Effects

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Experimental** · [Particle runtime](../../../packages/azora-particle-effects/src/particles.az) · [Particle harness](../../../tests/particles/) · [Render stages](../../../tests/render-stages/)

**Baseline.** The existing emitter supports CPU and GPU simulation, fixed pools, camera-relative spawning, billboard and streak drawing, wind, depth interaction and collision events.

**Related work** · [Platforms and Renderers](../platforms/README.md) · [Water Dynamics](../water/README.md) · [Destructions](../destructions/README.md) · [Sky Atmosphere and Weather](../sky-weather/README.md)

**Studio starting point** — `azora-studio/native/src/viewport.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Partial** · **Studio — Foundation** · [Test record and scope](../AUDIT.md)

Engine `ParticleEmitter` supports CPU/GPU pools, billboards, streaks and basic curves through start/end values. [Game code](../../../packages/azora-game/src/game.az) still owns `simulateSceneEmitters` and `drawSceneEmitters`. Full effect stacks and event-budget policies remain open.

Studio `viewport.az` provides shared rendering infrastructure. A dedicated stack, preview transport, curve editor and GPU diagnostics were not located. A generic component schema alone does not establish an effect editor.

**Main gap** — Effect assets, workflow editor and bounded cross-profile behavior.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Simulate rate and gravity on CPU and compare a GPU result to CPU. [Particle checks](../../../tests/particles/) passed with a real Vulkan device.
- [x] Follow the camera with a particle box, record depth hits and spawn secondary splashes. The same run passed all six checks and [render stage tests](../../../tests/render-stages/).

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** emitter evaluation, CPU/GPU simulation, buffer pools and drawing.
- [ ] **Studio owns** emitter stack, live preview controls, curve editing and profiling displays.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `spawn_rate.az`, `pool_step.az`, `gpu_dispatch.az`, `event_queue.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover zero lifetime, full pools, high rates, camera cuts and missing compute support. Add a regression test for every fix.

## Effect model

- [ ] **Partial** — Build an effect asset containing emitter stacks, exposed parameters, event links, bounds and quality settings. Separate spawn, initialization, simulation, collision, event and draw stages. Support deterministic seeds, rate and burst curves, looping, local/world space and moving emitter interpolation.
- [ ] **Partial** — Add distributions and curves for lifetime, velocity, size, rotation, color and opacity. Support point, sphere, box, camera volume, mesh surface and spline sources. Include drag, gravity, gusts, turbulence, attraction and vector fields. Report incompatible modules before cooking.
- [ ] **Partial** — Add billboard, streak, ribbon and instanced mesh renderers. Support flipbooks, soft depth fade, lit and emissive materials, velocity output and bounded sorting. Define culling bounds for fast particles and camera-relative effects.
- [ ] **Partial** — Schedule simulation and drawing through package-owned systems. Pool runtime state and share compiled pipelines per device. Preserve preview, paused stepping and offline warm-up without advancing the live world.

## Execution paths

- [ ] **Partial** — **CPU.** Batch contiguous particle arrays, split independent ranges across jobs and merge events in stable order. Use world collision queries for reliable offscreen contact. Expose gameplay events only through a documented authoritative CPU path.
- [ ] **Partial** — **GPU.** Dispatch compute updates over active pools. Use compacted live indices, bounded event queues, indirect draw counts and explicit synchronization. Reproject prior depth for visible collisions and disable stale history after cuts. Avoid synchronous readback in the frame loop.
- [ ] **Partial** — **Scaling.** Cap particles, lights, events, overdraw and secondary emitter recursion. Define drop, oldest-replacement and rate-scaling policies. Switch unsupported GPU effects to a reduced CPU configuration and show the effective mode in Studio.

## Studio and acceptance

- [ ] Add an emitter stack, curve editor, seed lock, solo/mute, slow motion, bounds preview and CPU/GPU toggle. Visualize lifetime histograms, spawn counts, queue overflow, dispatch cost, upload bytes and overdraw.
- [ ] Build rain with secondary splashes, tire spray, drifting leaves and fracture dust. Compare seeded spawn and lifetime distributions on CPU and GPU within declared tolerances. Require matching deterministic CPU replay.
- [ ] Force capacity overflow, disable compute, move through a wind zone, resize the viewport and cut the camera. Verify no persistent ghost collisions or memory growth. Test repeated effect creation, deletion and cell unload.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
