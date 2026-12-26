import json, subprocess, sys, re, collections, concurrent.futures as cf
db = json.load(open(sys.argv[1]))
skip = ['ozz-animation-junkyard/extern/', '/offline/tools/', '/offline/gltf/', '/offline/fbx/', '/framework/tools/', '/test/']
def strict(f):
    f = f.replace('\\', '/')
    return not any(s in f for s in skip)
entries = [e for e in db if strict(e['file'])]
STL = re.compile(r'[\\/]vc[\\/]tools[\\/]msvc[\\/][^\\/]+[\\/]include[\\/]([^\\/\s.]+)\s*$', re.I)
def run(e):
    cmd = e['command']
    cmd = re.sub(r'\s/Fo\S+|\s/Fd\S+|\s/FS\b|\s[-/]Zi\b|\s/MP\b', ' ', cmd) + ' /showIncludes /Zs'
    r = subprocess.run(cmd, cwd=e['directory'], capture_output=True, text=True, shell=True)
    hits = set()
    for l in (r.stdout + r.stderr).splitlines():
        if 'Note: including file' in l:
            m = STL.search(l)
            if m: hits.add(m.group(1))
    return e['file'], hits, r.returncode
bad = collections.defaultdict(set); fails = 0
with cf.ThreadPoolExecutor(8) as ex:
    for f, hits, rc in ex.map(run, entries):
        fails += rc != 0
        for h in hits: bad[h].add(f)
print('translation units checked:', len(entries), 'compile failures:', fails)
for h, fs in sorted(bad.items()):
    print('  <%s> from %d TU(s), e.g. %s' % (h, len(fs), sorted(fs)[0]))
print('STL headers found:', len(bad))
