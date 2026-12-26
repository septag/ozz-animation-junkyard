#!/usr/bin/env python3
"""Exports ozz-animation runtime libraries to Junkyard, as amalgamated sources.

Output (default ../Junkyard/code/External/ozz), no build system needed:

  ozz_base.cpp, ozz_animation.cpp, ozz_geometry.cpp   fused runtime libraries
  ozz/...                                            runtime headers
  REVISION.txt, MANIFEST.txt, LICENSE.md

Every quoted include is rewritten relative to the file that includes it
("ozz/base/platform.h", "Core/Base.h"...), following Junkyard convention where
there's no include directory. Junkyard Core is used from ../Junkyard/code/Core,
never copied.

Only runtime code is exported. Offline libraries, options, tools, tests and
dynamic ozz::string aren't. The header set is the include closure of runtime
headers and sources, and the export fails if it reaches anything excluded.

Output is also checked for file scope using-directives: Junkyard unity build
(UnityBuild.inl) compiles fused files and the whole engine in a single
translation unit, so they would leak into engine code.

Never edit the output: it's overwritten on every export. Files from a
previous export that aren't produced anymore are removed (MANIFEST.txt).

Usage:
  python build-utils/junkyard/export_junkyard.py [--junkyard ../Junkyard]
         [--dry-run] [--skip-check] [--force]
"""

import argparse
import datetime
import filecmp
import os
import re
import subprocess
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
INCLUDE_DIR = os.path.join(ROOT, 'include')
SRC_DIR = os.path.join(ROOT, 'src')
EXTERN_CORE_DIR = os.path.join(ROOT, 'extern', 'junkyard', 'Core')

# Fused libraries: output name, source directory, recursive.
LIBRARIES = [
    ('ozz_base', 'src/base', True),
    ('ozz_animation', 'src/animation/runtime', False),
    ('ozz_geometry', 'src/geometry/runtime', False),
]

# Runtime sources that aren't exported: dynamic ozz::string is for offline
# tools, options and samples only.
EXCLUDED_SOURCES = [
    'src/base/containers/string.cc',
    'src/base/containers/string_archive.cc',
]

# Public headers exported, and include closure roots (with fused sources).
HEADER_ROOTS = [
    'include/ozz/base',
    'include/ozz/animation/runtime',
    'include/ozz/geometry/runtime',
]

# Headers that must never be exported, nor reached by the include closure.
# Test headers (gtest_*.h) are excluded too.
EXCLUDED_HEADERS = [
    'include/ozz/base/containers/string.h',
    'include/ozz/base/containers/string_archive.h',
    'include/ozz/base/containers/deque.h',
    'include/ozz/base/containers/list.h',
    'include/ozz/base/containers/queue.h',
    'include/ozz/base/containers/unordered_map.h',
    'include/ozz/base/containers/unordered_set.h',
    'include/ozz/base/containers/intrusive_list.h',
]
EXCLUDED_HEADER_DIRS = [
    'include/ozz/animation/offline/',
    'include/ozz/options/',
]

INCLUDE_RE = re.compile(r'^(\s*#\s*include\s*)"([^"]+)"(.*)$')
HEADER_EXTENSIONS = ('.h', '.inl')


def rel(path):
    return os.path.relpath(path, ROOT).replace('\\', '/')


def fwd(path):
    return path.replace('\\', '/')


def read(path):
    with open(path, encoding='utf-8', newline='') as f:
        return f.read().replace('\r\n', '\n')


def is_excluded_header(relpath):
    return (relpath in EXCLUDED_HEADERS or
            any(relpath.startswith(d) for d in EXCLUDED_HEADER_DIRS) or
            os.path.basename(relpath).startswith('gtest_'))


def global_scope_leaks(content):
    """Lists file scope using-directives, tracking brace depth."""
    leaks = []
    depth = 0
    in_block = False
    for num, line in enumerate(content.split('\n'), 1):
        code = ''
        i = 0
        # Strips comments, string and char literals.
        while i < len(line):
            if in_block:
                end = line.find('*/', i)
                if end < 0:
                    break
                in_block = False
                i = end + 2
                continue
            c = line[i]
            if line.startswith('//', i):
                break
            if line.startswith('/*', i):
                in_block = True
                i += 2
                continue
            if c in '"\'':
                j = i + 1
                while j < len(line) and line[j] != c:
                    j += 2 if line[j] == '\\' else 1
                i = j + 1
                continue
            code += c
            i += 1
        stripped = code.strip()
        if depth == 0 and not stripped.startswith('#') and re.match(r'using\s+namespace\b', stripped):
            leaks.append((num, 'using namespace'))
        depth += code.count('{') - code.count('}')
    return leaks


class ExportError(Exception):
    pass


class Exporter:
    def __init__(self, junkyard_dir):
        self.junkyard_dir = os.path.abspath(junkyard_dir)
        self.code_dir = os.path.join(self.junkyard_dir, 'code')
        self.core_dir = os.path.join(self.code_dir, 'Core')
        self.out_dir = os.path.join(self.code_dir, 'External', 'ozz')
        self.outputs = {}  # output path -> content

    # Include resolution, in the ozz repository.
    def resolve(self, include, from_file, allow_private):
        """Returns ('ozz', path) | ('core', path) | ('private', path)."""
        if include.startswith('Core/'):
            return 'core', os.path.join(self.core_dir, *include.split('/')[1:])
        if include.startswith('ozz/'):
            path = os.path.normpath(os.path.join(INCLUDE_DIR, include))
            if os.path.isfile(path):
                return 'ozz', path
        local = os.path.normpath(os.path.join(os.path.dirname(from_file), include))
        if os.path.isfile(local):
            kind = 'ozz' if local.startswith(INCLUDE_DIR + os.sep) else 'private'
            return kind, local
        if allow_private:
            private = os.path.normpath(os.path.join(SRC_DIR, include))
            if os.path.isfile(private):
                return 'private', private
        raise ExportError('%s: unresolved include "%s"' % (rel(from_file), include))

    def check_header_allowed(self, path, from_file):
        if is_excluded_header(rel(path)):
            raise ExportError('%s includes excluded header %s: runtime must not depend on it'
                              % (rel(from_file), rel(path)))

    def output_header_path(self, path):
        return os.path.join(self.out_dir, os.path.relpath(path, INCLUDE_DIR))

    def rewrite_include(self, kind, target, out_file):
        """Include path of target (repository path) from out_file."""
        if kind == 'core':
            out_target = target
        else:
            out_target = self.output_header_path(target)
        return fwd(os.path.relpath(out_target, os.path.dirname(out_file)))

    # Header closure.
    def collect_headers(self, sources):
        roots = []
        for d in HEADER_ROOTS:
            for base, _, files in os.walk(os.path.join(ROOT, d)):
                for f in sorted(files):
                    p = os.path.join(base, f)
                    if f.endswith(HEADER_EXTENSIONS) and not is_excluded_header(rel(p)):
                        roots.append(p)
        headers = set()
        pending = list(roots)
        for src in sources:
            pending.extend(self.includes_of(src, allow_private=True, kinds=('ozz',)))
        while pending:
            h = pending.pop()
            if h in headers:
                continue
            headers.add(h)
            pending.extend(self.includes_of(h, allow_private=False, kinds=('ozz',)))
        return sorted(headers)

    def includes_of(self, path, allow_private, kinds):
        found = []
        for line in read(path).split('\n'):
            m = INCLUDE_RE.match(line)
            if not m:
                continue
            kind, target = self.resolve(m.group(2), path, allow_private)
            if kind == 'private':
                found.extend(self.includes_of(target, True, kinds))
                continue
            if kind == 'ozz':
                self.check_header_allowed(target, path)
            if kind in kinds:
                found.append(target)
        return found

    # Content generation.
    def banner(self, sources):
        return ('// Generated by ozz-animation-junkyard build-utils/junkyard/export_junkyard.py,\n'
                '// do not edit. Source: %s\n' % ', '.join(sources))

    def rewrite_file(self, path, out_file, allow_private, inlined):
        """Rewrites includes of path for out_file, inlining private headers."""
        lines = []
        for line in read(path).split('\n'):
            m = INCLUDE_RE.match(line)
            if not m:
                lines.append(line)
                continue
            kind, target = self.resolve(m.group(2), path, allow_private)
            if kind == 'private':
                if target in inlined:
                    lines.append('// Private include %s already inlined.' % rel(target))
                else:
                    inlined.add(target)
                    lines.append('// Inlines private include %s' % rel(target))
                    lines.append(self.rewrite_file(target, out_file, True, inlined))
                    lines.append('// End of private include %s' % rel(target))
                continue
            if kind == 'ozz':
                self.check_header_allowed(target, path)
            lines.append('%s"%s"%s' % (m.group(1), self.rewrite_include(kind, target, out_file), m.group(3)))
        return '\n'.join(lines)

    def library_sources(self, src_dir, recursive):
        sources = []
        base_dir = os.path.join(ROOT, src_dir)
        for base, dirs, files in os.walk(base_dir):
            dirs.sort()
            for f in sorted(files):
                p = os.path.join(base, f)
                if f.endswith('.cc') and rel(p) not in EXCLUDED_SOURCES:
                    sources.append(p)
            if not recursive:
                break
        return sources

    def build(self):
        all_sources = []
        for name, src_dir, recursive in LIBRARIES:
            sources = self.library_sources(src_dir, recursive)
            if not sources:
                raise ExportError('No source found for %s in %s' % (name, src_dir))
            all_sources.extend(sources)
            out_file = os.path.join(self.out_dir, name + '.cpp')
            inlined = set()
            parts = [self.banner([src_dir])]
            for src in sources:
                parts.append('// Fuses %s\n' % rel(src))
                parts.append(self.rewrite_file(src, out_file, True, inlined))
            self.outputs[out_file] = '\n'.join(parts)

        for header in self.collect_headers(all_sources):
            out_file = self.output_header_path(header)
            self.outputs[out_file] = (self.banner([rel(header)]) +
                                      self.rewrite_file(header, out_file, False, set()))

        license_path = os.path.join(ROOT, 'LICENSE.md')
        if os.path.isfile(license_path):
            self.outputs[os.path.join(self.out_dir, 'LICENSE.md')] = read(license_path)

        self.outputs[os.path.join(self.out_dir, 'REVISION.txt')] = self.revision()
        manifest = sorted(fwd(os.path.relpath(p, self.out_dir)) for p in self.outputs)
        manifest.append('MANIFEST.txt')
        self.outputs[os.path.join(self.out_dir, 'MANIFEST.txt')] = '\n'.join(sorted(manifest)) + '\n'

    def revision(self):
        def git(*args):
            try:
                return subprocess.run(['git', '-C', ROOT] + list(args), capture_output=True,
                                      text=True, check=True).stdout.strip()
            except (OSError, subprocess.CalledProcessError):
                return 'unknown'
        dirty = git('status', '--porcelain', '--', 'include', 'src')
        core_rev = 'unknown'
        rev_file = os.path.join(ROOT, 'extern', 'junkyard', 'REVISION.txt')
        if os.path.isfile(rev_file):
            core_rev = read(rev_file).strip()
        return ('ozz-animation-junkyard: %s%s\n'
                'Junkyard Core synced: %s\n'
                'Exported: %s\n' % (git('rev-parse', 'HEAD'),
                                    ' (with local changes)' if dirty and dirty != 'unknown' else '',
                                    core_rev, datetime.date.today().isoformat()))

    # Verification: every quoted include of the output must resolve relatively,
    # and nothing leaks to the global namespace (Junkyard unity build compiles
    # all fused files and the engine in a single translation unit).
    def verify(self):
        errors = []
        for out_file, content in self.outputs.items():
            if not out_file.endswith(('.cpp',) + HEADER_EXTENSIONS):
                continue
            for num, what in global_scope_leaks(content):
                errors.append('%s:%d: %s at global scope, leaks into unity builds'
                              % (fwd(os.path.relpath(out_file, self.code_dir)), num, what))
            for num, line in enumerate(content.split('\n'), 1):
                m = INCLUDE_RE.match(line)
                if not m:
                    continue
                target = os.path.normpath(os.path.join(os.path.dirname(out_file), m.group(2)))
                if target not in self.outputs and not os.path.isfile(target):
                    errors.append('%s:%d: unresolved include "%s"'
                                  % (fwd(os.path.relpath(out_file, self.code_dir)), num, m.group(2)))
        if errors:
            raise ExportError('\n'.join(errors))

    def check_core(self):
        """Engine Core must match the Core ozz port was built and checked with."""
        if not os.path.isdir(self.core_dir):
            raise ExportError('Junkyard Core not found in %s' % self.core_dir)
        diffs = []

        def compare(dcmp, prefix):
            for f in dcmp.left_only + dcmp.right_only + dcmp.diff_files + dcmp.funny_files:
                diffs.append(prefix + f)
            for name, sub in dcmp.subdirs.items():
                compare(sub, prefix + name + '/')
        compare(filecmp.dircmp(EXTERN_CORE_DIR, self.core_dir), '')
        return diffs

    def write(self, dry_run):
        manifest_path = os.path.join(self.out_dir, 'MANIFEST.txt')
        stale = []
        if os.path.isfile(manifest_path):
            for line in read(manifest_path).split('\n'):
                line = line.strip()
                if not line or '..' in line.split('/'):
                    continue
                p = os.path.normpath(os.path.join(self.out_dir, line))
                if p not in self.outputs and os.path.isfile(p):
                    stale.append(p)
        changed = 0
        for path, content in sorted(self.outputs.items()):
            if os.path.isfile(path) and read(path) == content:
                continue
            changed += 1
            if not dry_run:
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, 'w', encoding='utf-8', newline='\n') as f:
                    f.write(content)
        for p in stale:
            print(('would remove: ' if dry_run else 'removed: ') + fwd(os.path.relpath(p, self.code_dir)))
            if not dry_run:
                os.remove(p)
        print('%d file(s) %s, %d unchanged, in %s' %
              (changed, 'would change' if dry_run else 'written',
               len(self.outputs) - changed, fwd(self.out_dir)))


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawTextHelpFormatter)
    parser.add_argument('--junkyard', default=os.path.join(ROOT, '..', 'Junkyard'),
                        help='Junkyard root directory (default: ../Junkyard)')
    parser.add_argument('--dry-run', action='store_true', help='Reports changes only')
    parser.add_argument('--skip-check', action='store_true',
                        help="Doesn't run junkyardify.py --check first")
    parser.add_argument('--force', action='store_true',
                        help='Exports even if Junkyard Core differs from extern/junkyard/Core')
    args = parser.parse_args()

    if not args.skip_check:
        r = subprocess.run([sys.executable, os.path.join(ROOT, 'build-utils', 'junkyard', 'junkyardify.py'),
                            '--check'])
        if r.returncode:
            print('junkyardify.py --check failed, fix the port before exporting.')
            return 1

    exporter = Exporter(args.junkyard)
    try:
        diffs = exporter.check_core()
        if diffs:
            print('Junkyard Core differs from extern/junkyard/Core (run sync-junkyard.bat, build, '
                  'then export):')
            for d in diffs[:20]:
                print('  ' + d)
            if len(diffs) > 20:
                print('  ... %d more' % (len(diffs) - 20))
            if not args.force:
                return 1
        exporter.build()
        exporter.verify()
    except ExportError as e:
        print('Export failed:\n' + str(e))
        return 1

    exporter.write(args.dry_run)
    return 0


if __name__ == '__main__':
    sys.exit(main())
