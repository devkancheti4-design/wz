"""aitw.py -- AITDCC Weissman: W = (R/Rg) * ln(Tg+1)/ln(T+1); T = sum over 16 files of median-of-3 (compress + decompress) wall s; gzip ref."""
import subprocess, time, os, sys, statistics, tempfile, math
D = os.environ.get('AITDCC', 'data'); import sys
FS = [os.path.join(D, x) for x in (sys.argv[1] if len(sys.argv) > 1 else 'ABCDEFGHIJKLMNOP')]
TMP = tempfile.mkdtemp(); O = TMP + '/o'; R = TMP + '/r'; WZ = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'wz')
C = {'gzip': (lambda f: ['sh', '-c', 'gzip -c "%s" > %s' % (f, O)], ['sh', '-c', 'gzip -dc %s > %s' % (O, R)]),
     'zstd-1': (lambda f: ['zstd', '-q', '-f', '-1', f, '-o', O], ['zstd', '-q', '-f', '-d', O, '-o', R]),
     'zstd-3': (lambda f: ['zstd', '-q', '-f', '-3', f, '-o', O], ['zstd', '-q', '-f', '-d', O, '-o', R]),
     'wz': (lambda f: [WZ, 'c', f, O], [WZ, 'd', O, R]),
     'wza': (lambda f: [WZ + 'a', 'c', f, O], [WZ + 'a', 'd', O, R]),
     'copy': (lambda f: ['cp', f, O], ['cp', O, R])}
def med(cmd):
    ts = []
    for _ in range(3):
        for p in (O,) if cmd[0] != 'zstd' or '-d' not in cmd else (): pass
        t = time.perf_counter(); subprocess.run(cmd, check=True, capture_output=True); ts.append(time.perf_counter() - t)
    return statistics.median(ts)
res = {}
for k, (c, d) in C.items():
    O_ = C_ = T = 0; ok = True
    for f in FS:
        for p in (O, R):
            if os.path.exists(p): os.chmod(p, 0o644); os.remove(p)
        tc = med(c(f)); sz = os.path.getsize(O); td = med(d); ok &= subprocess.run(['cmp', '-s', f, R]).returncode == 0
        O_ += os.path.getsize(f); C_ += sz; T += tc + td
    res[k] = (O_ / C_, T, ok)
Rg, Tg, _ = res['gzip']
print('files', len(FS), 'bytes', sum(map(os.path.getsize, FS)))
for k, (r, t, ok) in res.items(): print('%-7s ratio %.3f (%.1f%%)  t_total %.3f s  W %.3f  %s' % (k, r, 100 / r, t, (r / Rg) * math.log(Tg + 1) / math.log(t + 1), 'lossless' if ok else 'BAD'))
