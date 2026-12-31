"""What one buys for water, sewer, gas and data: pipes and what joins them, manholes, boxes, cabinets, brackets, the service loop, the street light
and the trench box. models.py calls it. Metres; +x left, +y up, +z forward, the ground at y = 0.

Each is drawn in the frame it is used in and then laid down as an item; what the mod's own code draws goes to the models folder in that
first frame, so that it needs no turning."""
import math, tomllib
import numpy as np
from meshkit import Part, write_mesh
from kit import box
V = lambda *a: np.array(a, float)
GALV, STEEL, DARK, BLACK, GREY = (158, 166, 172), (178, 184, 188), (52, 57, 62), (28, 30, 33), (150, 156, 160)
PALE, WHITE, YELLOW, RED, ORANGE = (222, 224, 220), (236, 236, 232), (246, 196, 40), (186, 40, 32), (236, 112, 26)
WOOD, WOOD2, CONC, CONC2, IRON, IRON2, BRASS = (166, 124, 78), (196, 152, 96), (176, 174, 168), (160, 158, 152), (70, 72, 76), (92, 95, 100), (190, 150, 70)
BRUSHED, BRUSHED2, OLIVE, OLIVE2, HOLE = (178, 183, 187), (194, 199, 202), (104, 103, 88), (84, 84, 71), (24, 25, 28)
CABLE, CABLE2, CASE, CASE2 = (30, 32, 36), (52, 55, 60), (40, 42, 47), (60, 63, 69)
LENS, GLOW = (204, 210, 212), (255, 238, 180)
WATER, SEWER, GAS, DATA = (44, 104, 176), (60, 134, 78), (240, 190, 36), (232, 108, 32)
FLAT = V((0, -1, 0), (1, 0, 0), (0, 0, 1))                                        # laid on its side: what was up looks to -x, and +x looks up
SELF = np.eye(3)

ITEM = '''# Written by tools/models.py: change it there. +x left, +y up, +z forward, the ground at y = 0.
name = "{title}"

[model]
file = "{name}.mesh"
color = [0.62, 0.65, 0.67]

[hooks]
bar = [0, {bar:.4g}, 0]
ear_x = {ear:.4g}
seat_radius = 0.05

[[body]]
name = "thing"
part = "body"
mass = {kg:.4g}
center_of_mass = {middle}
inertia_box = {inertia}
friction = {friction:g}
damping = {{ linear = 0.05, angular = 0.35 }}
shape = [
{shape}]
'''
v = lambda a: '[' + ', '.join('%.4g' % (round(x, 5) + 0) for x in a) + ']'
class Thing:
    """What one buys. points are in the frame of the item; `R` and `at` take a point of the frame it was drawn in to there."""
    def __init__(self, item, title, about, R=SELF, at=(0, 0, 0)): self.item, self.title, self.about, self.R, self.at = item, title, about, R, V(*at); self.points, self.info, self.eyes, self.kg = {}, {}, [], 0
    def place(self, a): return self.R @ V(*a) + self.at
    def point(self, name, at, note): self.points[name] = ('thing', self.place(at), note)
    def eye(self, name, side, at, through=(1, 0, 0)): self.eyes.append((name, side, self.place(at), self.R @ V(*through)))

def save(out, T, draw, kg, middle, boxes, friction=1.0):
    """draw(p) in its own frame; boxes: (halves, middle) or (halves, middle, degrees about y) in that frame too."""
    q = Part('body'); draw(q); p = Part('body'); p.add(q, T.R, T.at); write_mesh(f'{out}/{T.item}.mesh', [p]); T.kg = kg; rows = []; lo, hi = [], []
    for b in boxes:
        h, a = np.abs(T.R @ V(*b[0])), T.place(b[1]); rows.append('  ' + box(h, a, ', rot_deg = [0, %g, 0]' % b[2] if len(b) > 2 and b[2] else '') + ',\n'); lo.append(a - h); hi.append(a + h)
    lo, hi = np.min(lo, 0), np.max(hi, 0); half = (hi - lo) / 2
    t = ITEM.format(name=T.item, title=T.title, kg=kg, middle=v(T.place(middle)), inertia=v(np.maximum(half, .05)), bar=T.eyes[0][2][1] if T.eyes else hi[1], ear=min(.5, half[0]), friction=friction, shape=''.join(rows))
    for name, side, a, pin in T.eyes: t += '\n[[recovery]]\nbody = "thing"\nside = "%s"\nat = %s\nthrough = %s\ndrawn = false\nname = "%s"\n' % (side, v(a), v(np.abs(pin)), name)
    D = tomllib.loads(t); assert len(D['body'][0]['shape']) <= 60; open(f'{out}/{T.item}.toml', 'w').write(t); T.info['size'] = [2 * h for h in half]; return T
def keep(mod, name, draw, *a, **k):
    p = Part('body'); draw(p, *a, **k); write_mesh(f'{mod}/{name}.mesh', [p])

def eye(p, at, r=.05, axis='x', w=.012):
    """A lifting eye: a ring one can see through."""
    at = V(*at); n = {'x': V(1, 0, 0), 'z': V(0, 0, 1)}[axis]; p.lathe(at, n, [(-w, r * .55, STEEL), (-w, r, STEEL), (w, r, STEEL), (w, r * .55, STEEL), (-w, r * .55, STEEL)], 16)
def bolt(p, at, axis, r=.014, h=.012, col=STEEL): at, n = V(*at), V(*axis); p.tube(at, at + n * h, r, col, 6)
def band(p, y, r, h=.025, t=.007, col=GALV):
    """A band round a pole that stands along y at 0, with the ears its two bolts go through."""
    p.lathe((0, y, 0), (0, 1, 0), [(-h, r, col), (-h, r + t, col), (h, r + t, col), (h, r, col)], 24)
    for s in (1, -1):
        for e in (1, -1): p.box((s * (r + t + .016), y, e * .012), (.018, h, .004), col)
        p.tube((s * (r + t + .018), y, -.034), (s * (r + t + .018), y, .034), .007, STEEL, 6)
def ring_boxes(r, half, y, n=8):
    """A round wall as solid boxes: r its middle, half: (thickness, height)."""
    w = (r + half[0]) * math.tan(math.pi / n) * .96; return [((w, half[1], half[0]), (r * math.sin(a), y, r * math.cos(a)), math.degrees(a)) for a in np.arange(n) * 2 * math.pi / n]

# ---------------------------------------------------------------- data: the loops of spare cable and the splice case
CASE_R, CASE_L, CASE_Y = .095, .30, -.235
def case_prof(k=1.0): return [(-CASE_L, .070), (-CASE_L + .03, .088), (-CASE_L + .05, CASE_R), (CASE_L - .06, CASE_R), (CASE_L - .02, .080), (CASE_L, .045)]
def case_ports(p, at):
    for x, y, c in ((-.036, -.02, CABLE), (.036, -.02, CABLE), (0, .036, RED)):
        a = V(*at) + (x, y, -CASE_L); p.tube(a + (0, 0, .01), a - (0, 0, .05), .021, CASE2, 10); p.tube(a - (0, 0, .045), a - (0, 0, .15), .0125, CABLE, 8)
        if c is RED: p.tube(a - (0, 0, .075), a - (0, 0, .105), .0145, c, 8)
    a = V(*at) + (0, 0, CASE_L); p.tube(a - (0, 0, .02), a + (0, 0, .035), .022, CASE2, 10); p.tube(a + (0, 0, .03), a + (0, 0, .13), .0125, CABLE, 8)
def closure(p, at=(0, 0, 0)):
    """The splice case, shut, along z: a ribbed black drum of two halves, bolted along both sides."""
    at = V(*at); prof = [(-CASE_L, 0, CASE)] + [(z, r, CASE) for z, r in case_prof()] + [(CASE_L, 0, CASE)]; p.lathe(at, (0, 0, 1), prof, 20)
    for z in (-.20, -.12, -.04, .04, .12, .20): p.lathe(at + (0, 0, z), (0, 0, 1), [(-.008, CASE_R - .004, CASE2), (-.006, CASE_R + .006, CASE2), (.006, CASE_R + .006, CASE2), (.008, CASE_R - .004, CASE2)], 20)
    for s in (1, -1):
        p.cbox(at + (s * (CASE_R + .007), 0, 0), (.013, .013, .245), CASE2, .005, 2)
        for z in (-.16, 0, .16): p.tube(at + (s * (CASE_R + .010), -.020, z), at + (s * (CASE_R + .010), .020, z), .007, STEEL, 6)
    case_ports(p, at)
FIBRES = ((52, 116, 200), ORANGE, (70, 170, 90), (238, 220, 70))
def closure_open(p, at=(0, 0, 0)):
    """The same with its upper half swung back: the trays with the spliced fibres."""
    at = V(*at); prof = case_prof(); p.shell(at, prof, 180, 360, .008, CASE, CASE2); lid = Part('lid'); lid.shell((0, 0, 0), prof, 0, 180, .008, CASE, CASE2); h = V(-CASE_R - .012, .012, 0)
    from rig import rot
    p.add(lid, rot((0, 0, 1), 118), at + h - rot((0, 0, 1), 118) @ h)
    for z in (-.16, 0, .16): p.tube(at + h + (0, 0, z - .03), at + h + (0, 0, z + .03), .009, STEEL, 8)
    p.cbox(at + (CASE_R + .004, -.013, 0), (.012, .010, .245), CASE2, .004, 2); case_ports(p, at)
    for i in range(4):                                                          # the trays, the top one tipped up to work at
        q = Part('tray'); q.box((0, 0, 0), (.066, .0035, .155), PALE)
        for s in (1, -1): q.box((s * .0645, .009, 0), (.0022, .0055, .155), PALE); q.box((0, .009, s * .1535), (.062, .0055, .0022), PALE)
        if i == 3:
            for e, c in ((-1, FIBRES[0]), (1, FIBRES[1])): q.path([(.040 * math.cos(t), .0065, e * .085 + .045 * math.sin(t)) for t in np.linspace(0, 2 * math.pi, 14, endpoint=False)], .0032, c, 5, True); q.path([(.028 * math.cos(t), .0065, e * .085 + .032 * math.sin(t)) for t in np.linspace(0, 2 * math.pi, 12, endpoint=False)], .0032, FIBRES[2 if e > 0 else 3], 5, True)
            q.box((0, .008, 0), (.034, .0045, .024), DARK); [q.box((-.024 + k * .012, .0135, 0), (.0025, .0014, .021), FIBRES[k % 4]) for k in range(5)]
            p.add(q, rot((1, 0, 0), -24), at + (0, .096, -.035))
        else: p.add(q, SELF, at + (0, -.012 + i * .020, 0)); [p.box(at + (s * .069, -.003 + i * .020, .11 * e), (.003, .003, .010), FIBRES[i]) for s in (1, -1) for e in (1, -1)]
    for x, c in ((-.03, FIBRES[0]), (0, FIBRES[1]), (.03, FIBRES[2])): p.path([at + (x, -.02, -CASE_L + .03), at + (x, .01, -.22), at + (x * .8, .045, -.185), at + (x * .5, .052, -.165)], .0045, c, 5)

LOOP_C, LOOP_R = 1.12, .178                                                     # the middle of each loop from the middle, and its radius
def service_loop(p):
    """Hangs under the strand, which runs along z at 0: a loop of spare cable at each end in its snowshoe, crossing over in the middle, and the splice case below."""
    p.tube((0, 0, -1.50), (0, 0, 1.50), .0065, STEEL, 8)
    def eight(r, x0):                                                           # one cable, round the one snowshoe, across, round the other and back
        a = math.asin(r / LOOP_C); w = np.linspace(math.pi / 2 - a, math.pi * 1.5 + a, 13); P = [V(x0 * math.cos(math.pi * i / 12), r * math.sin(t), -LOOP_C + r * math.cos(t)) for i, t in enumerate(w)]
        return P + [V(-x0, 0, 0)] + [V(-x0 * math.cos(math.pi * i / 12), r * math.sin(t), LOOP_C - r * math.cos(t)) for i, t in enumerate(w)][::1] + [V(x0, 0, 0)]
    for k, r in enumerate((LOOP_R - .024, LOOP_R, LOOP_R + .024)): p.path(eight(r, .032), .0112, CABLE if k != 1 else CABLE2, 6, True)
    for e in (1, -1):
        c = V(0, 0, e * LOOP_C); arc = lambda r, a0, a1, n: [c + (0, r * math.sin(t), e * r * math.cos(t)) for t in np.radians(np.linspace(a0, a1, n))]
        for r in (LOOP_R - .046, LOOP_R + .046): p.path(arc(r, -112, 112, 13), .0085, CASE2, 6)                                                      # the snowshoe: two hoops, their spokes, and a tail to the strand
        for t in (-90, -45, 0, 45, 90): p.tube(c, arc(LOOP_R + .046, t, t + 1, 2)[0], .0075, CASE2, 6)
        for s in (1, -1): p.tube(arc(LOOP_R + .046, s * 112, s * 113, 2)[0], (0, s * .012, e * .46), .0075, CASE2, 6)
        for z in (LOOP_C, .47): p.cbox((0, 0, e * z), (.019, .026, .034), GALV, .006, 2); bolt(p, (.019, 0, e * z), (1, 0, 0), .010, .010)
        p.path([(0, -.020, e * 1.50), (0, -.020, e * 1.32), (.012, -.024, e * 1.0), (.020, -.022, e * .60), (.024, -.020, e * .30)], .0112, CABLE, 6)      # the cable that goes on along the strand
        y = CASE_Y + (-.02 if e < 0 else 0); x = .036 if e < 0 else 0; z0 = CASE_L + (.14 if e < 0 else .12)
        p.path([(x, y, e * z0), (x, y + .002, e * (z0 + .08)), (x * .5, y + .020, e * (z0 + .22)), (-.022, -LOOP_R + .010, e * (LOOP_C - .26)), (-.030, -LOOP_R - .001, e * (LOOP_C - .06)), (-.032, -LOOP_R - .006, e * LOOP_C)], .0112, CABLE, 6)
        p.lathe((0, CASE_Y, e * .16), (0, 0, 1), [(-.011, CASE_R - .002, GALV), (-.011, CASE_R + .009, GALV), (.011, CASE_R + .009, GALV), (.011, CASE_R - .002, GALV)], 20)       # and the two hangers of the case
        p.box((0, (CASE_Y + CASE_R - .012) / 2 + .003, e * .16), (.0045, -(CASE_Y + CASE_R - .012) / 2, .011), GALV); p.cbox((0, .004, e * .16), (.017, .022, .024), GALV, .005, 2); bolt(p, (.017, .004, e * .16), (1, 0, 0), .009, .010)
    closure(p, (0, CASE_Y, 0))

def data_items(out, mod):
    T = Thing('util_service_loop', 'Service Loop with Splice Box, 3 m', 'Hangs under the strand of a data line: spare cable on two snowshoes and the case the cables are spliced in.', FLAT, (0, .125, 0)); P = T.point
    P('strand', (0, 0, 0), 'the strand it hangs on goes through here'); P('strand_a', (0, 0, 1.5), 'one end of its rod on the strand'); P('strand_b', (0, 0, -1.5), 'the other end'); P('cable_a', (0, -.02, 1.5), 'a data cable is joined here'); P('cable_b', (0, -.02, -1.5), 'and here')
    P('splice_box', (0, CASE_Y, 0), 'the middle of the splice case'); T.info.update(up=FLAT @ V(0, 1, 0), hung_model='util_service_loop_hung.mesh', open_model='util_splice_closure_open.mesh'); keep(mod, 'util_service_loop_hung', service_loop)
    A = [save(out, T, service_loop, 28, (0, -.08, 0), [((.055, .225, .235), (0, 0, s * LOOP_C)) for s in (1, -1)] + [((.105, .105, .30), (0, CASE_Y, 0)), ((.03, .03, 1.5), (0, -.005, 0)), ((.02, .07, .10), (0, -.075, 0))])]
    T = Thing('util_splice_closure', 'Splice Closure', 'The case the fibres of data cables are spliced in.', at=(0, CASE_R + .012, 0)); P = T.point; P('middle', (0, 0, 0), 'its middle, its length along z')
    for i, (x, y, z) in enumerate(((-.036, -.02, -CASE_L - .15), (.036, -.02, -CASE_L - .15), (0, .036, -CASE_L - .15), (0, 0, CASE_L + .13)), 1): P('cable_%d' % i, (x, y, z), 'the end of a cable\'s stub')
    T.info.update(open_model='util_splice_closure_open.mesh', shut_model='util_splice_closure_shut.mesh', trays=4); keep(mod, 'util_splice_closure_open', closure_open); keep(mod, 'util_splice_closure_shut', closure)
    A.append(save(out, T, closure, 9, (0, 0, 0), [((.105, .10, .30), (0, 0, 0)), ((.04, .04, .44), (0, 0, -.01))]))
    # ---- brackets
    def clamp(p, x, y):                                                         # the strand lies in it along z
        for e in (1, -1): p.cbox((x, y + e * .021, 0), (.032, .015, .085), GALV, .007, 2)
        for z in (-.055, 0, .055): p.tube((x + .020, y - .061, z), (x + .020, y + .050, z), .0065, STEEL, 6); bolt(p, (x + .020, y + .036, z), (0, 1, 0), .012, .010); bolt(p, (x + .020, y - .062, z), (0, 1, 0), .012, .012)
    def arm(p, x0, x1):
        p.box((x0 + .006, 0, 0), (.008, .085, .040), GALV); p.box(((x0 + x1) / 2, -.052, 0), ((x1 - x0) / 2 + .02, .005, .032), GALV); [p.box(((x0 + x1) / 2, -.070, s * .026), ((x1 - x0) / 2 + .018, .018, .0035), GALV) for s in (1, -1)]
        p.prism([(-.006, -.05), (.006, -.05), (.006, .06), (-.006, .06)], x0 + .01, x0 + .05, GALV); p.box((x1, -.043, 0), (.034, .007, .050), GALV)
        for i in range(2):                                                      # hooks for the thin cables to the houses
            x = x0 + .07 + i * .10; p.path([(x, -.055, 0), (x, -.115, 0), (x, -.145, .012), (x, -.150, .038), (x, -.128, .055)], .0065, STEEL, 6)
    def pole_bracket(p):
        band(p, .055, POLE_R); band(p, -.055, POLE_R); arm(p, POLE_R + .006, .42); clamp(p, .42, 0)
    def tower_bracket(p):
        for s in (1, -1):
            p.box((s * .078, 0, 0), (.010, .10, .115), GALV)
            for z in (-.092, .092):
                for y in (-.07, .07): bolt(p, (s * .088, y, z), (s, 0, 0), .014, .014)
        for z in (-.092, .092): [p.tube((-.10, y, z), (.10, y, z), .008, STEEL, 6) for y in (-.07, .07)]
        for z in (-.080, .080): p.box((0, 0, z), (.066, .030, .008), DARK)      # shoes that fit a leg up to 13 cm across
        arm(p, .088, .42); clamp(p, .42, 0)
    for name, title, about, f, kg, bx in (('util_pole_bracket', 'Data Line Bracket for a Wood Pole', 'Two bands round the pole and an arm with a clamp for the strand of the data lines.', pole_bracket, 9, [((.18, .085, .15), (0, 0, 0)), ((.15, .10, .085), (.31, -.03, 0))]),
                                          ('util_tower_bracket', 'Data Line Bracket for a Tower Leg', 'Two plates bolted round the leg of a steel tower and an arm with a clamp for the strand of the data lines.', tower_bracket, 12, [((.10, .10, .115), (0, 0, 0)), ((.17, .10, .085), (.27, -.03, 0))])):
        T = Thing(name, title, about, at=(0, .155, 0)); T.point('mount', (0, 0, 0), 'the middle line of the pole or leg, which runs along y'); T.point('strand', (.42, 0, 0), 'the strand lies here, along z')
        for i in range(2): T.point('drop_%d' % (i + 1), ((POLE_R + .006 if 'pole' in name else .088) + .07 + i * .10, -.135, .035), 'a thin cable lies in this hook')
        T.info.update(hung_model=name + '_hung.mesh', fits=POLE_R if 'pole' in name else .065); keep(mod, name + '_hung', f); A.append(save(out, T, f, kg, (.1, -.02, 0), bx))
    # ---- cable
    def reel(p, chocks=True):
        for s in (1, -1):
            p.lathe((s * (RW - .025), RR, 0), (1, 0, 0), [(-.025, 0, WOOD), (-.025, RR, WOOD), (.025, RR, WOOD), (.025, 0, WOOD)], 30); p.tube((s * RW, RR, 0), (s * (RW + .010), RR, 0), .11, STEEL, 16); p.tube((s * (RW + .009), RR, 0), (s * (RW + .012), RR, 0), .032, HOLE, 12)
            for k in range(6): t = k * math.pi / 3; p.tube((s * RW, RR + .40 * math.sin(t), .40 * math.cos(t)), (s * (RW + .012), RR + .40 * math.sin(t), .40 * math.cos(t)), .022, DARK, 6)
            for k in (0, 2): p.box((s * (RW + .003), RR - .24 + k * .24, 0), (.003, .045, math.sqrt(.56 ** 2 - .0576)), WOOD2)
            if chocks: [p.prism([(e * .14, 0), (e * .40, 0), (e * .31, .14)], s * (RW - .025) - .035, s * (RW - .025) + .035, WOOD2) for e in (1, -1)]
        p.tube((-RW + .042, RR, 0), (RW - .042, RR, 0), .24, WOOD2, 20); p.tube((-RW + .046, RR, 0), (RW - .046, RR, 0), .475, CABLE, 28)
        for k in range(10): x = -RW + .085 + k * (2 * RW - .17) / 9; p.lathe((x, RR, 0), (1, 0, 0), [(-.014, .470, CABLE2), (-.008, .486, CABLE2), (.008, .486, CABLE2), (.014, .470, CABLE2)], 28)
        p.path([(RW - .09, RR + .35, .335), (RW - .09, RR + .22, .455), (RW - .09, RR + .02, .505), (RW - .09, RR - .20, .53)], .012, CABLE, 6); p.tube((RW - .09, RR - .195, .5295), (RW - .09, RR - .225, .5325), .014, DATA, 6)
        if chocks: p.box((0, RR + .52, 0), (.030, .06, .035), STEEL); p.box((0, RR + .492, 0), (RW - .05, .014, .05), STEEL); eye(p, (0, RR + .62, 0), .06)
    T = Thing('util_data_reel', 'Reel of Data Cable, 600 m', 'Black cable with fibres, for the poles or for conduit.'); T.point('shaft', (0, RR, 0), 'middle of the reel, its shaft along x'); T.eye('lifting eye', 'left', (0, RR + .62, 0)); T.info.update(metres=600, bare_model='util_data_reel_bare.mesh')
    def bare(p): q = Part('q'); reel(q, False); p.add(q, SELF, (0, -RR, 0))
    keep(mod, 'util_data_reel_bare', bare); A.append(save(out, T, reel, 260, (0, RR, 0), [((RW, .43, .43), (0, RR, 0)), ((RW, .10, .40), (0, .10, 0)), ((RW, RR, .22), (0, RR, 0)), ((RW, .22, .59), (0, RR, 0))]))
    def piece(p):
        p.tube((0, 0, -.90), (0, 0, .90), .016, CABLE, 10); p.box((0, .0158, 0), (.0022, .0008, .80), PALE)
        for s in (1, -1):
            p.tube((0, 0, s * .90), (0, 0, s * .94), .0105, PALE, 8)
            for k, c in enumerate(FIBRES): a = k * math.pi / 2; o = V(.006 * math.cos(a), .006 * math.sin(a), 0); p.path([o + (0, 0, s * .935), o * 1.4 + (0, 0, s * .97), o * 2.6 + (0, 0, s * 1.0)], .0032, c, 5)
    T = Thing('util_cable_piece', 'Data Cable, 2 m', 'A short piece of data cable with its ends stripped.', at=(0, .018, 0)); T.point('end_a', (0, 0, 1), 'one end'); T.point('end_b', (0, 0, -1), 'the other'); T.info.update(radius=.016); A.append(save(out, T, piece, 5, (0, 0, 0), [((.022, .018, .98), (0, 0, 0))]))
    def line(p): p.tube((0, 0, -.5), (0, 0, .5), 1, CABLE, 8)                    # one metre of radius and length: stretched to what it has to be
    keep(mod, 'util_data_cable', line); return A
POLE_R, RR, RW = .135, .60, .34                                                 # a wood pole's radius some 8 m up its length; the reel: its radius and half its width

# ---------------------------------------------------------------- the traffic boxes
def louvers(p, x, y, z, hx, n, step, col, slit=HOLE):
    for k in range(n): p.box((x, y - k * step, z + .001), (hx, step * .20, .002), slit); p.prism([(z, y - k * step + step * .22), (z + .012, y - k * step + step * .10), (z, y - k * step + step * .62)], x - hx, x + hx, col)
CW, CH_, CD, CY = .47, .61, .30, .44                                            # the cabinet on the ground: half its width, half its height, half its depth, and what it stands on
def cabinet(p, door=True, inside=False):
    p.box((0, .06, .09), (.74, .06, .56), CONC2); p.loft([(-.62, .12, -.43), (.62, .12, -.43), (.62, .12, .43), (-.62, .12, .43)], [(-.60, CY, -.41), (.60, CY, -.41), (.60, CY, .41), (-.60, CY, .41)], CONC)
    y = CY + CH_; t = .012
    p.box((0, y, -CD + t), (CW, CH_, t), BRUSHED); [p.box((s * (CW - t), y, t), (t, CH_, CD - t), BRUSHED) for s in (1, -1)]; [p.box((0, y + s * (CH_ - t), t), (CW - 2 * t, t, CD - t), BRUSHED) for s in (1, -1)]
    p.loft([(-CW - .03, y + CH_, -CD - .03), (CW + .03, y + CH_, -CD - .03), (CW + .03, y + CH_, CD + .045), (-CW - .03, y + CH_, CD + .045)], [(-CW - .03, y + CH_ + .05, -CD - .03), (CW + .03, y + CH_ + .05, -CD - .03), (CW + .03, y + CH_ + .03, CD + .045), (-CW - .03, y + CH_ + .03, CD + .045)], BRUSHED2)
    p.box((0, CY + .0065, 0), (CW + .035, .0095, CD + .035), DARK)
    for s in (1, -1):
        p.box((s * .36, y + CH_ + .055, 0), (.025, .02, .012), STEEL); eye(p, (s * .36, y + CH_ + .105, 0), .042, 'z')
        [bolt(p, (s * (CW + .018), CY + .016, z), (0, 1, 0)) for z in (-.2, .2)]; louvers(p, s * .0, y, -9, 0, 0, 1, BRUSHED)
    if door: q = Part('d'); cabinet_door(q); p.add(q, SELF, CAB_HINGE)
    if not inside: return
    z0 = -CD + 2 * t; p.box((0, y, z0 + .008), (CW - .05, CH_ - .05, .008), PALE)          # what is in it: shelves, the controller, a row of switches, the cables from below
    for h in (-.12, .22): p.box((0, y + h, z0 + .20), (CW - .03, .008, .18), GREY)
    p.cbox((.12, y + .06, z0 + .20), (.20, .165, .14), DARK, .01, 2); p.box((.12, y + .135, z0 + .342), (.13, .045, .003), (116, 190, 150)); [p.box((.0 + k * .06, y + .03, z0 + .342), (.018, .012, .003), PALE) for k in range(5)]; [p.box((-.03 + k * .03, y - .04, z0 + .342), (.007, .007, .003), ((90, 210, 110), RED, YELLOW)[k % 3]) for k in range(10)]
    for k in range(4): p.cbox((-.36 + k * .085, y + .03, z0 + .184), (.034, .13, .136), (74, 80, 88), .006, 2); p.box((-.36 + k * .085, y + .10, z0 + .322), (.012, .006, .003), (90, 210, 110)); p.box((-.36 + k * .085, y + .06, z0 + .322), (.012, .006, .003), YELLOW)
    p.cbox((-.20, y + .36, z0 + .11), (.20, .085, .09), GREY, .008, 2); [p.box((-.35 + k * .05, y + .36, z0 + .203), (.016, .04, .004), BLACK) for k in range(7)]; p.box((.24, y + .35, z0 + .07), (.13, .10, .05), PALE)
    for k in range(4):
        x = -.24 + k * .15; p.tube((x, CY + .02, -.02), (x, CY + .12, -.02), .040, DATA, 12); p.path([(x, CY + .11, -.02), (x, CY + .24, -.03), (x * .9, y - .20, z0 + .06), (x * .9, y - .128, z0 + .045)], .017, CABLE, 6)
CAB_HINGE = V(CW - .02, CY + CH_, CD + .002)
def cabinet_door(p, inside=False):
    """Shut, seen from its hinge: 0 is the hinge line on the cabinet's left edge, half way up. Turned about +y it opens."""
    w, h = CW - .02, CH_ - .035; x0 = -w; p.box((x0, 0, .012), (w - .006, h, .012), BRUSHED2)
    for y in (-.42, 0, .42): p.tube((.004, y - .05, .012), (.004, y + .05, .012), .013, STEEL, 8)
    p.box((x0, .30, .0265), (.20, .085, .003), BRUSHED); p.box((x0, .30, .0305), (.175, .062, .0015), (150, 156, 160)); p.tube((x0 - .13, .30, .031), (x0 - .13, .30, .038), .011, DARK, 8)          # the small door for the police
    for s in (1, -1): p.box((x0 + s * .095 + .03, -.36, .0255), (.072, .125, .002), PALE); louvers(p, x0 + s * .095 + .03, -.265, .0270, .056, 6, .036, PALE)
    X = -2 * w + .075; p.tube((X, .02, .022), (X, .02, .048), .024, DARK, 12); p.cbox((X, -.035, .052), (.012, .075, .008), DARK, .005, 1); p.tube((X, .10, .023), (X, .10, .030), .012, DARK, 8)
    p.box((x0, 0, -.004), (w - .03, h - .03, .003), BRUSHED); p.box((x0, .15, -.009), (.16, .20, .002), PALE)

PW, PH, PD, PB = .31, .475, .20, .23                                            # the box on a pole: half its width, height, depth, and how far its back is from the pole's middle line
BOX_R = .150
POLE_HINGE = V(PW - .012, 0, PB + 2 * PD + .002)
def pole_cabinet(p, door=True, inside=False):
    """The pole's middle line is y at 0, the door looks to +z."""
    zc, t = PB + PD, .010; p.box((0, 0, PB + t), (PW, PH, t), OLIVE); [p.box((s * (PW - t), 0, zc + t), (t, PH, PD - t), OLIVE) for s in (1, -1)]; [p.box((0, s * (PH - t), zc + t), (PW - 2 * t, t, PD - t), OLIVE) for s in (1, -1)]
    f = lambda y, d, a, b: [(-PW - d, y, a), (PW + d, y, a), (PW + d, y, b), (-PW - d, y, b)]; Z0, Z1 = PB, PB + 2 * PD
    p.loft(f(PH, .012, Z0 - .010, Z1 + .045), [(-PW - .012, PH + .075, Z0 - .010), (PW + .012, PH + .075, Z0 - .010), (PW + .012, PH + .055, Z1 + .045), (-PW - .012, PH + .055, Z1 + .045)], OLIVE2); eye(p, (0, PH + .110, zc), .045); p.box((0, PH + .073, zc), (.014, .012, .03), STEEL)
    for y in (.30, -.30): band(p, y, BOX_R, .028, .007, GALV); p.box((0, y, (BOX_R + PB) / 2 + .002), (.045, .024, (PB - BOX_R) / 2 + .001), OLIVE2); p.box((0, y, PB - .006), (.20, .030, .007), OLIVE2)
    p.cbox((-PW - .055, -.17, zc - .02), (.055, .17, .10), OLIVE2, .010, 1); p.tube((-PW - .055, -.33, zc - .02), (-PW - .055, -.42, zc - .02), .020, GALV, 10)      # a smaller box at its side
    for x in (-.12, .12): p.tube((x, -PH - .055, zc - .08), (x, -PH + .01, zc - .08), .034, GALV, 12)                                       # where the cables come in from below
    if door: q = Part('d'); pole_door(q); p.add(q, SELF, POLE_HINGE)
    if not inside: return
    z0 = PB + 2 * t; p.box((0, 0, z0 + .006), (PW - .03, PH - .03, .006), PALE); p.box((0, -.06, z0 + .13), (PW - .02, .006, .12), GREY)
    p.cbox((.06, .09, z0 + .13), (.16, .135, .10), DARK, .008, 2); p.box((.06, .15, z0 + .232), (.10, .035, .003), (116, 190, 150)); [p.box((-.04 + k * .034, .05, z0 + .232), (.008, .008, .003), ((90, 210, 110), RED, YELLOW)[k % 3]) for k in range(7)]
    for k in range(2): p.cbox((-.24 + k * .075, .06, z0 + .13), (.029, .105, .09), (74, 80, 88), .005, 2); p.box((-.24 + k * .075, .11, z0 + .222), (.010, .006, .003), (90, 210, 110))
    p.cbox((0, .33, z0 + .07), (.22, .06, .05), GREY, .006, 2); [p.box((-.16 + k * .055, .33, z0 + .123), (.017, .030, .004), BLACK) for k in range(7)]
    for x in (-.12, .12): p.path([(x, -PH + .01, zc - .08), (x, -.30, zc - .08), (x * .8, -.18, z0 + .06), (x * .8, -.068, z0 + .05)], .016, CABLE, 6)
def pole_door(p, inside=False):
    w, h = PW - .012, PH - .022; x0 = -w; p.box((x0, 0, .011), (w - .004, h, .011), OLIVE)
    for y in (-.32, .32): p.tube((.003, y - .045, .011), (.003, y + .045, .011), .011, OLIVE2, 8)
    p.cbox((x0 - .10, -.17, .0265), (.095, .100, .006), OLIVE, .004, 1); p.tube((x0 - .10, -.17, .032), (x0 - .10, -.17, .037), .010, STEEL, 8); p.box((x0 - .10, -.066, .0245), (.095, .003, .004), OLIVE2)          # the small door
    for x in (.075, .195): louvers(p, x0 + x, -.075, .0220, .048, 9, .026, OLIVE)
    X = -2 * w + .125; p.path([(X, .16, .020), (X, .16, .055), (X, .02, .055), (X, .02, .020)], .0085, STEEL, 7); [p.tube((X + .07, y, .021), (X + .07, y, .028), .009, STEEL, 8) for y in (.10, .16, .22)]
    p.box((x0, 0, -.003), (w - .025, h - .025, .0025), OLIVE2)

def boxes_(out, mod):
    T = Thing('util_traffic_cabinet', 'Traffic Box on its Base', 'The controller of the traffic lights, in a steel cabinet on a block of concrete. Data cables end in it.'); y = CY + 2 * CH_
    for s, n in ((1, 'left'), (-1, 'right')): T.eye('%s lifting eye' % n, n, (s * .36, y + .105, 0), (0, 0, 1))
    T.point('hinge', CAB_HINGE, 'origin of util_traffic_cabinet_door.mesh'); T.point('front', (0, 1.05, CD + .05), 'the middle of its door'); [T.point('cable_%d' % (k + 1), (-.24 + k * .15, CY, -.02), 'a conduit comes up here') for k in range(4)]; T.point('top_of_base', (0, CY, 0), 'the cabinet stands here')
    T.info.update(open_model='util_traffic_cabinet_open.mesh', door_model='util_traffic_cabinet_door.mesh', door_axis=[0, 1, 0], door_open_deg=115); keep(mod, 'util_traffic_cabinet_open', cabinet, False, True); keep(mod, 'util_traffic_cabinet_door', cabinet_door)
    A = [save(out, T, cabinet, 1250, (0, .42, .02), [((.74, .06, .56), (0, .06, .09)), ((.61, .16, .42), (0, .28, 0)), ((CW + .02, CH_ + .02, CD + .02), (0, CY + CH_ + .02, 0))])]
    T = Thing('util_pole_cabinet', 'Traffic Box for a Pole', 'A smaller controller that hangs on a pole with two bands. Data cables end in it.', at=(0, PH + .06, 0)); T.eye('lifting eye', 'left', (0, PH + .110, PB + PD))
    T.point('mount', (0, 0, 0), 'the middle line of the pole, z to its front'); T.point('hinge', POLE_HINGE, 'origin of util_pole_cabinet_door.mesh'); T.point('cable_1', (.12, -PH - .055, PB + PD - .08), 'a cable comes in from below'); T.point('cable_2', (-.12, -PH - .055, PB + PD - .08), 'and here')
    T.info.update(hung_model='util_pole_cabinet_hung.mesh', open_model='util_pole_cabinet_open.mesh', door_model='util_pole_cabinet_door.mesh', door_axis=[0, 1, 0], door_open_deg=115, fits=BOX_R); keep(mod, 'util_pole_cabinet_hung', pole_cabinet); keep(mod, 'util_pole_cabinet_open', pole_cabinet, False, True); keep(mod, 'util_pole_cabinet_door', pole_door)
    A.append(save(out, T, pole_cabinet, 72, (0, 0, PB + PD - .02), [((PW + .01, PH + .055, PD + .02), (0, .0, PB + PD + .01)), ((.05, .17, .10), (-PW - .055, -.17, PB + PD - .02)), ((.16, .33, .17), (0, 0, .03))])); return A

# ---------------------------------------------------------------- the street light
def light(p):
    """The pole's middle line is y at 0; the arm goes out over the road, to +z."""
    for y in (.12, -.12): band(p, y, POLE_R)
    p.box((0, 0, POLE_R + .016), (.052, .185, .010), GALV); p.tube((0, 0, POLE_R + .02), (0, .006, .20), .040, GALV, 12)
    p.path([(0, 0, POLE_R + .02), (0, .02, .25), (0, .10, .42), (0, .235, .68), (0, .345, .96), (0, .415, 1.25), (0, .445, 1.55), (0, .452, 1.76)], .0285, GALV, 10); p.path([(0, -.13, POLE_R + .02), (0, -.02, .36), (0, .15, .60)], .012, GALV, 6)
    H = lambda z, x, y0, y1, c: [(-x, y0, z), (x, y0, z), (x, y1 - c, z), (x - c, y1, z), (c - x, y1, z), (-x, y1 - c, z)]; G1, G2 = (120, 127, 132), (100, 106, 111)
    p.loft(H(1.66, .055, .415, .490, .015), H(1.80, .125, .405, .492, .02), G1); p.loft(H(1.80, .125, .405, .492, .02), H(2.18, .115, .405, .478, .02), G1); p.loft(H(2.18, .115, .405, .478, .02), H(2.215, .085, .410, .462, .015), G1)
    for k in range(5): p.box((0, .492 - k * .0022, 1.86 + k * .06), (.085, .010, .008), G2)
    p.tube((0, .485, 1.75), (0, .530, 1.75), .034, DARK, 12); p.tube((0, .530, 1.75), (0, .540, 1.75), .034, DARK, 12, .022)         # the eye that switches it on at dusk
    p.box((0, .4025, 1.985), (.095, .0035, .165), LENS)
def glow(p): p.box((0, .3985, 1.985), (.0955, .0030, .1655), GLOW)
def light_item(out, mod):
    T = Thing('util_street_light', 'Street Light for a Pole, 2 m', 'An arm with a lamp that clamps on a wood pole. Wants power.', FLAT, (0, .165, 0)); P = T.point
    P('mount', (0, 0, 0), 'the middle line of the pole, the arm to its front'); P('lamp', (0, .395, 1.985), 'the middle of its glass: the light goes down from here'); P('power', (0, -.02, POLE_R + .02), 'its wire comes in here'); T.info.update(up=FLAT @ V(0, 1, 0), front=[0, 0, 1], hung_model='util_street_light_hung.mesh', glow_model='util_street_light_glow.mesh', fits=POLE_R, arm=2.2)
    keep(mod, 'util_street_light_hung', light); keep(mod, 'util_street_light_glow', glow)
    return [save(out, T, light, 21, (0, .20, 1.0), [((.165, .185, .15), (0, 0, 0)), ((.05, .10, .28), (0, .07, .42)), ((.05, .13, .35), (0, .32, .98)), ((.05, .05, .20), (0, .43, 1.50)), ((.125, .06, .28), (0, .46, 1.935))])]

# ---------------------------------------------------------------- the trench box
TL, TH, TI, TT = 1.50, 1.80, .60, .05                                           # half its length, its height, half the room inside, half a wall's thickness
def trench_box(p):
    PAINT, PAINT2 = (240, 176, 36), (206, 146, 28)
    for s in (1, -1):
        x = s * (TI + TT); p.box((x, .10 + (TH - .10) / 2, 0), (TT, (TH - .10) / 2, TL), PAINT)
        p.loft([(s * TI, .10, -TL), (s * (TI + 2 * TT), .10, -TL), (s * (TI + 2 * TT), .10, TL), (s * TI, .10, TL)], [(s * TI, 0, -TL), (s * (TI + .02), 0, -TL), (s * (TI + .02), 0, TL), (s * TI, 0, TL)], DARK)      # the cutting edge
        X = s * (TI + 2 * TT + .008)
        for y in (.17, TH - .07): p.box((X, y, 0), (.010, .06, TL - .004), PAINT2)
        for z in np.linspace(-TL + .06, TL - .06, 5): p.box((X, TH / 2 + .05, z), (.0095, TH / 2 - .18, .05), PAINT2)
        for z in (-1.13, 1.13):
            for y in (.70, 1.48):                                              # the sockets of the pipes and their pins
                p.tube((s * (TI - .10), y, z), (s * TI, y, z), .078, PAINT2, 14); p.box((s * (TI - .006), y, z), (.008, .125, .125), PAINT2); p.tube((s * (TI - .055), y - .105, z), (s * (TI - .055), y + .105, z), .013, STEEL, 8); p.tube((s * (TI - .055), y + .10, z), (s * (TI - .055), y + .112, z), .024, STEEL, 8)
            q = [(z - .11, TH - .22), (z + .11, TH - .22), (z + .11, TH + .03), (z + .06, TH + .115), (z - .06, TH + .115), (z - .11, TH + .03)]                # the lifting lugs: a plate with a ring
            p.prism([(z - .09, TH - .001), (z + .09, TH - .001), (z + .06, TH + .035), (z - .06, TH + .035)], x - .022, x + .022, DARK); eye(p, (x, TH + .075, z), .062, 'x', .016)
        p.box((s * (TI + 2 * TT + .0185), .95, 0), (.002, .10, .55), WHITE); [p.prism([(-.50 + k * .22, .85), (-.39 + k * .22, .85), (-.29 + k * .22, 1.05), (-.40 + k * .22, 1.05)], s * (TI + 2 * TT + .0195), s * (TI + 2 * TT + .0225), RED) for k in range(4)]
    for z in (-1.13, 1.13):
        for y in (.70, 1.48): p.tube((-TI + .09, y, z), (TI - .09, y, z), .057, STEEL, 16)
def trench_item(out, mod):
    T = Thing('util_trench_box', 'Trench Box, 3 m', 'Keeps a trench from falling in on who works in it. Lift it with an excavator: four eyes on top.'); x = TI + TT
    for s, n in ((1, 'left'), (-1, 'right')):
        for z, e in ((1.13, 'front'), (-1.13, 'rear')): T.eye('%s %s lifting eye' % (e, n), n, (s * x, TH + .075, z))
    T.point('middle', (0, 0, 0), 'the middle between its walls, on the floor of the trench'); T.info.update(inside=[2 * TI, TH, 2 * TL], under_pipes=.70 - .057)
    return [save(out, T, trench_box, 1150, (0, .92, 0), [((TT, TH / 2, TL), (s * x, TH / 2, 0)) for s in (1, -1)] + [((TI, .057, .057), (0, y, z)) for z in (-1.13, 1.13) for y in (.70, 1.48)] + [((.02, .06, .06), (s * x, TH + .06, z)) for s in (1, -1) for z in (-1.13, 1.13)], .9)]

# ---------------------------------------------------------------- pipes. A pipe's end stands in the fitting at the fitting's point of that name
LONG = 3.0
KINDS = (('water', 'Water', WATER, .080, .010, 26, 'Blue: drinking water.'), ('sewer', 'Sewer', SEWER, .110, .009, 21, 'Green: waste water. Lay it so that it falls.'), ('gas', 'Gas', GAS, .055, .008, 8, 'Yellow: gas.'), ('conduit', 'Data Conduit', DATA, .055, .006, 7, 'Orange: a data cable is pulled through it.'))
shade = lambda c, k: tuple(int(min(255, x * k)) for x in c)
def sleeve(p, at, out, r, wall, deep, col, lip=True):
    """A socket for a pipe's end: it opens toward `out` at `at`; the pipe goes `deep` into it."""
    ro, ri = r + wall + .004, r + .001; h = [(-deep - .02, r * .9, col), (-deep - .012, ro, col)] + ([(-.030, ro, col), (-.026, ro + .008, col), (-.002, ro + .008, col), (0, ro + .004, col)] if lip else [(0, ro, col)])
    p.lathe(at, out, h + [(0, ri, shade(col, .55)), (-deep, ri, HOLE), (-deep, 0, HOLE)], 20)
def pipes(out, mod):
    A = []
    for k, name, col, r, wall, kg, about in KINDS:
        D = r * 1.5 + .03; ro = r + wall + .012                                  # how deep a pipe goes in, and how far a fitting reaches from its middle line
        def straight(p):
            L = LONG / 2; p.lathe((0, 0, 0), (0, 0, 1), [(-L, r - wall, col), (-L + .012, r, col), (L - .012, r, col), (L, r - wall, shade(col, .5)), (-L, r - wall, col)], 20)
            for s in (1, -1): p.lathe((0, 0, s * (L - D)), (0, 0, 1), [(-.004, r, shade(col, .72)), (-.003, r + .0026, shade(col, .72)), (.003, r + .0026, shade(col, .72)), (.004, r, shade(col, .72))], 20)      # how far it goes into a fitting
            for i in range(6): p.box((0, r + .0003, -1.15 + i * .46), (.006, .0010, .13), shade(col, 1.45) if k != 'gas' else (96, 84, 40))        # the print along it
        T = Thing('util_%s_pipe' % k, '%s Pipe, 3 m' % name, about + ' Pushed into a coupling, an elbow or a tee.', at=(0, r, 0)); T.point('end_a', (0, 0, LONG / 2), 'the middle of one end'); T.point('end_b', (0, 0, -LONG / 2), 'and of the other'); T.info.update(radius=r, inner=r - wall, length=LONG, goes_in=D, kind=k); A.append(save(out, T, straight, kg, (0, 0, 0), [((r * .92, r * .98, LONG / 2), (0, 0, 0))]))
        def coupling(p):
            L, a, b = D + .004, r + wall + .004, r + .001; dark = shade(col, .55)
            p.lathe((0, 0, 0), (0, 0, 1), [(-L, b, col), (-L, a + .004, col), (-L + .002, a + .008, col), (-L + .026, a + .008, col), (-L + .030, a, col), (L - .030, a, col), (L - .026, a + .008, col), (L - .002, a + .008, col), (L, a + .004, col), (L, b, dark), (.004, b, dark), (.004, r - wall, dark), (-.004, r - wall, dark), (-.004, b, dark), (-L, b, dark)], 20)
        G = r * 1.1 + D + .02                                                    # from the middle of a bend or tee to the mouth of its sockets
        def elbow(p):
            q = G - D; p.path([(0, 0, q + .01)] + [(q * (1 - math.cos(t)), 0, q * (1 - math.sin(t))) for t in np.linspace(0, math.pi / 2, 9)] + [(q + .01, 0, 0)], r + wall * .5, col, 20, caps=False); sleeve(p, (0, 0, G), (0, 0, 1), r, wall, D, col); sleeve(p, (G, 0, 0), (1, 0, 0), r, wall, D, col)
        def tee(p):
            q = G - D; p.lathe((0, 0, 0), (0, 0, 1), [(-q, r, col), (-q, r + wall * .5, col), (q, r + wall * .5, col), (q, r, col)], 20); p.lathe((0, 0, 0), (1, 0, 0), [(0, r + wall * .5, col), (q, r + wall * .5, col)], 20)
            for a in ((0, 0, 1), (0, 0, -1), (1, 0, 0)): sleeve(p, V(*a) * G, a, r, wall, D, col)
        m = r + wall + .012
        for f, title, draw, w, ends, bx in (('coupling', 'Coupling', coupling, .16, ((0, 0, 1), (0, 0, -1)), [((m, m, D), (0, 0, 0))]), ('elbow', 'Elbow', elbow, .28, ((0, 0, 1), (1, 0, 0)), [((m, m, (G + m) / 2), (0, 0, (G - m) / 2)), (((G - m) / 2, m, m), ((G + m) / 2, 0, 0))]), ('tee', 'Tee', tee, .40, ((0, 0, 1), (0, 0, -1), (1, 0, 0)), [((m, m, G), (0, 0, 0)), (((G - m) / 2, m, m), ((G + m) / 2, 0, 0))])):
            T = Thing('util_%s_%s' % (k, f), '%s %s' % (name, title), 'Joins %s pipes%s.' % (name.lower(), {'coupling': ' in a line', 'elbow': ' round a corner', 'tee': ', three of them'}[f]), at=(0, m, 0)); e = .004 if f == 'coupling' else G - D
            for n, a in zip('abc', ends): T.point('pipe_%s' % n, V(*a) * e, 'the end of a pipe comes to here, from %s' % ('ahead' if a[2] > 0 else 'behind' if a[2] < 0 else 'the left'))
            T.info.update(kind=k, radius=r, outward=[list(a) for a in ends]); A.append(save(out, T, draw, max(5, round(kg * w, 1)), (0, 0, 0) if f == 'coupling' else (G * .25, 0, G * .25 if f == 'elbow' else 0), bx))
    return A

# ---------------------------------------------------------------- what stands in the street
MR, MI, MH = .60, .48, .60                                                       # a ring of the manhole: outer and inner radius, height
def manhole(out, mod):
    A = []; LOW = shade(CONC, .62)
    def rung(p, y, r):
        a = [(s * .15, y, z) for s, z in ((1, -r + .002), (1, -r + .11), (-1, -r + .11), (-1, -r + .002))]; p.path(a, .012, IRON, 6)
    def ring(p):
        p.lathe((0, 0, 0), (0, 1, 0), [(0, MI, CONC2), (0, MR, CONC), (MH - .03, MR, CONC2), (MH - .03, MR - .05, CONC2), (MH, MR - .055, CONC2), (MH, MI, LOW), (0, MI, LOW)], 32); [rung(p, y, MI) for y in (.15, .45)]
        for s in (1, -1): p.box((s * (MR - .003), .36, 0), (.006, .045, .06), DARK); p.path([(s * (MR + .001), .39, -.035), (s * (MR + .045), .37, -.035), (s * (MR + .045), .37, .035), (s * (MR + .001), .39, .035)], .011, STEEL, 6)
    T = Thing('util_manhole_ring', 'Manhole Ring, 60 cm', 'Rings stand on one another down to the pipe. The top goes on the last one.')
    for s, n in ((1, 'left'), (-1, 'right')): T.eye('%s lifting eye' % n, n, (s * (MR + .045), .37, 0), (0, 0, 1))
    T.point('foot', (0, 0, 0), 'the middle of its foot'); T.point('next', (0, MH, 0), 'the next ring or the top stands here'); T.info.update(outer=MR, inner=MI, height=MH); A.append(save(out, T, ring, 590, (0, .3, 0), ring_boxes((MR + MI) / 2, ((MR - MI) / 2, MH / 2), MH / 2)))
    def top(p):
        p.lathe((0, 0, 0), (0, 1, 0), [(0, MI, CONC2), (0, MR, CONC), (.10, MR, CONC), (.40, .45, CONC2), (.40, .30, LOW), (.12, MI, LOW), (0, MI, LOW)], 32); rung(p, .16, .46)
        p.lathe((0, 0, 0), (0, 1, 0), [(.399, .44, IRON), (.415, .44, IRON), (.425, .385, IRON), (.50, .375, IRON2), (.50, .343, IRON), (.448, .343, IRON2), (.448, .305, IRON), (.399, .305, IRON)], 32)       # the iron frame; the cover lies in it
        for s in (1, -1): p.path([(s * .515, .27, -.05), (s * .575, .31, -.05), (s * .575, .31, .05), (s * .515, .27, .05)], .012, STEEL, 6)
    T = Thing('util_manhole_top', 'Manhole Top with Iron Frame', 'The cone on the last ring. Its iron frame comes level with the road, the cover lies in it.')
    for s, n in ((1, 'left'), (-1, 'right')): T.eye('%s lifting eye' % n, n, (s * .575, .31, 0), (0, 0, 1))
    T.point('foot', (0, 0, 0), 'the middle of its foot'); T.point('cover', (0, .450, 0), 'the cover\'s foot lies here'); T.point('road', (0, .50, 0), 'level with the road'); T.info.update(outer=MR, opening=.305, height=.50); A.append(save(out, T, top, 420, (0, .2, 0), ring_boxes(.52, (.075, .10), .10) + ring_boxes(.41, (.085, .10), .30) + ring_boxes(.37, (.05, .05), .45)))
    def cover(p):
        R_ = .338; p.lathe((0, 0, 0), (0, 1, 0), [(0, 0, IRON), (0, R_ - .01, IRON), (.012, R_, IRON), (.042, R_, IRON2), (.045, R_ - .003, IRON2), (.045, R_ - .022, IRON), (.040, R_ - .024, IRON), (.040, 0, IRON)], 32)
        for r_, n in ((.075, 6), (.145, 12), (.215, 18), (.280, 24)):
            for i in range(n): a = 2 * math.pi * (i + .5 * (n % 4 > 0)) / n; p.lathe((r_ * math.cos(a), .040, r_ * math.sin(a)), (0, 1, 0), [(0, .017, IRON2), (.006, .014, IRON2), (.006, 0, IRON2)], 6, True)
        p.lathe((0, .040, 0), (0, 1, 0), [(0, .040, IRON2), (.006, .037, IRON2), (.006, 0, IRON2)], 16)
        for s in (1, -1): p.box((s * .248, .0402, 0), (.022, .0018, .011), HOLE)
    T = Thing('util_manhole_cover', 'Manhole Cover', 'Iron. Lies in the frame of the manhole\'s top.'); T.eye('lifting eye', 'left', (.248, .05, 0)); T.point('foot', (0, 0, 0), 'the middle of its underside'); T.info.update(radius=.338); A.append(save(out, T, cover, 58, (0, .022, 0), [((.24, .022, .24), (0, .022, 0)), ((.32, .022, .13), (0, .022, 0)), ((.13, .022, .32), (0, .022, 0))])); return A

def street(out, mod):
    A = []; HR = (196, 42, 34); HR2 = (168, 34, 28)
    def hydrant(p):
        p.lathe((0, 0, 0), (0, 1, 0), [(0, 0, IRON), (0, .165, IRON), (.028, .165, IRON2), (.028, .100, HR), (.050, .092, HR), (.080, .088, HR), (.40, .088, HR), (.42, .098, HR2), (.42, .125, HR2), (.450, .125, HR2), (.450, .102, HR), (.62, .102, HR), (.64, .120, HR2), (.665, .120, HR2), (.665, .108, HR), (.70, .100, HR), (.745, .070, HR), (.765, .040, HR2), (.775, .030, HR2), (.775, 0, HR2)], 24)
        p.tube((0, .765, 0), (0, .830, 0), .022, BRASS, 5)
        for k in range(8): a = k * math.pi / 4 + .39; bolt(p, (.140 * math.cos(a), .028, .140 * math.sin(a)), (0, 1, 0), .013, .014); bolt(p, (.1115 * math.cos(a), .450, .1115 * math.sin(a)), (0, 1, 0), .010, .010)
        for d, r_, L in ((V(0, 0, 1), .072, .185), (V(1, 0, 0), .046, .165), (V(-1, 0, 0), .046, .165)):                              # a big outlet ahead and one for a hose at each side
            c = V(0, .54, 0); p.lathe(c, d, [(.06, r_ * .8, HR), (L - .05, r_ * .8, HR), (L - .05, r_, HR2), (L - .036, r_, HR2), (L - .034, r_ * .93, STEEL), (L, r_ * .93, STEEL), (L + .008, r_ * .8, STEEL), (L + .008, 0, STEEL)], 16); p.tube(c + d * (L + .006), c + d * (L + .036), .017, STEEL, 5)
            u = V(d[2], 0, -d[0]); s_ = c + d * .095 + V(0, -r_ * .78, 0); e_ = c + d * (L - .015) + V(0, -r_ * .92, 0); p.path([s_, (s_ + e_) / 2 + V(0, -.050, 0), e_], .0045, STEEL, 5)
        eye(p, (0, .862, 0), .036, 'x', .008)
    T = Thing('util_fire_hydrant', 'Fire Hydrant', 'Stands on a tee of the water main.'); T.eye('lifting eye', 'left', (0, .862, 0)); T.point('foot', (0, 0, 0), 'the water comes in here, from below'); T.point('outlet', (0, .54, .195), 'the big outlet, ahead'); T.point('hose_1', (.175, .54, 0), 'an outlet for a hose'); T.point('hose_2', (-.175, .54, 0), 'the other')
    A.append(save(out, T, hydrant, 115, (0, .36, 0), [((.13, .015, .13), (0, .015, 0)), ((.095, .40, .095), (0, .43, 0)), ((.17, .045, .045), (0, .54, 0)), ((.06, .06, .10), (0, .54, .12))]))
    def valve(p):
        p.lathe((0, 0, 0), (0, 1, 0), [(0, .075, IRON), (0, .150, IRON), (.02, .150, IRON), (.16, .088, IRON), (.17, .074, IRON), (.42, .074, IRON2), (.42, .083, IRON2), (.50, .083, IRON), (.53, .115, IRON2), (.60, .115, IRON2), (.60, .092, IRON), (.585, .092, IRON), (.585, .074, HOLE), (0, .075, HOLE)], 24)
        p.lathe((0, .586, 0), (0, 1, 0), [(0, 0, WATER), (0, .089, WATER), (.014, .089, WATER), (.014, .070, shade(WATER, .8)), (.011, .068, shade(WATER, .8)), (.011, 0, WATER)], 24); p.box((0, .5985, 0), (.045, .0018, .007), PALE); p.box((0, .5985, 0), (.007, .0014, .034), PALE); p.box((.078, .6005, 0), (.007, .0008, .012), HOLE)
    T = Thing('util_valve_box', 'Water Valve Box', 'Stands over the valve of the water main: its blue lid comes level with the ground.'); T.point('foot', (0, 0, 0), 'it stands over the valve here'); T.point('lid', (0, .60, 0), 'level with the ground'); A.append(save(out, T, valve, 27, (0, .25, 0), [((.12, .05, .12), (0, .05, 0)), ((.075, .30, .075), (0, .30, 0)), ((.10, .04, .10), (0, .56, 0))]))
    def crate(p, hx, hz, h, col, t=.016):                                       # an open box without a floor, a little wider below
        for s in (1, -1):
            p.loft([(s * (hx + .025), 0, -hz - .025), (s * (hx + .025 - t), 0, -hz - .025), (s * (hx + .025 - t), 0, hz + .025), (s * (hx + .025), 0, hz + .025)], [(s * hx, h, -hz), (s * (hx - t), h, -hz), (s * (hx - t), h, hz), (s * hx, h, hz)], col)
            p.loft([(-hx - .024 + t, 0, s * (hz + .025)), (hx + .024 - t, 0, s * (hz + .025)), (hx + .024 - t, 0, s * (hz + .025 - t)), (-hx - .024 + t, 0, s * (hz + .025 - t))], [(-hx + t, h, s * hz), (hx - t, h, s * hz), (hx - t, h, s * (hz - t)), (-hx + t, h, s * (hz - t))], col)
            p.box((s * (hx + .008), h - .018, 0), (.012, .018, hz + .020), col); p.box((0, h - .018, s * (hz + .008)), (hx - .004, .018, .012), col)
    BLACKBOX, GREENLID = (44, 48, 50), (52, 112, 72)
    def house_box(p, lid=True):
        crate(p, .20, .14, .30, BLACKBOX)
        for s in (1, -1): p.tube((0, .09, s * .30), (0, .09, s * .060), .0145, WATER, 10); p.tube((0, .09, s * .085), (0, .09, s * .035), .023, BRASS, 6); p.tube((0, .09, s * .185), (0, .09, s * .150), .024, BLACKBOX, 10)
        p.lathe((0, .09, 0), (0, 1, 0), [(-.035, 0, BRASS), (-.030, .030, BRASS), (.030, .030, BRASS), (.050, .016, BRASS), (.085, .016, BRASS), (.085, 0, BRASS)], 12); p.box((0, .185, 0), (.040, .010, .009), BRASS)                                 # the stop: a quarter turn shuts the house off
        p.tube((.10, .09, 0), (.03, .09, 0), .012, BRASS, 8); p.tube((.105, .06, 0), (.105, .15, 0), .045, WATER, 16); p.tube((.105, .15, 0), (.105, .156, 0), .040, PALE, 16)
        if lid: q = Part('l'); house_lid(q); p.add(q, SELF, (0, .30, 0))
    def house_lid(p):
        p.box((0, .008, 0), (.212, .008, .152), GREENLID); [p.box((0, .0170, -.10 + k * .05), (.170, .0014, .008), shade(GREENLID, .8)) for k in range(5)]; p.box((.185, .0166, 0), (.010, .0010, .022), HOLE)
    T = Thing('util_house_box', 'House Hookup Box with Curb Stop', 'Between the main and a house: the valve that shuts off its water, and its meter.'); P = T.point; P('main', (0, .09, .30), 'the pipe from the main'); P('house', (0, .09, -.30), 'the pipe to the house'); P('valve', (0, .185, 0), 'the stop is turned here, about y'); P('lid', (0, .30, 0), 'origin of its lid; level with the ground')
    T.info.update(open_model='util_house_box_open.mesh', lid_model='util_house_box_lid.mesh'); keep(mod, 'util_house_box_open', house_box, False); keep(mod, 'util_house_box_lid', house_lid); A.append(save(out, T, house_box, 14, (0, .13, 0), [((.215, .158, .160), (0, .158, 0)), ((.016, .016, .30), (0, .09, 0))]))
    def gas(p):
        G, G2 = (198, 203, 200), (170, 176, 174); pipe = lambda pts: p.path(pts, .0165, GAS, 10); nut = lambda a, b: p.tube(a, b, .027, IRON2, 6)
        p.box((0, .012, 0), (.24, .012, .12), DARK); p.box((-.03, .16, -.06), (.018, .15, .010), GALV); p.box((-.03, .31, -.02), (.11, .008, .06), GALV)          # it stands on a foot, a shelf under the meter
        pipe([(.19, .02, 0), (.19, .30, 0), (.19, .60, 0), (.19, .665, 0), (.172, .69, 0), (.14, .70, 0), (.085, .70, 0), (.058, .690, 0), (.048, .665, 0), (.048, .60, 0)]); pipe([(-.108, .60, 0), (-.108, .69, 0), (-.108, .72, -.012), (-.108, .735, -.045), (-.108, .735, -.16)])
        nut((.19, .20, 0), (.19, .245, 0)); p.box((.19, .2225, .030), (.008, .010, .026), BRASS); nut((.048, .598, 0), (.048, .632, 0)); nut((-.108, .598, 0), (-.108, .632, 0))
        p.lathe((.19, .46, .0), (0, 0, 1), [(-.028, 0, G2), (-.028, .040, G2), (-.010, .072, G2), (.010, .072, G2), (.028, .040, G2), (.028, .022, G2), (.075, .022, G2), (.075, 0, G2)], 18)                    # the regulator
        p.cbox((-.03, .455, .0), (.118, .135, .075), G, .025, 2); p.cbox((-.03, .565, .0), (.105, .035, .062), G2, .015, 0); p.box((-.03, .49, .0775), (.075, .042, .004), DARK); [p.lathe((-.075 + k * .030, .492, .0815), (0, 0, 1), [(0, .0115, PALE), (.0015, .0115, PALE), (.0015, 0, PALE)], 10) for k in range(4)]; p.box((-.03, .395, .0762), (.055, .018, .0015), GAS)
    T = Thing('util_gas_meter', 'Gas Meter', 'At the wall of a house: the pipe from the ground on one side, the pipe into the wall on the other. Its back is -z.'); T.point('ground', (.19, 0, 0), 'the pipe from the main comes up here'); T.point('wall', (-.108, .735, -.16), 'the pipe goes into the wall here'); T.point('valve', (.19, .2225, .03), 'it is shut off here'); A.append(save(out, T, gas, 17, (0, .38, 0), [((.24, .013, .12), (0, .013, 0)), ((.15, .16, .085), (-.03, .46, 0)), ((.025, .35, .025), (.19, .37, 0)), ((.03, .14, .02), (-.03, .16, -.05)), ((.02, .02, .08), (-.108, .735, -.08))]))
    def handhole(p, lid=True):
        crate(p, .31, .22, .42, CONC2, .030)
        for s in (1, -1): p.lathe((s * .36, .12, 0), (s, 0, 0), [(-.12, .055, DATA), (.03, .055, DATA), (.03, .046, HOLE), (-.12, .046, HOLE), (-.12, .055, DATA)], 14)
        p.path([(.235 * math.cos(t), .12 + .012 * i / 13, .14 * math.sin(t)) for i, t in enumerate(np.linspace(0, 2 * math.pi, 14, endpoint=False))], .012, CABLE, 6, True)
        if lid: q = Part('l'); handhole_lid(q); p.add(q, SELF, (0, .42, 0))
    def handhole_lid(p):
        p.box((0, .012, 0), (.322, .012, .232), CONC); p.box((0, .0244, 0), (.10, .0010, .035), DATA); [bolt(p, (s * .285, .024, s * .19), (0, 1, 0), .014, .003) for s in (1, -1)]
        for s in (1, -1): p.box((0, .0242, s * .19), (.030, .0018, .010), HOLE); [p.box((s * (.16 + k * .045), .0246, 0), (.010, .0010, .15), CONC2) for k in range(3)]
    T = Thing('util_handhole', 'Data Handhole', 'A small box in the ground where data conduits meet and cable is pulled.'); P = T.point; P('conduit_a', (.39, .12, 0), 'a conduit comes in here, from the left'); P('conduit_b', (-.39, .12, 0), 'and here, from the right'); P('lid', (0, .42, 0), 'origin of its lid; level with the ground'); P('middle', (0, .13, 0), 'the cable is reached here'); T.eye('lifting eye', 'left', (.33, .41, 0), (0, 0, 1))
    T.info.update(open_model='util_handhole_open.mesh', lid_model='util_handhole_lid.mesh'); keep(mod, 'util_handhole_open', handhole, False); keep(mod, 'util_handhole_lid', handhole_lid); A.append(save(out, T, handhole, 52, (0, .22, 0), [((.33, .222, .24), (0, .222, 0)), ((.39, .055, .055), (0, .12, 0))])); return A

def make(out, mod): return data_items(out, mod) + boxes_(out, mod) + light_item(out, mod) + trench_item(out, mod) + pipes(out, mod) + manhole(out, mod) + street(out, mod)
