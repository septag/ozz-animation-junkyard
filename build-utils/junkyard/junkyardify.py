#!/usr/bin/env python3
"""
junkyardify.py: mechanical part of the ozz-animation -> Junkyard (STL-free) port.

Applies idempotent, regex based rewrites to ozz sources so they don't depend on
C++ standard library headers anymore, and use the STL-free ozz replacements
(ozz/base/utility.h, algorithm.h, cmath.h, containers/*.h, log.h) that are
themselves built on Junkyard Core (extern/junkyard/Core).

It only handles the mechanical renames. Semantic changes (iostream, threads,
std::function, chrono...) are done by hand and documented in
build-utils/junkyard/PORTING.md. Run with --check afterwards to list every
remaining STL dependency in the STL-free scope.

Usage:
  python build-utils/junkyard/junkyardify.py           # rewrite files in place
  python build-utils/junkyard/junkyardify.py --dry-run # list files that would change
  python build-utils/junkyard/junkyardify.py --check   # report remaining STL usage
"""

import argparse
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))

# Directories (relative to ROOT, '/' separated) that must be STL-free.
STRICT_DIRS = ['include/ozz', 'src', 'samples', 'howtos']

# Paths excluded from the STL-free scope. These are offline tools that depend on
# third party STL based libraries (FBX SDK, tiny_gltf, jsoncpp) or on gtest.
EXCLUDED = [
    'include/ozz/animation/offline/fbx/',
    'include/ozz/animation/offline/tools/',
    'include/ozz/base/gtest_helper.h',
    'include/ozz/base/maths/gtest_math_helper.h',
    'src/animation/offline/fbx/',
    'src/animation/offline/gltf/',
    'src/animation/offline/tools/',
    'samples/framework/tools/',
]

# Offline tools (subset of EXCLUDED) only get a light transform so they compile
# against ozz STL-free containers and logger. They keep using the STL
# internally, because of their 3rd party dependencies (jsoncpp, tiny_gltf, FBX).
TOOLS_DIRS = [
    'include/ozz/animation/offline/fbx/',
    'include/ozz/animation/offline/tools/',
    'src/animation/offline/fbx/',
    'src/animation/offline/gltf/gltf2ozz.cc',
    'src/animation/offline/tools/',
    'samples/framework/tools/',
]

EXTENSIONS = ('.h', '.cc', '.cpp', '.inl')

# Files written for the Junkyard port (STL replacements). They are checked but
# never rewritten, as they legitimately mention std:: names in comments.
NO_TRANSFORM = [
    'include/ozz/base/platform.h',
    'include/ozz/base/utility.h',
    'include/ozz/base/algorithm.h',
    'include/ozz/base/cmath.h',
    'include/ozz/base/log.h',
    'include/ozz/base/containers/',
    'include/ozz/base/memory/',
    'src/base/log.cc',
    'src/base/memory/allocator.cc',
    'src/base/containers/string.cc',
]

# C++ wrappers of C headers -> C headers.
C_HEADERS = {
    'cassert': None,  # Removed, OZZ_ASSERT comes from ozz/base/platform.h
    'cstring': 'string.h',
    'cstdlib': 'stdlib.h',
    'cstdio': 'stdio.h',
    'cstddef': 'stddef.h',
    'cstdint': 'stdint.h',
    'cfloat': 'float.h',
    'climits': 'limits.h',
    'cctype': 'ctype.h',
    'cstdarg': 'stdarg.h',
    'ctime': 'time.h',
}

# C++ headers -> ozz STL-free replacement headers.
CPP_HEADERS = {
    'cmath': 'ozz/base/cmath.h',
    'limits': 'ozz/base/utility.h',
    'utility': 'ozz/base/utility.h',
    'type_traits': 'ozz/base/utility.h',
    'functional': 'ozz/base/utility.h',
    'algorithm': 'ozz/base/algorithm.h',
    'numeric': 'ozz/base/algorithm.h',
    'iterator': 'ozz/base/algorithm.h',
    'vector': 'ozz/base/containers/vector.h',
    'string': 'ozz/base/containers/string.h',
    'map': 'ozz/base/containers/map.h',
    'set': 'ozz/base/containers/set.h',
    'array': 'ozz/base/containers/array.h',
    'stack': 'ozz/base/containers/stack.h',
    'memory': 'ozz/base/memory/unique_ptr.h',
    'new': None,  # Placement new comes from Junkyard PLACEMENT_NEW
}

# std:: symbols -> ozz:: equivalents, grouped by the header providing them.
OZZ_SYMBOLS = {
    'ozz/base/utility.h': [
        'move', 'forward', 'swap', 'pair', 'make_pair', 'numeric_limits',
        'min', 'max', 'less', 'equal_to', 'declval', 'remove_reference',
        'remove_reference_t', 'is_trivially_copyable',
    ],
    'ozz/base/algorithm.h': [
        'sort', 'stable_sort', 'lower_bound', 'upper_bound', 'unique', 'fill',
        'fill_n', 'copy', 'reverse', 'max_element', 'min_element', 'is_sorted',
        'inplace_merge', 'for_each', 'transform', 'iota', 'find', 'find_if',
        'count', 'count_if', 'remove', 'remove_if', 'equal',
    ],
    'ozz/base/cmath.h': [
        'sqrt', 'abs', 'cos', 'sin', 'tan', 'acos', 'asin', 'atan', 'atan2',
        'fabs', 'floor', 'ceil', 'round', 'trunc', 'fmod', 'pow', 'copysign',
        'frexp', 'modf', 'isnan',
    ],
    'ozz/base/containers/vector.h': ['vector'],
    'ozz/base/containers/string.h': ['string', 'to_string'],
    'ozz/base/containers/array.h': ['array'],
    'ozz/base/containers/map.h': ['map'],
    'ozz/base/containers/set.h': ['set'],
    'ozz/base/containers/stack.h': ['stack'],
    'ozz/base/memory/unique_ptr.h': ['unique_ptr', 'make_unique'],
}

# std:: iostream manipulators -> ozz::log manipulators.
LOG_MANIPULATORS = ['endl', 'flush', 'hex', 'dec', 'boolalpha', 'noboolalpha']

# std:: C runtime symbols -> global C symbols.
C_SYMBOLS = [
    'memcpy', 'memset', 'memmove', 'memcmp', 'memchr', 'strlen', 'strcmp',
    'strncmp', 'strstr', 'strchr', 'strrchr', 'strcpy', 'strncpy', 'strcat',
    'strncat', 'snprintf', 'sprintf', 'vsnprintf', 'printf', 'fprintf',
    'fopen', 'fclose', 'fread', 'fwrite', 'fseek', 'ftell', 'fflush', 'fgets',
    'fputs', 'puts', 'atoi', 'atof', 'atol', 'strtol', 'strtoul', 'strtod',
    'strtof', 'tolower', 'toupper', 'isspace', 'isdigit', 'isalpha', 'isalnum',
    'qsort', 'exit', 'getenv', 'abort', 'FILE', 'size_t', 'ptrdiff_t',
    'int8_t', 'uint8_t', 'int16_t', 'uint16_t', 'int32_t', 'uint32_t',
    'int64_t', 'uint64_t', 'intptr_t', 'uintptr_t', 'time', 'clock',
]

INCLUDE_RE = re.compile(r'^(\s*#\s*include\s*)<([\w./]+)>(.*)$')


def rel(path):
    return os.path.relpath(path, ROOT).replace('\\', '/')


def is_strict(relpath):
    if not any(relpath.startswith(d + '/') for d in STRICT_DIRS):
        return False
    return not any(relpath.startswith(e) for e in EXCLUDED)


def iter_files():
    for d in STRICT_DIRS:
        for base, _, files in os.walk(os.path.join(ROOT, d)):
            for f in files:
                if f.endswith(EXTENSIONS):
                    p = os.path.join(base, f)
                    if is_strict(rel(p)):
                        yield p


def iter_tool_files():
    for t in TOOLS_DIRS:
        p = os.path.join(ROOT, t)
        if os.path.isfile(p):
            yield p
            continue
        for base, _, files in os.walk(p):
            for f in files:
                if f.endswith(EXTENSIONS):
                    yield os.path.join(base, f)


def transform_tool(text):
    """Light transform for tools: ozz::log manipulators and OZZ_ASSERT."""
    text = re.sub(r'(?<![\w])assert\(', 'OZZ_ASSERT(', text)
    text = re.sub(r'\bstd::(endl|flush)\b', r'ozz::log::\1', text)
    return text


def strip_comments_and_strings(line, in_block):
    """Returns (code, in_block): line content outside of comments/strings."""
    out = []
    i = 0
    n = len(line)
    while i < n:
        if in_block:
            j = line.find('*/', i)
            if j < 0:
                return ''.join(out), True
            i = j + 2
            in_block = False
            continue
        c = line[i]
        if line.startswith('//', i):
            break
        if line.startswith('/*', i):
            in_block = True
            i += 2
            continue
        if c == '"' or c == "'":
            q = c
            i += 1
            while i < n and line[i] != q:
                i += 2 if line[i] == '\\' else 1
            i += 1
            out.append(q + q)
            continue
        out.append(c)
        i += 1
    return ''.join(out), in_block


def transform(text):
    lines = text.split('\n')
    out = []
    for line in lines:
        m = INCLUDE_RE.match(line)
        if m:
            name = m.group(2)
            if name in C_HEADERS:
                repl = C_HEADERS[name]
                if repl is None:
                    continue
                line = '%s<%s>%s' % (m.group(1), repl, m.group(3))
            elif name in CPP_HEADERS:
                repl = CPP_HEADERS[name]
                if repl is None:
                    continue
                line = '%s"%s"%s' % (m.group(1), repl, m.group(3))
            out.append(line)
            continue
        out.append(line)
    text = '\n'.join(out)

    # assert( -> OZZ_ASSERT(, but not static_assert/OZZ_ASSERT/_assert.
    text = re.sub(r'(?<![\w])assert\(', 'OZZ_ASSERT(', text)

    for m in LOG_MANIPULATORS:
        text = re.sub(r'\bstd::%s\b' % m, 'ozz::log::%s' % m, text)
    for header, symbols in OZZ_SYMBOLS.items():
        for s in symbols:
            text = re.sub(r'\bstd::%s\b' % s, 'ozz::%s' % s, text)
    for s in C_SYMBOLS:
        text = re.sub(r'\bstd::%s\b' % s, s, text)

    # Removes duplicated includes introduced by header mapping.
    seen = set()
    out = []
    for line in text.split('\n'):
        key = line.strip()
        if key.startswith('#include') and key in seen:
            continue
        if key.startswith('#include'):
            seen.add(key)
        out.append(line)
    text = '\n'.join(out)

    # Ensures headers providing ozz:: replacements are included.
    for header, symbols in OZZ_SYMBOLS.items():
        if ('"%s"' % header) in text:
            continue
        pattern = r'\bozz::(%s)\b' % '|'.join(symbols)
        if re.search(pattern, text):
            text = add_include(text, header)
    return text


def add_include(text, header):
    lines = text.split('\n')
    last = -1
    for i, line in enumerate(lines):
        if line.lstrip().startswith('#include'):
            last = i
    if last < 0:
        return text
    lines.insert(last + 1, '#include "%s"' % header)
    return '\n'.join(lines)


def check(path):
    """Lists remaining STL dependencies of a file."""
    issues = []
    in_block = False
    with open(path, encoding='utf-8', errors='replace', newline='') as f:
        for num, line in enumerate(f.read().replace('\r\n', '\n').split('\n'), 1):
            m = INCLUDE_RE.match(line)
            if m and '.' not in m.group(2):
                issues.append((num, 'C++ std header <%s>' % m.group(2)))
                continue
            code, in_block = strip_comments_and_strings(line, in_block)
            for s in re.findall(r'\bstd::\w+', code):
                issues.append((num, s))
            if re.search(r'(?<![\w])assert\(', code):
                issues.append((num, 'assert('))
    return issues


# Runtime libraries (ozz_base, ozz_animation, ozz_geometry) must not use the
# dynamic ozz::string: runtime names are stored in packed buffers, and offline
# names use the fixed capacity ozz::name_string. ozz::string is only kept for
# offline tools, options and samples. --check enforces it.
RUNTIME_DIRS = [
    'include/ozz/base/',
    'include/ozz/animation/runtime/',
    'include/ozz/geometry/',
    'src/base/',
    'src/animation/runtime/',
    'src/geometry/',
]
RUNTIME_STRING_ALLOWED = [
    'include/ozz/base/containers/string.h',
    'include/ozz/base/containers/string_archive.h',
    'src/base/containers/string.cc',
    'src/base/containers/string_archive.cc',
]
DYNAMIC_STRING_INCLUDE_RE = re.compile(r'^\s*#\s*include\s*"ozz/base/containers/string(_archive)?\.h"')
DYNAMIC_STRING_RE = re.compile(r'(?<![\w.:])(ozz::)?string\b(?!\.h|_)')


# Runtime libraries use Junkyard Str:: functions instead of libc strings, and
# Junkyard asserts. stdio based ozz::io::File is kept (Junkyard uses memory
# streams). memcpy/memset/memmove are allowed, as Junkyard Core uses them.
RUNTIME_LIBC_ALLOWED = ['src/base/io/stream.cc']
RUNTIME_LIBC_INCLUDE_RE = re.compile(r'^\s*#\s*include\s*<(string|strings|stdio|stdlib|assert|ctype)\.h>')
RUNTIME_LIBC_CALL_RE = re.compile(
    r'(?<![\w.:>])(strlen|strnlen|strcmp|strncmp|strcpy|strncpy|strcat|strncat|'
    r'strchr|strrchr|strstr|strdup|stricmp|strcasecmp|_stricmp)\s*\(')


def is_runtime(relpath):
    return (any(relpath.startswith(d) for d in RUNTIME_DIRS) and
            relpath not in RUNTIME_STRING_ALLOWED)


def check_runtime_string(path):
    """Lists dynamic ozz::string usages in runtime libraries."""
    issues = []
    in_block = False
    with open(path, encoding='utf-8', errors='replace', newline='') as f:
        for num, line in enumerate(f.read().replace('\r\n', '\n').split('\n'), 1):
            if DYNAMIC_STRING_INCLUDE_RE.match(line):
                issues.append((num, 'runtime includes dynamic ozz::string header'))
                continue
            libc_allowed = rel(path) in RUNTIME_LIBC_ALLOWED
            if RUNTIME_LIBC_INCLUDE_RE.match(line) and not libc_allowed:
                issues.append((num, 'runtime includes libc header, use Junkyard Core'))
                continue
            if INCLUDE_RE.match(line):
                continue
            code, in_block = strip_comments_and_strings(line, in_block)
            if DYNAMIC_STRING_RE.search(code):
                issues.append((num, 'runtime uses dynamic ozz::string'))
            m = RUNTIME_LIBC_CALL_RE.search(code)
            if m and not libc_allowed:
                issues.append((num, 'runtime uses libc %s(), use Junkyard Str::' % m.group(1)))
    return issues


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawTextHelpFormatter)
    parser.add_argument('--dry-run', action='store_true')
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()

    if args.check:
        total = 0
        for p in sorted(iter_files()):
            for num, what in check(p):
                print('%s:%d: %s' % (rel(p), num, what))
                total += 1
        print('%d STL dependencies found in the STL-free scope.' % total)
        runtime = 0
        for p in sorted(iter_files()):
            if not is_runtime(rel(p)):
                continue
            for num, what in check_runtime_string(p):
                print('%s:%d: %s' % (rel(p), num, what))
                runtime += 1
        print('%d dynamic string / libc usages found in runtime libraries.' % runtime)
        return 1 if total or runtime else 0

    changed = 0
    for p in sorted(iter_files()):
        if any(rel(p).startswith(e) for e in NO_TRANSFORM):
            continue
        with open(p, encoding='utf-8', newline='') as f:
            raw = f.read()
        crlf = '\r\n' in raw
        text = raw.replace('\r\n', '\n')
        new = transform(text)
        if new != text:
            changed += 1
            print(('would change: ' if args.dry_run else 'changed: ') + rel(p))
            if not args.dry_run:
                if crlf:
                    new = new.replace('\n', '\r\n')
                with open(p, 'w', encoding='utf-8', newline='') as f:
                    f.write(new)
    for p in sorted(iter_tool_files()):
        with open(p, encoding='utf-8', errors='surrogateescape', newline='') as f:
            raw = f.read()
        crlf = '\r\n' in raw
        text = raw.replace('\r\n', '\n')
        new = transform_tool(text)
        if new != text:
            changed += 1
            print(('would change (tool): ' if args.dry_run else 'changed (tool): ') + rel(p))
            if not args.dry_run:
                if crlf:
                    new = new.replace('\n', '\r\n')
                with open(p, 'w', encoding='utf-8', errors='surrogateescape', newline='') as f:
                    f.write(new)
    print('%d file(s) %s.' % (changed, 'would change' if args.dry_run else 'changed'))
    return 0


if __name__ == '__main__':
    sys.exit(main())
