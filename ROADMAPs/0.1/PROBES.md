# Reproducing the targeted checks

[Implementation audit](AUDIT.md) · 14 December 2026

These small programs exercise Engine operations independently of Studio. They were built in temporary projects. The road scene path below is relative to the Engine root for portability. Run each binary from that root. Keep the programs separate so a build failure in one module cannot hide working paths in another.

Use one directory per probe and place its manifest in `azora.azon` and its source in `src/main.az`. With the compiler environment from [the audit](AUDIT.md#reproduction), run the following for the chosen directory.

```sh
AZORA_SHADER_SCOPE=project bash tools/build.sh "$project" build &&
  "$project/.azora-build/$(basename "$project")"
```

## ParentProbe

Passed. A three-node cycle and self-link were rejected. Reusing the deleted parent slot did not adopt an orphan.

```json
{"project":{"name":"ParentProbe","version":"0.1.0","entry":"main.az","src":"src"},"dependencies":{"azora-ecs":{}}}
```

```azora
import std.io
import engine.ecs
func main() {
    var w: World = .()
    fin a = w.spawn()
    fin b = w.spawn()
    fin c = w.spawn()
    w.setParent(b,a)
    w.setParent(c,b)
    w.setParent(a,c)
    assert !w.getParent(a).isValid panic "cycle"
    w.setParent(a,a)
    assert !w.getParent(a).isValid panic "self"
    w.despawn(b)
    fin d = w.spawn()
    assert !w.getParent(c).isValid && d.id == b.id panic "reuse"
    println("cycle and parent reuse passed")
}
```

## TerrainProbe

Passed. Both chunks had surface levels after a cavity edit. The sign of the interior and roof samples matched the intended cut.

```json
{"project":{"name":"TerrainProbe","version":"0.1.0","entry":"main.az","src":"src"},"dependencies":{"azora-landscape":{}}}
```

```azora
import std.io
import engine.landscape.field
import engine.landscape.surface
import engine.landscape.lod
func main() {
    var f = startingField(32,32,32,1.0)
    assert f.sample(0.0,-6.0,0.0) < 0.0 panic "ground"
    fin r = f.brush("cave",.(0.0,-6.0,0.0),3.0,1.0,0.5,0.2,.(),.(0.0,1.0,0.0))
    assert r.changed && f.sample(0.0,-6.0,0.0) > 0.0 panic "air"
    assert f.sample(0.0,-1.0,0.0) < 0.0 panic "roof"
    fin a = meshChunk(f,0,0,0)
    fin b = meshChunk(f,1,0,0)
    assert a.levels.size > 0 && b.levels.size > 0 panic "chunk"
    println("cave and chunk extraction passed")
}
```

## RoadProbe

The two road-height assertions passed. The final printed value was `true`, revealing over-filtering of an open roundabout center. Run from the Engine root for the relative template path.

```json
{"project":{"name":"RoadProbe","version":"0.1.0","entry":"main.az","src":"src"},"dependencies":{"azora-engine":{}}}
```

```azora
import engine
import std.io
import engine.math
import engine.roads
import engine.ecs
import engine.scene.io
import engine.foliage.gpu
import engine.io
func main() {
    var w: World = .()
    var file = readFile("templates/dolomites-drive/dolomites.azscene")
    assert file.ok() && readScene(w,file.text(0,file.size)) > 0 panic "scene"
    file.release()
    fin net = buildRoadNetwork(w)
    fin r = roadSurfaceAt(net,-1000.0,305.4)
    assert r.found panic "pavement"
    assert foliagePaved(net,-1000.0,r.height,305.4,0.0) panic "asphalt filter"
    assert !foliagePaved(net,-1000.0,r.height-5.0,305.4,0.0) panic "vertical filter"
    fin hole = roadSurfaceAt(net,3350.0,300.0)
    assert !hole.found panic "hole"
    fin rim = roadSurfaceAt(net,3350.0,327.0)
    assert rim.found panic "rim"
    println("asphalt rejection and vertical separation passed")
    println(foliagePaved(net,3350.0,rim.height,300.0,0.0))
}
```

## WaterProbe

The ocean was detected. The preceding bare lake and river components did not register a surface. This records the current gap. A second build using just water, math and ECS with explicit imports produced the same observation.

```json
{"project":{"name":"WaterProbe","version":"0.1.0","entry":"main.az","src":"src"},"dependencies":{"azora-engine":{}}}
```

```azora
import engine
import engine.math
import std.io
import engine.ecs
import engine.water.components
import engine.water.query
func main() {
    var w: World = .()
    fin l = w.spawn()
    storageInsert<Lake>(ensureStorage(w),l,.())
    fin r = w.spawn()
    storageInsert<River>(ensureStorage(w),r,.())
    assert !waterSurfaceAt(w,0.0,0.0,0.0).found panic "unexpected hit"
    fin o = w.spawn()
    storageInsert<Ocean>(ensureStorage(w),o,.())
    fin sample = waterSurfaceAt(w,0.0,0.0,0.0)
    assert sample.found && sample.body.id == o.id panic "missing ocean"
    println("bare lake and river missed, ocean detected")
}
```

## HexProbe

Passed for six layouts, 121 coordinates per layout and six neighbors at each coordinate.

```json
{"project":{"name":"HexProbe","version":"0.1.0","entry":"main.az","src":"src"},"dependencies":{"azora-tilemap":{}}}
```

```azora
import std.io
import engine.tilemap.types
import engine.tilemap.hex
func checkHex(system: HexCoordSystem) {
    for x: Int in 0..<11 {
        for y: Int in 0..<11 {
            fin a = tilePos(x-5,y-5)
            fin p = hexFromAxial(hexToAxial(a,system),system)
            assert p.x == a.x && p.y == a.y panic "hex"
            for d: Int in 0..<6 {
                assert hexDistanceBetween(a,hexNeighborAt(a,system,d),system) == 1 panic "neighbor"
            }
        }
    }
}
func main() {
    checkHex(.Row)
    checkHex(.Column)
    checkHex(.RowOdd)
    checkHex(.RowEven)
    checkHex(.ColumnOdd)
    checkHex(.ColumnEven)
    println("six hex modes passed")
}
```

## SpriteProbe

Passed. This exercises the sprite frame lookup alone.

```json
{"project":{"name":"SpriteProbe","version":"0.1.0","entry":"main.az","src":"src"},"dependencies":{"azora-animation-core":{},"azora-animation-2d":{}}}
```

```azora
import std.io
import engine.animation.core
import engine.animation.d2
func main() {
    fin f = frameAnimation("walk",2,5,4.0,.Repeat)
    assert f.frameAt(0.25) == 3 panic "frame"
    println("sprite sampling passed")
}
```

## GridProbe

Passed after the coordinate fix. The native executable reported `9 grid round trips passed` across 576 tile centers and checked a negative coordinate for each hex layout.

```json
{"project":{"name":"GridProbe","version":"0.1.0","entry":"main.az","src":"src"},"dependencies":{"azora-tilemap":{}}}
```

```azora
import std.io
import engine.tilemap.types
import engine.tilemap.coords
import engine.tilemap.hex
func checkGrid(g: TilemapGeometry) {
    for x: Int in 0..<8 {
        for y: Int in 0..<8 {
            fin point = tileCenter(g,tilePos(x,y))
            fin p = worldToTile(g,point)
            assert p.x == x && p.y == y panic "round trip"
        }
    }
}
func checkHex(system: HexCoordSystem) {
    checkGrid(hexGeometry(system,8,8,32.0,32.0))
    fin p = hexFromAxial(hexToAxial(tilePos(-5,-3),system),system)
    assert p.x == -5 && p.y == -3 panic "negative hex"
}
func main() {
    checkGrid(squareGeometry(8,8,32.0,32.0))
    checkGrid(isoGeometry(.Diamond,8,8,32.0,16.0))
    checkGrid(isoGeometry(.Staggered,8,8,32.0,16.0))
    checkHex(.Row)
    checkHex(.Column)
    checkHex(.RowOdd)
    checkHex(.RowEven)
    checkHex(.ColumnOdd)
    checkHex(.ColumnEven)
    println("9 grid round trips passed")
}
```

## ClipProbe

Passed after the ownership and storage fixes. The executable reported `clip and sprite sampling passed`. The [integration project](../../tests/tilemap-animation/src/main.az) also samples the sprite using the wrapped player time.

```json
{"project":{"name":"ClipProbe","version":"0.1.0","entry":"main.az","src":"src"},"dependencies":{"azora-animation-core":{},"azora-animation-2d":{}}}
```

```azora
import std.io
import engine.animation.core
import engine.animation.d2
func main() {
    var c = animationClip("walk",1.0,.Repeat)
    clipEvent(c,0.2,"foot",1)
    var p = playingPlayer(take c)
    p.advance(0.25)
    assert eventFired(playerEvent(p)) panic "event"
    p.advance(1.0)
    assert p.localTime() == 0.25 panic "wrap"
    fin f = frameAnimation("walk",2,5,4.0,.Repeat)
    assert f.frameAt(0.25) == 3 panic "frame"
    println("clip and sprite sampling passed")
}
```
