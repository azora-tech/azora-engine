# TileMap

[2D roadmap](../../ROADMAPs/0.1/2d/README.md) · [Geometry](src/coords.az) · [Layers](src/map.az) · [Tile entities](src/ecs.az)

The Engine owns coordinates, tile data, drawing, collision and ECS synchronization. Studio owns brushes, selection, undo history and the TileSet and TileMap editing surfaces. Game code can use the package without Studio.

## Data and ownership

- A map keeps independent geometry. Use the origin, anchor and size setters to refresh cached bounds. `worldToTile` returns signed lattice coordinates. Use `pickTile` to distinguish out-of-map picks from valid cells.
- Layers match the map dimensions. Adding a layer transfers its cell planes. `layerAt` and `tilemapFindLayer` return snapshots. Use `tilemapLayerIndex` for repeated lookups and mutate the original layer through the map.
- Static tiles occupy cell arrays. Interactive cells can bind an entity. Spawn writes through immediately. Synchronize appearance after component edits and sweep dead handles after despawns.
- [Tile animation](src/anim.az) resolves the displayed frame from the clock. [Atlas lookup](src/atlas.az) maps global indices to sheet-local indices. [Layer loading](src/load.az) supports CSV and fixed-width little-endian cells.

## Verification

Run `bash tests/qualify-tilemap-animation.sh` from the Engine root. The [native runner](../../tests/qualify-tilemap-animation.sh) links the Engine runtime for the byte and CSV tests. The ECS checks run inside a [native project](../../tests/tilemap-animation/src/main.az) so global entity handles are initialized as in a game.

- [x] Round-trip square, diamond, staggered and six hex layouts. Check negative parity, fractional origins, custom anchors, empty maps, culling and resize.
- [x] Verify layer growth, stable ordering, removal, independent snapshots, sparse planes, chunk occupancy and off-map edits.
- [x] Exercise single and multiple sheets, animation bindings, all eight mirror combinations, packed cell widths, truncated input and CSV round trips.
- [x] Test camera transforms, parallax, collision sweeps, one-way platforms, rays, sliding and tile traits.
- [x] Exercise ECS spawn, appearance updates, visibility, despawn and stale handle cleanup in the integration project.
- [ ] Validate rendered output on the target GPUs and compare saved Studio brush edits with runtime results.

The macOS arm64 run on 14 December 2026 passed 55 TileMap unit tests and 6 Physics 2D unit tests. The [audit](../../ROADMAPs/0.1/AUDIT.md#test-record) records the animation and integration results separately.
