# 03 · Road System

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Experimental** · [Geometry and queries](../../../packages/azora-roads/src/roads.az) · [Grading](../../../packages/azora-roads/src/grading.az) · [Current vegetation test](../../../packages/azora-foliage/src/gpu.az) · [Road design](../../../proposals/ROADS.MD)

**Baseline.** `SplineRoad` and ordered `RoadPoint` children define the road. `RoadJunction` covers T, crossroads and roundabout presets. The engine already builds bridge geometry, grades heightfields, shares paved triangles with vehicle contact and buckets road spans. `foliagePaved` tests lateral span distance and circular junction regions with a vertical tolerance. The next step is a connected, editable network with exact coverage and local rebuilds.

**Related work** · [Non-Heightfield Terrain](../terrain/README.md) · [Vehicle System](../vehicles/README.md) · [Foliage and Vegetation Builder](../vegetation/README.md) · [Procedural Generation](../procedural-generation/README.md) · [World Partition](../world-partition/README.md)

**Studio starting point** — `azora-studio/native/src/worldtools.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Partial** · **Studio — Partial** · [Test record and scope](../AUDIT.md)

Engine `buildRoadNetwork` builds spans and triangles. `gradeRoadTerrain` grades the heightfield against those spans. A terrain edit driving a constrained road re-solve was not confirmed. `foliagePaved` also rejected the open roundabout center at rim height. Its circular approximation loses the planting island.

Studio `worldtools.az` provides placement commands, `junctionSnap` and terrain picking. Inspection found no lane movement editor, longitudinal solver, tunnel workflow or signal phase editor. Existing signal geometry does not establish traffic logic.

**Main gap** — Lane graph, tunnel excavation and reversible local updates.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Generate T-junction, crossroads and roundabout surfaces with an open island. [World driving](../../../tests/world-driving/) checked all three, second-lane coverage and asphalt contact.
- [x] Keep a bridge deck driveable above the ravine. The same test cast from above and below and measured at least 20 m of separation.
- [x] Filter vegetation at road height and preserve a point 5 m below it. The road probe passed on the Dolomites asphalt sample.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** curve sampling, network topology, grading, clearance solving, signals, masking and contact.
- [ ] **Partial** — **Studio owns** spline handles, cross-section panel, junction editing and warning navigation.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `arc_length.az`, `lane_graph.az`, `junction_patch.az`, `grade_solver.az`, `coverage.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover coincident knots, invalid widths, grade conflicts, stacked crossings and old mask removal. Add a regression test for every fix.

## Network and road profiles

- [ ] Store persistent nodes, directed edges, lane sections and lane connectors. Give each edge a horizontal spline, vertical profile, cross-section template, material slots, speed, design constraints and independent ranges for structures. Preserve IDs across resampling. Splitting or merging returns an ID and station remap for attached objects.
- [ ] Import legacy lane counts into explicit forward and reverse lanes. Map `isBridge` to a full-length bridge range. Preserve old junction transforms and expose ambiguous connections for review. Keep legacy scenes readable during migration.
- [ ] **Partial** — Parameterize by arc length. Cache station-to-curve lookup and a transported local frame. Subdivide on chord error, heading change, grade break, bank change and lane-width interpolation error. Pin section boundaries, junction mouths and structure ends. Prevent flipped frames at vertical tangents and discontinuities at closed loops.
- [ ] **Partial** — Represent lane direction, type, width curve, height, camber, surface, friction, access, predecessor and successor. Support travel, turn, parking, cycle and bus lanes, median, shoulder, verge, curb and sidewalk. Add tapers, widening, crown, crossfall, superelevation and transition length. Derive UVs, dash phase and repeated props from continuous station.
- [ ] **Partial** — Generate paved strips, marked boundaries, curb risers, gutters, sidewalk ramps, barriers and retaining walls. Separate visual paint from solid contact. Give each wheel hit a surface ID, wetness, lane, station, lateral offset and friction. Query nearby geometry in 3D so a vehicle beneath an overpass stays on the lower road.

## Intersections, junctions and traffic controls

- [ ] Detect candidate crossings with a spatial index and refine them against the curves. Test vertical separation, structure type and explicit connection intent. Offer snap, connect, split, merge or grade separation. Never create an at-grade turn just because two splines overlap in plan view.
- [ ] **Partial** — Build T, Y, X, skewed and multi-arm intersections, roundabouts, merges, diverges and ramps from ordered approaches. Trim each approach at a solved mouth. Fit tangent curb returns to requested radii, interpolate elevations and triangulate the central polygon with islands as holes. Reuse shared boundary samples to avoid cracks or overlapping asphalt.
- [ ] Generate permitted lane movements using direction, lane type and turn restrictions. Expose draggable connector handles, turning envelopes, priority, stop/yield rules and pedestrian crossings. Validate missing successors, impossible radii, disconnected islands and conflicting paths. Keep roundabout circulation and entries explicit.
- [ ] **Partial** — Derive stop lines, zebra markings, arrows, sign placement and signal heads from the solved geometry. Support manual overrides anchored to lane and station. Run signal groups on fixed ticks with green, amber, all-red and pedestrian intervals. Reject incompatible greens using a movement conflict matrix. Publish the same aspect to rendering, scripts and driver logic.
- [ ] Provide lane sampling, nearest compatible lane, look-ahead curvature, route cost, signal state and next legal movement to gameplay. Stream compact boundary connectivity even when detailed meshes are absent.

## Landscape adaptation, bridges and tunnels

| Segment policy | What a landscape edit can change | What must remain stable |
|---|---|---|
| Follow terrain | Resample the selected underlying surface, smooth grade and recompute cut/fill | Plan alignment, explicit height pins, minimum radius and grade limits |
| Designed profile | Refit shoulders, embankments, cuts, retaining walls and drainage | Authored elevation and banking unless the designer accepts a proposed change |
| Bridge | Recast abutments and pier foundations, update clearance warnings | Deck profile, open ground and water beneath the span |
| Tunnel | Recompute portal seams, overburden, swept excavation and exposure warnings | Interior clearance, lining and driveable profile |
| Free-standing | Revalidate intersections and attachments | Absolute control points even without a landscape |

- [ ] **Partial** — **Solve once against upstream terrain.** Read base terrain and selected upstream layers with the road's own grade excluded. Solve heights and vertical curves subject to max grade, grade change, locked points, approach continuity and clearances. Write a reversible cut/fill layer with falloff. Never feed that result back into the same solve. Report contradictory pins with station ranges and keep the last valid network.
- [ ] **Partial** — **Bridge tools.** Define spans, deck depth, parapets, expansion joints, pier spacing and editable support exclusions. Cast to the selected ground layer, avoid lanes and channels beneath, validate headroom and expose unsupported spans. Blend approaches into abutments without filling the valley.
- [ ] **Tunnel tools.** Sweep an editable clearance profile along the road, subtract the bore from the SDF and generate lining, drainage, lighting sockets and portals. Convert a local heightfield region to a volume when a roof is required. Preserve terrain above the bore. Test portal collision, light leaks and double surfaces. Flag exposed roofs after erosion.
- [ ] **Assistance.** Highlight excessive grade, insufficient cover, earthwork volume and clearance conflicts in a longitudinal profile. Offer candidate cut, bridge and tunnel intervals with estimated costs. Preview changes and preserve manually locked spans. Report infeasibility instead of silently moving a locked road.

## Vegetation exclusion is part of the road build

- [ ] **Partial** — Derive exact coverage from final paved triangles, junction polygons, crossings, sidewalks and configured shoulders. Preserve holes for medians and planting islands. Rasterize tile-local signed edge distance, surface identity and vertical intervals. Keep exact triangle tests at ambiguous edges or stacked levels.
- [ ] **Partial** — Store brush strokes and generated densities independently. For painted, scattered and manually placed vegetation, apply the same final exclusion test after jitter and surface projection. Reject roots inside protected surfaces. Expand the margin by species footprint and expected wind displacement so blades and low branches cannot cross the asphalt edge.
- [ ] **Partial** — Use a vertical clearance test for elevated roads and tunnel surfaces. Permit low plants below a tall bridge and grass on a tunnel roof. Exclude plants colliding with piers, portals, road cuts or the swept traffic envelope. Show suppressed manual instances and the reason in Studio.
- [ ] Refresh both old and new footprints after edits, widening, lane deletion, undo or streaming. Share the coverage revision across CPU placement, GPU culling, shadows, far impostors and procedural generation. Remove or move a road and the original paint must reappear with the same seed.

## Incremental build and editor experience

- [ ] Map terrain tiles to nearby road intervals, junction dependencies and downstream consumers. Expand old and new bounds by grading width, interpolation support, prop reach and plant margin. Propagate a grade change until a fixed boundary or a verified unchanged profile. Include opposite cell borders and affected junction arms.
- [ ] During a drag, coalesce jobs per affected region and show a low-resolution preview with provisional suppression. At commit, build geometry, grade, collision, lane graph, masks and prop batches off the editor thread. Publish dependent outputs as one revision. Keep vehicles on the previous valid surface until the swap, then remap by lane ID and station or issue a safe-stop event.
- [ ] **Partial** — Cache per-section geometry by profile and curve hashes. Index junctions as well as spans. Batch props and markings by material and cell. Preserve border samples across LODs, retain near-field contact independently of camera LOD and avoid rebuilding static triangles during steady driving.
- [ ] **Partial** — Studio needs plan, cross-section and elevation views linked by station, editable spline tangents, snapping, road presets, lane strip editor, junction movement editor, signal phase preview, structure handles and a drive-from-here command. Add repeaters for guardrails, fences, lamps, signs and bollards with automatic gaps at openings.
- [ ] Show dirty area, dependency edges, rebuilt metres, queued and cancelled jobs, preview latency, commit time, draw calls, triangle counts, query cost and excluded plants. Selecting a warning frames its location.

## Road acceptance suite

- [ ] Run all five fixtures in native Studio and in a packaged build. Save per-fixture captures, surface hits and generation IDs.

| Fixture | Action | Required observation |
|---|---|---|
| Mountain pass | Raise and lower ground across a hairpin, then lock a grade and repeat | Conforming sections update, pins hold, no feedback drift across ten rebuilds, distant sections retain their hashes. |
| Urban block | Drive every permitted turn at skewed T, X and Y intersections, a multi-lane roundabout and a merge | Continuous contact and markings, valid lane links, no conflicting green movements or coplanar pavement. |
| Stacked crossing | Drive over and under a bridge, then through a tunnel crossing a cell seam | Correct deck selection, intact roof, no false turns, no terrain plug and no missed wheel contact. |
| Painted meadow | Paint maximum density before and after creating roads, widen a junction, move it and undo | Zero protected-surface intrusions in instance tests and rendered views, including wind, shadows and distant LODs. Eligible plants survive below the bridge and above the tunnel. |
| Editing under load | Drag one point repeatedly while cells stream, cancel, undo and reopen | No obsolete revision becomes visible. Final output matches a clean rebuild. Unrelated tiles receive no work. |

- [ ] **Proposed performance test.** Cook 100 km of roads with 200 junctions in a partitioned world. Edit a 100 m section between pinned boundaries. Target p95 first preview under 50 ms, committed local rebuild under 250 ms and main-thread publication under 2 ms on the reference desktop. Increase the remote network tenfold with the active set fixed. Track candidate counts and require zero scans of remote junctions per plant. Record worst-case propagation separately for an unconstrained mountain profile.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
