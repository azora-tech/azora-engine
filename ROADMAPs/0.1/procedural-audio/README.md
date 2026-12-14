# 20 · Procedural Audio

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Experimental** · [DSP](../../../packages/azora-audio/src/dsp.az) · [Mixer and buffers](../../../packages/azora-audio/src/runtime.az) · [Output](../../../packages/azora-audio/src/output.az) · [Audio design](../../../proposals/AUDIO.MD)

**Baseline.** Azora already has audio output, buffer management, buses, DSP primitives, WAV capture, vehicle voices, speech and environmental sound. Build a visual sound graph editor where creators can synthesize, sequence, modulate and mix sound in response to game state.

**Related work** · [Platforms and Renderers](../platforms/README.md) · [Vehicle System](../vehicles/README.md) · [Movie Maker](../movie-maker/README.md) · [Gameplay](../gameplay/README.md) · [Sky Atmosphere and Weather](../sky-weather/README.md)

**Studio starting point** — `azora-studio/native/src/play.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Foundation** · **Studio — Missing** · [Test record and scope](../AUDIT.md)

Engine [DSP](../../../packages/azora-audio/src/dsp.az), [mixer](../../../packages/azora-audio/src/runtime.az) and [vehicle voices](../../../packages/azora-vehicles/src/enginesound.az) provide signal processing and authored sound implementations. No executable user graph, typed port compiler or hot-swap runtime was found.

Studio `forge.az` and `viewport.az` support speech audition and playback. No sound graph canvas, node inspector, isolated graph audition or stem renderer was located. No callback deadline or device-loss test was run.

**Main gap** — DSP graph compiler, sample transport and sound graph editor.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Generate bounded noise, filter signals, read delays, limit peaks and decay reverb. All nine [DSP checks](../../../tests/audio-dsp/expected.txt) matched, including finite positioning and smooth sine output.
- [x] Keep engine voice peaks bounded across vehicle handover. [Vehicle sound](../../../tests/vehicle-switch-sound/) passed for existing synthesized voices.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** graph schema, DSP nodes, scheduling, mixing, device output and offline rendering.
- [ ] **Studio owns** graph canvas, parameter controls, audition transport and meter displays.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `graph_plan.az`, `trigger_queue.az`, `voice_pool.az`, `block_mix.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover feedback cycles, sample boundaries, denormal inputs, voice stealing and output loss. Add a regression test for every fix.

## Sound graph assets

- [ ] Define a versioned graph asset with stable node and port IDs, typed edges, exposed parameters, defaults, ranges, units, channel layout, sample dependencies, seed, voice policy and output bus. Support reusable subgraphs and parameter presets without duplicating DSP code.
- [ ] Distinguish sample streams, block-rate controls, timestamped trigger events and immutable assets. Make mono/stereo conversion, resampling, unit conversion and smoothing explicit. Reject invalid connections at edit time and identify both endpoints.
- [ ] Compile reachable nodes into a topological execution plan. Detect recursive subgraphs and zero-delay feedback loops. Allow feedback only through an explicit stateful delay with well-defined scheduling. Precompute buffer lifetimes and scratch offsets. Fold constants and remove dead branches.
- [ ] Provide a custom `.az` DSP node interface with schema, initialization, bounded state size, reset, block processing, tail length and disposal. Validate channel count, sample rate, maximum block size and parameter ranges before activation. Keep project code and reusable node definitions inspectable in Studio.

## Node library

- [ ] **Partial** — Implement and audition the node families below in isolation and in the reference graphs. Compare live and offline output for identical input traces.

| Family | First implementation | Example |
|---|---|---|
| Sources | Band-limited oscillators, seeded white/pink noise, sampler, loop regions, granular playback | Mix tire hiss with rolling texture. |
| Control | ADSR, LFO, ramps, curve lookup, remap, smooth, random choice without repetition | Follow throttle without audible steps. |
| Timing | Sample clock, trigger, delay, gate, counter, beat division, tempo, quantization and sequence | Switch music layers at a bar boundary. |
| Processing | Gain, pan, sum, crossfade, biquad EQ, saturation, compressor, limiter, delay and reverb send | Muffle the engine when the camera enters the cabin. |
| Spatial | Distance attenuation, listener-relative direction, Doppler, occlusion and zone sends | Transition into a tunnel and hear its reverb tail. |
| Analysis | Peak, RMS, envelope follower, spectrum, event monitor and output recording | Drive a visual effect from a smoothed level. |

## Audio engine and integration

- [ ] Run immutable graph plans on the audio processing thread with preallocated voice state. Keep allocation, blocking locks, file access, shader work and direct world queries out of audio processing. Decode or stream assets on workers into bounded queues. Define starvation and recovery fades.
- [ ] Convert simulation ticks and film times to absolute sample indices using integer or rational arithmetic. Dispatch events at offsets inside the current block. Preserve simultaneous event ordering. Define late-event policy, pause, seek, loop, transport reset and device-rate changes.
- [ ] Publish ECS control snapshots and timestamped events through bounded queues. Smooth continuous controls, preserve trigger edges and report overflow. Return compact meter data without blocking. Stop or detach voices explicitly when an entity unloads.
- [ ] **Partial** — Support one-shot, sustained and pooled voices. Set per-graph limits, priority, distance-based virtualization, release tails and deterministic voice stealing with short fades. Route to music, effects, speech and UI buses. Add side-chain ducking and listener/zone routing.
- [ ] Recompile edits off the processing thread. Swap plans at block boundaries, migrate compatible state and crossfade incompatible changes. Keep the last working graph if validation fails. Supply reduced voice limits and pre-rendered clips for constrained profiles.
- [ ] **Reference graph.** Bind engine RPM and load to oscillator frequency and harmonic gain. Mix filtered road noise driven by tire slip, surface class and wetness. Trigger independent joint and gravel transients. Send the result through cabin EQ and tunnel reverb. Reuse the same graph in a driving game and an offline movie mix.

## Studio and acceptance

- [ ] Build a searchable node palette, typed cables, parameter inspector, preset browser, waveform and spectrum views, live meters, node audition, solo/mute, trigger injection and source navigation. Visualize per-node CPU time, buffer use, active voices, dropped events and underruns.
- [ ] Ship editable graphs for a vehicle, material-aware footsteps, wind and surf, a reactive music loop and a UI cue. Allow a user to audition a graph without running a game, record WAV, and export isolated stems from Movie Maker.
- [ ] **Partial** — Test impulse response, filter stability, oscillator frequency, seed repeatability, loop seams, smoothing and sample-accurate triggers at 44.1 and 48 kHz with 64, 128 and 512-frame blocks. Schedule events immediately before, at and after a block boundary. Check event sample indices across all block sizes.
- [ ] Run a 48 kHz, 128-frame stress mix with a proposed 32 active voices on the reference desktop. The block deadline is 2.67 ms. Target p99 processing under 70% of that interval, no steady-state allocations and zero underruns in a ten-minute run. Record maximum callback duration separately.
- [ ] Exercise a bad graph edit, missing sample, device disconnect, focus loss and repeated world unload. Capture output and check for spikes, non-finite samples, orphan voices and drift against the film clock. Extend [DSP tests](../../../tests/audio-dsp/) and [output tests](../../../tests/audio-output/) with a headless graph renderer.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
