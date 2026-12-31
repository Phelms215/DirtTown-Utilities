"""Do two bodies stick through each other: their solid boxes, and the drawn triangles. For check.py."""
import numpy as np

def boxes_meet(a, b, slack=.01):
    """Two turned boxes (middle, axes as rows, halves): how deep they are in one another, 0 when no more than `slack`."""
    (ca, A, ha), (cb, B, hb) = a, b; d = cb - ca
    if d @ d > (np.sqrt(ha @ ha) + np.sqrt(hb @ hb)) ** 2: return 0
    L = [*A, *B] + [np.cross(x, y) for x in A for y in B]; least = 1e9
    for n in L:
        q = np.linalg.norm(n)
        if q < 1e-6: continue
        n = n / q; least = min(least, np.abs(A @ n) @ ha + np.abs(B @ n) @ hb - abs(d @ n))
        if least <= slack: return 0
    return least

def triangles_meet(P, Q, eps=5e-4, most=4000000):
    """The places where triangles of P cross triangles of Q. Touching, or lying flat on one another, is not crossing."""
    if not len(P) or not len(Q): return np.zeros((0, 3))
    p0, p1, q0, q1 = P.min(1), P.max(1), Q.min(1), Q.max(1); lo, hi = np.maximum(p0.min(0), q0.min(0)), np.minimum(p1.max(0), q1.max(0))
    if (lo > hi).any(): return np.zeros((0, 3))
    k = ((p1 >= lo) & (p0 <= hi)).all(1); P, p0, p1 = P[k], p0[k], p1[k]; k = ((q1 >= lo) & (q0 <= hi)).all(1); Q, q0, q1 = Q[k], q0[k], q1[k]; out = []
    if not len(P) or not len(Q): return np.zeros((0, 3))
    step = max(1, most // len(Q))
    for i in range(0, len(P), step):
        m = np.ones((len(P[i:i + step]), len(Q)), bool)
        for x in range(3): m &= (p1[i:i + step, None, x] > q0[None, :, x] + eps) & (p0[i:i + step, None, x] < q1[None, :, x] - eps)
        a, b = np.nonzero(m)
        if len(a): out.append(cross(P[i + a], Q[b], eps))
    return np.concatenate(out) if out else np.zeros((0, 3))

def cross(A, B, eps):
    na = np.cross(A[:, 1] - A[:, 0], A[:, 2] - A[:, 0]); nb = np.cross(B[:, 1] - B[:, 0], B[:, 2] - B[:, 0]); la, lb = np.linalg.norm(na, axis=1), np.linalg.norm(nb, axis=1)
    k = (la > 1e-9) & (lb > 1e-9); A, B, na, nb = A[k], B[k], na[k] / la[k, None], nb[k] / lb[k, None]
    db = np.einsum('ijk,ik->ij', B - A[:, :1], na); da = np.einsum('ijk,ik->ij', A - B[:, :1], nb)
    k = (db.max(1) > eps) & (db.min(1) < -eps) & (da.max(1) > eps) & (da.min(1) < -eps); A, B, na, nb, da, db = A[k], B[k], na[k], nb[k], da[k], db[k]
    if not len(A): return np.zeros((0, 3))
    D = np.cross(na, nb); L = np.linalg.norm(D, axis=1); k = L > 1e-6; A, B, da, db, D = A[k], B[k], da[k], db[k], D[k] / L[k, None]
    def span(T, d):                                                             # where the triangle's edges go through the other's plane, along the line both planes share
        lo, hi = np.full(len(T), np.inf), np.full(len(T), -np.inf); at = np.zeros((len(T), 2, 3))
        for i in range(3):
            j = (i + 1) % 3; m = (d[:, i] > 0) != (d[:, j] > 0); s = np.where(m, d[:, i] / np.where(m, d[:, i] - d[:, j], 1), 0); x = T[:, i] + (T[:, j] - T[:, i]) * s[:, None]; t = np.einsum('ij,ij->i', x, D)
            u = m & (t < lo); at[u, 0] = x[u]; lo = np.where(m, np.minimum(lo, t), lo); u = m & (t > hi); at[u, 1] = x[u]; hi = np.where(m, np.maximum(hi, t), hi)
        return lo, hi, at
    a0, a1, pa = span(A, da); b0, b1, pb = span(B, db); k = np.minimum(a1, b1) - np.maximum(a0, b0) > eps
    return np.where((a0 > b0)[:, None], pa[:, 0], pb[:, 0])[k]
