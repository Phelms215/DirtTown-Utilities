"""Dirt Town .mesh (DIGM v2) writer and a few flat-shaded primitives. +x left, +y up, +z forward, metres."""
import math, struct, warnings
import numpy as np
warnings.filterwarnings('ignore', 'Arrays of 2-dimensional')

V3 = lambda *a: np.array(a, float)
class Part:
    def __init__(self, name, at=(0, 0, 0), parent=None):
        self.name, self.at, self.parent, self.tris = name, np.array(at, float), parent, []   # `at` in item frame

    def quad(self, a, b, c, d, col): self.tris += [(a, b, c, col), (a, c, d, col)]

    def convex(self, faces, col):
        """Faces as point loops; each is wound to look away from the solid's middle."""
        mid = np.mean([p for f in faces for p in f], axis=0)
        for f in faces:
            f = [np.array(p, float) for p in f]
            n = sum(np.cross(f[i] - f[0], f[i + 1] - f[0]) for i in range(1, len(f) - 1))
            if np.dot(n, np.mean(f, axis=0) - mid) < 0: f = f[::-1]
            for i in range(1, len(f) - 1): self.tris.append((f[0], f[i], f[i + 1], col))

    def box(self, at, half, col):
        x, y, z = at; a, b, c = half
        self.prism([(z - c, y - b), (z + c, y - b), (z + c, y + b), (z - c, y + b)], x - a, x + a, col)

    def prism(self, zy, x0, x1, col):
        """A convex side profile of (z, y) points run from x0 to x1."""
        t = [np.cross(np.subtract(zy[(i + 1) % len(zy)], zy[i]), np.subtract(zy[(i + 2) % len(zy)], zy[(i + 1) % len(zy)])) for i in range(len(zy))]; assert min(t) > -1e-9 or max(t) < 1e-9, ('not convex', zy)
        L = [(x0, y, z) for z, y in zy]; R = [(x1, y, z) for z, y in zy]; n = len(zy)
        self.convex([L, R] + [[L[i], L[(i + 1) % n], R[(i + 1) % n], R[i]] for i in range(n)], col)

    def tube(self, a, b, r, col, n=16, r2=None):
        a, b = np.array(a, float), np.array(b, float); w = (b - a) / np.linalg.norm(b - a)
        u = np.cross(w, (0, 1, 0) if abs(w[1]) < .9 else (1, 0, 0)); u /= np.linalg.norm(u); v = np.cross(w, u)
        ring = [math.cos(t) * u + math.sin(t) * v for t in np.linspace(0, 2 * math.pi, n, endpoint=False)]
        A = [a + r * q for q in ring]; B = [b + (r if r2 is None else r2) * q for q in ring]
        for i in range(1, n - 1): self.tris += [(A[0], A[i + 1], A[i], col), (B[0], B[i], B[i + 1], col)]
        for i in range(n):
            j = (i + 1) % n
            self.tris += [(A[i], A[j], B[j], col, (ring[i], ring[j], ring[j])), (A[i], B[j], B[i], col, (ring[i], ring[j], ring[i]))]

    def cbox(self, at, half, col, c=.04, axis=0):
        """A box with its four long edges chamfered, run along `axis`."""
        i, j = [k for k in range(3) if k != axis]; hi, hj = half[i], half[j]; c = min(c, hi * .9, hj * .9)
        loop = [(-hi + c, -hj), (hi - c, -hj), (hi, -hj + c), (hi, hj - c), (hi - c, hj), (-hi + c, hj), (-hi, hj - c), (-hi, -hj + c)]
        def P(u, e):
            q = [0, 0, 0]; q[axis] = at[axis] + e * half[axis]; q[i] = at[i] + u[0]; q[j] = at[j] + u[1]; return q
        L = [P(u, -1) for u in loop]; R = [P(u, 1) for u in loop]
        self.convex([L, R] + [[L[k], L[(k + 1) % 8], R[(k + 1) % 8], R[k]] for k in range(8)], col)

    def loft(self, A, B, col):
        """A solid between two loops of as many points."""
        n = len(A); self.convex([A, B] + [[A[i], A[(i + 1) % n], B[(i + 1) % n], B[i]] for i in range(n)], col)

    def path(self, pts, r, col, n=8, closed=False, caps=True):
        """A bent tube through the points, its bends smooth: one skin, no joints in it."""
        P = [np.array(p, float) for p in pts]; m = len(P); rings = []; u = None
        for i in range(m):
            a, b = (P[(i - 1) % m], P[(i + 1) % m]) if closed or 0 < i < m - 1 else (P[max(i - 1, 0)], P[min(i + 1, m - 1)])
            d1, d2 = P[i] - a, b - P[i]; d1, d2 = [d / max(np.linalg.norm(d), 1e-9) for d in (d1, d2)]; w = d1 + d2; w /= np.linalg.norm(w)
            if u is None: u = np.cross(w, (0, 1, 0) if abs(w[1]) < .9 else (1, 0, 0))
            u = u - w * (u @ w); u /= np.linalg.norm(u); v = np.cross(w, u); rings.append((P[i], [math.cos(t) * u + math.sin(t) * v for t in np.linspace(0, 2 * math.pi, n, endpoint=False)]))
        for i in range(m if closed else m - 1):
            (a, A), (b, B) = rings[i], rings[(i + 1) % m]; k = 0
            if closed and i == m - 1: k = int(np.argmax([A[0] @ q for q in B]))
            for j in range(n):
                g = (j + 1) % n; q = [a + r * A[j], a + r * A[g], b + r * B[(g + k) % n], b + r * B[(j + k) % n]]; s = [A[j], A[g], B[(g + k) % n], B[(j + k) % n]]
                self.tris += [(q[0], q[1], q[2], col, (s[0], s[1], s[2])), (q[0], q[2], q[3], col, (s[0], s[2], s[3]))]
        if not closed and caps:
            for (c, R), e in ((rings[0], -1), (rings[-1], 1)):
                for i in range(1, n - 1): t = (c + r * R[0], c + r * R[i], c + r * R[i + 1]); self.tris.append((*(t if e > 0 else t[::-1]), col))

    def lathe(self, at, axis, prof, n=24, flat=False):
        """Turns a profile about an axis through `at`. prof: (along the axis, radius, colour of the band up to the next point). Going along the
        axis with the solid under it, the outside is up: a profile runs up from the axis, over, and down to it again."""
        at, w = np.array(at, float), np.array(axis, float); w /= np.linalg.norm(w); u = np.cross(w, (0, 1, 0) if abs(w[1]) < .9 else (1, 0, 0)); u /= np.linalg.norm(u); v = np.cross(w, u)
        ring = [math.cos(t) * u + math.sin(t) * v for t in np.linspace(0, 2 * math.pi, n, endpoint=False)]
        for (x0, r0, col), (x1, r1, _) in zip(prof, prof[1:]):
            if col is None: continue
            L = math.hypot(x1 - x0, r1 - r0); nx, nr = -(r1 - r0) / L, (x1 - x0) / L
            for i in range(n):
                j = (i + 1) % n; q = [at + w * x + ring[k] * r for x, r, k in ((x0, r0, i), (x0, r0, j), (x1, r1, j), (x1, r1, i))]; s = [w * nx + ring[k] * nr for k in (i, j, j, i)]
                for a, b, c in ((0, 1, 2), (0, 2, 3)):
                    if np.linalg.norm(np.cross(q[b] - q[a], q[c] - q[a])) > 1e-10: self.tris.append((q[a], q[b], q[c], col) if flat else (q[a], q[b], q[c], col, (s[a], s[b], s[c])))

    def shell(self, at, prof, t0, t1, wall, col, inner, n=12):
        """Part of a round case that lies along z, from the angle t0 to t1 (degrees, 0 is +x, 90 is up), hollow, its cut edges closed. prof: (z, radius)."""
        at = np.array(at, float); A = np.radians(np.linspace(t0, t1, n + 1)); P = lambda z, r, a: at + (r * math.cos(a), r * math.sin(a), z); q = [(z, max(r - wall, .001)) for z, r in prof]
        def face(a, b, c, d, way, k):
            f = [a, b, c, d]; m = np.cross(c - a, d - b); f = f if m @ way > 0 else f[::-1]
            for t in ((f[0], f[1], f[2]), (f[0], f[2], f[3])):
                if np.linalg.norm(np.cross(t[1] - t[0], t[2] - t[0])) > 1e-10: self.tris.append((*t, k))
        for (z0, r0), (z1, r1), (_, s0), (_, s1) in zip(prof, prof[1:], q, q[1:]):
            for a, b in zip(A, A[1:]):
                m = V3(math.cos((a + b) / 2) * (z1 - z0), math.sin((a + b) / 2) * (z1 - z0), r0 - r1); face(P(z0, r0, a), P(z0, r0, b), P(z1, r1, b), P(z1, r1, a), m, col); face(P(z0, s0, a), P(z0, s0, b), P(z1, s1, b), P(z1, s1, a), -m, inner)
            for a, e in ((A[0], -1), (A[-1], 1)): face(P(z0, r0, a), P(z1, r1, a), P(z1, s1, a), P(z0, s0, a), V3(-math.sin(a), math.cos(a), 0) * e, col)
        for (z, r), (_, s_), e in ((prof[0], q[0], -1), (prof[-1], q[-1], 1)):
            for a, b in zip(A, A[1:]): face(P(z, r, a), P(z, r, b), P(z, s_, b), P(z, s_, a), V3(0, 0, e), col)

    def add(self, other, R=np.eye(3), at=(0, 0, 0)):
        """Another part's triangles, turned and moved."""
        at = np.array(at, float)
        for t in other.tris: self.tris.append((*(R @ np.array(a, float) + at for a in t[:3]), t[3], *[[R @ np.array(n, float) for n in m] for m in t[4:]]))

def write_mesh(path, parts):
    index = {p.name: i for i, p in enumerate(parts)}
    head, subs, verts, count = b'', b'', [], 0
    for i, p in enumerate(parts):
        par = index[p.parent] if p.parent else -1
        assert par < i, p.name
        rel = p.at - (parts[par].at if p.parent else 0)
        head += p.name.encode().ljust(32, b'\0') + struct.pack('<i7f', par, *rel, 0, 0, 0, 1)
        subs += struct.pack('<5I', i, 10, count, 3 * len(p.tris), 0)
        for a, b, c, col, *smooth in p.tris:
            n = np.cross(np.subtract(b, a), np.subtract(c, a)); n = n / max(np.linalg.norm(n), 1e-12)
            for q, m, k in zip((a, b, c), smooth[0] if smooth else (n, n, n), (col,) * 3): verts.append(struct.pack('<6f4B', *(np.array(q, float) - p.at), *m, *k, 255))
        count += 3 * len(p.tris)
    with open(path, 'wb') as f:
        f.write(b'DIGM' + struct.pack('<5I', 2, len(parts), len(parts), count, count) + head + subs
                + b''.join(verts) + np.arange(count, dtype='<u4').tobytes())
    return count // 3
