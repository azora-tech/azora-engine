# Reactive UI widget catalog

[Reactive UI Builder](README.md) · [Engineering requirements](../engineering/README.md) · Experimental · May 2027

**Engine owns every reusable widget**, including state, measurement, input, accessibility, rendering and `.az` APIs. **Studio owns the palette and editing experience**, including insertion, property sheets, design-time fixtures and preview controls. Studio instantiates the public Engine widget. Keep editor code out of Engine and shared widget logic out of Studio.

Use one small implementation file per focused control or behavior, with shared foundations for focus, semantics, styling, layout and gestures. Document public properties, defaults, events and accessibility actions in source. Use typed state, signals, variants and generic item providers where appropriate. Add unit tests for every control, state transition, limit and error path. Each checkbox includes runtime behavior, Studio availability, documentation and tests.

## Implementation audit · 14 December 2026

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification. This catalog requires both public controls and Studio authoring. No full control family passed that complete gate. [Audit evidence](../AUDIT.md) distinguishes working components from editor-only UI.

- [x] Build a keyed row, column, button and text tree, attach the button action and measure the root. [Constructor tests](../../../tests/constructor-ui/) passed.
- [x] Preserve tree identity on a skipped update and remove unclaimed descendants. The same test also disposed the entire owner.
- [x] Save and reload a dock layout with floating roots and reordered tabs. [Dock tests](../../../tests/dock-layout/) passed.

[Runtime sources](../../../packages/azora-ui/src/node.az) also define a wrapping row, scroll column, icon, image and shape components. Studio text editing and platform-native dialogs are outside the reusable catalog.

## Layout and containers

- [ ] **Frame and overlay** with aligned children, clipping, child stacking, content sizing and constraints available to child layout.
- [ ] **Partial** — **Horizontal and vertical groups** with weights, spacing, baseline alignment, wrapping, reverse order, responsive direction and intrinsic sizing.
- [ ] **Partial** — **Flow layouts** in both axes with configurable line breaks, maximum items, overflow behavior and expandable hidden content.
- [ ] **Partial** — **Spacer, inset and separator** with fixed, flexible and percentage sizes, horizontal and vertical rules, indents and safe areas.
- [ ] **Partial** — **Surface, panel and card** with filled, bordered, raised, clickable, selectable and expandable variants. Support rounded corners, content colors, clipping and shadows.
- [ ] **Screen layout** with top and bottom bars, sidebar, content region, floating actions, transient messages and keyboard insets.
- [ ] **Partial** — **Split view, resizable panes and adaptive layouts** for single-column, list/detail and supporting panels. Preserve selection when width changes.
- [ ] **Custom layout and drawing region** with measurement hooks, bounds, clipping, transforms, paths, gradients, hit testing and semantic children.

## Text, images and symbols

- [ ] **Partial** — **Label and paragraph** with typography tokens, selectable ranges, line height, letter spacing, wrapping, alignment, max lines, ellipsis, auto-size and explicit overflow.
- [ ] **Rich text, link and inline content** with styled spans, annotations, inline images, keyboard activation, selection controls and accessible link labels.
- [ ] **Partial** — **Image and icon** with raster and vector assets, atlas regions, tint, crop, fit, stretch, alignment, mirroring, placeholder, loading and error states.
- [ ] **Avatar, badge and counter** with shape masks, status indicators, numeric overflow and accessible descriptions.
- [ ] **Animated image and custom graphic** with frame timing, pause and reduced-motion behavior.

## Actions and selection

- [ ] **Partial** — **Button family** with filled, tonal, outlined, raised, text-only and destructive styles, optional leading/trailing icons, busy states and repeat activation.
- [ ] **Icon button and toggle button** with stateful icon, selection, tooltip and accessible action name.
- [ ] **Floating action** in small, standard, large and extended sizes. Support label expansion and collapse.
- [ ] **Split button and grouped actions** with a primary command, overflow menu and independent focus targets.
- [ ] **Checkbox** with checked, unchecked and mixed states, group aggregation and label activation.
- [ ] **Radio selection** with exclusive groups, optional empty selection, keyboard traversal and disabled options.
- [ ] **Switch** with drag and tap activation, optional thumb icon, pending state and label.
- [ ] **Segmented controls** with single and multiple selection, equal or intrinsic widths and shared borders.
- [ ] **Chips** for actions, filters, input tokens and suggestions, including removable items, leading icons and selected states.

## Forms, editing and pickers

- [ ] **Text input** in minimal, filled and outlined styles. Provide single-line and multiline editing, label, placeholder, help, required indicator, error, prefix, suffix, icons, length limits and counters.
- [ ] **Text editing services** with caret, selection handles, word navigation, clipboard, undo/redo, composing text, keyboard type, next/done actions, focus transfer and read-only state.
- [ ] **Password field** with masked rendering, controlled reveal and exclusion of sensitive values from logging, history previews and accessibility summaries.
- [ ] **Numeric input and stepper** with signed and decimal values, units, locale-aware parsing, increments, bounds and invalid intermediate text.
- [ ] **Slider and range slider** with continuous and discrete steps, ticks, value labels, keyboard increments, minimum separation and drag completion events.
- [ ] **Dropdown selector and editable combo box** with option groups, filtering, type-ahead, empty results, clear selection and anchor positioning.
- [ ] **Search field and expanded search panel** with suggestions, history, clearing, delayed queries, loading, cancellation and keyboard selection.
- [ ] **Date, date range and calendar** with typed input, selectable days, year navigation, locale, leap-year handling, minimum and maximum dates.
- [ ] **Time picker and time input** with dial and numeric editing, 12/24-hour modes, minute precision and invalid-value feedback.
- [ ] **Form container** with field validation, touched and dirty state, submit/reset, pending requests, error summary and focus on the first invalid field.

## Collections, scrolling and navigation

- [ ] **Partial** — **Scroll containers** for both axes with nested scrolling, inertia, overscroll policy, scrollbars, wheel input, programmatic positioning and restoration by item key.
- [ ] **List and list item** with one to three text lines, leading/trailing content, dividers, selection, swipe actions, reorder and sticky section headers.
- [ ] **Virtual lists, grids and staggered grids** with stable keys, variable sizes, spans, prefetch, sparse updates, pinned items and bounded offscreen memory.
- [ ] **Horizontal and vertical pager** with snapping, page indicators, adjacent-page preload, direct navigation and drag cancellation.
- [ ] **Carousel** with variable item widths, center alignment, snapping, keyboard movement, masks and accessible positions.
- [ ] **Tree and data table** with expansion, headers, sorting, column sizing, row selection and keyboard focus.
- [ ] **Top bar, bottom bar and toolbar** with compact, centered, expanded and collapsing states, actions, overflow and contextual selection.
- [ ] **Fixed and scrollable tabs** with active indicators, keyboard movement, badges and optional synchronized page content.
- [ ] **Navigation bar, side rail and drawer** with modal, dismissible and permanent forms, selected destinations, nested routes and adaptive presentation.
- [ ] **Navigation host** with back stack, back action, state restoration, deep links, transition cancellation and per-screen focus history.

## Overlays, feedback and motion

- [ ] **Popup, dropdown menu and context menu** with anchored positioning, nested items, separators, shortcuts, hover delay, edge avoidance and outside dismissal.
- [ ] **Tooltip** in plain and rich forms, available on hover, focus and long press, with dismissal timing and optional action.
- [ ] **Dialog and alert** with title, icon, body, custom content, confirm/cancel, keyboard focus containment, close policy and restoration.
- [ ] **Bottom and side sheets** with modal and persistent modes, drag stops, scrim, nested scrolling, safe-area handling and back dismissal.
- [ ] **Transient message and persistent banner** with queue, priority, optional action, timeout, dismissal and accessible announcement.
- [ ] **Linear and circular progress** with determinate, indeterminate, buffered and paused states, plus a loading placeholder and refresh indicator.
- [ ] **Pull to refresh, swipe to dismiss and drag/drop** with thresholds, cancellation, disabled targets, undo feedback and non-pointer alternatives.
- [ ] **Visibility, size and content transitions** with interruption, crossfade, spring or timed curves, shared element movement and reduced-motion alternatives.

## Shared state and interaction tests

- [ ] Publish a runnable catalog with one `.az` example per widget and a corresponding editable Studio instance. Show default, hover, pressed, focused, selected, disabled, busy, error, empty and read-only states wherever meaningful.
- [ ] Exercise mouse, touch, stylus, keyboard, controller and assistive actions through the same command paths. Check focus order, pointer capture, double taps, long press, drag cancellation, nested gestures, escape and back.
- [ ] **Partial** — Verify explicit and externally bound state, stable identity after reorder, cleanup after removal, one event per action, no events from disabled controls and recovery from missing or invalid values.
- [ ] Test zero and unbounded constraints, tiny screens, high DPI, 200% font scaling, bidirectional text, multiline input, emoji, missing fonts, safe areas, orientation changes and on-screen keyboards.
- [ ] Check semantic role, readable name, current value, available actions, focus indication, contrast, minimum touch area and reduced motion. Verify with platform accessibility services on actual targets.
- [ ] Capture layout bounds, hit regions, keyboard routes, screenshots and semantics trees. Compare the public runtime example with Studio preview and exported builds. Measure idle updates, rapid value changes and a virtual collection of 10,000 rows.
