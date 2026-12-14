# Platforms and Renderers

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Deployment and host requirements** · [Engine workspace](../../../workspace.azon)

**Related work** · [Full ECS with Relations](../ecs-relations/README.md) · [Strata Materials](../strata-materials/README.md) · [Particle Effects](../particles/README.md) · [Photon Field](../photon-field/README.md) · [AutoLOD](../autolod/README.md) · [Reactive UI Builder](../reactive-ui-builder/README.md) · [Procedural Audio](../procedural-audio/README.md)

**Studio starting point** — `azora-studio/native/src/host.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification. [Test record](../AUDIT.md)

The host was macOS arm64. Linux and Windows Vulkan, Android and browser support have source paths only in this audit. Studio includes Android build and run commands in `commands.az`. No dedicated iOS Engine host or Windows D3D12 device backend was located. DXIL cooking alone does not establish a renderer.

- [x] Exercise the existing native Studio assembly workflow on macOS with a temporary project.
- [x] Run Vulkan headlessly on Apple M1 Max, including GPU particles, a scene loop and a nonblank 640 × 384 readback. This is a macOS compatibility run. Native target verification remains open.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** device discovery, native and browser hosts for games, shader targets and headless packaging.
- [ ] **Partial** — **Studio owns** editor windows, deployment profiles, signing prompts, device picker and run logs.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test the public operation without Studio, then compare the result with the editor workflow.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `capabilities.az`, `surface.az`, `lifecycle.az`, `export_manifest.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover missing device, minimized window, unsupported formats, context loss and restart. Add a regression test for every fix.

## Deployment matrix

The six platforms are **Engine runtime and Studio export targets**. Plan native Studio and Launcher hosts for macOS, Windows and Linux. Treat iOS, Android and browsers as run, preview and deployment targets. Studio must distinguish creating an export, building on a compatible host, installing it and running it. Show which step needs an external SDK, device or signing identity.

| Deployment target | Execution and rendering | Starting point | May proof from Studio or its matching build tools |
|---|---|---|---|
| macOS | Native LLVM, Metal | Native game path and embedded Studio Metal view | Build an app bundle, validate shader libraries and assets after moving it, resize, use high DPI and switch displays. |
| iOS | Native LLVM arm64, Metal | Plan a dedicated mobile host and package flow | Build and sign on macOS, deploy to a physical device, exercise touch, safe areas, orientation, background and resume. |
| Android | Native LLVM arm64, Vulkan | NativeActivity and APK tooling | Produce debug and release artifacts, install a signed build, recreate the surface, handle rotation, touch, audio focus and memory pressure. |
| Linux | Native LLVM, Vulkan | Desktop Vulkan path | Run a packaged build on a clean machine, verify loader diagnostics, shader assets, fonts, mouse capture and gamepad input. |
| Windows | Native LLVM, Vulkan **and DirectX 12** | Vulkan path and DXIL cooking. A D3D12 runtime remains release work. | Run the same scene under each backend, force either at startup, check validation output, resize, present, recover resources and compare frames. |
| Web | WebAssembly (WASM), browser host and WebGL | Engine WebGL module and WASM imports | Export HTML, host glue, WASM and hashed assets. Serve over HTTP, verify cold load, input, audio activation, tab suspension, context restoration and a second load. |

**Starting sources** — [build scripts](../../../tools/build.sh), [Vulkan staging](../../../tools/build-vulkan.sh), [native driver](../../../runtime/src/vulkan/), [Android packager](../../../tools/android-apk.py), [shader cooker](../../../tools/shader-cook.sh) and [browser bindings](../../../packages/azora-render/src/webgl.az). WASM executes game code. WebGL draws the browser frame.

## Platform engineering work

- [ ] **Partial** — **Host boundary.** Separate window, surface, input, file roots, clipboard, timers, audio device, process launch, dialogs and lifecycle from simulation. Isolate platform-specific editor panels behind host adapters. Exercise project creation, docks, inspector, source navigation, build, play, diagnostics, assistant and shutdown on each desktop host. Ship matched native compiler, language services, standard library and Engine. Keep the installed product JVM-free.
- [ ] **Partial** — **Portable rendering.** Define one pass description with explicit reads, writes, attachments, sample counts, resource lifetimes and synchronization. Reflect bind layouts, vertex formats and constants from cooked shader metadata. Test projection depth, winding, texture origin, sRGB, normal maps, alpha, depth bias and buffer alignment with small reference scenes.
- [ ] **DirectX 12.** Add adapter selection, device and queues, swapchain, descriptor heaps, root signatures from reflection, pipeline state cache, upload arenas, resource barriers and fence-based retirement. Exercise indexed drawing, compute, indirect submission, readback and device removal. Cook DXIL alongside Metal libraries and SPIR-V. Validate a real draw and compute dispatch on Windows before enabling advanced paths.
- [ ] **Partial** — **Capabilities.** Detect compute, storage buffers, indirect draws, mesh shaders, ray queries, texture formats and limits independently. Store requested and effective settings with the reason for each downgrade. An editor override can disable a capability. It cannot manufacture hardware support.
- [ ] **Partial** — **Exports.** Share one target manifest across Studio and CLI with architecture, renderer, asset hashes, shader variants, quality profile and tool versions. Validate missing bindings and incompatible formats before packaging. Load relative to the installed bundle or browser asset root. Verify each artifact without access to the source checkout.

| Profile | Required behavior | Representative reductions |
|---|---|---|
| Portable | Play, ECS, input, reactive UI, basic Strata, collision, selection of cooked geometry and audio | Indexed meshes, CPU particles, analytic sky, simplified water, probes and conventional shadows. Browser execution must tolerate a single thread. |
| Desktop | Full reference world on Metal, Vulkan and D3D12 | Compute effects, streamed clusters through indirect draws, virtual shadows and software GI. |
| Advanced | Enable individually verified hardware features | Mesh-shader submission and accelerated tracing can be toggled independently. |

Qualify at least one device per platform and backend. Record GPU, driver, OS or browser version, architecture, toolchain, memory and profile. Run mobile builds on hardware. Record browser compatibility by tested browser. Mark untested combinations explicitly.

## Qualification checklist

- [ ] **Partial** — **macOS Metal** — complete the matrix scenario and archive the launch log, capability report, frame capture and input trace.
- [ ] **iOS Metal** — complete the matrix scenario and archive the launch log, capability report, frame capture and input trace.
- [ ] **Partial** — **Android Vulkan** — complete the matrix scenario and archive the launch log, capability report, frame capture and input trace.
- [ ] **Partial** — **Linux Vulkan** — complete the matrix scenario and archive the launch log, capability report, frame capture and input trace.
- [ ] **Partial** — **Windows Vulkan** — complete the matrix scenario and archive the launch log, capability report, frame capture and input trace.
- [ ] **Windows DirectX 12** — complete the matrix scenario and archive the launch log, capability report, frame capture and input trace.
- [ ] **Partial** — **Web WASM and WebGL** — complete the matrix scenario and archive the launch log, capability report, frame capture and input trace.
- [ ] Test an installed native Studio on each desktop host using only the bundled toolchain and declared platform SDKs. Include a clean uninstall and side-by-side version test.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
