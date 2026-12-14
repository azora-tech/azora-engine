# 12 · Sky Atmosphere and Weather

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Experimental** · [Atmosphere](../../../packages/azora-atmosphere/src/) · [Weather systems](../../../packages/azora-weather/src/) · [Weather checks](../../../tests/weather-parts/)

**Baseline.** `AetherSky`, clouds, celestial calculations, scattering, precipitation, wind zones, storms, surface response and weather audio already provide a scene-driven base.

**Related work** · [Foliage and Vegetation Builder](../vegetation/README.md) · [Water Dynamics](../water/README.md) · [Strata Materials](../strata-materials/README.md) · [Particle Effects](../particles/README.md) · [Photon Field](../photon-field/README.md)

**Studio starting point** — `azora-studio/native/src/worldtools.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Partial** · **Studio — Partial** · [Test record and scope](../AUDIT.md)

Engine [simulation](../../../packages/azora-weather/src/simulation.az) updates wetness, haze, clouds and lightning. [Wind zones](../../../packages/azora-weather/src/wind.az) provide local forces. These are narrower than regional weather or roof-aware accumulation.

Studio `worldtools.az` adds atmosphere and defines `drawPhysicalSky`. `viewport.az` provides time interaction. Shared preview systems coexist with direct Studio orchestration. The full regional editor and history tests remain open.

**Main gap** — Regional blending and shelter-aware wetness and snow.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Advance and serialize separate rain, snow, dust and thunder components. [Weather parts](../../../tests/weather-parts/) passed on native and Vulkan runs.
- [x] Check the clock, wind direction, gust limits, environment packing, legacy fields and moon phase. All 16 [environment expectations](../../../tests/scene-environment/expected.txt) matched.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** celestial calculations, wind sampling, clouds, precipitation and environment state.
- [ ] **Partial** — **Studio owns** weather controls, preset picker, region handles and diagnostic views.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `solar_time.az`, `wind_sample.az`, `zone_blend.az`, `wetness.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover midnight wrap, calm wind, zone ties, sheltered surfaces and history reset. Add a regression test for every fix.

## Atmosphere and simulation

- [ ] **Partial** — Publish one environment sample per world and time containing sun and moon direction, irradiance, sky color, cloud cover, visibility, wind, temperature, precipitation and accumulated wetness/snow. Keep view-dependent scattering and cloud history separate for each camera.
- [ ] **Partial** — Use latitude, longitude, date, time zone and simulation rate for celestial motion. Rebuild transmittance and scattering lookup tables only when their physical inputs change. Handle below-horizon views, negative world altitude and transitions to underwater rendering without non-finite colors.
- [ ] **Partial** — Add layered cloud coverage, height, density, erosion, wind advection and cloud shadows. Reproject history with camera and cloud motion. Reject history on camera cuts, rapid time jumps and major changes to weather inputs.
- [ ] **Partial** — Define regional weather volumes with blend distances, priority and deterministic overlap resolution. Blend continuous values over fixed time. Schedule lightning and thunder from seeded events and listener distance. Steer rain, snow, dust and mist through the shared wind field.
- [ ] **Partial** — Accumulate wetness and snow on exposed surfaces. Account for slope, temperature, melting, drainage and shelter under roofs, bridges and caves. Feed the same samples to Strata, vehicle grip, foliage, water, Life Forge and particles.
- [ ] **Partial** — Bound cloud steps, lookup resolution, wind zone selection, precipitation counts and shadow refresh. Provide analytic sky, distance fog and low-cost precipitation when volumetric passes are unavailable.

## Studio and acceptance

- [ ] **Partial** — Add time-of-day scrubber, geographic settings, saved presets, transition curves and local volume gizmos. Preview a storm from a frozen clock. Expose wind vectors, exposure, cloud transmittance, effective zone weights, history rejection and precipitation budgets.
- [ ] Run noon to sunset to night and back. Move below sea level, through a tunnel, under a bridge and into a local storm. Verify sky continuity, sheltered ground and stable reflections on wet roads.
- [ ] Record a gust affecting a tree, clothing, rain and water. Replay the same seeds and times in Studio, game and Movie Maker. Check phase alignment and reset histories after a hard cut.
- [ ] Load an older procedural-sky scene, save a migrated copy and compare lighting with the original. Record CPU update cost, GPU cloud cost, lookup rebuilds and peak history memory for each profile.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
