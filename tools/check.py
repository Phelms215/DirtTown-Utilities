"""Poses the service van and looks for anything that sticks through anything else, for the rules its boom has to keep; also what the game asks
of item files, the rams' lengths, the tipping moment, and faces that would shimmer. usage: check.py <folder that models.py wrote>
Ends with 1 when something is wrong."""
import collections, itertools, math, os, random, re, sys, tomllib
from concurrent.futures import ProcessPoolExecutor
from quiet import workers
sys.dont_write_bytecode = True
import numpy as np
from overlap import triangles_meet
from preview import flicker
from rig import Item, even, parts, allowed, rot
import tipping

def folders(top): return f'{top}/utilities/utilities_models', f'{top}/utilities_items/official/utilities'
IT = {}
def van(S):
    if S not in IT: IT[S] = Item(S, 'util_service_van')
    return IT[S]
def sides(t, z): n = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); return t[np.abs(n @ z) < .99 * np.linalg.norm(n, axis=1)]
def clash(S, f, q):
    """[(body, body, where)] of everything drawn that crosses in this pose. Bodies on one hinge may touch round it."""
    it = van(S); T = it.pose(**even(it, f, q)); P = it.mesh(T, True); tri = collections.defaultdict(list); out = []
    for p, (b, w, _) in P.items():
        if p not in it.aims: tri[b if not p.startswith('wheel') else 'chassis'].append(w)
    tri = {b: np.concatenate(w) for b, w in tri.items()}
    for p in it.aims:                                                           # the rams against all but the pins they hang on
        pins = [it.place(T, it.of[k], it.P[k][1]) for k in (p, it.aims[p])]
        for b in tri:
            x = triangles_meet(P[p][1], tri[b]); x = np.array([y for y in x if min(np.linalg.norm(y - q_) for q_ in pins) > .14])
            if len(x): out.append((p, b, np.round(np.mean(x, 0), 2).tolist()))
    for a, b in itertools.combinations(tri, 2):
        u, v = tri[a], tri[b]
        if {a, b} == {'upper', 'tip'}: continue                                 # the one slides in the other
        if a.startswith('leg') or b.startswith('leg'):
            if 'chassis' in (a, b): continue
        x = triangles_meet(u, v)
        if len(x) and it.jointed(a, b):
            j = it.J[a] if a in it.J and it.J[a]['parent'] == b else it.J[b]; Rm, t = T[j['parent']]; o, d = Rm @ np.array(j['at'], float) + t, Rm @ np.array(j['axis'], float)
            x = x[np.linalg.norm(np.cross(x - o, d), axis=1) > {'slew': .40, 'lower': .30, 'upper': .32, 'level': .14}[j['name']]]
        if len(x): out.append((a, b, np.round(np.mean(x, 0), 2).tolist()))
    low = min(t[:, :, 1].min() for b, t in tri.items() if b in ('basket', 'tip', 'upper', 'lower'))
    if low < 0: out.append(('ground', 'boom', round(low, 2)))
    return out
def job(a): return a[2], clash(*a)
def run(S, f, Q):
    with ProcessPoolExecutor(workers()) as X: return list(X.map(job, [(S, f, q) for q in Q], chunksize=max(1, len(Q) // 200)))
def corners(it, f):
    J = [{}]
    for s in (0, 1, 5, 15, 30, 45, 69, 70, 80, 90, 100, 110, 111, 135, 150, 165, 175):
        for l in (0, 2, 5, 10, 20, 35, 50, 60, 70, 85):
            for lead in (-50, -45, -40, -30, -20, -10, -5, 0, 2, 5, 10, 30, 60, 80):
                for r in (0, 1.9):
                    q = dict(slew=s if (l + r) % 2 else -s, lower=l, upper=l + lead, reach=r)
                    if 0 <= q['upper'] <= 165 and allowed(f, q): J.append(q)
    return J
def chance(it, f, N, seed=7):
    R_ = random.Random(seed); J = []
    while len(J) < N:
        q = {k: R_.choice((lo, hi, R_.uniform(lo, hi), R_.uniform(lo, hi))) for k in ('slew', 'lower', 'upper', 'reach') for lo, hi in [it.limits(it.joints[k])]}
        if allowed(f, q): J.append(q)
    return J

def files(M, S, F):
    """What the game asks of the files, and that no name can meet another mod's."""
    bad = 0; D = tomllib.load(open(f'{S}/mod.toml', 'rb'))
    def wrong(*t): nonlocal bad; bad += 1; print('  WRONG', *t)
    ids = [i['id'] for i in D['item']]; names = []
    if len(set(ids)) != len(ids): wrong('an id twice')
    for i in D['item']:
        t = tomllib.load(open(f"{S}/{i['file']}", 'rb')); names.append(t['name']); mesh = parts(f"{S}/{t['model']['file']}"); have = {b['name'] for b in t['body']}
        if set(i) != {'id', 'file'} or i['file'] != i['id'] + '.toml' or re.search(r'_\d+$', i['id']) or not re.fullmatch(r'util_[a-z_0-9]+', i['id']): wrong('name', i)
        for b in t['body']:
            if not 5 <= b['mass'] <= 100000 or not 1 <= len(b['shape']) <= 60: wrong(i['id'], b['name'], b['mass'], len(b['shape']))
            if b.get('part', 'body') not in mesh: wrong(i['id'], 'no part', b['part'])
            if min(min(s['box']) for s in b['shape']) < .004: wrong(i['id'], 'a box thinner than 8 mm')
        for j in t.get('joint', []):
            if not {j['parent'], j['child']} <= have: wrong(i['id'], j['name'])
        J = {j['name'] for j in t.get('joint', [])}
        if J - {r['joint'] for r in t.get('ram', [])}: wrong(i['id'], 'a joint without a ram')
        r = [r['name'] for r in t.get('recovery', []) if 'name' in r]
        if len(set(r)) != len(r): wrong(i['id'], 'two places of the same name')
        for b in t['body']:                                                     # what is drawn and what is solid should be about as big
            if i['id'] == 'util_service_van': continue
            v = mesh['body'][2].reshape(-1, 3); H = [np.abs(np.linalg.multi_dot([rot(x, g) for x, g in zip(np.eye(3), s.get('rot_deg', (0, 0, 0)))])) @ s['box'] for s in b['shape']]; lo = np.min([np.array(s['at']) - h for s, h in zip(b['shape'], H)], 0); hi = np.max([np.array(s['at']) + h for s, h in zip(b['shape'], H)], 0); d = max(np.abs(lo - v.min(0)).max(), np.abs(hi - v.max(0)).max())
            if d > .16: wrong(i['id'], 'solid and drawn differ by %.2f m' % d, lo.round(2), v.min(0).round(2), hi.round(2), v.max(0).round(2))
            if v[:, 1].min() < -.02 and 'buried' not in F[i['id'][5:]]: wrong(i['id'], 'goes %.2f m into the ground' % -v[:, 1].min())
    if len(set(names)) != len(names): wrong('two items of the same name', [n for n in names if names.count(n) > 1])
    for f in os.listdir(S) + os.listdir(M):
        if not f.startswith('util_') and f not in ('mod.toml', 'figures.toml'): wrong(f)
    if set(os.listdir(S)) & set(os.listdir(M)): wrong('in both folders', set(os.listdir(S)) & set(os.listdir(M)))
    print('files: %d items, %d wrong' % (len(ids), bad)); return bad
def shimmer(path):
    P = parts(path); return os.path.basename(path), sum((flicker([(p[2], p[3])]) for n, p in P.items() if len(p[2]) > 1), [])

if __name__ == '__main__':
    M, S = folders(sys.argv[1] if len(sys.argv) > 1 else 'build-models'); F = tomllib.load(open(f'{M}/figures.toml', 'rb')); f = F['service_van']; it = van(S); bad = files(M, S, F)
    with ProcessPoolExecutor(workers()) as X:
        for n, h in X.map(shimmer, [f'{d}/{x}' for d in (M, S) for x in sorted(os.listdir(d)) if x.endswith('.mesh')]):
            if h: bad += 1; print('  SHIMMERS %s: %d places, first %s' % (n, len(h), h[0]))
    for n, joint, a, b in (('lift', 'lower', 'turret', 'lower'), ('elbow', 'upper', 'lower', 'upper')):
        D = []
        for l in np.linspace(*it.limits(it.joints[joint]), 60): T = it.pose(**{joint: l}); D.append(np.linalg.norm(it.place(T, b, it.P[n + '_rod'][1]) - it.place(T, a, it.P[n + '_barrel'][1])))
        x, y = f[n + '_ram']; ok = max(x, y) <= min(D) + .01 and x + y >= max(D) + .04; bad += not ok; print('%s ram: %.2f to %.2f m between its pins, barrel %.2f + rod %.2f: %s' % (n, min(D), max(D), x, y, 'fits' if ok else 'DOES NOT FIT'))
    w = tipping.worst(it, f, 200); ok = w[0] > 1.5; bad += not ok; print('200 kg in the bucket, on the wheels alone, the worst way to hold it: holds %.0f kNm against %.0f, %.2f times at %s' % (w[1], w[2], w[0], w[3]))
    w = tipping.corner(it, it.pose()); ok = w > 1.02; bad += not ok; print('driving round a corner, all stowed: it holds %.2f g before it rolls over' % w)
    for k in ('lower', 'upper'): need, has = tipping.strain(it, f, k, 200), next(r['relief'] for r in it.D['ram'] if r['joint'] == k); ok = has > 1.5 * need; bad += not ok; print('ram of %s: needs %.0f kNm at most, has %.0f%s' % (k, need / 1000, has / 1000, '' if ok else ' TOO WEAK'))
    at = lambda q: it.place(it.pose(**even(it, f, q)), 'basket', f['bucket_floor']['at'])
    J = corners(it, f) + chance(it, f, 1500); H = [at(q) for q in J]; c = np.array(it.joints['slew']['at']); i = int(np.argmax([h[1] for h in H])); k = int(np.argmin([h[1] for h in H])); o = int(np.argmax([math.hypot(*(h - c)[[0, 2]]) for h in H]))
    print('bucket floor: highest %.2f m at %s; lowest %.2f m at %s; farthest out %.2f m' % (H[i][1], J[i], H[k][1], J[k], math.hypot(*(H[o] - c)[[0, 2]])))
    by = collections.OrderedDict()
    for q, h in run(S, f, J):
        for a, b, w in h: by.setdefault((a, b), []).append((q, w))
    for k, v in by.items(): print('  MEET %-8s %-8s %4d poses, first %s at %s' % (*k, len(v), {a: round(b, 1) for a, b in v[0][0].items()}, v[0][1]))
    bad += len(by); print('%d poses looked at' % len(J)); print('all well' if not bad else '%d things wrong' % bad); sys.exit(bool(bad))
