---
description: Adapt ozz-animation sources to the Junkyard (STL-free) port after syncing upstream ozz or Junkyard Core
---

You are maintaining the Junkyard port of ozz-animation in this repository. Read `CLAUDE.md` and
`build-utils/junkyard/PORTING.md` first: they describe the port, its scope, every manual change and the
Junkyard Core API it depends on.

Something was just synced: Junkyard Core (copied into `extern/junkyard/Core` by `sync-junkyard.bat`),
upstream ozz-animation (merged into this branch), or both. Your job is to bring the port back to a
working, STL-free state. Do not run any built executable (samples, tools, tests): only build them.

1. **Find what changed.**
   - Junkyard Core: `extern/junkyard/PREVIOUS_REVISION.txt` and `REVISION.txt` hold the Junkyard
     commits. If both are known, `git -C ../Junkyard diff <prev>..<new> -- code/Core` shows Core changes;
     otherwise use `git diff -- extern/junkyard/Core`. Look for changes to the API listed in
     PORTING.md "Junkyard Core API used by ozz" (renamed/removed functions, signature changes, new
     requirements such as initialization, alignment or C++ standard).
   - Upstream ozz: `git log` / `git diff` since the last port commit. Look for unresolved merge
     conflicts (`git diff --name-only --diff-filter=U`, `<<<<<<<` markers). For a conflict in a hunk that
     is purely mechanical (`std::` vs `ozz::` renames, `assert` vs `OZZ_ASSERT`, `<cxxx>` includes), take
     upstream's version: the script re-applies the transform. For conflicts in files listed in
     PORTING.md "Manual (semantic) changes", merge upstream's logic and re-apply the `[junkyard]` change.
     New upstream files/directories: decide whether they belong to the STL-free scope or the tools scope,
     and update `STRICT_DIRS`/`EXCLUDED`/`TOOLS_DIRS` in `junkyardify.py` and the CMake lists if needed.

2. **Re-apply the mechanical transforms**: `python build-utils/junkyard/junkyardify.py`, then
   `python build-utils/junkyard/junkyardify.py --check`. Fix every remaining item by hand, following
   PORTING.md's replacement table. Prefer extending the STL-free replacement headers
   (`include/ozz/base/utility.h`, `algorithm.h`, `cmath.h`, `containers/*.h`, `log.h`) with the missing
   std-compatible piece over rewriting upstream call sites, and prefer extending `junkyardify.py`
   mappings when a new rename is mechanical, so the next sync is automatic. Use Junkyard Core
   facilities (Jobs, Atomic, Timer, Random, Str, Log, Mem) for anything semantic (threads, time,
   formatting...). Tag every manual change with a `// [junkyard]` comment.

3. **Adapt to Junkyard Core changes** at every call site listed in PORTING.md (and
   `git grep -n "Core/\|Mem::\|Jobs::\|Atomic::\|Timer::\|Random::\|Str::\|Log::_private\|Assert::\|BlitSort\|PLACEMENT_NEW"`).
   `build-utils/cmake/junkyard.cmake` globs `extern/junkyard/Core/*.cpp`: check new Core files build,
   and new link dependencies (system libraries) are added. Never edit `extern/junkyard/Core` itself:
   if Core has a bug that blocks the port, work around it in ozz and report it.

4. **Build** (Windows, from a VS developer environment; reuse existing build dirs if present):
   ```
   cmake -S . -B build/jy -G Ninja -DCMAKE_BUILD_TYPE=Debug -Dozz_build_fbx=OFF -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
   cmake --build build/jy -- -k 0
   cmake -S . -B build/jyr -G Ninja -DCMAKE_BUILD_TYPE=Release -Dozz_build_fbx=OFF
   cmake --build build/jyr -- -k 0
   ```
   Warnings are errors. Fix everything until all libraries, samples, howtos and tools build in both
   configurations. Every sample and howto must still build.

5. **Verify STL-freedom**: `--check` must report 0, and
   `python build-utils/junkyard/check_stl_includes.py build/jy/compile_commands.json` must report
   0 STL headers (it re-runs each STL-free translation unit with `/showIncludes /Zs`).

6. **Update documentation**: add any new manual change to PORTING.md's table, new Core API usage
   to its API list, and new gotchas to CLAUDE.md's "Gotchas" section.

7. **Export check**: `python build-utils/junkyard/export_junkyard.py --dry-run` must succeed (it fails on
   includes reaching excluded headers, unresolved includes, or file scope `using namespace` that would leak
   into Junkyard unity build). Fix the cause in ozz sources (tag `[junkyard]`), don't patch the export output.
   Don't run the real export unless asked: it writes into ../Junkyard.

8. **Report**: what changed upstream / in Core, what you adapted (file by file), anything you could not
   fix, and every new behavior difference or risk the user should verify when running the samples.
   Don't commit unless asked.
