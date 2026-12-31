"""Poses a built item outside the game: reads its .toml and .mesh and moves its bodies by its joints. For check.py and preview.py."""
import math, os, struct, tomllib
import numpy as np

def rot(axis, deg):
    a = np.array(axis, float); a /= np.linalg.norm(a); t = np.radians(deg); K = np.array([[0, -a[2], a[1]], [a[2], 0, -a[0]], [-a[1], a[0], 0]])
    return np.eye(3) + np.sin(t) * K + (1 - np.cos(t)) * K @ K
def euler(d): return rot((0, 0, 1), d[2]) @ rot((0, 1, 0), d[1]) @ rot((1, 0, 0), d[0])      # only one of the three is ever given here

def parts(path):
    """name -> (parent, place, triangles, colours), all in the frame of the item as built."""
    b = open(path, 'rb').read(); _, _, n, ns, nv, ni = struct.unpack_from('<4s5I', b); o = 24; P = []
    for _ in range(n): P.append((b[o:o + 32].split(b'\0')[0].decode(), *struct.unpack_from('<i3f', b, o + 32))); o += 64
    S = [struct.unpack_from('<5I', b, o + 20 * i) for i in range(ns)]; o += 20 * ns
    W = np.frombuffer(b, np.dtype([('p', '<3f4'), ('n', '<3f4'), ('c', 'u1', 4)]), nv, o); I = np.frombuffer(b, '<u4', ni, o + 28 * nv); out, at = {}, []
    for name, parent, x, y, z in P: at.append((at[parent] if parent >= 0 else 0) + np.array((x, y, z), float))
    for part, _, first, count, _ in S:
        q = W[I[first:first + count]]; out[P[part][0]] = (P[P[part][1]][0] if P[part][1] >= 0 else None, at[part], (q['p'].astype(float) + at[part]).reshape(-1, 3, 3), q['c'][::3, :3].astype(float))
    return out

class Item:
    def __init__(self, store, item):
        self.name = item; self.D = tomllib.load(open(f'{store}/{item}.toml', 'rb')); self.P = parts(f'{store}/{item}.mesh'); self.bodies = {b['name']: b for b in self.D['body']}; self.root = self.D['body'][0]['name']
        self.J = {j['child']: j for j in self.D.get('joint', [])}; self.joints = {j['name']: j for j in self.D.get('joint', [])}; of = {b['part']: n for n, b in self.bodies.items()}; self.of = {}
        for n in self.P:
            q = n
            while q and q not in of: q = self.P[q][0]
            self.of[n] = of[q] if q else self.root                             # wheels hang on nothing: the game puts them on their axles
        self.aims = {}
        for q in ('lift', 'elbow'):                                             # the game aims these two halves at each other
            if q + '_barrel' in self.P: self.aims[q + '_barrel'], self.aims[q + '_rod'] = q + '_rod', q + '_barrel'
    def jointed(self, a, b): return any(self.J.get(x, {}).get('parent') == y for x, y in ((a, b), (b, a)))
    def limits(self, j): d = '_deg' if j['kind'] == 'hinge' else ''; return (j.get('min' + d, -1e9), j.get('max' + d, 1e9))
    def pose(self, **q):
        """body -> (turn, shift) for the joints given; the rest stand at 0."""
        for n, v in q.items(): lo, hi = self.limits(self.joints[n]); assert lo - 1e-6 <= v <= hi + 1e-6, (self.name, n, v, lo, hi)
        T = {}
        def of(b):
            if b in T: return T[b]
            if b not in self.J: T[b] = (np.eye(3), np.zeros(3)); return T[b]
            j = self.J[b]; R, t = of(j['parent']); a, x, v = np.array(j['axis'], float), np.array(j['at'], float), q.get(j['name'], 0)
            r, s = (rot(a, v), x - rot(a, v) @ x) if j['kind'] == 'hinge' else (np.eye(3), a * v)
            T[b] = (R @ r, R @ s + t); return T[b]
        for b in self.bodies: of(b)
        return T
    def place(self, T, body, at): R, t = T[body]; return R @ np.array(at, float) + t
    def mesh(self, T, by_part=False):
        """Triangles and colours in a pose; or, by_part, part -> (body, triangles)."""
        out = {}
        for n, (_, at, tri, col) in self.P.items():
            R, t = T[self.of[n]]; w = tri @ R.T + t
            if n in self.aims:
                a, b = [self.place(T, self.of[k], self.P[k][1]) for k in (n, self.aims[n])]; z = (b - a) / np.linalg.norm(b - a); x = T[self.of[n]][0] @ (1, 0, 0); y = np.cross(z, x); w = (tri - at) @ np.stack([x, y, z]) + a
            out[n] = (self.of[n], w, col)
        if by_part: return out
        return np.concatenate([o[1] for o in out.values()]), np.concatenate([o[2] for o in out.values()])
    def boxes(self, T, body):
        """The solid boxes of a body: (middle, axes as rows, halves)."""
        R, t = T[body]; out = []
        for s in self.bodies[body]['shape']: out.append((R @ np.array(s['at'], float) + t, (R @ euler(s.get('rot_deg', (0, 0, 0)))).T, np.array(s['box'], float)))
        return out

def even(item, info, q):
    """Fills in what the mod's code keeps by itself: a level bucket."""
    q = dict(q); lo = info.get('level_from', {})
    if 'level' in item.joints: q.setdefault('level', sum(k * q.get(n, 0) for n, k in lo.items()))
    return q

def allowed(f, q):
    """What the mod's code must keep to so that nothing sticks through anything: the rules of [service_van.guard] in figures.toml, for a pose.
    lead = upper - lower: how many degrees the second arm points up from level. rise: how far the end of the boom is over where it lies stowed."""
    g, s, l, r = f['guard'], abs(q.get('slew', 0)), q.get('lower', 0), q.get('reach', 0); lead = q.get('upper', 0) - l
    if lead > g['lead_max']: return False
    if g['beside'][0] <= s <= g['beside'][1]: return lead >= g['lead_min_beside']       # the bucket is out beside the van and may go down there
    rise = g['arms'][0] * math.sin(math.radians(l)) + (g['arms'][1] + r) * math.sin(math.radians(lead)); still, turned, longer = g['rise_min']; r = r if l <= g['low_max'] else 1      # low over its rest only with the first arm low
    return rise >= (longer if r > .02 else turned if s > .5 else still) - 1e-9
