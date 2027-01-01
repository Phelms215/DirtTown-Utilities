"""Draws the built models as PNG pictures, to look at them without the game.
usage: preview.py <folder that models.py wrote> <folder for the pictures> [name ...]"""
import os, struct, sys, zlib
from concurrent.futures import ProcessPoolExecutor
from quiet import workers
import tomllib
import numpy as np
sys.dont_write_bytecode = True
from rig import Item, even, parts, rot

def load(path): P = parts(path); return np.concatenate([p[2] for p in P.values()]), np.concatenate([p[3] for p in P.values()])
def put(mesh, at=(0, 0, 0), yaw=0, scale=(1, 1, 1), pitch=0): R = rot((0, 1, 0), yaw) @ rot((1, 0, 0), pitch); return (mesh[0] * scale) @ R.T + at, mesh[1]
def ground(x0, x1, z0, z1, n=1.0, y=-.002):
    T, C = [], []
    for i, x in enumerate(np.arange(x0, x1, n)):
        for k, z in enumerate(np.arange(z0, z1, n)):
            a, b, c, d = (x, y, z), (x, y, z + n), (x + n, y, z + n), (x + n, y, z); T += [(a, b, c), (a, c, d)]; C += [(146, 120, 88) if (i + k) % 2 else (140, 114, 83)] * 2
    return np.array(T, float), np.array(C, float)

def draw(meshes, eye, at, w=900, h=640, f=2.1, fine=2):
    T = np.concatenate([m[0] for m in meshes]); C = np.concatenate([m[1] for m in meshes]); W, H = w * fine, h * fine
    eye, at = np.array(eye, float), np.array(at, float); z = at - eye; z /= np.linalg.norm(z); x = np.cross(z, (0, 1, 0)); x /= np.linalg.norm(x); y = np.cross(x, z)
    N = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); N /= np.linalg.norm(N, axis=1)[:, None] + 1e-12; keep = ((T - eye) @ z > .02).all(1) & (np.einsum('ij,ij->i', N, T[:, 0] - eye) < 0)
    T, C, N = T[keep], C[keep], N[keep]; L = np.array([.45, .8, .4]); L /= np.linalg.norm(L); col = C * (.45 + .55 * np.clip(N @ L, 0, 1))[:, None]
    Q = T - eye; cz = Q @ z; X = W / 2 + Q @ x / cz * f * H / 2; Y = H / 2 - Q @ y / cz * f * H / 2; img = np.full((H, W, 3), (176, 198, 214), float); zb = np.zeros((H, W))
    for i in range(len(T)):
        px, py, iz = X[i], Y[i], 1 / cz[i]; x0, x1, y0, y1 = max(int(px.min()), 0), min(int(px.max()) + 1, W - 1), max(int(py.min()), 0), min(int(py.max()) + 1, H - 1)
        if x0 > x1 or y0 > y1: continue
        d = (px[1] - px[0]) * (py[2] - py[0]) - (px[2] - px[0]) * (py[1] - py[0])
        if abs(d) < 1e-9: continue
        gx, gy = np.arange(x0, x1 + 1)[None] + .5, np.arange(y0, y1 + 1)[:, None] + .5
        u = ((gx - px[0]) * (py[2] - py[0]) - (px[2] - px[0]) * (gy - py[0])) / d; v = ((px[1] - px[0]) * (gy - py[0]) - (gx - px[0]) * (py[1] - py[0])) / d
        q = iz[0] + u * (iz[1] - iz[0]) + v * (iz[2] - iz[0]); zz = zb[y0:y1 + 1, x0:x1 + 1]; m = (u >= 0) & (v >= 0) & (u + v <= 1) & (q > zz); zz[m] = q[m]; img[y0:y1 + 1, x0:x1 + 1][m] = col[i]
    return img.reshape(h, fine, w, fine, 3).mean((1, 3)).clip(0, 255).astype('u1')

def png(path, a):
    h, w, _ = a.shape; raw = b''.join(b'\0' + a[i].tobytes() for i in range(h)); c = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    with open(path, 'wb') as f: f.write(b'\x89PNG\r\n\x1a\n' + c(b'IHDR', struct.pack('>2I5B', w, h, 8, 2, 0, 0, 0)) + c(b'IDAT', zlib.compress(raw)) + c(b'IEND', b''))
def sheet(path, pictures, across=2):
    rows = [np.concatenate(pictures[i:i + across], 1) for i in range(0, len(pictures), across)]; png(path, np.concatenate([r for r in rows if r.shape == rows[0].shape], 0))

def flicker(meshes, near=.0012):
    """Pairs of faces that look the same way, lie in one plane, overlap, and differ in colour: those shimmer in the game."""
    T = np.concatenate([m[0] for m in meshes]); C = np.concatenate([m[1] for m in meshes]); N = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); A = np.linalg.norm(N, axis=1); ok = A > 1e-8; T, C, N = T[ok], C[ok], N[ok] / A[ok][:, None]
    D = np.einsum('ij,ij->i', N, T[:, 0]); order = np.argsort(D); bad = []
    for a_, i in enumerate(order):
        for j in order[a_ + 1:]:
            if D[j] - D[i] > near: break
            if N[i] @ N[j] < .9999 or np.abs(C[i] - C[j]).max() < 1: continue
            u = T[i][1] - T[i][0]; u /= np.linalg.norm(u); v = np.cross(N[i], u); a, b = [np.stack([t @ u, t @ v], 1) for t in (T[i], T[j])]; apart = False
            for s, o in ((a, b), (b, a)):                                       # do they overlap by more than a millimetre?
                for k in range(3):
                    e = s[(k + 1) % 3] - s[k]; m = np.array([-e[1], e[0]]) / (np.linalg.norm(e) + 1e-12); p, q = s @ m, o @ m
                    apart |= p.max() < q.min() + .001 or q.max() < p.min() + .001
            if not apart: bad.append((T[i].mean(0).round(3).tolist(), C[i].tolist(), C[j].tolist()))
    return bad

def lattice_leg():
    from meshkit import Part; p = Part('p'); p.tube((0, -1, 0), (0, 1, 0), .06, (158, 166, 172), 4); return np.array([t[:3] for t in p.tris], float), np.array([t[3] for t in p.tris], float)      # a leg of the tower of Lines & Power
def shot(a): return draw(*a)
if __name__ == '__main__':
    TOP, OUT = sys.argv[1:3]; only = sys.argv[3:]; os.makedirs(OUT, exist_ok=True); M, S = f'{TOP}/utilities/utilities_models', f'{TOP}/utilities_items/official/utilities'; F = tomllib.load(open(f'{M}/figures.toml', 'rb')); JOBS = []
    def add(name, *views, across=2):                                            # views: (meshes, eye, at) or (meshes, eye, at, zoom)
        if not only or any(name.startswith(o) for o in only): JOBS.append((name, views, across))
    s = lambda n: load(f'{S}/util_{n}.mesh'); m = lambda n: load(f'{M}/util_{n}.mesh'); turn = lambda q, axis, deg, at: ((q[0]) @ rot(axis, deg).T + at, q[1]); at_ = lambda n, k: np.array(F[n][k]['at'])
    def wood(y0, y1, r=.135, z=0, x=0):
        from meshkit import Part; p = Part('p'); p.tube((x, y0, z), (x, y1, z), r, (124, 92, 62), 18); return np.array([t[:3] for t in p.tris], float), np.array([t[3] for t in p.tris], float)
    def rod(a, b, r, col):
        from meshkit import Part; p = Part('p'); p.tube(a, b, r, col, 10); return np.array([t[:3] for t in p.tris], float), np.array([t[3] for t in p.tris], float)
    # ---- the van
    it = Item(S, 'util_service_van'); info = F['service_van']; van = lambda **q: it.mesh(it.pose(**even(it, info, q))); g, G = ground(-7, 7, -8, 8), ground(-14, 14, -14, 14, 2.0); L = {n: info['leg_stroke_to_ground'] for n in ('leg_fl', 'leg_fr', 'leg_rl', 'leg_rr')}
    st = [g, van()]; up = [G, van(**L, slew=-20, lower=52, upper=64, reach=1.3)]; add('van_stowed', (st, (-7.2, 3.8, 6.4), (0, 1.75, -.3), 2.5), (st, (6.8, 3.2, 6.6), (0, 1.75, -.3), 2.5), (st, (-6.2, 4.0, -7.6), (0, 1.75, -.6), 2.5), (st, (-13, 2.2, -.2), (0, 1.9, -.2), 3.2))
    add('van_like_the_photo', (up, (-7.6, 5.6, 6.6), (.1, 2.9, -1.3), 2.0), (up, (9, 3.4, -6), (0, 3.2, -1.0), 2.0)); add('van_cab', (st, (-2.9, 2.2, 5.4), (-.2, 1.15, 1.7)), (st, (3.4, 2.4, 3.6), (0, 1.2, 1.3)), (st, (.42, 1.716, .76), (.35, 1.2, 4), 1.2), (st, (1.7, 3.0, -.1), (.3, 1.2, 1.1), 1.7))
    add('van_boom', (st, (-2.6, 4.8, -.2), (0, 3.2, -.6), 1.7), (st, (2.2, 4.0, 4.4), (0, 3.4, 1.4)), (up, (2.6, 6.8, 3.4), (.6, 5.3, 1.2), 2.6), (up, (-2.6, 3.4, 1.6), (0, 3.4, -.1), 2.0)); add('van_back', (st, (-3, 2.4, -6.6), (0, 1.5, -3)), (st, (2.8, 1.7, -6.2), (0, 1.3, -3)), (st, (-3.0, .9, -.9), (0, .8, -1.2)), (st, (3.4, 1.5, .6), (0, 1.0, -1.4)))
    hi = [G, van(**L, slew=0, lower=85, upper=165, reach=1.9)]; lo = [G, van(**L, slew=-90, lower=50, upper=2, reach=1.9)]; far = [G, van(**L, slew=-90, lower=85, upper=90, reach=1.9)]; add('van_reach', (hi, (-15, 4, 9), (0, 5.4, -1), 2.0), (lo, (-6, 3, 10), (-1.5, 2.4, 0), 2.0), (lo, (-6.4, 1.8, -.2), (0, 1.8, -.2), 1.7), (far, (2, 4.5, 17), (-2, 3.6, 0), 2.2))
    q = it.mesh(it.pose()); bk = info['bucket_floor']['at']; add('van_bucket', (st, (1.5, 5.0, bk[2] - 1.4), (0, 3.4, bk[2])), (st, (-1.7, 3.7, bk[2] + 1.7), (0, 3.5, bk[2] + .2)))
    # ---- data
    f2 = ground(-3, 3, -3, 3, .5); strand = rod((0, 0, -4), (0, 0, 4), .005, (120, 124, 128)); H = [m('service_loop_hung'), strand, rod((0, -.02, 1.5), (0, -.02, 4), .0112, (30, 32, 36)), rod((0, -.02, -1.5), (0, -.02, -4), .0112, (30, 32, 36))]
    add('service_loop', (H, (3.2, -.25, .5), (0, -.08, 0), 1.9), (H, (-2.1, .5, 1.6), (0, -.10, .3), 1.9), (H, (1.1, -.05, -.9), (0, -.12, -.6), 1.6), ([f2, s('service_loop')], (1.7, 1.3, 1.5), (0, .1, 0)))
    c = [f2, s('splice_closure'), put(m('splice_closure_open'), (.55, .11, 0))]; add('splice_closure', (c, (.75, .75, .95), (.26, .1, 0), 2.2), (c, (-.6, .6, -.95), (.24, .1, 0), 2.2), ([put(m('splice_closure_open'))], (.45, .55, .35), (0, .04, 0), 2.0), ([put(m('splice_closure_open'))], (.05, .75, -.45), (0, .04, 0), 2.0))
    # ---- the traffic boxes, shut and with the door turned on its hinge
    o = lambda n, body, ang, R0=(0, 0, 0): [put(m(body), R0), turn(m(n + '_door'), (0, 1, 0), ang, at_(n, 'hinge') - (np.zeros(3) if n == 'traffic_cabinet' else at_(n, 'mount')) + R0)]
    a, b = [f2, s('traffic_cabinet')], [f2] + o('traffic_cabinet', 'traffic_cabinet_open', 115); add('traffic_cabinet', (a, (-1.6, 1.6, 3.0), (0, .85, 0)), (b, (-1.2, 1.5, 2.9), (.15, .9, 0)), (a, (2.2, 2.4, -2.4), (0, .85, 0)), (b, (.1, 1.25, 1.7), (0, 1.05, 0), 1.8))
    w = wood(-1.5, 1.5, .147); a, b = [w, m('pole_cabinet_hung')], [w] + o('pole_cabinet', 'pole_cabinet_open', 115); add('pole_cabinet', (a, (-1.1, .35, 2.2), (0, 0, .35)), (b, (-.8, .3, 2.1), (.05, 0, .35)), (a, (1.5, .7, -1.2), (0, 0, .3)), ([f2, s('pole_cabinet')], (-1.4, 1.2, 2.0), (0, .5, .3)))
    # ---- brackets, reel, cable
    w = wood(-1.0, 1.0, .1345); leg = lambda: rod((0, -1, 0), (0, 1, 0), .085, (158, 166, 172)); sx = lambda x: rod((x, 0, -1.5), (x, 0, 1.5), .0055, (60, 63, 68))
    add('brackets', ([w, m('pole_bracket_hung'), sx(.42)], (.95, .40, .85), (.2, 0, 0)), ([w, m('pole_bracket_hung'), sx(.42)], (.7, -.5, -.8), (.2, 0, 0)), ([lattice_leg(), m('tower_bracket_hung'), sx(.42)], (.95, .40, .85), (.15, 0, 0)), ([f2, s('pole_bracket'), put(s('tower_bracket'), (-.7, 0, 0))], (.5, 1.0, 1.3), (-.2, .1, 0)))
    add('data_reel', ([f2, s('data_reel')], (1.9, 1.5, 1.9), (0, .6, 0)), ([f2, s('data_reel')], (-1.6, .8, -1.9), (0, .6, 0)), ([f2, s('cable_piece')], (.6, .5, .6), (0, 0, 0)), ([f2, s('cable_piece')], (.14, .12, 1.16), (0, .01, .97)))
    w = wood(-1.5, 1.5, .1345); a = [w, m('street_light_hung')]; add('street_light', (a, (3.0, .8, 1.6), (0, .15, .9)), (a, (-1.2, -.5, 3.0), (0, .3, 1.4), 1.8), (a + [m('street_light_glow')], (1.0, -.4, 2.8), (0, .35, 1.7)), ([f2, s('street_light')], (1.8, 1.3, 3.0), (0, .1, 1.0)))
    f3 = ground(-4, 4, -4, 4); add('trench_box', ([f3, s('trench_box')], (3.4, 2.6, 3.8), (0, .9, 0)), ([f3, s('trench_box')], (.3, 1.5, 4.6), (0, .9, 0)), ([f3, s('trench_box')], (-1.6, 3.6, -2.6), (0, 1.2, 0)), ([f3, s('trench_box')], (1.5, 2.4, 2.1), (.62, 1.75, 1.13)))
    # ---- pipes, laid out and joined
    a = [ground(-5, 5, -4, 4)]
    for i, k in enumerate(('water', 'sewer', 'gas', 'conduit')): x = 1.9 - i * 1.15; a += [s(k + '_pipe') if False else put(s(k + '_pipe'), (x, 0, -.3)), put(s(k + '_coupling'), (x + .42, 0, -.9)), put(s(k + '_elbow'), (x + .36, 0, -.25)), put(s(k + '_tee'), (x + .36, 0, .45))]
    def joined(k):                                                              # a tee with three pipes, an elbow at the end of one: by the points in figures.toml
        P, E, t, u = F[k + '_pipe'], F[k + '_elbow'], F[k + '_tee'], []; tee = np.array((0, .3, 0)); u.append(put(s(k + '_tee'), tee)); p1 = tee + t['pipe_a']['at'] - np.array(P['end_b']['at']); u.append(put(s(k + '_pipe'), p1)); p2 = tee + t['pipe_b']['at'] - np.array(P['end_a']['at']); u.append(put(s(k + '_pipe'), p2)); R = rot((0, 1, 0), 90)
        q = s(k + '_pipe'); u.append((q[0] @ R.T + (tee + t['pipe_c']['at'] - R @ np.array(P['end_b']['at'])), q[1])); e = p1 + P['end_a']['at']; R = rot((0, 1, 0), 180); q = s(k + '_elbow'); u.append((q[0] @ R.T + (e - R @ np.array(E['pipe_a']['at'])), q[1])); c = s(k + '_coupling'); u.append(put(c, p2 + P['end_b']['at'] - np.array(F[k + '_coupling']['pipe_a']['at']))); return u
    add('pipes', (a, (3.4, 2.8, 3.6), (.2, 0, -.3)), (a, (2.9, 1.0, 1.9), (1.6, .1, 0)), ([f3] + joined('water'), (2.8, 1.9, 2.6), (0, .3, .4)), ([f3] + joined('sewer'), (.9, .95, 1.1), (.05, .35, 0)))
    st_ = [f3] + [put(s('manhole_ring'), (0, .6 * i, 0)) for i in range(2)] + [put(s('manhole_top'), (0, 1.2, 0)), put(s('manhole_cover'), (0, 1.65, 0))]; a = [f3, put(s('manhole_ring'), (1.4, 0, 0)), s('manhole_top'), put(s('manhole_cover'), (-1.15, 0, .2))]
    add('manhole', (a, (1.6, 2.4, 2.9), (.1, .2, 0)), (st_, (2.0, 2.6, 2.6), (0, 1.0, 0)), ([put(s('manhole_top')), put(s('manhole_cover'), (0, .45, 0))], (.7, 1.3, .9), (0, .4, 0)), ([put(s('manhole_ring'))], (.5, 1.8, .9), (0, .3, 0)))
    add('hydrant', ([f2, s('fire_hydrant')], (.9, 1.0, 1.3), (0, .42, 0)), ([f2, s('fire_hydrant')], (-1.0, .6, .5), (0, .42, 0))); a = [f2, s('valve_box'), put(s('house_box'), (-.55, 0, 0)), put(m('house_box_open'), (-1.2, 0, 0)), put(m('house_box_lid'), (-1.2, .0, .45))]; add('valve_and_house_box', (a, (.3, 1.2, 1.5), (-.6, .15, 0)), (a, (-1.25, 1.0, .55), (-1.2, .15, 0)), ([s('valve_box')], (.25, 1.0, .35), (0, .52, 0)), (a, (-1.6, .6, -1.2), (-.7, .2, 0)))
    v_ = lambda k: [put(s(k + '_pipe'), (0, -F[k + '_pipe']['radius'], 0)), m(k + '_valve_body'), rod((0, .15, 0), (0, .55, 0), .04, (70, 72, 76)), put(m(k + '_valve_cap'), (0, .60, 0))]; a = [f2, s('water_valve'), put(s('gas_valve'), (.45, 0, 0))]
    add('valves', (v_('water'), (.9, .75, 1.0), (0, .25, 0)), (v_('gas'), (-.6, 1.1, .7), (0, .25, 0)), (a, (1.1, .8, .9), (.2, .1, 0)), ([m('water_valve_cap')], (.2, .35, .3), (0, 0, 0)))
    a = [f2, m('water_meter_piece'), put(m('gas_meter_piece'), (-.65, 0, 0))]; add('meters', (a, (.3, .9, 1.4), (-.1, .35, 0)), (a, (-.9, .8, -1.2), (-.1, .35, 0)), (a, (.35, .95, .45), (.15, .45, 0)), (a, (-.35, .75, .7), (-.46, .5, 0)))
    a = [m('tower_hanger_hung'), rod((-.6, 0, 0), (.9, 0, 0), .05, (150, 156, 158)), rod((.42, -.33, -.8), (.42, -.33, .8), .014, (30, 30, 34))]; add('hanger', (a, (1.1, .5, 1.2), (.2, -.2, 0)), (a, (.2, -.1, 1.4), (.2, -.2, 0)))
    f4 = ground(-3, 3, -3, 3); add('basin_and_regulator', ([f4, s('catch_basin')], (1.6, 1.8, 1.9), (0, .4, 0)), ([s('catch_basin')], (.4, 2.1, .7), (0, .7, 0)), ([f4, s('gas_regulator')], (2.2, 1.6, 2.0), (0, .5, 0)), ([f4, s('gas_regulator')], (-1.8, 1.2, -1.2), (0, .5, 0)))
    a = [f2, put(s('handhole'), (.55, 0, 0)), put(m('handhole_open'), (-.55, 0, 0)), put(m('handhole_lid'), (-.5, 0, .6))]; add('handhole', (a, (1.0, 1.3, 1.6), (0, .15, .1)), (a, (-.75, 1.3, .7), (-.55, .1, 0)))
    with ProcessPoolExecutor(workers()) as X:
        P = list(X.map(shot, [(tuple(w[0]), w[1], w[2], 900, 640, w[3] if len(w) > 3 else 2.1) for _, V_, _ in JOBS for w in V_]))
    for name, V_, across in JOBS: sheet(f'{OUT}/{name}.png', P[:len(V_)], across); P = P[len(V_):]
    print('%d sheets in %s' % (len(JOBS), OUT))
