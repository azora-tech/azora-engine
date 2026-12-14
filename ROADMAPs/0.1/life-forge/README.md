# 05 · Life Forge

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Experimental** · [Anatomy](../../../packages/azora-life-forge/src/anatomy.az) · [Rig, IK, skin and speech](../../../packages/azora-life-forge/src/) · [Animation](../../../packages/azora-animation-3d/src/)

**Baseline.** Generated human, animal and creature bodies, custom joint hierarchies, keyed poses, two-bone IK, skin corrections, wardrobe, secondary motion and speech provide a starting point. The existing native editor can preview and key rig controls.

**Related work** · [Full ECS with Relations](../ecs-relations/README.md) · [Movie Maker](../movie-maker/README.md) · [Sky Atmosphere and Weather](../sky-weather/README.md) · [Procedural Audio](../procedural-audio/README.md)

**Studio starting point** — `azora-studio/native/src/forge.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Partial** · **Studio — Partial** · [Test record and scope](../AUDIT.md)

Engine `Anatomy` provides human, animal and creature presets. The rig uses the acyclic ECS hierarchy. Custom controls extend the presets. The tested solver and existing skin corrections do not provide general weight painting or role-based retargeting. The parent probe verified rejection of self-links and a three-node cycle.

Studio `forge.az` and `sam.az` expose key editing, a rig timeline, expressions, wardrobe and playback. The assembly test inspected the saved scene. Arbitrary skin import and a complete dope sheet remain open.

**Main gap** — Arbitrary body plans, weight authoring and retargeting.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Pose individual skin joints, isolate facial controls and restore the prior pose. [Forge tests](../../../tests/forge/) also checked two-bone IK limits, speech timing and scene serialization.
- [x] Create a generated figure, add an imported character, edit IK, copy and paste a keyed pose, undo, redo and save. Studio's native assembly test passed these operations.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** body generation, joint constraints, skinning, retargeting, animation sampling and speech.
- [ ] **Partial** — **Studio owns** rig tree, pose tools, weight brushes and timeline gestures.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `body_plan.az`, `joint_limits.az`, `skin_weights.az`, `clip_sample.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover empty rigs, cyclic attachments, unreachable targets, unmapped bones and clip endpoints. Add a regression test for every fix.

## Open body plans

- [ ] **Partial** — Let users start from an empty root, an imported skin or a preset.
- [ ] **Partial** — Model attachment sockets, chains, mirrored and radial groups, arbitrary limb counts, wings, tails, fins, tendrils, shells and soft controls.
- [x] Keep the transform hierarchy acyclic.
- [ ] Use separate constraints for closed mechanisms.
- [ ] **Partial** — A head, spine and pair of legs must all be optional.

## Rigging

- [ ] **Partial** — Store bind pose, local axes, joint limits, semantic roles and stable bone IDs.
- [ ] Generate editable initial weights from capsules and proximity.
- [ ] Paint, normalize, mirror and lock influences.
- [ ] Validate unweighted vertices, singular transforms and unsupported palettes.
- [ ] Preview deformation before replacing a bind pose.

## Motion

- [ ] **Partial** — Add multi-bone chain solving, reach limits, pole controls, foot or tip pinning, spline chains and procedural phase offsets.
- [ ] **Partial** — Blend authored clips, additive facial poses, locomotion, secondary motion and environmental reactions in a documented order.
- [ ] Retarget by explicit role mapping, with rest-pose correction and unmapped-track warnings.

## Studio

- [ ] **Partial** — Combine skeleton and mesh views with symmetry tools, pose library, dope sheet, curve editor, onion skinning, looping, root-motion extraction and speech timing.
- [ ] **Partial** — Reuse clips in Gameplay and Movie Maker.
- [ ] Lower update frequency and bone count at distance while preserving attachment points.

## Acceptance

- [ ] **Partial** — Build a speaking biped, a quadruped, a six-legged creature, a limbless swimmer and a radial organism without adding engine enums.
- [ ] **Partial** — Animate each, retime a clip, change proportions, export and reopen.
- [ ] **Partial** — Check joint limits, normalized weights, stable keys, root motion and pose restoration after preview.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
