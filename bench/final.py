"""final.py -- wz (auto route) vs zstd levels on a file set; CLI wall time best of 3; Weissman vs zstd -3 (alpha 1, ms)."""
import subprocess, time, os, json, sys, math, tempfile
WZ = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'wz'); name, files = sys.argv[1], sys.argv[2:]
TMP = tempfile.mkdtemp(); O = TMP + '/o'; R = TMP + '/r'
Z = [('zstd--fast=5', ['--fast=5']), ('zstd--fast=3', ['--fast=3']), ('zstd--fast=1', ['--fast=1'])] + [('zstd-%d' % l, ['-%d' % l]) for l in (1, 3, 6, 9, 12, 15, 19)]
def tm(cmd):
    b = 1e18
    for _ in range(3):
        for p in (O, R):
            if os.path.exists(p): os.remove(p)
        t = time.perf_counter(); subprocess.run(cmd, check=True, capture_output=True); b = min(b, time.perf_counter() - t)
    return b * 1000
res = {}
for f in files:
    n = os.path.basename(f); r = res[n] = {'n': os.path.getsize(f)}
    for k, a in Z: t = tm(['zstd', '-q', '-f', '-T1'] + a + [f, '-o', O]); r[k] = (os.path.getsize(O), t)
    t = tm([WZ, 'c', f, O]); r['wz'] = (os.path.getsize(O), t)
    td = tm([WZ, 'd', O, R]) if False else None
    subprocess.run([WZ, 'c', f, O], check=True); subprocess.run([WZ, 'd', O, R], check=True); r['wz_ok'] = subprocess.run(['cmp', '-s', f, R]).returncode == 0; r['wz_td'] = td
    print(n, flush=True)
json.dump(res, open('final_%s.json' % name, 'w'), indent=1)
def W(r, k): return (r['zstd-3'][0] / r[k][0]) * (math.log(r['zstd-3'][1]) / math.log(r[k][1]))
print('%-11s %7s %9s %9s %8s %8s  %s' % ('file', 'MB', 'W wz', 'best zstd', 'level', 'ratio+%', 'round trip'))
g = gz = 0
for n, r in res.items():
    bz = max((k for k, _ in Z), key=lambda k: W(r, k)); g += math.log(W(r, 'wz')); gz += math.log(W(r, bz))
    print('%-11s %7.1f %9.3f %9.3f %13s %7.1f%%  %s' % (n[:11], r['n'] / 2**20, W(r, 'wz'), W(r, bz), bz, 100 * (r['zstd-3'][0] / r['wz'][0] - 1), 'exact' if r['wz_ok'] else 'BAD'))
N = len(res); print('geo-mean W: wz %.3f | best zstd level per file %.3f | zstd -3 = 1.000' % (math.exp(g / N), math.exp(gz / N)))
tot = lambda k: (sum(r[k][0] for r in res.values()), sum(r[k][1] for r in res.values())); zc, zt = tot('zstd-3'); wc, wt = tot('wz')
print('whole set: zstd -3 %d B %.0f ms | wz %d B %.0f ms | W %.3f' % (zc, zt, wc, wt, (zc / wc) * (math.log(zt) / math.log(wt))))
