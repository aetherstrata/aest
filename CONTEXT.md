# aest

C++26 libraries growing into a real-time renderer and, later, a game engine.
See [docs/architecture.md](docs/architecture.md) for the structure.

## Structure

**Library**:
One `aest.<lib>` module with its own folder, CMake target and tier.
_Avoid_: package, component, subsystem

**Tier**:
A layer of libraries; a library depends only on its own tier or lower ones.
_Avoid_: level, layer

**Foundation library**:
A tier 0 library: no OS, no GPU, published as a vcpkg port.
_Avoid_: core library

**Application**:
An executable under `apps/` (sandbox, sample, editor, cook); never depended on.
_Avoid_: tool, binary

## Windows

**Window system**:
The one per-process owner of a window backend: it creates windows, delivers their events and answers questions about displays.
_Avoid_: context, display (that is a monitor), event loop

**Window backend**:
One implementation of the window system for one windowing API (SDL3, GLFW, Win32).
_Avoid_: driver, platform

## GPU

**RHI**:
The render hardware interface, `aest.rhi`: the only code that talks to a graphics API.
_Avoid_: GAL, graphics layer, driver

**Backend**:
One implementation of a library's abstract interface for one third-party or OS API; always said as graphics backend or window backend.
_Avoid_: driver, platform

**Graphics backend**:
One implementation of the RHI for one graphics API (Vulkan, D3D12).
_Avoid_: driver, platform

**Handle**:
A generational index naming a resource owned elsewhere; stale handles are detected.
_Avoid_: id (except for assets), reference, pointer

## Rendering

**Render world**:
The renderer's retained state: everything it can draw, changed only through queued changes.
_Avoid_: scene (reserved for a future game-side model), render scene

**Renderable**:
Anything the render world holds that produces pixels: mesh instance, SDF volume, splat cloud, neural field, sprite, text.
_Avoid_: object, entity, drawable

**Render feature**:
A unit of the renderer that reads the render world and adds passes to the render graph (shadows, SDF ray marching, splats).
_Avoid_: technique, plugin, render system

**Render graph**:
The per-frame description of passes and the resources they read and write, from which barriers and memory aliasing follow.
_Avoid_: frame graph

**Pass**:
One node of the render graph: a unit of GPU work with declared inputs and outputs.
_Avoid_: stage, job

**Transient resource**:
A GPU resource that lives within one frame's render graph and can share memory with others.
_Avoid_: temporary, scratch texture

**Splat cloud**:
A set of 3D Gaussians rendered by sorting and rasterizing them, and trainable from images.
_Avoid_: point cloud, Gaussian scene

**Neural field**:
A trained network (such as an MLP with a hash-grid encoding) evaluated to produce radiance, density, or texture values.
_Avoid_: NeRF (one kind of neural field), neural model

## Assets

**Source asset**:
A file as authored (glTF, PNG, font).
_Avoid_: raw asset, input file

**Cooked asset**:
A source asset converted to the engine's own format, ready to load without processing.
_Avoid_: compiled asset, baked asset, built asset

**Asset id**:
A stable identifier of an asset that survives renames and hot reloads.
_Avoid_: asset handle, path
