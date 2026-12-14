# Azora Engine

A native game engine and app framework written in **Azora**. The LLVM
backend compiles the game and engine to native code. macOS defaults to Metal.
Windows, Linux and Android use Vulkan. Browser projects use Engine WASM and
Azora-provided WebGL shaders.

The engine is a **workspace of Azora packages**. Every subsystem is
its own package under `packages/`, each with a `package.azon` manifest declaring
its dependencies and the native frameworks it links. The `azora-engine` facade
re-exports them all, so a game just writes `import engine`.

```
┌──────────────────────────────────────────────────┐
│  your project (src/*.az)     import engine        │
│                                                   │
│  packages/azora-engine  (facade + DefaultPlugins) │   Azora language
│  packages/azora-app     Plugin / GameSystem / App │
│    ├─ azora-core/ecs/jobs   ECS, jobs, decorators │
│    ├─ azora-platform/       Window, events, input │
│    ├─ azora-gpu/            Render passes, text   │
│    ├─ azora-objc/           Device bindings       │
│    └─ azora-math/ui/render/shaders/input/…        │
├──────────────────────────────────────────────────┤
│  azpm resolves .azon → azora compiler → LLVM IR   │
│                       → clang → native binary     │
├──────────────────────────────────────────────────┤
│  Native bindings and memory access               │
│  Metal via Objective-C or Vulkan via C           │
└──────────────────────────────────────────────────┘
```

The same Azora code schedules render passes, submits geometry and particles,
and binds materials on both native backends. During staging, the Vulkan
build overlays package files from `vulkan/` onto `src/`. The Metal bindings
use Objective-C and CoreText. The Vulkan driver in `runtime/src/vulkan/`
uses SDL2 on desktop and NativeActivity on Android.

English speech synthesis uses [Flite 2.2](runtime/voice/README.md), built offline as a separate static library. The adapter returns PCM and phoneme data. The Azora audio mixer controls playback and Life Forge maps those phonemes to mouth shapes.

## Layout

| Path                       | Contents                                                    |
|----------------------------|-------------------------------------------------------------|
| `workspace.azon`           | Package workspace manifest (members, version)               |
| `packages/azora-engine/`   | Facade: re-exports every package + `DefaultPlugins`         |
| `packages/azora-app/`      | `Plugin` / `PluginGroup` / `GameSystem` specs + the `Engine` builder |
| `packages/azora-platform/` | Window, event pump, input, frame lifecycle            |
| `packages/azora-gpu/`      | Shared GPU resources, render passes, drawing and text                 |
| `packages/azora-render/`   | Cameras, meshes, materials, render queues (+ WebGL)         |
| `packages/azora-{ui,input,audio,physics,ecs,jobs}/` | UI/text, input, audio, physics, ECS, jobs |
| `packages/azora-{objc,math,shaders,core}/` | objc FFI, math, shader sources, ECS/decorator core |
| `packages/<pkg>/package.azon` | Per-package manifest: dependencies + native frameworks   |
| `runtime/`                 | Native bindings, Vulkan driver and offline speech library                       |
| `templates/*`              | Project templates (app, game, tetris, runner, …)            |
| `tools/azpm.py`            | Package resolver: reads `.azon`, computes the dep closure + link set |
| `tools/azon.py`            | AZON (Azora Object Notation) reader used by azpm            |
| `tools/build.sh`           | Compiles+links a project to a native executable (via azpm)  |
| `tools/package.sh`         | Assembles the installable library bundle (`dist/*.azlib`)   |
| `library.json`             | Library manifest read by Azora Studio (templates + variants)|

## Native rendering

Use Bash, Python 3, a current Azora compiler with LLVM and shader support, and
its matching standard library. If needed, set `AZORA_COMPILER_BIN` and
`AZORA_STDLIB` to absolute paths. From the engine root, run

```sh
bash tools/build.sh templates/third-person run
```

- **Linux and Windows x64** require Clang, pkg-config packages `sdl2` (2.0.18+)
  and `vulkan`, and `glslangValidator`. On Windows use a MinGW-compatible
  Clang environment with Bash, such as MSYS2, and put SDL2.dll on PATH or
  next to the executable. On Linux install a TrueType font such as DejaVu Sans.
  Set `AZORA_FONT` to choose another trusted font file.
- **macOS** uses the Xcode Metal tools. To exercise Vulkan, install SDL2,
  pkg-config, glslang, a Vulkan loader and MoltenVK, then prefix the command
  with `AZORA_RENDERER=vulkan`. Configure `VK_DRIVER_FILES` if needed.
- **Android arm64** requires SDK platform and build tools, an NDK with
  native_app_glue, a JDK, and host glslangValidator. Set `ANDROID_HOME`
  to the SDK root. Set `ANDROID_NDK_HOME` to override NDK discovery.

```sh
AZORA_TARGET=android bash tools/build.sh templates/third-person build
```

The Android build produces a locally signed debug APK in
`templates/third-person/.azora-build/vulkan-android/third-person.apk`.
Use `run` with an attached adb device to install and launch it. Use
`release` for an unsigned `aligned.apk` and set `AZORA_ANDROID_PACKAGE`
to customize the application ID. Android requires API 29+ and Vulkan.
Only arm64 is packaged. The first touch also drives the mouse. Games can use
`App.hasTouch()` and `App.touchIn(x, y, width, height, edge)` for independent
held contacts or press edges. `App.touchAxisX(x, y, width, height, travel)`
captures the oldest held finger that started inside the rectangle. It
returns a value between -1 and 1 relative to the center, clamped at
`travel` pixels on either side. Set `project.androidOrientation` in azora.azon
to `sensorLandscape` for games that use a landscape HUD.

Android's default `performance` profile requests 120 Hz where supported.
It caps the short edge at 720 pixels and scales touch coordinates with the
swapchain. It uses an analytic sky, a 768-pixel nearby shadow cascade and
direct rendering when no scene effect needs a separate pass. Build with
`AZORA_ANDROID_PROFILE=quality` for the native window resolution and the
desktop lighting and temporal path. `AZORA_ANDROID_SHORT_EDGE` overrides the
pixel cap (0 disables it) and `AZORA_ANDROID_OPTIMIZE` overrides `-O3`.
The frame counter measures the game's frame loop. Actual display cadence
depends on the device, scene and thermal state.

Desktop Vulkan outputs live in `<project>/.azora-build/vulkan-<target>/`.
Keep the cooked `shaders/` beside the executable and launch from the game
data directory. For cross builds, set `AZORA_TARGET=linux` or
`AZORA_TARGET=windows` and point `AZORA_CLANG` at a compiler wrapper that
supplies the matching target, sysroot, SDL2 and Vulkan. Windows and desktop
cross builds use the speech adapter only when given `AZORA_VOICE_LIB`, an
archive built for the target.

The runtime negotiates the highest version available to the loader and
GPU, from Vulkan 1.4 down to 1.0. Vulkan 1.0 requires VK_KHR_maintenance1.
Every device needs graphics, compute, independent blending and a
transfer-destination swapchain for windowed rendering. Portable SPIR-V 1.0
works across these levels. For testing, cap the API version with
`AZORA_VULKAN_MAX_VERSION=1.2`.
The driver waits for the previous frame before reusing shared CPU buffers.
Studio's embedded Metal view is separate from the standalone Vulkan window.

Run `bash tests/qualify-vulkan.sh` with a hardware or software Vulkan driver
to check the render stages, compute particles, game loop and a nonblank
readback from the third-person scene. For individual desktop tests, use

```sh
export AZORA_RENDERER=vulkan AZORA_HEADLESS=1
bash tools/harness.sh tests/particles
bash tools/harness.sh tests/render-stages
AZORA_FRAME_LIMIT=6 AZORA_CAPTURE="3:$PWD/frame.png" bash tools/build.sh templates/game run
```

## Shader builds

Azora shader modules are `.az` files with `@Execution("GPU")` before the module
declaration. To cook Engine shaders and the materials in a project, run the
following with the Azora compiler and target toolchains available.

```sh
bash tools/shader-cook.sh /path/to/project /path/to/output metallib spv dxil
```

The cooker uses Apple's Metal tools, glslang for SPIR-V and DXC for DXIL. Native
macOS builds load the cooked `.metallib` files. `AZORA_SHADER_SCOPE=project` limits
cooking to project materials, and `AZORA_SHADER_SCOPE=engine` cooks the Engine
shader libraries. The Vulkan build runs `tools/vulkan-shaders.py` after
cooking SPIR-V. It packs stage-specific descriptor bindings and sampler
settings with each entry point in a `.vk` file. Keep the corresponding
`.spv.stamp` and `.spv.stamp.bindings` files alongside those entries.

## Application structure

`import engine` pulls in the whole engine. A game builds an `Engine`, adds the
standard `defaultPlugins()` (window + input + render + UI) plus its own `Plugin`,
and runs. A `Plugin.build` registers `GameSystem`s that run each frame; systems
dispatch dynamically through Azora `spec` trait objects.

```azora
import engine

// A system carries its own state; run() is called every frame.
pack Scene {
    var cam: Camera
    var cube: Mesh
    var ready: Bool
}
impl GameSystem for Scene {
    func run(app: mut ref App) {
        mut ref self ->
        if !self.ready { self.cube = app.meshCube(1.0); self.ready = true }
        self.cam.update(app, app.deltaTime(), 5.0, 1.8)
        app.applyCamera(self.cam)
        app.drawMesh(self.cube, mat4RotationY(app.timeNow()), 0.9, 0.5, 0.2)
    }
}

pack GamePlugin
impl Plugin for GamePlugin {
    func name(): String { ref self -> return "GamePlugin" }
    func build(engine: mut ref Engine) {
        mut ref self ->
        engine.addUpdateSystem(Scene(cameraDefault(), Mesh(0L, 0), false) as GameSystem)
    }
}

func main() {
    var e = engine("My Game", 1280, 720)
    e.addPlugins(defaultPlugins())
    e.addPlugin(GamePlugin() as Plugin)
    e.run()
}
```

## Packages & `.azon`

Each package has a manifest. `azpm` reads a project's
`import engine[.x]` statements, resolves the transitive package closure from the
manifests, stages exactly those sources, and unions the native frameworks/libs to
link — replacing any hard-coded dependency graph.

```azon
// packages/azora-render/package.azon
package: {
    name: "azora-render"
    version: "0.1.0"
    module: "engine.render"
    kind: "core"
}
dependencies: {
    azora-ui:      { path: "../azora-ui" }
    azora-math:    { path: "../azora-math" }
    azora-shaders: { path: "../azora-shaders" }
}
```

```sh
tools/azpm.py graph                 # print the package dependency graph
tools/azpm.py resolve templates/game   # packages to stage + frameworks to link
```

A simulation-only project that imports only `engine.ecs` links no renderer;
`import engine` (via the facade) pulls in everything.

### World packages

Dolomites Drive exercises `azora-landscape`, `azora-foliage`, `azora-roads`, `azora-vehicles`,
`azora-atmosphere` and `azora-weather` as Engine workspace packages. Use the
template's `azora.azon` and scene as a starting point. `azora-game` renders
the atmosphere and runs weather stages from the scene components. The
`engine.sky` import remains available for older procedural-sky scenes.

Road control points are child entities ordered by their `RoadPoint.order`.
`SplineRoad` controls the cross section and grading. The renderer and vehicle
contact use the same paved triangles and heightfield cut and fill. The original
16-bit terrain in the template can be recreated with
`python3 tools/generate-dolomites-heightmap.py`.

Foliage instances are streamed in tiles. Their root heights follow the current
terrain triangles, including the stitched edges between terrain LODs.
`VehicleSetup.sport` selects the sport drivetrain and suspension used by the
template's GT and superbike.

## Building the library bundle

```sh
tools/package.sh        # → dist/azora-engine-<version>/ and .azlib zip
```

The bundle embeds the Azora compiler CLI (built from the sibling `azora-lang`
repository, override with `--azora-lang <path>`), the FFI shim, the engine
packages + `workspace.azon`, the `azpm` resolver and all project templates.

## Native Studio target

Studio and Launcher must be written in Azora and compiled through LLVM, with no
virtual-machine dependency in the installed applications or their bundled
compiler and language services. The earlier Studio prototype is a development
tool; its successful builds do not qualify the native product. See the sibling
Studio's [NATIVE_ARCHITECTURE.md](../azora-studio/NATIVE_ARCHITECTURE.md).

`tools/build.sh` compiles with the compiler `AZORA_COMPILER_BIN` names, else an
installed bundle's own (`tools/azorac/azora`), else the `azora` on the PATH.

## Legacy Studio prototype integration

Install the bundle from **Project Browser → Libraries** (or copy it to
`~/.azora/libraries/<id>/<version>`). The library contributes the **App** and
**Game** templates to the create-project dialog; Game offers a dropdown of
starting points (Tetris, Temple Run, Shape Examples, Empty). Created projects
build & run through the Studio's Run/Play button (`run.sh` → `tools/build.sh`).

## TileMap and Animation Core tests

Run `bash tests/qualify-tilemap-animation.sh` from this directory with the
sibling Azora release compiler and standard library. The runner builds the
native runtime, executes a headless ECS and sprite playback project, checks
the sources and runs the [TileMap](packages/azora-tilemap/README.md),
[Animation Core](packages/azora-animation-core/README.md) and Physics 2D
unit tests. See the [test record](ROADMAPs/0.1/AUDIT.md#test-record) for coverage.

## Roadmap

The [Engine + Studio 0.1 roadmap](ROADMAPs/VERSION_0_1_ROADMAP.md) targets
May 2027. It links the implementation checklists for 3 Beta and 18 Experimental
systems, the [platform matrix](ROADMAPs/0.1/platforms/README.md) and the
[engineering requirements](ROADMAPs/0.1/engineering/README.md).

The [implementation audit](ROADMAPs/0.1/AUDIT.md) separates Engine and native
Studio progress for all 21 systems. Each feature checklist marks working
capabilities, partial implementations and remaining work.

Engine owns reusable runtime behavior, asset formats and headless tools.
Studio owns editor workflows and calls the same Engine APIs as games and
build tools. Keep Studio logic out of Engine and reusable Engine logic out
of Studio. Use focused source files, document the code and test each behavior,
including invalid inputs, boundary conditions and recovery.
