# 09 · Strata Materials

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Beta** · [Current shader template](../../../materials/blank.az) · [Material Fusion](../../../packages/azora-material-fusion/README.md) · [Existing material graph](../../../packages/azora-material-fusion/src/fusion.az) · [Cooker](../../../tools/shader-cook.sh)

**Baseline.** Studio creates `.az` GPU material modules. The current pipeline has vertex and fragment entry points, Fusion graphs, CPU material masks and shader cooking. Strata is the proposed layered material interface over this foundation.

**Related work** · [Platforms and Renderers](../platforms/README.md) · [Foliage and Vegetation Builder](../vegetation/README.md) · [Sky Atmosphere and Weather](../sky-weather/README.md) · [Photon Field](../photon-field/README.md)

**Studio starting point** — `azora-studio/native/src/materials.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Foundation** · **Studio — Foundation** · [Test record and scope](../AUDIT.md)

Engine [blank shader](../../../materials/blank.az) and [shader cooking](../../../tools/shader-cook.sh) provide GPU entry points and target compilation. Fusion handles masks and representative albedo. No released Strata library, layer contract or Strata migration was located.

Studio `materials.az` creates and assigns shader assets and polls asynchronous cooking. `state.az` requests a recook on save. The existing command is New Material. No dedicated layered preview or cost view was located.

**Main gap** — Public layered shader API, migration and profile parity.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Validate legacy graph pin types, reject cycles and serialize the graph. [Material tests](../../../tests/material-fusion/) passed. These checks cover the existing material path.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** layer definitions, shader validation, bindings, cooking and runtime material instances.
- [ ] **Partial** — **Studio owns** source editing, swatches, layer inspection, preview selection and diagnostics display.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `layer_math.az`, `binding_layout.az`, `variant_key.az`, `material_instance.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover invalid normals, empty masks, reserved bindings, missing textures and incompatible overrides. Add a regression test for every fix.

## Shader authoring contract

- [ ] **Partial** — Publish a documented `.az` Strata library and a compilable material template using `@Execution("GPU")`. Keep `materialVertex` and `materialFragment` integration. Define typed material inputs for world and tangent frames, UV sets, vertex color, derivatives, time, surface masks and instance parameters.
- [ ] **Partial** — Define surface layers for diffuse response, metal, dielectric specular, roughness, normal detail, emission, opacity and clear coat. Expose optical parameters with units and bounds. Separate linear data from sRGB textures. Normalize blended normals and guard against invalid values or negative energy.
- [ ] **Partial** — Give authors horizontal mix, masked stack, additive emission and height blend operators. Document the order of coverage, attenuation and shading. Preserve energy when a coat attenuates a lower layer. Define neutral inputs, zero masks, missing texture defaults and limits on active layers.
- [ ] **Reference material.** Build road asphalt with aggregate normal detail, masked paint, wetness-driven roughness and a water film. Reuse it for road strips and intersections. Supply a terrain rock/soil/snow stack, leaf cutout, coated vehicle and emissive lamp as executable `.az` examples.
- [ ] **Partial** — Define a compact surface summary for Photon Field, collision tags, tire grip, footsteps and procedural queries. Let authors provide a CPU-readable classification mask when GPU-only code cannot run on the CPU. Report approximations in the inspector.

## Compilation, compatibility and Studio

- [ ] **Partial** — Reflect parameter IDs, types, units, defaults, ranges, color spaces and bindings. Validate texture/sampler counts, reserved slots, stage legality and uniform layout. Generate a versioned manifest per variant. Map compiler errors to the original `.az` line and include the target and dependency chain.
- [ ] **Partial** — Separate structural switches from instance uniforms. Fold constant branches, share expressions, cap permutations and report variant count and cost. Key caches by imported modules, layer topology, vertex layout, compiler and profile. Generate compatible depth, shadow, motion and forward variants.
- [ ] **Partial** — Cook Metal, SPIR-V, DXIL and the portable browser material path. Offer a deterministic reduced layer stack or baked textures when a profile exceeds its budget. List dropped features before export. Fail validation if no compatible variant exists.
- [ ] **Partial** — Add New Strata Material, inline diagnostics, parameter groups, live sphere/plane/selected-mesh preview, solo layer, mask visualization and a variant cost view. Compile asynchronously, swap only a validated pipeline and retain the last successful version after errors. Editing a uniform must avoid recompilation.
- [ ] **Partial** — Read existing Fusion materials and standalone GPU shaders. Offer a copy-based migration for supported graphs, preserve unmapped nodes and list manual conversions. Keep instance overrides by stable parameter ID through rename and reorder. Require an explicit migration for incompatible type changes.

## Beta acceptance

- [ ] Test layer math with black, white, grazing-angle, fully masked and extreme-roughness inputs. Capture a neutral lighting scene across all qualified backends and compare linear color, normal direction, cutoff and depth against declared tolerances.
- [ ] Edit an imported layer and check exact invalidation. Introduce a syntax error, repair it and confirm camera state and overrides survive. Test an over-limit material and a missing binding. No invalid variant may ship.
- [ ] Open a legacy sample, convert a copy, save, reopen, cook from a clean cache and run packaged. Verify matching classification on road paint and wet asphalt. Publish the shader API, supported operations by profile, compatibility table and migration guide.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
