# ADR-0017: Babylon builds as C++20 with pinned dependencies and doctest

- **Status:** Accepted
- **Date:** 2026-11-03

## Context

Babylon needs a C++ standard, a way to get SDL3 and miniaudio on Windows, Linux and macOS
([ADR-0009](ADR-0009-sdl3-and-sdl3-gpu.md), [ADR-0010](ADR-0010-miniaudio.md),
[ADR-0012](ADR-0012-desktop-first-portable-interfaces.md)), and a test framework. Its dependencies must stay
permissive ([ADR-0008](ADR-0008-babylon-license.md)).

Options for SDL3: CMake `FetchContent`, vendoring the source or a submodule, system packages only, or a
package manager such as vcpkg or Conan. Windows has no system SDL3 and older Linux distributions lack it;
vendoring adds about 100 MB of source; a package manager is an extra tool for two or three dependencies.

## Decision

- Babylon is **C++20**. C++20 modules stay deferred
  ([ADR-0015](ADR-0015-babylon-modules-as-cmake-targets.md)).
- **SDL3** comes through CMake `FetchContent`, pinned to an exact release tag, never a branch, and patched
  (see below). **Amended 2026-12-29:** an installed SDL3 is no longer used when one is found, because it lacks
  the patches. A developer can still ask for one, of any version, with
  `-DFETCHCONTENT_TRY_FIND_PACKAGE_MODE=ALWAYS`; the configure then warns, and such a build is not for release
  packages.
- **miniaudio**, a single header, is vendored into `Babylon/` at a recorded version.
- Babylon's tests use **doctest** (MIT). Game and adapter code keep Unity Fixture.

## SDL3 patches

`Babylon/cmake/sdl-patches/` holds changes to the pinned SDL3 3.4.18, each marked "Altered by Babylon" in the
source as SDL's zlib license asks. The configure step applies them to the fetched source
(`Babylon/cmake/BabylonApplySdlPatches.cmake`) and stops if one doesn't apply.

| Patch | Why |
|---|---|
| `0001-vulkan-skip-draws-without-descriptor-sets.patch` | When the driver couldn't allocate a descriptor set, SDL bound a null one and the driver crashed. The draw is skipped, the next one tries again, and the Vulkan error is logged |
| `0002-d3d12-switch-descriptor-heaps-before-a-draw.patch` | A command buffer that needs more than one descriptor heap (2048 samplers) could write past the heap's end, and draws after the switch read bindings from the old heap. The heaps are switched before a draw, and everything is bound again |
| `0003-d3d12-skip-draws-without-uniform-buffers.patch` | When a uniform buffer couldn't be created or mapped (device lost, out of memory), pushing uniform data, drawing and dispatching went through a null pointer. Draws and dispatches that need the buffer are skipped until there is one again, because D3D12 allows a device reset when a shader reads an unset or null root descriptor |
| `0004-vulkan-skip-draws-without-uniform-buffers.patch` | The same missing check in the Vulkan backend: without a new uniform buffer, pushing uniform data, binding a pipeline and creating the device went through a null pointer. Draws and dispatches that need the buffer are skipped until there is one again |

All four bugs are still in SDL 3.4.22. Recheck the patches on every SDL3 update: drop the ones that are fixed
upstream, redo the others. `babylon.render` covers the first and the fourth on Linux, with a Vulkan driver that fails
when told to, and the second on a D3D12 device. `babylon.render.loss` covers the fourth on a lost device. The third
has no permanent test, because the failure can't be caused through Babylon's interface; neither have the skipped
dispatches, because Babylon has no compute passes.

Patches 1 and 4 change the same file. The configure step recognizes an applied patch by its own lines and the
context around them, so a later patch must not touch those of an earlier one.

## Consequences

- Every OS builds against the same SDL3 version, and nothing of SDL3 is committed.
- The first configure needs network access to GitHub; later configures use the copy in the build tree. Offline
  builds need a pre-filled `FETCHCONTENT_BASE_DIR`.
- Updating SDL3 or miniaudio is a deliberate change of the pinned version, checked by the license check.
- C++20 sets the minimum compilers for all three platforms; the exact versions are recorded in chapter 7.
