# 19 · Reactive UI Builder

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Experimental** · [UI components](../../../packages/azora-ui/src/node.az) · [UI runtime](../../../packages/azora-ui/src/) · [Reactive state](../../../packages/azora-ui/src/reactive.az) · [Design](../../../proposals/REACTIVE_ECS_UI.MD)

**Baseline.** Azora has keyed UI updates, ECS UI components, revision observers, layout, paint and a declarative UI template. The release goal is a visual Studio builder that shares the runtime model with declarative `.az` UI.

**Related work** · [Platforms and Renderers](../platforms/README.md) · [Full ECS with Relations](../ecs-relations/README.md) · [Gameplay](../gameplay/README.md) · [AI Driven Agent Workflow](../ai-agent-workflow/README.md)

**Studio starting point** — `azora-studio/native/src/ui.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Partial** · **Studio — Missing** · [Test record and scope](../AUDIT.md)

Engine `node.az`, `systems.az` and `reactive.az` contain reusable controls, measurement, hit testing, scrolling and revision tracking. Layout primitives are usable from code. The widget inventory remains incomplete.

Studio `ui.az`, `panels.az` and `forge.az` use UI primitives to build the editor. No end-user canvas, editable UI asset format, binding picker or widget gallery was located. Studio's own controls are excluded from runtime widget counts.

**Main gap** — Visual document builder, complete widget library and binding editor.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Construct rows, columns, actions and text. Skip unchanged revisions, preserve keyed identities, remove stale children and dispose the tree. [Constructor UI](../../../tests/constructor-ui/) passed.
- [x] Persist dock layouts and floating windows and reorder tabs. [Dock layout](../../../tests/dock-layout/) passed. See the [widget assessment](widgets.md) for per-family gaps.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** widget implementations, layout, state, input, accessibility semantics, drawing and data binding.
- [ ] **Studio owns** canvas, palette, inspector, binding picker, design previews and document editing.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `node_key.az`, `measure.az`, `focus_route.az`, `text_edit.az`, `binding_eval.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover duplicate keys, zero constraints, long text, focus loss, disabled controls and disposed subscriptions. Add a regression test for every fix.

## Widget library

- [ ] **Partial** — Implement the complete [widget catalog and interaction checklist](widgets.md) in Engine. Include layout containers, text, images, drawing, buttons, selection, editing, search, pickers, scrolling, virtual collections, navigation, dialogs, sheets, feedback and motion.
- [ ] Expose every public control through the Studio palette with live states, editable parameters, event bindings and a runnable `.az` example. Verify equivalent behavior in the preview and exported project.
- [ ] Test accessibility, keyboard and controller focus, touch gestures, text entry, responsive sizing, themes and cleanup for every applicable widget.

## Authoring model

- [ ] Store a versioned UI document with stable node keys, ordered children, layout modifiers, theme tokens, bindings, action IDs, accessibility metadata and reusable component instances. Map hierarchy to ECS relations without creating two independently writable parent lists.
- [ ] **Partial** — Provide rows, columns, flow, stack, scrolling, text, image, icon, button, toggle, slider, text input, progress, modal and virtualized list controls. Define min/max constraints, intrinsic sizing, weight, alignment, padding, clipping, safe areas and high-DPI rounding.
- [ ] **Partial** — Support theme inheritance, local overrides and interaction states for normal, hover, pressed, disabled, focused and selected. Preview localized strings, missing glyphs, right-to-left layout, long labels and large text.
- [ ] **Partial** — Expose typed bindings to component fields, resources, derived values and signals. Validate type conversions, missing recipients and binding cycles. Map user actions to project `.az` handlers through stable symbols. Keep arbitrary code in user-owned modules. Generate only clearly owned adapters and source mappings.

## Runtime and Studio

- [ ] **Partial** — Reconcile keyed nodes under their parent. Preserve focus, text selection, scroll and animation when siblings move. Dispose observers, effects and pointer captures exactly once when nodes disappear. Define how unresolved streamed targets display fallback values and reconnect.
- [ ] **Partial** — Observe revisions per dependency. Batch changes, update affected subtrees and distinguish layout, style, text and paint dirtiness. Cache measured text, glyphs and draw batches. Bound reactive update loops and diagnose repeated writes from a binding.
- [ ] **Partial** — Route pointer, touch, keyboard and controller through hit testing, capture, focus traversal and modal ownership. Support IME composition, text selection, clipboard, semantic role, label, value and focus announcements through platform adapters.
- [ ] Build a canvas with device presets, rulers, snapping, layer tree, inspector, reusable component library, theme editor, binding picker, live data simulator and focus-order preview. Add source navigation, undoable drag/drop, responsive resize and a runtime preview using the actual layout engine.

## Acceptance

- [ ] Recreate a menu, settings modal and live vehicle HUD. Bind speed, seat state and a checkpoint list to ECS. Reorder keyed rows while editing a field and verify focus follows the correct item.
- [ ] Change one speed value 1,000 times and record updated nodes, layout work and allocations. An idle screen should do no structural work. Scroll 10,000 rows with a bounded visible pool.
- [ ] Test touch safe areas and rotation, controller-only navigation, keyboard focus, browser resize and a missing data source. Save, reopen and run packaged. Compare text bounds and hit rectangles. Extend [retained UI](../../../tests/retained-ui/) and [constructor UI](../../../tests/constructor-ui/) coverage.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
