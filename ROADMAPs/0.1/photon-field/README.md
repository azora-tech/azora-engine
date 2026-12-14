# 17 · Photon Field

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Experimental** · [Photon Field baseline](../../../packages/azora-photon-field/README.md) · [Page cache](../../../packages/azora-photon-field/src/photon.az) · [Local lights](../../../tests/local-lights/)

**Baseline.** Photon Field has a directional depth page cache for primitives and heightfields and an approximate single diffuse bounce. The target is a dynamic lighting system with dynamic indirect illumination, virtual shadow maps, a scalable many-light path and reflections independent of hardware ray tracing.

**Related work** · [Platforms and Renderers](../platforms/README.md) · [Strata Materials](../strata-materials/README.md) · [Sky Atmosphere and Weather](../sky-weather/README.md) · [AutoLOD](../autolod/README.md)

**Studio starting point** — `azora-studio/native/src/viewport.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Partial** · **Studio — Partial** · [Test record and scope](../AUDIT.md)

Engine [scene extraction](../../../packages/azora-render/src/scene.az) and `buildPhotonField` use primitive and heightfield casters. The existing directional surface cache approximates diffuse bounce. Local-light tests establish a bounded list only. No complete offscreen reflection tracer or hardware switch was located.

Studio `commands.az` toggles Photon Field and `viewport.az` calls `updateScenePhotons`. The viewport also has a water reflection option, separate from general scene reflections. Full page, probe and tracing diagnostics remain open.

**Main gap** — Scalable local lighting, full GI and dual tracing paths.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Populate directional pages, reuse unchanged cache entries with zero retracing and restore the scene component. [Material and photon tests](../../../tests/material-fusion/) passed.
- [x] Order and encode point and spot lights up to the existing eight-light limit. [Local lights](../../../tests/local-lights/) passed in both native and Vulkan runs.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** scene proxies, virtual shadow allocation, tracing, light selection and filtering.
- [ ] **Partial** — **Studio owns** quality presets, visualization controls and profiler panels.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `shadow_pages.az`, `probe_update.az`, `light_select.az`, `trace_policy.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover empty light lists, exhausted pages, moving casters, disocclusion and tracing disabled. Add a regression test for every fix.

## Scene representation and lighting

- [ ] **Partial** — Publish a camera-relative lighting scene containing stable instance IDs, world bounds, transforms, geometry proxies and Strata surface summaries. Add indexed meshes, AutoLOD proxies, terrain volumes, roads, moving objects and masked vegetation. Tag each entry with geometry, material and lighting revisions.
- [ ] **Partial** — **Virtual shadow maps.** Allocate clipmapped virtual pages for the sun and tiled projections for local lights. Build receiver requests from visible depth, prioritize near and high-contrast pages, render only dirty pages and filter across page edges. Invalidate old and new caster bounds. Reserve coarse coverage when the physical pool is full.
- [ ] **Partial** — **Diffuse GI.** Cache albedo, normals, emissive radiance and direct light in surface tiles. Trace a bounded set of directions from screen probes, integrate irradiance, reproject history and reject invalid samples. Blend neighboring probes with depth and normal weights. Budget updates by visibility, age and light change.
- [ ] **Many lights.** Bin point, spot and area sources by screen tile and depth. Rank contributors by estimated incident radiance, preserve dominant lights and importance-sample the remaining set with probability compensation. Validate temporal and spatial reuse against current visibility. Cap shadow queries independently of authored light count.
- [ ] **Reflections.** Trace the screen first, validate thickness and hit confidence, then resolve missing or offscreen samples against the scene. Select ray count and filter radius by roughness. Combine sky and local probe fallback. Handle thin surfaces, disocclusion and camera cuts explicitly.

## Trace paths and controls

- [ ] **Without hardware tracing.** Build a bounded hierarchy of mesh proxies and terrain distance fields. Use conservative stepping, explicit thickness and a maximum travel budget. Give moving objects reduced proxies. Verify offscreen contributions with screen tracing disabled.
- [ ] **With hardware tracing.** Build or refit acceleration structures from eligible geometry, reuse stable instances and cap update cost. Reuse the same material summary, miss lighting and filtering as the software path. Detect tracing independently of mesh shaders.
- [ ] **Partial** — **Portable.** Provide cascaded or conventional shadows, probes, simplified reflections and a bounded local light list. Preserve material semantics and expose effective quality in Studio.
- [ ] **Partial** — Add debug views for raw/direct/indirect light, probe age, virtual page residency, missing casters, light selection, ray hits, invalid history and per-pass GPU time. Expose trace mode, page pool, per-frame updates, sample budgets and denoising controls.

## Acceptance

- [ ] Render a color-bleeding room, an emissive corridor, a wet night intersection with 1,000 candidate lights and a moving vehicle entering a tunnel. Switch hardware tracing off and on. Require indirect illumination, occlusion and offscreen reflections on both desktop paths.
- [ ] Remove a wall, move the sun, change an emissive material and unload a cell. Check that obsolete shadows and radiance disappear within the declared refresh interval. Force page exhaustion and verify bounded memory and coarse coverage.
- [ ] Compare fixed-camera results against a high-sample reference. Track luminance error, temporal variance, disocclusion recovery, shadow misses, rays per pixel and frame time. Publish quality and cost for each tested device.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
