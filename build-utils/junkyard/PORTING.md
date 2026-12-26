# ozz-animation → Junkyard port

This fork of ozz-animation is built on top of **Junkyard Core** (`extern/junkyard/Core`, a copy of
`../Junkyard/code/Core`), and does **not** depend on any C++ standard library header (STL) in its
libraries, samples and howtos.

* Assertions go through Junkyard (`Assert::DebugMessage` / `Assert::RunFailCallback` / `DEBUG_BREAK`).
* Logging goes through Junkyard `Log` (`LOG_VERBOSE` / `LOG_INFO` / `LOG_ERROR`).
* Every ozz allocation goes through a Junkyard `MemAllocator` (`Mem::GetDefaultAlloc()` by default).
* `ozz::sort` uses Junkyard `BlitSort`.
* The multithread sample uses Junkyard `Jobs` (fiber job dispatcher) instead of `std::async`.

Every change made to upstream files is tagged with a `[junkyard]` comment, so `git grep "\[junkyard\]"` lists them.

## Scope

| Path | Status |
|------|--------|
| `include/ozz/**`, `src/base`, `src/animation/runtime`, `src/animation/offline/*.cc`, `src/geometry`, `src/options` | STL-free |
| `samples/**` (except `samples/framework/tools`), `howtos/**` | STL-free |
| `src/animation/offline/tools` (import2ozz), `src/animation/offline/gltf` (gltf2ozz), `src/animation/offline/fbx`, `samples/framework/tools` (fbx2mesh) | **Keep the STL**: they depend on jsoncpp, tiny_gltf and the FBX SDK, which are STL based. They compile against the STL-free ozz containers/logger. |
| `test/**` | Not ported (gtest is STL based). `ozz_build_tests` defaults to `OFF`. |

The STL-free scope is defined by `STRICT_DIRS`/`EXCLUDED` in `junkyardify.py`.
C runtime headers (`<string.h>`, `<math.h>`, `<stdio.h>`, `<stdlib.h>`...) are allowed, as Junkyard Core uses them too.

## Layering

```
extern/junkyard/Core         Junkyard Core (synced copy, never edited here)
  └─ include/ozz/base/platform.h       includes Core/Base.h, defines OZZ_ASSERT, OZZ_IF_DEBUG
       ├─ utility.h                     move/forward/swap/pair/min/max/less/equal_to/numeric_limits/declval/traits
       ├─ algorithm.h                   sort (BlitSort)/lower_bound/upper_bound/unique/fill/copy/reverse/...
       ├─ cmath.h                       float/double overloads over C <math.h> (sqrt, abs, cos...)
       ├─ memory/allocator.h + .cc      ozz::memory::Allocator → Junkyard MemAllocator
       ├─ memory/unique_ptr.h           ozz::unique_ptr / make_unique
       ├─ containers/vector.h           ozz::vector (RAII, raw pointer iterators)
       ├─ containers/fixed_string.h     ozz::fixed_string<N> (wraps Junkyard String<N>), ozz::name_string
       ├─ containers/string.h + .cc     ozz::string (dynamic) + ozz::to_string: options, samples, tools only
       ├─ containers/map.h, set.h       ozz::map / ozz::set (sorted vector, "flat")
       ├─ containers/stack.h, array.h   ozz::stack (on vector) / ozz::array (aggregate)
       └─ log.h + .cc                   ozz::log::Logger → Junkyard Log, ozz::log::endl/hex/dec/boolalpha
```

`containers/deque.h, list.h, queue.h, unordered_map.h, unordered_set.h, intrusive_list.h` are `#error` stubs:
they were std redirections that no ozz library uses. Delete them if you prefer.

## Replacement table

| Upstream | Junkyard port |
|----------|---------------|
| `assert(x)` / `<cassert>` | `OZZ_ASSERT(x)` (platform.h), enabled by `CONFIG_ENABLE_ASSERT` |
| `#ifdef NDEBUG` in `OZZ_IF_DEBUG` | `OZZ_DEBUG_ENABLED` (= `CONFIG_ENABLE_ASSERT`) |
| `std::vector/string/map/set/stack/array/unique_ptr` | `ozz::` equivalents (see layering) |
| `std::move/forward/swap/pair/make_pair/min/max/less/equal_to/numeric_limits` | `ozz::` (utility.h) |
| `std::sort/lower_bound/.../inplace_merge/iota` | `ozz::` (algorithm.h) |
| `std::sqrt/abs/cos/...` | `ozz::` (cmath.h) |
| `std::memcpy/strlen/snprintf/fopen/...` | global C functions |
| `std::endl/flush/hex/dec/boolalpha` | `ozz::log::endl/...` |
| `std::to_string` | `ozz::to_string` (Junkyard `Str::PrintFmt`) |
| `ozz::string name` of `RawSkeleton::Joint`, `RawAnimation`, `RawTrack` | `ozz::name_string` (`fixed_string<OZZ_MAX_NAME_LENGTH>`, default 64 bytes) |
| `new (ptr) T(...)` / `<new>` | `PLACEMENT_NEW(ptr, T)(...)` (Junkyard) |
| `std::cout/std::cerr` (options) | `ozz::log::Out()` / `ozz::log::Err()` |
| `std::async` (multithread sample) | `Jobs::Dispatch` + `Jobs::WaitForCompletionAndDelete` |
| `std::chrono` (sample framework) | Junkyard `Timer` |
| `<random>` (browse sample) | Junkyard `Random::Int` |
| `std::bind` (animation_optimizer) | lambdas |
| `std::atomic` | Junkyard `Atomic` / `AtomicUint32` |

## Mechanical transforms: `junkyardify.py`

`python build-utils/junkyard/junkyardify.py` rewrites the STL-free scope in place (idempotent):
include remapping, `assert(` → `OZZ_ASSERT(`, the `std::` → `ozz::`/C renames above, and adds the
`ozz/base/*.h` include providing any `ozz::` symbol it introduced. Tools get a light pass only
(`std::endl` → `ozz::log::endl`, `assert(` → `OZZ_ASSERT(`).
Files written for the port (`NO_TRANSFORM` list) are never rewritten.

* `--dry-run`: lists files that would change.
* `--check`: lists every remaining `std::` / C++ header / `assert(` in the STL-free scope, and every
  dynamic `ozz::string` usage in runtime libraries (`RUNTIME_DIRS`). Both must report 0.

## Strings

* Runtime libraries (ozz_base, ozz_animation, ozz_geometry) never use the dynamic `ozz::string`
  (enforced by `--check`). Runtime `Skeleton`/`Animation`/`Track` names are upstream's packed, exactly
  sized buffers, allocated with the object.
* Offline names (`RawSkeleton::Joint::name`, `RawAnimation::name`, `RawTrack::name`) are
  `ozz::name_string`: fixed capacity, no allocation. Names longer than `OZZ_MAX_NAME_LENGTH - 1` are
  truncated, and **assert in debug** (`CONFIG_ENABLE_ASSERT`), including when loading raw archives.
* Archive format is unchanged (uint32 length + chars), raw archives from upstream load as before.
* `ozz::string` stays for options, samples (paths, help text) and offline tools, where sizes are unbounded.
* Runtime libraries use Junkyard `Str::Len/Compare/IsEqual` instead of libc string functions, and include
  no `<string.h>/<stdio.h>/<stdlib.h>/<assert.h>/<ctype.h>` (enforced by `--check`). Exception:
  `src/base/io/stream.cc` keeps stdio for `ozz::io::File` (Junkyard uses `MemoryStream`).
  `memcpy/memset/memmove` are fine (Junkyard `Core/Base.h` provides them through `<memory.h>`).

`python build-utils/junkyard/check_stl_includes.py build/<dir>/compile_commands.json` (MSVC only)
re-runs every STL-free translation unit with `/showIncludes /Zs` and reports STL headers pulled in
**transitively**. Configure with `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON`. Must report 0.

## Manual (semantic) changes

These aren't produced by the script. When upstream changes these places, re-apply by hand.

| File | Change |
|------|--------|
| `CMakeLists.txt` | C++20 default; `ozz_build_tests` OFF; `ozz_build_msvc_rt_dll` ON (Junkyard uses /MD); includes `junkyard.cmake` |
| `CMakeLists.txt` | `ozz_junkyard_postfix_executables()`: per configuration postfixes for executables too (upstream only postfixes libraries, so VS configurations overwrote each other's exe/pdb) |
| `CMakeLists.txt`, `src/animation/offline/tools/CMakeLists.txt` | `ozz_build_run_tools` (OFF): dump2ozz post-build execution is opt-in; VS startup project `sample_playback` |
| `build-utils/cmake/junkyard.cmake` | new: `ozz_junkyard_core` target (glob `extern/junkyard/Core/*.cpp`), or wraps an existing target via `ozz_junkyard_core_target` |
| `build-utils/cmake/fuse_target_script.cmake` | skips `#include "..."` that aren't ozz private files (ie `"Core/Log.h"`) |
| `src/base/CMakeLists.txt` | adds `containers/string.cc`, new headers; links `ozz_junkyard_core`; drops stubbed headers |
| `include/ozz/base/platform.h` | includes `Core/Base.h`; `OZZ_ASSERT` (expression form, see gotchas); `OZZ_IF_DEBUG` keyed on `CONFIG_ENABLE_ASSERT` |
| `include/ozz/base/{utility,algorithm,cmath}.h` | new |
| `include/ozz/base/containers/*.h`, `src/base/containers/string.cc` | rewritten STL-free |
| `include/ozz/base/memory/allocator.h`, `src/base/memory/allocator.cc` | Junkyard allocator adapter, `SetDefaultMemAllocator`, `GetAllocationCount` |
| `include/ozz/base/memory/unique_ptr.h` | own `unique_ptr` |
| `include/ozz/base/log.h`, `src/base/log.cc` | Junkyard backed logger, own manipulators, string-like `operator<<` template for tools' `std::string` |
| `src/options/options.cc` | iostream → `ozz::log::Out/Err` (single `Out` instance in `Help()` so lines aren't split), `setw` → padding, `stringstream` → `FormatValue`, placement new → `PLACEMENT_NEW`, explicit `<stdio.h>/<stdlib.h>` |
| `src/animation/offline/animation_optimizer.cc` | `std::bind` → lambdas |
| `samples/multithread/sample_multithread.cc` | `std::async` recursion → one `Jobs::Dispatch` with one group per grain; `Jobs::Initialize/Release` in `OnInitialize/OnDestroy`; monitor uses `Atomic` + `Thread::GetCurrentId` |
| `src/animation/runtime/ik_aim_job.cc`, `ik_two_bone_job.cc` | `using namespace ozz::math` moved inside `namespace ozz::animation`, so it doesn't leak into Junkyard unity builds (export fails on file scope using-directives) |
| `samples/framework/application.h/.cc` | Upstream high-dpi bug fix (Windows/X11): gui rect, cursor, `WorldToScreen` and resolution presets in gui units (`GuiScale()`/`GuiSize()`), `GLFW_SCALE_TO_MONITOR`, content scale callback. Not Junkyard related, drop it if upstream fixes it |
| `samples/framework/utils.h/.cc` | `ProfileFctLog` uses Junkyard `Timer` |
| `samples/browse/sample_browse.cc` | `<random>` → `Random::Int` |
| `include/ozz/animation/offline/raw_{skeleton,animation,track}.h`, `src/animation/offline/raw_*archive.cc`, `raw_track.cc` | `ozz::string name` → `ozz::name_string`, `fixed_string_archive.h` |
| `include/ozz/base/log.h`, `src/base/log.cc` | no `ozz::string` overload: the `c_str()` template covers every string type |
| `src/animation/offline/tools/import2ozz_skel.cc` | `LogHierarchy`: `setw/setfill/setprecision` → loop + `FloatPrecision` |

## Junkyard Core API used by ozz

When Core changes, check these still exist with the same semantics:

* `Core/Base.h`: `ASSERT`, `ASSERT_ALWAYS`, `DEBUG_BREAK`, `Assert::DebugMessage(fmt, ...)`, `Assert::RunFailCallback()`,
  `CONFIG_ENABLE_ASSERT`, `CONFIG_MACHINE_ALIGNMENT`, `MemAllocator::{Malloc,Free}(.., align)`, `Mem::GetDefaultAlloc()`,
  `PLACEMENT_NEW` (+ `_private::PlacementNewTag`), `Max/Min<T>`, `Random::Int(min, max)`, `uint32/uint64` types.
* `Core/BlitSort.h`: `BlitSort(T*, size_t, cmp)` with a 3-way `cmp` only tested with `<= 0` / `> 0`.
* `Core/Log.h`: `Log::_private::PrintVerbose/PrintInfo/PrintError(channels, file, line, fmt, ...)`.
* `Core/StringUtil.h`: `Str::PrintFmt`, `Str::PrintFmtArgs`.
* `Core/Atomic.h`: `AtomicUint32`, `Atomic::Load/Store/FetchAdd/FetchSub`.
* `Core/Jobs.h`: `JobsInitParams`, `Jobs::Initialize/Release/Dispatch/WaitForCompletionAndDelete`, `JobsType`, `JobsPriority`.
* `Core/System.h`: `Timer::GetTicks/Diff/ToMS`, `Thread::GetCurrentId`.

`git grep -n "Core/\|Mem::\|Jobs::\|Atomic::\|Timer::\|Random::\|Str::\|Log::_private\|Assert::\|BlitSort\|PLACEMENT_NEW"` lists call sites.

## Export to Junkyard

See the "Workflow: export the runtime to Junkyard" section of `CLAUDE.md`. Exported:
fused `src/base` (minus `containers/string*.cc`), `src/animation/runtime`, `src/geometry/runtime`, and the
include closure of `include/ozz/{base,animation/runtime,geometry/runtime}`.

## Gotchas

See the "Gotchas" section of `CLAUDE.md` at the repository root.
