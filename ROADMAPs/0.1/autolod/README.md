# 18 · AutoLOD

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Experimental** · [Geometry assets](../../../packages/azora-render/src/geometry.az) · [GPU](../../../packages/azora-gpu/) · [Shard design](../../../proposals/SHARD.MD)

**Baseline.** Existing render geometry and terrain LOD are useful integration points. The Shard proposal describes virtualized geometry. AutoLOD is the release-facing workflow for importing dense meshes, constructing a hierarchy and selecting detail automatically.

**Related work** · [Platforms and Renderers](../platforms/README.md) · [Strata Materials](../strata-materials/README.md) · [World Partition](../world-partition/README.md) · [Photon Field](../photon-field/README.md)

**Studio starting point** — `azora-studio/native/src/viewport.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Foundation** · **Studio — Missing** · [Test record and scope](../AUDIT.md)

Engine has [terrain-specific simplification](../../../packages/azora-landscape/src/lod.az) and [conventional mesh data](../../../packages/azora-render/src/geometry.az). The terrain probe exercised chunk levels. There is no verified general AutoLOD capability to check off. No shared cluster hierarchy, meshlet cooker, page traversal or mesh-shader submission was located.

Studio `viewport.az` renders the current mesh and landscape paths. No AutoLOD importer, error inspector or forced mesh versus indexed path selector was located. General imported geometry remains an open implementation.

**Main gap** — General mesh cooker, cluster streaming and both PC paths.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

## Engine and Studio boundary

- [ ] **Engine owns** mesh processing, error hierarchy, page streaming, culling and draw submission.
- [ ] **Studio owns** import controls, error overlays, residency inspector and backend comparison.
- [ ] Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `cluster_build.az`, `error_bound.az`, `page_cache.az`, `draw_select.az`. Keep Studio tools in separate files by interaction.
- [ ] Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover degenerate meshes, seams, missing pages, near-plane clipping and unsupported mesh shaders. Add a regression test for every fix.

## Asset cooker

- [ ] Validate source positions, winding, indices, normals, UVs and material ranges. Preserve hard edges, UV seams and material boundaries. Build triangle adjacency and partition spatially coherent clusters within configurable vertex and triangle limits.
- [ ] Simplify adjacent groups with a geometric error metric. Preserve shared boundaries across alternative cuts and generate parent clusters with monotonic accumulated error. Store a bounding sphere, normal cone, error, material range and child dependencies. Detect degenerate or disconnected topology.
- [ ] Pack quantized attributes and local indices into versioned compressed pages. Use a consistent decode grid on shared borders. Include checksums, dependency ranges, a permanently resident coarse root and conventional indexed LODs. Keep collision and picking proxies independent of visual page residency.
- [ ] Start with opaque static meshes and rigid instances. Route unsupported deformation, skinning, transparency and complex displacement through conventional LODs with visible import diagnostics. Preserve the source asset for future recooks.

## Runtime paths

- [ ] Traverse the hierarchy per view. Estimate projected error in pixels as `worldError × focalLengthPixels / nearestPositiveDepth` for perspective views. Account for instance scale, near-plane intersection and orthographic cameras. Add split/merge hysteresis and select a complete cut only when all required children are resident.
- [ ] Frustum-cull, reject conservative back-facing cones and use hierarchical depth for occlusion. Disable uncertain occlusion after camera cuts. Request pages by visibility and error reduction per byte. Deduplicate requests and protect pages still referenced by in-flight frames.
- [ ] **Mesh shader PC.** Dispatch visible meshlets through native mesh pipelines where device features and output limits permit. Decode cluster attributes once and emit only surviving primitives. Verify Vulkan and D3D12 capability paths separately.
- [ ] **PC without mesh shaders.** Use compute traversal, compaction and indexed indirect draws from bounded decode buffers. Share the same pages, error metric and material table. Keep this a fully tested desktop renderer.
- [ ] **Portable.** Select conventional indexed LODs on CPU when compute or indirect submission is unavailable. Use the same projected error controls. Feed stable coarse proxies to shadows and Photon Field when detailed geometry is unavailable.

## Studio and acceptance

- [ ] Show source and cooked sizes, build time, cluster overlays, selected triangle counts, per-pixel error, residency and fallback reason. Offer import presets, seam locks, maximum error, streaming budget and forced backend comparison.
- [ ] Cook a dense cliff, hard-surface vehicle shell and repeated city block. Fly from distant to close views and inspect shared edges, silhouette error, material continuity and camera-cut recovery.
- [ ] Force mesh and non-mesh paths on the same capable device and test a second PC lacking mesh shaders. Compare coverage and selected cuts. Starve the page pool, corrupt one page and teleport. Require coarse geometry to remain visible, bounded memory and no invalid draws.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
