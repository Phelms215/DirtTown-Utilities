"""How far the van is from tipping over, and what its rams have to hold. For check.py. From power/tools."""
import math
import numpy as np
from rig import allowed, even

def middle(b):
    """A body's centre of mass: the one its file gives, else the middle of its boxes by volume."""
    if 'center_of_mass' in b: return np.array(b['center_of_mass'], float)
    v = np.array([np.prod(s['box']) for s in b['shape']]); return (np.array([s['at'] for s in b['shape']], float) * v[:, None]).sum(0) / v.sum()
def masses(it, T):
    """(kg, middle) of every body and of the wheels."""
    w = it.D['wheels']; return [(b['mass'], it.place(T, n, middle(b))) for n, b in it.bodies.items()] + [(w['mass'], np.array([s * a['track'] / 2, w['radius'], a['z']])) for a in it.D['axle'] for s in (1, -1)]
def arms(f):
    for l in (0, 15, 30, 45, 60, 75, 85):
        for lead in (-50, -25, 0, 20, 40, 60, 80):
            for r in (0, 1.9):
                if 0 <= l + lead <= 165: yield dict(lower=l, upper=l + lead, reach=r)
def worst(it, f, kg):
    """The least holding ratio with `kg` in the bucket, on the wheels alone, their springs left out: (ratio, kNm, kNm, pose)."""
    F = [np.array([s * a['track'] / 2, 0, a['z']]) for a, s in zip([it.D['axle'][i] for i in (0, 0, 1, 1)], (1, -1, -1, 1))]; c = sum(F) / 4; W = (1e9, 0, 0, None)
    for q in arms(f):
        for s in (-175, -135, -90, -45, 0, 45, 90, 135, 175):
            p = dict(q, slew=s)
            if not allowed(f, p): continue
            T = it.pose(**even(it, f, p)); L = masses(it, T) + [(kg, it.place(T, 'basket', f['bucket_floor']['at']))]
            for a, b in zip(F, F[1:] + F[:1]):
                e = b - a; n = np.array([-e[2], 0, e[0]]); n /= np.linalg.norm(n); n = n if (c - a) @ n > 0 else -n; m = [k * 9.81 * ((x - a) @ n) for k, x in L]; hold, tip = sum(x for x in m if x > 0), -sum(x for x in m if x < 0)
                if hold / max(tip, 1) < W[0]: W = (hold / max(tip, 1), hold / 1000, tip / 1000, p)
    return W
def corner(it, T):
    """The sideways pull, in g, at which it rolls over on its wheels. The tyres hold 1: above that it slides, below it falls."""
    L = masses(it, T); return sum(a['track'] for a in it.D['axle']) / 2 / len(it.D['axle']) / (sum(m * x[1] for m, x in L) / sum(m for m, _ in L))
def strain(it, f, joint, kg):
    """The most an arm's hinge has to hold, Nm: the weight beyond it."""
    j = it.joints[joint]; kids = {j['child']}; most = 0
    for _ in it.bodies: kids |= {c for c, k in it.J.items() if k['parent'] in kids}
    for q in arms(f):
        T = it.pose(**even(it, f, q)); o = it.place(T, j['parent'], j['at']); most = max(most, abs(sum(m * 9.81 * (p - o)[2] for m, p in [(b['mass'], it.place(T, n, middle(b))) for n, b in it.bodies.items() if n in kids] + [(kg, it.place(T, 'basket', f['bucket_floor']['at']))])))
    return most
