#!/usr/bin/env python3
"""Runs the cases matching argv[1] (argv[2:]: extra plusargs of tb.v) and checks:
no resync after the first lock, all output lines / frames the same number of
clocks, every output picture line shows one whole source line, in order,
repeated Y_RPT+1 times, margins of the 2-line buffer (time from write to read,
from last read to the next write)."""
import sys, os, re, subprocess, tempfile, concurrent.futures as cf
here = os.path.dirname(os.path.abspath(__file__))
def run(c, extra):
    name, args, rpt, ht, il = c.split('|'); rpt, ht, il = int(rpt), int(ht), int(il)
    fd, fn = tempfile.mkstemp(); os.close(fd)
    subprocess.run([here+'/obj_dir/tb'] + args.split() + extra + ['+OUT='+fn], stdout=subprocess.DEVNULL, check=True)
    H, T, V, E, L, R, M = [], [], [], [], [], [], None
    for l in open(fn):
        p = l.split()
        if p[0] == 'H': H.append(int(p[1])); T.append(float(p[2]))
        elif p[0] == 'V': V.append(int(p[1]))
        elif p[0] == 'E': E.append(int(p[1]))
        elif p[0] == 'L': L.append(tuple(map(int, p[1:])))
        elif p[0] == 'R': R.append(int(p[2]))
        elif p[0] == 'M': M = [float(x) for x in p[1:]]
    os.unlink(fn)
    hl = sorted(set(b-a for a, b in zip(H, H[1:]))); vl = sorted(set(b-a for a, b in zip(V, V[1:])))
    err = []
    if R: err.append('resyncs %d' % len(R))
    if hl != [ht]: err.append('line lengths %s' % hl[:4])
    if vl and vl[-1]-vl[0] > (il and 1): err.append('frame lengths %s' % vl[:4])
    torn = sum(1 for x in L if x[1] > 1)
    if torn: err.append('torn lines %d' % torn)
    # sequence of source lines: groups of equal tags
    g = []
    for x in L:
        k = (x[2], x[3])
        if g and g[-1][0] == k: g[-1][1] += 1
        else: g.append([k, 1])
    seq = sum(1 for a, b in zip(g, g[1:]) if b[0][0] == a[0][0] and b[0][1] != a[0][1]+1 and b[0][1]-a[0][1] < 20)
    rep = {}
    for a in g[2:-2]: rep[a[1]] = rep.get(a[1], 0)+1
    main = max(rep, key=rep.get)
    if main != rpt+1: err.append('repeats %s' % rep)
    if seq: err.append('order %d' % seq)
    # duration of the output lines in ns, over 4 frames in the middle
    d = [b-a for a, b in zip(T, T[1:])]; mean = sum(d)/len(d)
    # output frame period
    vt = [T[H.index(v)] for v in V if v in set(H)] if len(V) < 800 else []
    fd = [b-a for a, b in zip(vt, vt[1:])]
    js = '%.0f' % (max(fd)-min(fd)) if fd else '-'
    lp = float(re.search(r'LP=(\d+)', args).group(1))/65536/27*1000
    e2 = E[len(E)//2:]
    ok = not err and M[0] > 0 and M[1] > 0
    return ok, '%-4s %-20s lag %4d..%4d  margin write>read %4.1f%% read>write %4.1f%% of a line  line time %+.0f..%+.0fppm  frame jitter %s ns  repeats %s %s' % ('ok' if ok else 'BAD', name, min(e2), max(e2), 100*M[0]/lp, 100*M[1]/lp,
        (min(d)/mean-1)*1e6, (max(d)/mean-1)*1e6, js, rep, '; '.join(err))
if __name__ == '__main__':
    pat = sys.argv[1] if len(sys.argv) > 1 else '.'; extra = sys.argv[2:]
    if not any(a.startswith('+NF') for a in extra): extra.append('+NF=26')
    cs = [l for l in subprocess.run([here+'/cases'], capture_output=True, text=True).stdout.split('\n') if l and re.search(pat, l.split('|')[0])]
    nb = 0
    with cf.ThreadPoolExecutor(os.cpu_count()) as ex:
        for ok, s in ex.map(lambda c: run(c, extra), cs): nb += not ok; print(s, flush=True)
    print('%d cases, %d bad' % (len(cs), nb))
