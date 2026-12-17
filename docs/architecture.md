# Architecture

Status: **draft**. This document plans how the aest libraries grow from a
math and color collection into a real-time renderer and, later, an engine.
The words it uses are defined in [`CONTEXT.md`](../CONTEXT.md).

## Goals

- **A learning playground.** Clarity and iteration speed come before
  feature completeness. A technique is worth adding when it teaches
  something; a library exists when it makes the next technique easier.
- **Rendering first.** 3D real-time rendering, 2D (sprites, text, UI),
  signed distance fields, Gaussian splats and neural rendering, the last two
  with training on the GPU. The game-side world model (ECS, scene graph) is
  open; see [Render world and threads](#render-world-and-threads).
- **Tooling.** An editor and hot reload are in scope, built as applications
  on the libraries, never inside them.
- **Platforms.** Linux and Windows. Vulkan first, D3D12 later through our own
  RHI.

Non-goals for now: shipping games, consoles, mobile, the web, networking,
physics and audio (each one gets its own design when a demo needs it).

## Tiers

The engine grows in this repository, as more `aest.<lib>` libraries. Every
library belongs to exactly one tier. **A library depends only on libraries of
its own tier or a lower one**, and never on a library of its own tier that
depends on it back.

```mermaid
flowchart BT
    subgraph T0["Tier 0 · Foundation (ports, no OS, no GPU)"]
        math; colors; memory; reflect; serialize; image; mesh; text
    end
    subgraph T1["Tier 1 · Platform & I/O"]
        platform; log; profile; window; asset
    end
    subgraph T2["Tier 2 · GPU"]
        rhi; shader
    end
    subgraph T3["Tier 3 · GPU services"]
        render_graph; neural
    end
    subgraph T4["Tier 4 · Rendering"]
        render
    end
    subgraph T5["Tier 5 · Runtime"]
        app
    end
    T1 --> T0
    T2 --> T1
    T3 --> T2
    T4 --> T3
    T5 --> T4
    apps["apps/: sandbox, samples, editor, asset cooker"] --> T5
```

| Tier | Name          | May touch                                  | Shipped as        |
|------|---------------|--------------------------------------------|-------------------|
| 0    | Foundation    | Memory and the CPU only; `constexpr` where possible | vcpkg port, in `import aest;` |
| 1    | Platform & I/O| The OS: files, threads, time, windows, input | internal          |
| 2    | GPU           | The graphics API through one RHI           | internal          |
| 3    | GPU services  | Work recorded through the RHI, no notion of a scene | internal |
| 4    | Rendering     | The render world and its render features   | internal          |
| 5    | Runtime       | The frame loop, the threads, the glue      | internal          |

Only tier 0 libraries become vcpkg ports and join the `aest` umbrella
module: they are useful on their own, while the engine tiers change too often
for a versioned API to be worth its cost. The others stay internal (built in
this tree, no port, not in `import aest;`) until their API settles.

The engine stays in this repository rather than in a separate one that
consumes the ports, so that a change spanning `math` and the renderer is one
commit, not a release in each of two repositories.

Applications (`apps/`) are not libraries: they may depend on any tier and
nothing depends on them.

Every `aest_add_library` call declares its `TIER <n>`, and the configure
step fails when a `DEPENDS` entry has a higher tier. The rule then holds by
construction, not by review. The umbrella `aest` declares tier 0, so the same
check keeps the engine tiers out of it.

## Library catalog

"When" names the first milestone (see the roadmap below) that needs the library;
no library is created before that. "Depends on" describes the finished
library: one that arrives before some of its dependencies starts without them
(`rhi` without `memory`, `asset` without `serialize`, `render` without
`render_graph`, `neural` and `text`) and adopts each once it exists.

### Tier 0: Foundation

| Library     | Scope                                                                 | Not in scope                       | Depends on          | Third party (proposed) | When |
|-------------|-----------------------------------------------------------------------|------------------------------------|---------------------|------------------------|------|
| `math`      | Exists. Vectors, matrices, transforms, rotations, splines, intersections, noise, random | GPU code, spatial structures | -                  | -                      | -    |
| `colors`    | Exists. Color spaces, transfer functions, tonemapping, compositing     | Images, pixel storage              | `math`              | -                      | -    |
| `memory`    | Allocators with explicit lifetimes: arena, frame (linear, reset per frame), pool | GPU memory (that is `rhi`)        | -                   | -                      | M2   |
| `reflect`   | Compile-time descriptions of types: fields, names, attributes (see [Reflection](#reflection)) | Serialization formats, UI | -        | -                      | M3   |
| `serialize` | Binary and text (JSON) encoding of any reflected type                  | Files (callers pass bytes)         | `reflect`           | a JSON parser, if any  | M3   |
| `image`     | CPU images: pixel formats, views, mip generation, decoding and encoding from bytes | Textures on the GPU     | `colors`, `math`    | stb_image or wuffs, libktx | M2 |
| `mesh`      | CPU mesh processing: vertex layouts, tangents, meshlets, simplification | Loading files, GPU buffers        | `math`              | meshoptimizer          | M2   |
| `text`      | Fonts and text layout: shaping, line breaking, MSDF glyph atlas        | Drawing glyphs (a render feature)  | `image`             | FreeType, HarfBuzz, msdfgen | M7 |

Candidate, not yet planned: `spatial` (BVH, grids, octrees for picking,
SDF baking and splat sorting on the CPU), extracted from `math` once a
second user needs it.

### Tier 1: Platform & I/O

| Library    | Scope                                                                   | Depends on                   | Third party (proposed) | When |
|------------|-------------------------------------------------------------------------|------------------------------|------------------------|------|
| `platform` | Files and paths, memory-mapped reads, file watching, dynamic libraries, clocks, thread naming | -       | -                      | M1   |
| `log`      | Leveled, structured logging to sinks (console, file, editor panel)      | `platform`                   | -                      | M1   |
| `profile`  | CPU and GPU zones and frame marks; compiles to nothing when disabled (macros in `include/`) | -      | Tracy               | M2   |
| `window`   | Windows, surfaces for the RHI, keyboard, mouse, gamepad, high-DPI events | `platform`, `math`          | SDL3                   | M1   |
| `asset`    | The asset database: ids, import of source files into cooked assets, loading cooked assets, dependency tracking, hot reload notifications. Knows nothing about the GPU. | `platform`, `serialize`, `image`, `mesh` | fastgltf | M2 |

### Tier 2: GPU

| Library  | Scope                                                                     | Depends on              | Third party (proposed)          | When |
|----------|---------------------------------------------------------------------------|-------------------------|---------------------------------|------|
| `rhi`    | The render hardware interface (see [GPU layer](#gpu-layer)): device, queues, command lists, buffers, textures, pipelines, bindless descriptor heap, timeline fences, swapchain, and the generational `Handle<T>` that names its resources. Backends: Vulkan now, D3D12 later. | `memory`, `window`, `log` | Vulkan-Hpp (`import vulkan;`), Vulkan Memory Allocator (D3D12 Memory Allocator later) | M1 |
| `shader` | Slang compilation, offline (CMake) and at run time (hot reload); reflection into RHI binding layouts; the shader cache | `rhi`, `platform` | Slang | M1 |

### Tier 3: GPU services

| Library        | Scope                                                                 | Depends on        | When |
|----------------|-----------------------------------------------------------------------|-------------------|------|
| `render_graph` | Passes declare the resources they read and write; the graph orders them, places barriers, aliases transient memory and schedules async compute. Compiling a graph is pure CPU work, testable without a GPU. | `rhi`, `memory` | M3 |
| `neural`       | GPU tensors, layers (MLP, hash-grid and frequency encodings), losses, optimizers (Adam), training and inference recorded as passes. Usable without the renderer (see [Neural networks](#neural-networks)). | `rhi`, `shader`, `render_graph` | M5 |

### Tier 4: Rendering

| Library  | Scope                                                                      | Depends on                                 | When |
|----------|----------------------------------------------------------------------------|--------------------------------------------|------|
| `render` | The render world (cameras, meshes, materials, lights, SDF volumes, splat clouds, neural fields, sprites, text) and the render features that turn it into passes: PBR forward/deferred, shadows, post-processing, SDF ray marching, splat rasterization and training, neural fields, 2D, debug UI (Dear ImGui). Uploads assets to the GPU. | `render_graph`, `neural`, `asset`, `colors`, `text` | M2 |

`render` is one library with one folder per render feature
(`libs/render/src/features/splats/`). A feature becomes its own library only
when something outside `render` needs it without the rest.

### Tier 5: Runtime

| Library | Scope                                                                        | Depends on                  | When |
|---------|------------------------------------------------------------------------------|-----------------------------|------|
| `app`   | The application shell: main loop, frame pacing, the threads (see [Render world and threads](#render-world-and-threads)), wiring window, input, assets and renderer, hot reload | `render`, `window`, `asset` | M2 |

### Applications (`apps/`)

- `sandbox`: the scratch application for one technique at a time.
- `samples/<name>`: one per milestone, kept building so regressions show.
- `editor`: scene inspection, asset browser, property panels from `reflect`.
- `cook`: the command-line asset cooker, built from tier 0 and 1 only.

## GPU layer

### The RHI

The renderer talks to the GPU only through `aest.rhi`, our own render
hardware interface, rather than SDL_GPU, WebGPU, bgfx or NVRHI: writing it
is part of what this project is meant to teach.

Its model is Vulkan 1.4 as it is used today: dynamic rendering,
synchronization2, timeline semaphores, buffer device address and one bindless
descriptor heap. That model maps onto D3D12 closely enough that the D3D12
backend needs no API change. Paths for older hardware (render pass objects,
descriptor sets allocated from pools and bound per draw) are left out on
purpose.

Vulkan 1.4 makes core, and so lets the RHI assume, four features beyond 1.3:

- **Push descriptors.** A command list writes the few bindings of one draw or
  dispatch straight into the command stream, with no descriptor set to
  allocate. They carry what does not belong in the bindless heap, such as the
  transient buffers of a compute pass. D3D12 offers the same through root
  descriptors.
- **Dynamic rendering local read.** A fragment shader reads, at its own
  pixel, what earlier draws of the same rendering wrote to an attachment, as
  deferred lighting does, without ending the rendering. D3D12 has no
  equivalent: its backend ends the rendering, places a barrier and reads the
  attachment as a texture, at the cost of a second rendering.
- **Maintenance5.** Pipelines are created from SPIR-V directly, with no shader
  module object, which keeps the shader cache and hot reload simple; index
  buffers are bound with an explicit size.
- **Maintenance6.** Binding commands (descriptor sets, push constants, push
  descriptors) take one structure naming the shader stages they apply to, so
  the RHI binds the bindless heap and push constants for graphics and compute
  in a single call. On D3D12 the heap is bound once for both as well, while
  root constants are set per pipeline type.

Until the D3D12 backend exists, the backend is chosen per build: the RHI's
types are concrete classes, without virtual calls. Choosing a backend at run
time is reconsidered when D3D12 lands (M8).

### The Vulkan backend

The Vulkan backend uses Vulkan-Hpp through its named module, `import
vulkan;`, which ships with Vulkan-Headers (the vcpkg `vulkan-headers` port
included), instead of the C API and volk.

- **Configuration.** The module is built with `VULKAN_HPP_NO_EXCEPTIONS` and
  `VULKAN_HPP_USE_STD_EXPECTED`, so its results are `std::expected<T,
  vk::Result>`, which the backend maps to the error types of `rhi` (see
  [Errors](#errors)). Its dynamic dispatch loader replaces volk.
- **Build.** An internal CMake target compiles `vulkan.cppm` with these
  macros, without the project's warning flags. Every unit that imports it
  sees the same macros. The module is still marked experimental upstream,
  so each compiler must build it before the backend relies on it.
- **Containment.** Only the backend's implementation units import it; no
  `vk::` type appears in the `aest.rhi` interface. Replacing Vulkan-Hpp
  touches nothing outside the backend.
- **Lifetimes.** `vk::raii` types own only long-lived objects (instance,
  device, swapchain). Pooled resources are plain `vk::` handles, destroyed by
  the RHI's deferred deletion queue once the GPU has finished with them:
  `vk::raii` would destroy them at once, and would store a dispatcher and a
  device pointer in every pooled object.
- **Memory.** Vulkan Memory Allocator is used through its C API; its handles
  convert from `vk::` types with a cast.

### Shaders

All shaders are Slang, compiled to SPIR-V now and to DXIL for D3D12 later.
Slang was picked over HLSL (through DXC) and GLSL for its automatic
differentiation, which Gaussian splat training and neural rendering need, and
for its modules, generics and reflection, which `aest.shader` turns into RHI
binding layouts. No second shader language is supported, so every shared
shader module is written once.

A library that has code worth running in shaders ships Slang modules in a
`shaders/` folder next to `src/` (`math`: packing, noise, quaternions;
`colors`: transfer functions, OkLab, tonemapping). Each one mirrors a C++
function, and a GPU test runs the Slang version against the C++ one so the
two cannot drift.

## Neural networks

`aest.neural` implements tensors, layers, encodings and optimizers as Slang
compute shaders on `aest.rhi`, training included, rather than calling CUDA,
ONNX Runtime, TensorRT or a PyTorch process. This keeps one GPU API and one
memory model, works on any Vulkan or D3D12 GPU, lets training passes sit in
the render graph next to rendering passes, and is the point of the exercise.

The networks it targets are small (MLPs, hash grids), where hand-written
kernels are competitive; large models are out of scope. There are no tensor
cores through vendor libraries: cooperative matrix extensions are used if and
when the RHI exposes them. Gradients from Slang autodiff are tested against
finite differences.

## Render world and threads

The game-side world model (ECS, scene graph, or none) is not decided yet, and
the renderer does not wait for it. It owns a retained **render world** of
cameras, instances, lights and other renderables, changed only through
queued changes. Any future world model only has to produce those changes, so
choosing one later touches `app` and the game code, not `render`. Render
features never read game state directly.

The runtime uses three kinds of threads:

- the **main thread**: window, input, game update;
- one **render thread**: applies render world changes, builds and submits
  frame N while the main thread works on frame N+1;
- a pool of **loader threads**: asset I/O and decoding.

A job system is added only when profiling shows these threads cannot keep
the CPU busy. Libraries still avoid hidden global state and take the
allocator and the command list they use as parameters, so parallel
recording stays possible later.

```mermaid
sequenceDiagram
    participant Main as Main thread (app)
    participant RW as Render world (render)
    participant RT as Render thread (render)
    participant RG as render_graph
    participant RHI as rhi
    participant Load as Loader pool (asset)
    Main->>Main: poll window and input, update game state
    Load-->>Main: cooked asset ready
    Main->>RW: queue changes (add instance, move camera, swap texture)
    Main->>RT: end of frame N: hand over the change queue
    RT->>RW: apply changes
    RT->>RG: each render feature adds its passes
    RG->>RG: compile: order, barriers, transient aliasing
    RG->>RHI: record command lists, submit, present
    Main->>Main: meanwhile simulates frame N+1
```

## Cross-cutting rules

These extend the code conventions in
[`CONTRIBUTING.md`](../CONTRIBUTING.md).

### Errors

Failures a caller can handle (a missing file, an unsupported format, a lost
device, a shader compile error) return `std::expected<T, E>`, where `E` is an
error type of the library that fails. There is no engine-wide error class:
converting to one would drop the details a caller may need, such as the
diagnostics of a shader compile error, without the signature saying so.

- **One error type per library**, or per distinct operation, not per function.
- **Every error type has a `message()`** returning text for people, so
  generic code can report any error. The concept that checks it lives in
  `log`, its user; libraries satisfy it without importing anything. A failure
  that is part of the normal flow, such as an out-of-date swapchain, can be a
  plain enum instead.
- **A library that calls others wraps their errors** in its own type and adds
  context, such as the path of the asset. It keeps the cause as a typed
  member only if a caller acts on it, and as its message otherwise.

Programming errors (an out-of-range handle, a wrong resource state) are
`assert`s, which stop the program in checked builds and compile out in
release. C++26 contracts replace them once all supported compilers implement
them.

Engine libraries throw no exceptions: errors stay visible in signatures, and
nothing unwinds through the render thread or through GPU and OS callbacks.
Third-party code that throws is caught at the boundary of the library that
wraps it.

### Reflection

C++26 static reflection (P2996) drives serialization, editor property panels
and shader parameter binding, but only `aest.reflect` uses it. That library
exposes compile-time type descriptions (fields, names, attributes) and fills
them either from P2996 or, on compilers without it, from a registration macro
in `include/aest/reflect/`. Every consumer reads descriptions, never
`std::meta` directly, so the rest of the code builds on all three compilers
whatever their reflection support, and the fallback can be deleted once they
all support P2996.

### Ownership and lifetime

- **Handles over pointers** across library boundaries for anything with a
  GPU or asset lifetime: `Handle<Texture>`, `AssetId<Mesh>`. A handle is
  generational, so a stale one fails a check instead of reading freed memory.
- **Lifetime is explicit.** Frame-scoped data lives in a frame allocator,
  GPU deletions wait for the frame's fence; no shared ownership in the
  renderer.

### Third-party code

Third-party code stays behind one library: only `window` includes SDL, only
`rhi` uses Vulkan, only `shader` includes Slang. Their headers go in the
global module fragment of an implementation unit, never in an exported
interface. A third-party library that ships a named module is imported
instead, under the same rule, as the Vulkan backend imports Vulkan-Hpp.

### Testing GPU code

`render_graph` compiles graphs without a device. `rhi`, `shader`, `neural`
and `render` tests run on a real device locally and on lavapipe (Mesa's
software Vulkan) in CI.

## How to decide on a new library

Before creating a library, check:

1. **A milestone needs it now.** No speculative libraries.
2. **It has one reason to change**, and its interface is much smaller than its
   implementation (a deep module). Size alone is no reason to split: use
   partitions and `src/` folders.
3. **Split** when another library needs part of it without the rest, when
   that part brings a third-party dependency the rest does not need, or when
   it belongs to a lower tier.
4. **Merge** when two libraries always change together or one exists only
   to serve the other.
5. **Its tier is the highest tier among its dependencies**, unless the design
   says to lower its dependencies instead (as `asset` stays clear of the GPU).
6. **It can be tested on its own**: if testing it needs the whole engine, the
   boundary is wrong.

## Roadmap

Each milestone is a sample application. The libraries it needs come into
existence with it, no earlier.

| Milestone | Sample                                   | New libraries                                    |
|-----------|------------------------------------------|--------------------------------------------------|
| M1        | Triangle: window, device, swapchain, a Slang shader | `platform`, `log`, `window`, `rhi`, `shader` |
| M2        | glTF viewer: PBR, IBL, orbit camera, hot reload of shaders and assets | `memory`, `image`, `mesh`, `asset`, `profile`, `render`, `app` |
| M3        | Render graph rewrite of M2, cascaded shadows, post-processing, editor shell with property panels | `render_graph`, `reflect`, `serialize`; `apps/editor` |
| M4        | SDF scenes: ray marching, SDF from meshes, soft shadows and AO from SDFs | (features in `render`)                  |
| M5        | Neural hello world: train an MLP with a hash-grid encoding to fit an image, then a neural texture | `neural`               |
| M6        | Gaussian splats: viewer (sort and rasterize), then training from posed images with Slang autodiff | (features in `render`, `neural`) |
| M7        | 2D: sprites, MSDF text, UI overlay       | `text`                                           |
| M8        | D3D12 backend for `rhi`                  | -                                                |

## Open questions

- **Backend selection**: one backend per build (no virtual calls, simpler)
  or chosen at run time (compare Vulkan and D3D12 in one Windows build).
  Per build until M8, as [The RHI](#the-rhi) says.
- **Hardware baseline**: bindless descriptors, buffer device address,
  dynamic rendering, synchronization2, timeline semaphores, push descriptors
  and dynamic rendering local read are assumed (Vulkan 1.4). Mesh shaders,
  ray tracing and host image copy (optional in 1.4): optional features or
  required?
- **SDL3 or GLFW** for `window`: the visual examples use GLFW today; SDL3
  adds gamepads and broader platform support.
