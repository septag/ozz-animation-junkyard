# CLAUDE.md

This is a fork of [ozz-animation](https://github.com/guillaumeblanc/ozz-animation) ported to run on top of
**Junkyard Core** (`extern/junkyard/Core`, a copy of `../Junkyard/code/Core`), without any C++ standard
library (STL) header. Read `build-utils/junkyard/PORTING.md` for the full description of the port:
scope, replacement table, every manual change, and the Junkyard API it relies on.

## Rules

- **No STL** in `include/`, `src/` (except offline tools), `samples/` (except `samples/framework/tools`) and
  `howtos/`. C runtime headers (`<string.h>`, `<math.h>`, `<stdio.h>`...) are fine. Use the `ozz::`
  replacements (`ozz/base/utility.h`, `algorithm.h`, `cmath.h`, `containers/*.h`, `memory/*.h`, `log.h`)
  or Junkyard Core (Jobs, Atomic, Timer, Random, Str...).
- Offline tools (`src/animation/offline/{tools,gltf,fbx}`, `samples/framework/tools`) and `test/` may use
  the STL (jsoncpp, tiny_gltf, FBX SDK, gtest are STL based).
- `assert` → `OZZ_ASSERT`. Placement new → `PLACEMENT_NEW(ptr, T)(args)`. Logging → `ozz::log::Log/LogV/Out/Err`.
- **Never edit `extern/junkyard/Core`**: it's overwritten by `sync-junkyard.bat`. Fix Core issues in
  `../Junkyard`, or work around them on the ozz side and report them.
- Tag every manual change to an upstream file with a `// [junkyard]` comment, and record it in PORTING.md.
- Don't run built executables (samples/tools/tests). Building is fine.
- Working tree uses CRLF line endings for upstream files: preserve the existing line endings when editing.

## Workflow: re-sync after an upstream ozz merge or a Junkyard Core update

```bat
sync-junkyard.bat              :: copy ../Junkyard/code/Core, run junkyardify.py, launch claude "/junkyard-sync"
sync-junkyard.bat --no-claude  :: only copy Core + mechanical transforms
sync-junkyard.bat --headless   :: run the prompt non interactively (claude -p)
```

`/junkyard-sync` (`.claude/commands/junkyard-sync.md`) is the adaptation prompt: diff what changed,
re-run the transforms, fix the rest by hand, build Debug + Release, verify STL-freedom, update docs, report.

Tools:
- `python build-utils/junkyard/junkyardify.py [--dry-run|--check]`: idempotent mechanical rewrite of the
  STL-free scope; `--check` must report 0 remaining STL dependencies.
- `python build-utils/junkyard/check_stl_includes.py build/jy/compile_commands.json`: compiles every
  STL-free translation unit with `/showIncludes /Zs` (MSVC) and reports transitively included STL headers.

## Workflow: export the runtime to Junkyard

```bat
export-to-junkyard.bat              :: writes ../Junkyard/code/External/ozz
export-to-junkyard.bat --dry-run    :: lists what would change
```

`build-utils/junkyard/export_junkyard.py` fuses the runtime libraries (ozz_base, ozz_animation, ozz_geometry)
into `ozz_*.cpp`, copies the runtime headers (include closure, never offline/options/tests/dynamic string),
and rewrites every quoted include relative to the including file (Junkyard has no include directories):
`"ozz/..."` and `"Core/..."` become `"../../Core/Log.h"` style paths. It refuses to export if
`junkyardify.py --check` fails, if `../Junkyard/code/Core` differs from `extern/junkyard/Core` (sync first, or
`--force`), if an include doesn't resolve, or if a file scope `using namespace` would leak into Junkyard's unity
build (`code/UnityBuild.inl` compiles the fused files and the whole engine as one translation unit).
`MANIFEST.txt` lists exported files, so files that aren't produced anymore are removed on the next export.
Never edit `code/External/ozz`. The repository sources keep upstream include style, only the export rewrites.

Junkyard side: `code/Animation/Anim.h/.cpp` (`Anim::Initialize/Release`, proxy allocator "Animation"), listed in
`projects/Windows/Junkyard.vcxproj(.filters)`, `projects/CMake/CMakeLists.txt` and `code/UnityBuild.inl`.

## Build (Windows, VS developer prompt)

```bat
cmake -S . -B build/jy -G Ninja -DCMAKE_BUILD_TYPE=Debug -Dozz_build_fbx=OFF -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build/jy -- -k 0
cmake -S . -B build/jyr -G Ninja -DCMAKE_BUILD_TYPE=Release -Dozz_build_fbx=OFF
cmake --build build/jyr -- -k 0
```

Visual Studio 2022 solution (`build/vs2022/ozz.sln`, startup project `sample_playback`):

```bat
cmake -S . -B build/vs2022 -G "Visual Studio 17 2022" -A x64
```

Samples load `media/` and `README.md` from their binary directory (`build/vs2022/samples/<name>/`), which
is VS default debugger working directory. Executables are postfixed per configuration (`_d` Debug, `_r` Release,
`_rd` RelWithDebInfo, `_rs` MinSizeRel), so configurations don't overwrite each other's exe/pdb.

Never execute built binaries from the build: `ozz_build_run_tools` (OFF) gates upstream's dump2ozz
post-build step, `ozz_build_data` (OFF) gates fbx2ozz data generation.

Warnings are errors (/W4 /WX). C++20 is required (Junkyard Core). `ozz_build_tests` defaults to OFF.

Integrating into Junkyard: set `ozz_junkyard_core_target` to Junkyard's existing Core target so ozz links
the same Core instead of building its own `ozz_junkyard_core` copy (two copies of Core = duplicated
globals/ODR issues). Junkyard builds with `/MD`, so `ozz_build_msvc_rt_dll` defaults to ON.

## Gotchas

Behavior differences with upstream ozz / the STL that matter when using or modifying the port:

**Containers**
- `ozz::map` / `ozz::set` are sorted vectors ("flat"): insert/erase invalidate **all** iterators and
  references, insertion is O(n), and `map::iterator->first` isn't const-protected (don't modify keys).
  No `multimap`/`multiset`, no node handles, no hint inserts.
- `ozz::vector` iterators are raw pointers; no `vector<bool>` specialization (it's a real array of bools);
  out of range `at()` uses `ASSERT_ALWAYS` (no exceptions). Growth is x2, min 8 elements.
- Runtime libraries must not use the dynamic `ozz::string` (`--check` fails). Names in `RawSkeleton::Joint`,
  `RawAnimation`, `RawTrack` are `ozz::name_string` (`fixed_string<OZZ_MAX_NAME_LENGTH>`, 64 bytes = 63 chars).
  Longer names assert in debug and are **silently truncated in release**, which can make two names collide
  (joint lookups by name, importer joint/track matching). Raise `OZZ_MAX_NAME_LENGTH` for the whole build
  if assets need it, and bake with asserts enabled. `fixed_string` is ~N+4 bytes inline, so don't make it huge.
- `ozz::string` (options, samples, tools) has no small string optimization (every non empty string allocates),
  is `char` only, and its `to_string(float/double)` uses `%f`, like `std::to_string`.
- `ozz::sort` uses Junkyard `BlitSort` for trivially copyable types (it has a `T swap[512]` stack buffer: watch fiber
  stack sizes when sorting big elements inside a job), and a **non-stable** heap sort otherwise.
  `ozz::stable_sort` only accepts trivially copyable types.
- `deque.h, list.h, queue.h, unordered_map.h, unordered_set.h, intrusive_list.h` are `#error` stubs.

**Memory**
- All ozz allocations go to `Mem::GetDefaultAlloc()`, or the allocator set with
  `ozz::memory::SetDefaultMemAllocator()`. It must be thread safe when ozz is used from several threads
  (jobs), and must outlive all ozz objects allocated with it. Each block stores its allocator, so changing
  it later is safe.
- Every allocation has a header (32 bytes for alignments <= 32, else `alignment` bytes) in front of the user pointer, and alignment is at least `CONFIG_MACHINE_ALIGNMENT`.
- Like upstream, the default allocator asserts on leaks at static destruction (`ozz::memory::GetAllocationCount()`).
  Junkyard's own allocators may already be released by then.
- Junkyard Core issue: `Mem::GetDefaultAlloc()` always returns the heap allocator, ignoring `Mem::SetDefaultAlloc()`.
  Use `ozz::memory::SetDefaultMemAllocator()` to redirect ozz.
- ozz static objects (options registration, default allocator) allocate/log before `main`, so they use
  Junkyard Core before the engine initializes it.

**Asserts / debug**
- `OZZ_ASSERT` and `OZZ_IF_DEBUG` are keyed on Junkyard's `CONFIG_ENABLE_ASSERT` (from `_DEBUG`/`DEBUG`), not `NDEBUG`.
  A Release build with `CONFIG_ENABLE_ASSERT=1` (Junkyard ReleaseDev) keeps ozz asserts. Non-MSVC Debug
  builds get `_DEBUG` from `junkyard.cmake`.
- `OZZ_ASSERT` is an expression (like `assert`), reporting through `Assert::DebugMessage` + fail callback + `DEBUG_BREAK`.

**Logging**
- `ozz::log` streams are buffered per line (1024 chars) and sent to Junkyard `LOG_VERBOSE/INFO/ERROR`
  on `endl`/`'\n'`/destruction. Each `ozz::log::Log()` temporary is one log entry: text split
  across temporaries without `endl` ends up as separate lines. `LogV` → verbose, `Log`/`Out` → info,
  `Err` → error (which may break into the debugger if Junkyard's `breakOnErrors` is set).
- No `std::setw/setfill/setprecision`: use `ozz::log::FloatPrecision`/`precision()`. Floats print with `%g` by default.

**Threading**
- The multithread sample uses one `Jobs::Dispatch` with one group per grain instead of recursive `std::async`.
  It initializes Junkyard Jobs in `OnInitialize` and releases them in `OnDestroy`; inside Junkyard, Jobs are already
  initialized by the engine, so don't initialize them twice. Waiting happens on the main thread (blocking).
- ozz runtime jobs (`SamplingJob`, `BlendingJob`...) are synchronous and thread agnostic. Use one `SamplingJob::Context` per job.

**Misc**
- Math uses the C runtime (`<math.h>`) via `ozz/base/cmath.h`, not Junkyard's math approximations.
- Junkyard Core headers are pulled in by `platform.h`, so Junkyard macros/functions (`ASSERT`, `Max`, `Min`, `Swap`...)
  are visible from every ozz header.
- Offline tools still use the STL; on clang/gcc with libc++/libstdc++, `<math.h>` may itself pull C++ headers.
- Tests (gtest) aren't ported and are disabled.
