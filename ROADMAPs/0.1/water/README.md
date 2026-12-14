# 07 · Water Dynamics

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Experimental** · [Water components](../../../packages/azora-water/src/components.az) · [Spectrum](../../../packages/azora-water/src/spectrum.az) · [Queries](../../../packages/azora-water/src/query.az) · [Shore](../../../packages/azora-water/src/shore.az)

**Baseline.** Ocean work includes spectral waves, CPU sampling, shore maps, foam, underwater rendering and exclusion volumes. `Lake`, `River`, `RiverPoint` and `Buoyancy` declarations exist. A complete river-to-lake workflow needs simulation, drawing, queries and editor verification together.

**Related work** · [Non-Heightfield Terrain](../terrain/README.md) · [Vehicle System](../vehicles/README.md) · [Sky Atmosphere and Weather](../sky-weather/README.md) · [Photon Field](../photon-field/README.md)

**Studio starting point** — `azora-studio/native/src/worldtools.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Partial** · **Studio — Foundation** · [Test record and scope](../AUDIT.md)

Engine [ocean systems](../../../packages/azora-water/src/ocean.az) contain wave drawing and shoreline updates. `waterSurfaceAt` and `waterLevelAt` iterate oceans only. The first returns zero flow. `River`, `RiverPoint`, `Lake` and `Buoyancy` have schemas but no corresponding complete solver was found. Hull flotation is a separate vehicle path.

Studio `viewport.az` runs shared scene phases and `fields.az` supplies generic inspection. No dedicated ocean, river, lake or downhill-tracing tool was found in the native command set. Ocean visual quality was not measured.

**Main gap** — River and lake simulation, generic buoyancy and authoring.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Select an enabled ocean through the public surface query. The water probe verified the returned body ID using the Engine facade.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** wave evaluation, flow, shore tracing, body selection, buoyancy and underwater rendering.
- [ ] **Studio owns** river handles, bank tools, level controls and query visualization.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `wave_sample.az`, `river_profile.az`, `lake_fill.az`, `pontoon.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover dry points, closed basins, steep drops, overlapping bodies and missing neighbors. Add a regression test for every fix.

## Connected bodies

- [ ] **Partial** — Give each body a stable ID, boundary, level or profile, flow, optical properties, priority and exclusion volumes. Build a spatial index by cell and vertical interval. Extend `waterSurfaceAt` with a position-aware query for stacked surfaces, depth, velocity and submersion. Keep the existing horizontal query for compatible scenes.
- [ ] **Partial** — **Ocean.** Expose spectrum seed, fetch, swell, directionality, depth, choppiness, cascade scales, FFT resolution and foam decay. Blend changed wind spectra over time. Share low-frequency phases between CPU buoyancy and GPU displacement. Keep crests, refraction, underwater fog and shoreline sound synchronized.
- [ ] **River.** Fit a downstream profile through ordered points with width, depth and bank controls. Maintain non-increasing water levels between constraints. Generate flow tangents, adaptive cross sections and a reversible channel cut. Accelerate flow in narrows using discharge divided by wet area, with bounded speeds. Detect drops, split waterfalls and spawn foam at impact.
- [ ] **Lake.** Flood connected terrain below a level from an explicit seed. Stop at ridges, exclusions and the configured reach. Extract shoreline loops with holes for islands. Recompute affected boundaries after terrain edits. Flag a spill point or an unresolved unloaded boundary.
- [ ] Match section width, level and velocity across river mouths. Blend shading and flow without drawing overlapping surfaces. Define a body priority at confluences. Use bounded surface approximations for 0.1 and document where conservation or flood simulation is approximate.

## Interaction and Studio

- [ ] **Partial** — Compute pontoon immersion at fixed-step time. Apply buoyant force `ρgVsubmerged` at each sample and drag relative to local flow. Avoid duplicate forces on specialized hulls. Expose wakes, splash events, swimming transitions, wet shore masks and cockpit exclusions.
- [ ] Add Ocean, River and Lake creation tools, trace-downhill assistance, point editing, bank profiles, water level handles and an underwater preview. Visualize flow vectors, depth, dry samples, shore distance, wave spectra, exclusion boxes and buoyancy forces.
- [ ] **Partial** — Cache shore tiles and update them after channel edits. Budget FFT work, refraction copies and geometry by projected coverage. Provide analytic waves, scrolling normals, simplified absorption and a compatible low-frequency query on reduced profiles.

## Acceptance

- [ ] Connect a mountain river to a lake and an outlet to the ocean. Cross a cell seam, a rapid, a waterfall and a bridge. Check downstream levels, visible flow direction, shoreline continuity and unambiguous body IDs.
- [ ] Compare CPU queries against the matching low-frequency visual surface over a seeded 60-second run. Record height error, normal error and drift at multiple frame rates. Test an equilibrium float, river advection and a dry cockpit.
- [ ] Change a bank, undo it and rebuild from source. Check road approaches, shoreline vegetation and collision. Capture above-water, waterline and submerged views after a camera cut.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
