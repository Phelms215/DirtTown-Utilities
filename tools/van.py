"""The splicing van: a white one-ton cab with a workshop body, a tower between the two, and a folding boom with a bucket for one. It has no
script: the mod's own code reads its levers and drives its rams by name, and the names mean what they mean on the bucket truck of Lines &
Power (legs, slew, lower, upper, reach, level). models.py calls it.

Zero of every joint is the van stowed for driving: the first boom lies ahead over the cab, the second lies back over that one, and the bucket
stands on the roof of the workshop. `level` = `lower` - `upper` keeps the bucket upright. +x left, +y up, +z forward, the ground at y = 0."""
import math, tomllib
from meshkit import Part, write_mesh
from kit import *
from rig import rot
V = lambda *a: np.array(a, float)
UP, IN = (0, 1, 0), (1, 0, 0)
ALU, GLASS, PANEL, RIM_ = (188, 193, 196), (40, 48, 56), (70, 75, 80), (196, 204, 212)
CREAM, HOSE, AMBER, TAIL = (236, 232, 220), (226, 92, 30), (244, 150, 30), (186, 32, 26)

R, AXF, AXR, TF, TR = .41, 2.28, -1.95, 1.80, 1.64                                # a wheel's radius, the axles, and from wheel to wheel
CAB = (.42, .70, .76)                                                            # the driver, as the game wants it: the eye is 1.016 over it
WH = V(CAB[0], CAB[1] + .687, CAB[2] + .332); WA = V(0, -.39, .92) / np.linalg.norm((.39, .92)); WU = V(0, .92, .39) / np.linalg.norm((.39, .92))
W, FL, ROOF, BF, BR, CH = 1.10, .98, 2.80, -.72, -3.45, (2.36, -1.10)              # the workshop: half its width, floor, roof, front, back, and where its slanted front begins and ends
# The legs steady the van, they do not lift it: they reach 4 cm deeper than flat ground, and the front wheels go on bearing
LX, LY, LEAN, STROKE, PAD, LEGZ = .86, .50, .35, .58, (.24, .025, .28), (-.22, -2.85)
LDIR = (LEAN, -math.sqrt(1 - LEAN ** 2))
# ---- the boom. Its first arm lies PY high from PZ forward to EZ; the second, 2 STEP higher, from there back to LZ, where the bucket hangs
TUR, PY, PZ, STEP, EZ, LZ = V(0, 2.86, -.22), 3.36, -.30, .20, 2.20, -1.40
UY, REACH = PY + 2 * STEP, 1.9
PIV, ELB, LEV = V(0, PY, PZ), V(0, PY + STEP, EZ), V(0, UY, LZ)
HX, HZ, FLOOR, RIM, GAP = .42, .40, 2.90, 3.93, .20                              # the bucket: half its sizes, and its wall from the pin it hangs on
BZ = LZ - GAP - HZ

class Truck:
    """Gathers the parts, the item's text and the figures of one truck."""
    def __init__(self, item, title):
        self.item, self.title, self.parts, self.M, self.rams, self.keys = item, title, [], '', '', ''
        self.points, self.info, self.eyes, self.boom, self.guard = {}, {}, [], None, {}
    def part(self, *a, **k): p = Part(*a, **k); self.parts.append(p); return p
    def point(self, name, body, at, note): self.points[name] = (body, V(*at), note)
    def joint(self, name, kind, parent, child, at, axis, lo=None, hi=None, rate=None, force=0, inertia=None):
        self.M += joint(name, kind, parent, child, at, axis, lo, hi)
        if rate: self.rams += ram(name, rate, force, inertia, kind == 'hinge')
    def key(self, *a, **k): self.keys += control(*a, **k)

def plate(p, a, b, x0, x1, t, col, lift=0):
    """A flat strip on a wall that is seen from the side as the line a to b, (z, y), solid on its left: it stands t proud of the wall."""
    a, b = V(*a), V(*b); d = (b - a) / np.linalg.norm(b - a); n = V(d[1], -d[0]); p.prism([a + n * (lift - .001), b + n * (lift - .001), b + n * (lift + t), a + n * (lift + t)], x0, x1, col)
def side(p, s, x, zy, t, col): p.prism(zy, s * (x - .001), s * (x + t), col)      # a flat plate on a side wall
def rect(z, y, hz, hy, c=0):
    """The outline of a plate, its corners cut."""
    return [(z - hz + c, y - hy), (z + hz - c, y - hy), (z + hz, y - hy + c), (z + hz, y + hy - c), (z + hz - c, y + hy), (z - hz + c, y + hy), (z - hz, y + hy - c), (z - hz, y - hy + c)] if c else [(z - hz, y - hy), (z + hz, y - hy), (z + hz, y + hy), (z - hz, y + hy)]

# ---------------------------------------------------------------- the cab
def wing(b, s, z0, z1):
    """The side of the bonnet round a front wheel: down to the sill before and behind it, cut out in a round over it, a black lip along the cut."""
    ra, cy, top = .52, R + .03, .97; arc = [(AXF + ra * math.cos(t), cy + ra * math.sin(t)) for t in np.linspace(0, math.pi, 13)]
    for (za, ya), (zb, yb) in zip(arc, arc[1:]): b.prism([(zb, yb), (za, ya), (za, top), (zb, top)], s * .80, s * .985, WHITE)
    b.prism([(AXF + ra, .62), (z1, .62), (z1, top), (AXF + ra, top)], s * .72, s * .985, WHITE); b.prism([(z0, .58), (AXF - ra, .58), (AXF - ra, top), (z0, top)], s * .72, s * .985, WHITE)
    lip = [(rr, t) for rr in (ra - .012, ra + .055) for t in np.linspace(-.10, math.pi + .10, 14)]; q = lambda i, k: (AXF + lip[i * 14 + k][0] * math.cos(lip[i * 14 + k][1]), cy + lip[i * 14 + k][0] * math.sin(lip[i * 14 + k][1]))
    for k in range(13): b.prism([q(0, k), q(0, k + 1), q(1, k + 1), q(1, k)], s * .93, s * 1.035, BLACK)

def cab(b):
    ZB, ZF, SILL, BELT, TOP = .25, 1.58, .58, 1.37, 1.985                         # its back, where the bonnet begins, the sill, under the windows, under the roof
    for s in (1, -1):
        b.prism(rect((ZB + ZF) / 2, (SILL + BELT) / 2, (ZF - ZB) / 2, (BELT - SILL) / 2), s * .925, s * .985, WHITE)                               # the side with the door
        for z in (.42, 1.50): side(b, s, .985, rect(z, .98, .005, .36), .002, DARK)
        side(b, s, .985, rect(.96, .632, .54, .004), .002, DARK); side(b, s, .985, rect(.56, 1.24, .085, .020, .008), .024, BLACK)
        b.box((s * .955, BELT + .008, .92), (.036, .008, .66), BLACK)
        b.cbox((s * .93, .53, .92), (.05, .05, .66), DARK, .015, 2); b.cbox((s * 1.02, .47, .95), (.075, .022, .47), BLACK, .01, 2)                # sill and running board
        for z in (.62, 1.28): b.box((s * .97, .49, z), (.05, .015, .03), BLACK)
        # pillars: the windscreen's, and the wide one behind the door
        P = lambda y, x, z, dx, dz: [(s * x, y, z), (s * (x - dx), y, z), (s * (x - dx), y, z + dz), (s * x, y, z + dz)]
        b.loft(P(BELT + .01, .955, 1.50, .06, .07), P(TOP + .005, .845, 1.02, .06, .07), WHITE); b.loft(P(BELT + .01, .955, ZB, .035, .16), P(TOP + .005, .845, ZB, .035, .16), WHITE)
        b.loft(P(BELT + .01, .955, ZB, .33, .03), P(TOP + .005, .845, ZB, .28, .03), WHITE)
        # mirrors on two arms
        b.cbox((s * 1.21, 1.43, 1.42), (.095, .155, .05), BLACK, .03, 1); b.box((s * 1.21, 1.47, 1.369), (.075, .09, .003), STEEL); b.box((s * 1.21, 1.335, 1.369), (.075, .03, .003), STEEL)
        for y in (1.40, 1.49): b.tube((s * .95, y - .01, 1.44), (s * 1.13, y, 1.43), .017, BLACK, 8)
        # the seats
        x = s * CAB[0]; b.cbox((x, 1.07, .74), (.25, .10, .25), SEAT, .05, 0); b.cbox((x, 1.48, .43), (.24, .36, .075), SEAT, .05, 1); b.cbox((x, 1.86, .42), (.12, .075, .05), SEAT, .03, 0); b.box((x, .91, .72), (.19, .07, .19), BLACK)
        # what is on the wing: a vent, and the lamps in front
        side(b, s, .985, rect(1.665, 1.10, .045, .13, .02), .008, DARK); [side(b, s, .993, rect(1.665, 1.02 + k * .053, .032, .010), .004, CHROME) for k in range(4)]
        b.cbox((s * .81, 1.09, 3.015), (.155, .165, .075), RIM_, .03, 1); b.cbox((s * .77, 1.13, 3.092), (.085, .075, .006), LAMP, .02, 2); b.cbox((s * .77, .985, 3.092), (.085, .035, .006), (232, 236, 238), .012, 2)
        b.cbox((s * .925, 1.09, 3.080), (.030, .13, .014), AMBER, .008, 2); wing(b, s, ZF, 3.03)
        b.path([(s * .40, .64, 3.24), (s * .40, .63, 3.34), (s * .40, .69, 3.37), (s * .40, .74, 3.33)], .016, DARK, 6)                               # tow hooks
        b.tube((s * .74, .66, 3.262), (s * .74, .66, 3.285), .055, LAMP, 14)
    r0, r1 = [(-.86, TOP, .23), (.86, TOP, .23), (.86, TOP, 1.09), (-.86, TOP, 1.09)], [(-.74, 2.06, .33), (.74, 2.06, .33), (.74, 2.06, .98), (-.74, 2.06, .98)]
    b.loft(r0, r1, WHITE); [b.cbox((x, 2.062, .96 - abs(x) * .06), (.045, .012, .028), AMBER, .008, 0) for x in (-.56, -.18, 0, .18, .56)]
    b.box((0, 1.965, .265), (.80, .025, .015), WHITE); b.box((0, (SILL + BELT) / 2, .28), (.925, (BELT - SILL) / 2, .03), WHITE); b.box((0, .835, .92), (.925, .015, .62), BLACK)       # above and under the back window; the floor
    b.box((0, 1.12, 1.56), (.925, .30, .018), DARK); b.prism([(1.38, 1.12), (1.56, 1.08), (1.56, 1.42), (1.42, 1.42), (1.36, 1.36)], -.92, .92, DARK); b.box((CAB[0], 1.415, 1.385), (.20, .045, .03), BLACK); b.box((0, 1.28, 1.360), (.13, .07, .008), BLACK)
    ring_ = [WH + .185 * (math.cos(t) * V(1, 0, 0) + math.sin(t) * WU) for t in np.linspace(0, 2 * math.pi, 20, endpoint=False)]; b.path(ring_, .015, BLACK, 7, True)
    for t in (90, 210, 330): b.tube(WH + .02 * WA, WH + .18 * (math.cos(math.radians(t)) * V(1, 0, 0) + math.sin(math.radians(t)) * WU), .013, DARK, 6)
    b.tube(WH - .012 * WA, WH + .30 * WA, .033, BLACK, 12)
    # ---- the bonnet, with its raised middle; the grille and the bumper
    A = lambda z, x, y0, y1, cx, y2: [(-x, y0, z), (x, y0, z), (x, y1, z), (x - cx, y2, z), (cx - x, y2, z), (-x, y1, z)]
    b.loft(A(ZF, .985, .97, 1.29, .10, 1.44), A(3.03, .965, .97, 1.19, .13, 1.30), WHITE); b.loft(A(1.70, .56, 1.2, 1.40, .09, 1.468), A(2.99, .44, 1.2, 1.29, .08, 1.336), WHITE)
    b.prism([(1.52, 1.40), (1.70, 1.40), (1.70, 1.439), (1.60, 1.462), (1.52, 1.462)], -.90, .90, BLACK)
    for x in (.55, -.12): b.tube((x, 1.475, 1.60), (x - .42, 1.54, 1.53), .008, BLACK, 5)                                                          # wipers
    b.box((0, .80, 2.28), (.52, .17, .73), BLACK); b.cbox((0, 1.065, 3.045), (.655, .20, .045), BLACK, .04, 2)
    for i in range(5): b.box((0, .925 + i * .07, 3.094), (.60, .011, .006), PANEL)
    for x in (-.30, 0, .30): b.box((x, 1.065, 3.093), (.010, .17, .006), PANEL)
    b.loft([(-1.0, .54, 3.02), (1.0, .54, 3.02), (1.0, .82, 3.02), (-1.0, .82, 3.02)], [(-.90, .56, 3.26), (.90, .56, 3.26), (.90, .79, 3.26), (-.90, .79, 3.26)], BLACK); b.box((0, .86, 3.10), (.80, .045, .06), BLACK)
    b.box((0, .50, 3.13), (.78, .045, .06), DARK); b.box((0, .675, 3.262), (.16, .06, .005), OFFWHITE)
    b.cbox((0, 2.085, .60), (.30, .028, .07), DARK, .015, 0); [b.cbox((x, 2.13, .60), (.085, .032, .055), AMBER, .015, 0) for x in (-.18, .18)]                      # the flashing light: low, the boom lies over it

def wheel(part, name, x, z, dual):
    p = part(name, (x, R, z)); s = 1 if x > 0 else -1; T = BLACK
    def ring(c, back, rim):                                                     # c is the middle of the tyre
        w = .118; prof = [(-w + .03, 0, DARK), (-w + .03, .245, STEEL), (-w + .012, .258, T), (-w, .29, T), (-w, .345, T), (-w + .028, .392, T), (w - .028, .392, T), (w, .345, T), (w, .29, T), (w - .012, .258, RIM_)] + rim
        p.lathe((x + s * c, R, z), (s, 0, 0), prof, 26)
        for k in range(22):
            t = k * math.pi / 11
            for e in (1, -1): a = t + (e > 0) * math.pi / 22; u, v = V(0, math.sin(a), math.cos(a)), V(0, math.cos(a), -math.sin(a)); o = V(x + s * c, R, z); q = [(o + V(dx, 0, 0) + u * r_ + v * dv) for r_ in (.386, .408) for dx, dv in ((e * .006, -.021), (e * .096, -.021), (e * .096, .021), (e * .006, .021))]; p.convex([q[4:]] + [[q[i], q[(i + 1) % 4], q[4 + (i + 1) % 4], q[4 + i]] for i in range(4)], TREAD)
    if dual:
        c = .137; ring(-c, True, [(.080, .240, RIM_), (.05, .22, DARK), (.05, 0, DARK)])
        ring(c, True, [(.095, .240, RIM_), (-.02, .215, RIM_), (-.035, .185, RIM_), (-.035, .105, DARK), (.085, .090, DARK), (.105, .070, DARK), (.105, 0, DARK)]); f, r_, o_ = c - .035, .148, s
    else:
        c = 0; ring(0, False, [(.095, .240, RIM_), (.055, .222, RIM_), (.075, .185, RIM_), (.098, .165, RIM_), (.098, .092, DARK), (.150, .075, DARK), (.160, .055, DARK), (.160, 0, DARK)]); f, r_ = .098, .130
    for k in range(10): t = k * math.pi / 5; y, zz = R + r_ * math.sin(t), z + r_ * math.cos(t); p.tube((x + s * (f - .01), y, zz), (x + s * (f + .022), y, zz), .013, DARK, 6)

# ---------------------------------------------------------------- the workshop
def shop(b):
    prof = [(BF, FL), (BF, CH[0]), (CH[1], ROOF), (BR, ROOF), (BR, FL)]; b.prism(prof, -W, W, WHITE)      # goes round so that the outside is on its left
    edges = list(zip(prof, prof[1:])); w, t = .055, .008
    for s in (1, -1):
        x0, x1 = sorted((s * (W - w), s * (W + t)))
        for a, c in edges: plate(b, a, c, x0, x1, t, ALU)
        for (za, ya), (zc, yc) in edges + [(prof[-1], prof[0])]:                  # the same edges, seen from the side
            d = V(zc - za, yc - ya); d /= np.linalg.norm(d); n = V(-d[1], d[0]) * w; q = [V(za, ya), V(zc, yc), V(zc, yc) + n, V(za, ya) + n]; b.prism(q, s * (W + .0002), s * (W + t), ALU)
        for z in (-1.22, -2.28, -3.38): side(b, s, W + t, rect(z, ROOF - .028, .035, .016), .012, AMBER)
        side(b, s, W + t, rect(-.80, FL + .028, .035, .016), .012, AMBER); side(b, s, W + t, rect(-3.38, FL + .028, .035, .016), .012, TAIL)
        for z in (-.95, -3.27): side(b, s, W, rect(z, 2.44, .085, .055, .025), .022, STEEL); side(b, s, W + .022, rect(z, 2.44, .065, .037, .015), .006, LAMP)          # work lamps
        side(b, s, W, rect(-2.62, 2.28, .43, .30, .06), .016, BLACK); [side(b, s, W + .016, rect(z, 2.28, .185, .245, .03), .004, GLASS) for z in (-2.415, -2.825)]        # a sliding window
        for z in (-1.45, -2.13): side(b, s, W, rect(z, 1.44, .004, .40), .002, OFFWHITE)
        side(b, s, W, rect(-.92, 1.16, .075, .035), .003, ORANGE); side(b, s, W + .003, rect(-.92, 1.175, .062, .012), .003, WHITE)                                    # a warning label, without words
        b.box((s * .83, .60, -2.47), (.27, .27, .010), BLACK); b.box((s * .83, .90, -2.47), (.20, .06, .02), DARK)                                                      # mud flaps
        # the back: lamps in the corners
        b.box((s * .99, 1.20, BR - .010), (.055, .13, .012), TAIL); b.box((s * .99, 1.00 + .02, BR - .010), (.055, .035, .012), LAMP); b.box((s * .99, 2.72, BR - .012), (.045, .018, .010), TAIL)
    # the hatch for the cables, on the right; a cupboard and the plug for shore power on the left
    side(b, -1, W, rect(-1.86, 2.22, .245, .37), .012, ALU); side(b, -1, W + .012, rect(-1.86, 2.22, .195, .32), .006, WHITE)
    for y in (2.02, 2.42): side(b, -1, W + .018, rect(-1.66, y, .05, .018), .012, STEEL)
    side(b, -1, W + .018, rect(-2.02, 2.22, .018, .055), .022, DARK)
    side(b, 1, W, rect(-1.50, 1.62, .36, .44), .012, ALU); side(b, 1, W + .012, rect(-1.50, 1.62, .315, .395), .006, WHITE); side(b, 1, W + .018, rect(-1.27, 1.62, .022, .06), .022, DARK)
    for y in (1.36, 1.88): side(b, 1, W + .018, rect(-1.80, y, .045, .018), .012, STEEL)
    for k in range(5): side(b, 1, W + .018, rect(-1.56, 1.32 + k * .035, .16, .008), .005, PANEL)
    side(b, 1, W, rect(-3.05, 1.30, .075, .075, .02), .030, DARK); side(b, 1, W + .030, rect(-3.05, 1.30, .045, .045, .015), .010, HOSE)
    # the slanted front with its dark window
    a, c = V(BF, CH[0]), V(CH[1], ROOF); plate(b, a + (c - a) * .16, a + (c - a) * .84, -.90, .90, .010, BLACK); plate(b, a + (c - a) * .22, a + (c - a) * .78, -.86, .86, .004, GLASS, .010)
    for x in (-.8, .8): b.cbox((x, ROOF + .018, CH[1] - .10), (.035, .014, .02), AMBER, .006, 0)
    # the air conditioner
    z = -2.84; b.loft([(-.46, ROOF, z + .33), (.46, ROOF, z + .33), (.46, ROOF, z - .33), (-.46, ROOF, z - .33)], [(-.45, ROOF + .13, z + .32), (.45, ROOF + .13, z + .32), (.45, ROOF + .13, z - .32), (-.45, ROOF + .13, z - .32)], (206, 210, 210))
    b.loft([(-.47, ROOF + .13, z + .33), (.47, ROOF + .13, z + .33), (.47, ROOF + .13, z - .33), (-.47, ROOF + .13, z - .33)], [(-.38, ROOF + .27, z + .22), (.38, ROOF + .27, z + .22), (.38, ROOF + .27, z - .26), (-.38, ROOF + .27, z - .26)], WHITE)
    for s in (1, -1): [b.box((s * .462, ROOF + .035 + k * .026, z), (.004, .007, .26), DARK) for k in range(4)]
    for k in range(4): b.box((0, ROOF + .035 + k * .026, z - .332), (.34, .007, .004), DARK)
    # what the bucket stands on, with a strap
    for d in (-.24, .24): b.box((0, ROOF + .010, BZ + d), (.36, .010, .035), STEEL)
    for s in (1, -1): b.path([(s * .52, ROOF, BZ - .10), (s * .52, ROOF + .13, BZ - .08), (s * .52, ROOF + .13, BZ + .08), (s * .52, ROOF, BZ + .10)], .012, BLUE, 6)
    # the back: a door, the step and its rails
    plate(b, (BR, 2.64), (BR, FL + .02), -.44, .44, .010, ALU); plate(b, (BR, 2.60), (BR, FL + .05), -.395, .395, .006, WHITE, .010); plate(b, (BR, 2.48), (BR, 1.98), -.27, .27, .006, BLACK, .016); plate(b, (BR, 2.445), (BR, 2.015), -.235, .235, .003, GLASS, .022)
    b.cbox((-.32, 1.75, BR - .035), (.025, .085, .018), DARK, .008, 1); [b.box((.405, y, BR - .020), (.03, .05, .010), STEEL) for y in (1.25, 1.80, 2.35)]
    for s in (1, -1): b.path([(s * .56, 1.35, BR), (s * .56, 1.35, BR - .07), (s * .56, 1.95, BR - .07), (s * .56, 1.95, BR)], .014, BLACK, 7)
    zs, ys = -3.73, .80; b.box((0, ys, zs), (.95, .025, .26), BLACK); [b.box((0, ys + .028, zs - .22 + k * .088), (.90, .004, .010), PANEL) for k in range(6)]
    b.box((0, ys - .055, zs - .245), (.95, .035, .015), BLACK); b.box((0, .52, zs - .10), (.38, .018, .14), BLACK)
    for s in (1, -1):
        b.prism([(BR - .005, .62), (BR - .005, ys - .02), (zs - .24, ys - .02), (zs - .24, ys - .08)], s * .93 - .015, s * .93 + .015, BLACK); b.box((s * .37, .66, zs - .10), (.012, .125, .05), BLACK); b.box((s * .42, .73, zs + .14), (.045, .05, .18), DARK)
        b.path([(s * .92, ys, zs + .22), (s * .92, 1.70, zs + .22), (s * .92, 1.76, zs + .16), (s * .92, 1.76, zs - .16), (s * .92, 1.70, zs - .22), (s * .92, ys, zs - .22)], .016, BLACK, 7); b.tube((s * .92, 1.28, zs + .22), (s * .92, 1.28, zs - .22), .012, BLACK, 6)
        b.box((s * .84, ys - .055, zs - .263), (.05, .022, .004), TAIL)
    for s in (1, -1): b.box((s * .55, .955, -2.085), (.05, .026, 1.36), DARK); [b.box((s * .80, .950, z), (.29, .031, .04), DARK) for z in (-.85, -1.35, -2.60, -3.30)]      # its floor beams

def tower(b):
    z0 = TUR[2]; oct_ = lambda y, x, z, c: [(-x + c, y, z0 - z), (x - c, y, z0 - z), (x, y, z0 - z + c), (x, y, z0 + z - c), (x - c, y, z0 + z), (-x + c, y, z0 + z), (-x, y, z0 + z - c), (-x, y, z0 - z + c)]
    lo, hi, X0, X1 = .885, 2.68, .385, .350; b.loft(oct_(lo, X0, .335, .03), oct_(hi, X1, .315, .03), WHITE); b.loft(oct_(hi, X1, .315, .03), oct_(2.76, .37, .335, .03), WHITE)
    b.tube((0, 2.755, z0), (0, 2.86, z0), .345, BLACK, 30); [b.tube((.30 * math.cos(t), 2.80, z0 + .30 * math.sin(t)), (.36 * math.cos(t), 2.80, z0 + .36 * math.sin(t)), .014, DARK, 6) for t in np.arange(12) * math.pi / 6]
    xs = lambda y: X0 + (X1 - X0) * (y - lo) / (hi - lo)
    def slab(s, zy, t, col, off=0): b.loft([(s * (xs(y) + off - .001), y, z0 + z) for z, y in zy], [(s * (xs(y) + off + t), y, z0 + z) for z, y in zy], col)
    for s in (1, -1):
        slab(s, [(-.15, 1.66), (.15, 1.66), (.17, 1.74), (.10, 2.44), (.05, 2.50), (-.12, 2.50), (-.17, 2.44), (-.17, 1.74)], .010, BLACK)                          # the dark plate with its holes
        for i in range(9):
            for k in range(3): slab(s, rect(-.10 + k * .075, 2.38 - i * .075, .010, .010), .003, PANEL, .010)
        slab(s, rect(-.02, 2.08, .055, .075), .003, WHITE, .013); slab(s, rect(-.02, 2.132, .055, .020), .002, ORANGE, .016); slab(s, rect(-.02, 1.87, .055, .055), .003, WHITE, .013); slab(s, rect(-.02, 1.905, .055, .017), .002, RED, .016)
        slab(s, rect(0, 1.24, .17, .28, .03), .010, BLACK); slab(s, rect(0, 1.57, .24, .006), .004, OFFWHITE)
    f = lambda y: z0 + .335 - .020 * (y - lo) / (hi - lo)                       # ahead, over the cab: a plate, and the knob of the pump
    b.loft([(-.09, 2.30, f(2.30) - .001), (.09, 2.30, f(2.30) - .001), (.09, 2.56, f(2.56) - .001), (-.09, 2.56, f(2.56) - .001)], [(-.09, 2.30, f(2.30) + .006), (.09, 2.30, f(2.30) + .006), (.09, 2.56, f(2.56) + .006), (-.09, 2.56, f(2.56) + .006)], OFFWHITE)
    b.tube((.20, 2.30, f(2.30) - .01), (.20, 2.30, f(2.30) + .045), .016, BLACK, 10); b.tube((.20, 2.30, f(2.30) + .04), (.20, 2.30, f(2.30) + .065), .034, BLACK, 12)

# ---------------------------------------------------------------- the bucket
def tool_hook(k, at, out):
    """A steel hook on the wall of a bucket. at: on the wall, out: away from it. Gives where a tool's loop hangs."""
    a, w = V(*at), V(*out); k.box(a + .006 * w, (.006 + .022 * abs(w[2]), .038, .006 + .022 * abs(w[0])), DARK)
    k.tube(a, a + .075 * w, .009, STEEL, 8); k.tube(a + .070 * w, a + .085 * w + (0, .045, 0), .009, STEEL, 8); return a + .045 * w + (0, .009, 0)

def bucket(T, k):
    """Open above, for one. What is solid is thicker than it looks, outward, so that nobody's feet or shoulders go through. Gives its boxes."""
    ym, h, w = (FLOOR + RIM) / 2, (RIM - FLOOR) / 2, .015
    k.box((0, FLOOR - .02, BZ), (HX, .02, HZ), CREAM); k.box((0, FLOOR + .003, BZ), (HX - .05, .003, HZ - .05), DARK)
    for s in (1, -1):
        k.box((s * (HX - w), ym, BZ), (w, h, HZ), CREAM); k.box((0, ym, BZ + s * (HZ - w)), (HX - 2 * w, h, w), CREAM)
        k.cbox((s * HX, RIM, BZ), (.033, .025, HZ + .033), WHITE, .010, 2); k.cbox((0, RIM, BZ + s * HZ), (HX - .034, .025, .033), WHITE, .010, 0)
        for e in (1, -1): k.box((s * (HX - .10), FLOOR - .055, BZ + e * (HZ - .10)), (.05, .015, .05), BLACK)
        for z in (-.24, .24): k.box((s * (HX + .006), ym - .10, BZ + z), (.006, h - .20, .025), CREAM)                                                # ribs
    k.cbox((0, ym + .06, BZ - HZ - .045), (.26, .34, .046), CREAM, .03, 1); k.box((0, ym + .18, BZ - HZ - .093), (.17, .06, .003), OFFWHITE)       # the box on its outer wall
    k.cbox((0, RIM + .065, BZ + HZ - .02), (.15, .065, .05), DARK, .02, 0)       # the levers' box, on the rim beside the boom
    for i in range(4): q = V(-.09 + i * .06, RIM + .13, BZ + HZ - .02); k.tube(q, q + (0, .07, 0), .008, STEEL, 8); k.tube(q + (0, .06, 0), q + (0, .095, 0), .015, RED if i == 0 else BLACK, 8)
    T.point('bucket_floor', 'basket', (0, FLOOR + .006, BZ), 'middle of the bucket\'s floor, where one stands'); T.point('bucket_levers', 'basket', (0, RIM + .19, BZ + HZ - .02), 'the levers on the rim')
    hooks = [((s * (HX + .004), RIM - .13, BZ + d), (s, 0, 0)) for s in (1, -1) for d in (.12, -.12)]
    for i, (at, out) in enumerate(hooks, 1): T.point('tool_hook_%d' % i, 'basket', tool_hook(k, at, out), 'a tool hangs here, its back to the wall'); T.info.setdefault('tool_hook_out', []).append(list(map(float, out)))
    T.info['bucket_inside'] = [2 * (HX - .04), RIM - FLOOR, 2 * (HZ - .04)]; t = .06; ox, oz = HX + 2 * t - .04, HZ + 2 * t - .04
    return [box((ox, .05, oz), (0, FLOOR - .045, BZ))] + [box((t, h, oz), (s * (HX - .04 + t), ym, BZ)) for s in (1, -1)] + [box((ox, h, t), (0, ym, BZ + s * (HZ - .04 + t))) for s in (1, -1)]

def cheeks(p, zy, x, t, col):
    """Two plates, one on each side."""
    for s in (1, -1): p.prism(zy, s * x - t, s * x + t, col)
def pistons(T, name, foot, on, rod, to, hinge, axis, hi, r0, r1):
    """A ram over a hinge that goes from 0 to hi. Both halves are drawn lying along +z: the game aims them at each other. As long as the
    pins ever come close, so that neither end comes out at the far side."""
    D = [np.linalg.norm(hinge + rot(axis, a) @ (rod - hinge) - foot) for a in np.linspace(0, hi, 90)]; L = min(D) - .09; assert 2 * L > max(D) + .04, (name, min(D), max(D))
    T.info[name + '_ram'] = [L, L]; T.part(name + '_barrel', foot, on).tube(foot, foot + (0, 0, L), r0, DARK, 16); T.part(name + '_rod', rod, to).tube(rod, rod + (0, 0, L), r1, STEEL, 14)

def make(out):
    T = Truck('util_service_van', 'Splicing Van with Bucket, 12 m'); b = T.part('body')
    for s in (1, -1): b.box((s * .42, .72, -.35), (.04, .09, 3.12), DARK)                                                                         # frame, axles, shaft, exhaust, fuel
    b.tube((-.75, R, AXF), (.75, R, AXF), .055, BLACK, 10); b.tube((-.70, R, AXR), (.70, R, AXR), .075, BLACK, 12); b.lathe((0, R, AXR), (0, 0, 1), [(-.17, 0, BLACK), (-.17, .10, BLACK), (-.08, .17, BLACK), (.08, .17, BLACK), (.17, .10, BLACK), (.17, 0, BLACK)], 14)
    b.tube((0, .66, 1.2), (0, R + .05, AXR + .15), .045, DARK, 10); b.box((0, .72, -2.95), (.34, .17, .36), BLACK); b.tube((-.62, .66, 1.3), (-.62, .66, -.95), .038, STEEL, 10); b.tube((-.62, .66, .35), (-.62, .66, -.45), .085, STEEL, 14)
    b.box((0, .860, -.235), (1.02, .022, .475), BLACK)                              # the deck between cab and workshop
    for s in (1, -1): b.box((s * .985, .80, -.235), (.03, .04, .475), DARK); [b.box((s * .73, .885, z), (.26, .004, .012), PANEL) for z in (-.62, -.02, .13)]
    cab(b); shop(b); tower(b)
    for s in (1, -1):                                                           # the sleeves the legs slide in
        b.loft(*[[(s * (x + dx), y, LEGZ[0] + dz) for dx, dz in ((-.08, -.09), (.08, -.09), (.08, .09), (-.08, .09))] for x, y in ((.785, .70), (.510, 1.435))], BLACK); b.cbox((s * .73, .80, LEGZ[1]), (.11, .14, .10), DARK, .02, 1); b.box((s * .52, .72, LEGZ[1]), (.12, .05, .07), DARK)
    for n, sx, z, tr, dual in (('wheel_fr', -1, AXF, TF, False), ('wheel_fl', 1, AXF, TF, False), ('wheel_rr', -1, AXR, TR, True), ('wheel_rl', 1, AXR, TR, True)): wheel(T.part, n, sx * tr / 2, z, dual)
    sh = [box((.46, .10, 3.10), (0, .72, -.35)), box((.98, .70, .67), (0, 1.33, .92)), box((.97, .24, .72), (0, 1.19, 2.31)), box((1.0, .14, .12), (0, .68, 3.14)), box((1.02, .03, .475), (0, .85, -.235)), box((.37, .94, .33), (0, 1.82, TUR[2])),
          box((W, (CH[0] - FL) / 2, (BF - CH[1]) / 2), (0, (CH[0] + FL) / 2, (BF + CH[1]) / 2)), box((W, (ROOF - FL) / 2, (CH[1] - BR) / 2), (0, (ROOF + FL) / 2, (CH[1] + BR) / 2)), box((.46, .13, .33), (0, ROOF + .13, -2.84)), box((.95, .03, .26), (0, .80, -3.73))]
    T.M = body('chassis', 6800, sh, extra='center_of_mass = [0.0, 0.50, -0.30]\ninertia_box = [1.0, 0.85, 3.1]\ndamping = { linear = 0.0, angular = 0.2 }\nhull = true\ngrains = true\n' + FIRM)
    for n, s, z in (('fl', 1, LEGZ[0]), ('fr', -1, LEGZ[0]), ('rl', 1, LEGZ[1]), ('rr', -1, LEGZ[1])):
        foot = V(s * LX, LY, z); up = -V(s * LDIR[0], LDIR[1], 0); p = T.part('leg_' + n, foot, 'body')
        p.tube(foot + (0, .05, 0), foot + up * .96, .050, STEEL, 12); p.cbox(foot + (0, .025, 0), PAD, BLACK, .01, 1); p.cbox(foot + (0, .07, 0), (.075, .035, .075), DARK, .02, 1); p.box(foot + (0, .0515, PAD[2] - .03), (PAD[0] - .02, .0015, .015), YELLOW)
        T.M += body('leg_' + n, 60, [box(PAD, (s * LX, LY + .025, z)), box((.05, .34, .05), (s * (LX - .15), LY + .46, z))], foot, 'bears = true\n')
        T.joint('leg_' + n, 'slider', 'chassis', 'leg_' + n, foot, (s * LDIR[0], LDIR[1], 0), 0, STROKE, .25, 160000)
    T.info['leg_stroke_to_ground'] = LY / -LDIR[1]
    # ---- the turntable
    t = T.part('turret', TUR, 'body'); z = TUR[2]; t.tube(TUR, TUR + (0, .075, 0), .330, WHITE, 30)
    cheeks(t, [(z - .27, 2.93), (z + .27, 2.93), (z + .27, 3.04), (PZ + .17, PY + .02), (PZ + .10, PY + .13), (PZ - .10, PY + .13), (PZ - .17, PY + .02)], .195, .022, WHITE)
    t.box((0, 3.07, z - .235), (.172, .12, .025), WHITE); t.tube(PIV - (.235, 0, 0), PIV + (.235, 0, 0), .055, STEEL, 16)
    RB, RR = V(0, 3.01, z + .19), V(0, PY - .22, PZ + 1.20); t.tube(RB - (.173, 0, 0), RB + (.173, 0, 0), .035, STEEL, 12)
    for x in (-.10, -.04, .10): t.path([(x, 2.935, z - .10), (x, 3.08, z - .19), (x, 3.24, z - .20), (x, PY - .06, PZ - .02)], .013, HOSE, 6)          # hoses up to the boom
    # ---- the first arm
    l = T.part('lower', PIV, 'turret'); l.cbox((0, PY, (PZ - .10 + EZ - .72) / 2), (.125, .14, (EZ - .72 - PZ + .10) / 2), WHITE, .03, 2); l.box((0, PY - .18, RR[2]), (.045, .07, .05), DARK); l.tube((-.13, PY - .06, EZ - .24), (.13, PY - .06, EZ - .24), .035, STEEL, 12)
    cheeks(l, [(EZ - .80, PY - .11), (EZ - .80, PY + .10), (EZ - .22, PY + STEP + .10), (EZ + .07, PY + STEP + .10), (EZ + .10, PY + STEP - .05), (EZ - .06, PY - .13), (EZ - .30, PY - .14)], .147, .018, WHITE)
    cheeks(l, [(PZ + .62, PY - .11), (PZ + .62, PY + .09), (PZ + .10, PY + .09), (PZ - .06, PY)], .135, .010, WHITE)
    [l.tube(ELB + (s * .100, 0, 0), ELB + (s * .185, 0, 0), .048, STEEL, 16) for s in (1, -1)]
    for s in (1, -1): l.tube((s * .148, PY - .215, PZ + .02), (s * .148, PY - .215, EZ - .35), .020, WHITE, 10); l.box((s * .147, PY - .175, EZ - .42), (.014, .06, .05), WHITE); l.box((s * .147, PY - .16, PZ + .10), (.014, .07, .05), WHITE)      # the rods that keep the bucket level
    for s in (1, -1): l.box((s * .1275, PY, PZ + 1.05), (.0025, .065, .24), BLACK); l.box((s * .1305, PY, PZ + 1.20), (.001, .042, .042), ORANGE)
    # ---- the second arm, and what slides out of it
    u = T.part('upper', ELB, 'lower'); u.cbox((0, UY, (EZ + .10 + EZ - 2.85) / 2), (.110, .125, 2.95 / 2), WHITE, .028, 2); u.cbox((0, UY, EZ + .125), (.100, .115, .035), BLACK, .03, 2); u.cbox((0, UY, EZ - 2.83), (.118, .133, .05), OFFWHITE, .028, 2)
    cheeks(u, [(EZ - .42, UY - .11), (EZ + .10, UY - .11), (EZ + .19, ELB[1] + .05), (EZ + .17, ELB[1]), (EZ + .05, ELB[1] - .065), (EZ - .06, ELB[1] - .06)], .108, .012, WHITE)
    for s in (1, -1): u.box((s * .1125, UY, EZ - 1.05), (.0025, .06, .26), BLACK); u.box((s * .1155, UY, EZ - .89), (.001, .040, .040), ORANGE); u.box((s * .1125, UY - .02, EZ - 2.0), (.0025, .012, .30), ORANGE)
    u.path([(.05, UY + .04, EZ + .15), (.09, UY - .02, EZ + .24), (.09, UY - .12, EZ + .22), (.07, ELB[1] + .10, EZ + .12)], .013, HOSE, 6); u.path([(-.05, UY + .04, EZ + .15), (-.09, UY - .02, EZ + .22), (-.09, UY - .12, EZ + .20), (-.07, ELB[1] + .10, EZ + .10)], .013, HOSE, 6)
    EB, ER = V(0, PY + STEP + .036, EZ - 1.02), ELB + (0, .040, .12); l.box((0, PY + .18, EB[2]), (.03, .05, .05), DARK); u.tube(ER - (.124, 0, 0), ER + (.124, 0, 0), .026, STEEL, 12)
    e = T.part('tip', LEV, 'upper'); e.cbox((0, UY, (LZ + .20 + EZ - .50) / 2), (.082, .095, (EZ - .70 - LZ) / 2), WHITE, .022, 2)
    e.cbox((0, UY, LZ + .25), (.088, .101, .09), BLACK, .02, 2); cheeks(e, [(LZ + .32, UY - .09), (LZ + .32, UY + .09), (LZ + .15, UY + .09), (LZ - .03, UY + .06), (LZ - .055, UY), (LZ - .03, UY - .06), (LZ + .15, UY - .09)], .098, .012, BLACK); e.tube(LEV - (.13, 0, 0), LEV + (.13, 0, 0), .034, STEEL, 14)
    k = T.part('basket', LEV, 'tip'); q = BZ + HZ                                  # the black bracket on the bucket's wall, and the post it could be turned by
    cheeks(k, [(q, UY - .10), (q, UY + .05), (LZ - .02, UY + .05), (LZ + .045, UY), (LZ + .02, UY - .05), (LZ - .10, UY - .10)], .066, .014, BLACK); cheeks(k, [(q, UY - .42), (q, UY - .10), (LZ - .10, UY - .10), (q + .05, UY - .40)], .066, .014, BLACK)
    k.box((0, UY - .17, q + .006), (.11, .26, .008), BLACK); k.tube((0, UY - .52, q + .055), (0, UY - .20, q + .055), .038, BLACK, 12); k.box((0, UY - .47, q + .02), (.05, .03, .02), DARK); k.tube((-.055, UY - .28, q + .055), (-.055, UY - .10, q + .055), .016, HOSE, 6)
    solid = bucket(T, k)
    pistons(T, 'lift', RB, 'turret', RR, 'lower', PIV, (-1, 0, 0), 85, .062, .036); pistons(T, 'elbow', EB, 'lower', ER, 'upper', ELB, IN, 165, .036, .022)
    T.M += body('turret', 330, [box((.32, .04, .32), (0, 2.90, z)), box((.21, .24, .24), (0, 3.18, z - .02))], TUR) + body('lower', 230, [box((.13, .14, 1.20), (0, PY, PZ + 1.10)), box((.165, .16, .35), (0, PY + .08, EZ - .32))], PIV)
    T.M += body('upper', 170, [box((.12, .135, 1.50), (0, UY, EZ - 1.36))], ELB) + body('tip', 65, [box((.085, .10, 1.50), (0, UY, LZ + 1.55))], LEV) + body('basket', 95, solid, LEV)
    T.joint('slew', 'hinge', 'chassis', 'turret', TUR, UP, -175, 175, 16, 40000, 14000); T.joint('lower', 'hinge', 'turret', 'lower', PIV, (-1, 0, 0), 0, 85, 11, 90000, 15000)
    T.joint('upper', 'hinge', 'lower', 'upper', ELB, IN, 0, 165, 15, 60000, 12000); T.joint('reach', 'slider', 'upper', 'tip', LEV, (0, 0, -1), 0, REACH, .5, 16000); T.joint('level', 'hinge', 'tip', 'basket', LEV, IN, -95, 90, 60, 8000, 80)
    T.key('legs', 'Legs', 'axis', 'Delete / Insert', ('up', 'down')); T.key('slew', 'Turn boom', 'axis', 'J / L', ('right', 'left')); T.key('lower', 'Lower boom up / down', 'axis', 'I / K', ('down', 'up')); T.key('upper', 'Upper boom up / down', 'axis', 'Up / Down', ('down', 'up'))
    T.key('reach', 'Boom longer / shorter', 'axis', 'Right / Left', ('shorter', 'longer')); T.key('fine', 'Slow and careful, on / off', 'press', 'O'); T.key('stow', 'Stow everything', 'press', 'P')
    T.boom = dict(pivot=PIV, elbow=ELB, tip=LEV, forward=[0, 0, 1], level_from=dict(lower=1, upper=-1))
    T.guard.update(GUARD)
    finish(T, out); return T
GUARD = dict(lead_max=80, beside=[80, 110], lead_min_beside=-50, arms=[EZ - PZ, EZ - LZ], rise_min=[0, .05, .45], low_max=10)

def finish(T, out):
    speck = lambda name, at, parent: T.part(name, at, parent).box(at, (.00001,) * 3, BLACK)
    O = V(*CAB); speck('cab_seat', O - (0, .52, 0), 'body'); speck('cab_wheel', O + (0, .687, .332), 'body')
    for k, e in (('axis', (0, -.045, .107)), ('grip_l', (.177, .097, .041)), ('grip_r', (-.177, .097, .041))): speck('cab_wheel_' + k, O + (0, .687, .332) + V(*e), 'cab_wheel')
    write_mesh(f'{out}/{T.item}.mesh', T.parts); AXLES = (('front', AXF, TF), ('rear', AXR, TR))
    M = T.M + T.rams + running(''.join(AXLE % r for r in AXLES), ['front', 'rear']) + DRIVING + T.keys
    for side_, x, y, z in (('front', .40, .69, 3.36), ('front', -.40, .69, 3.36), ('rear', .37, .60, -3.90), ('rear', -.37, .60, -3.90)): M += '[[recovery]]\nbody = "chassis"\nside = "%s"\nat = %s\nthrough = [1, 0, 0]\n\n' % (side_, vec((x, y, z)))
    for kind, x, y, z, aim in (('', .77, 1.13, 3.12, '[0.0, -0.12, 1.0]'), ('tail', .99, 1.20, BR - .03, '[0.0, -0.15, -1.0]'), ('backup', .99, 1.02, BR - .03, '[0.0, -0.3, -1.0]')):
        for s in (1, -1): M += '[[lamp]]\n%spart = "body"\nat = %s\naim = %s\n\n' % ('kind = "%s"\n' % kind if kind else '', vec((s * x, y, z)), aim)
    eye = (CAB[0], CAB[1] + 1.016, CAB[2])
    text = HEAD.replace('@', T.item) % T.title + M + VOICES.replace('@BEACON@', '[0.0, 2.17, 0.60]') + SEAT_ROW % ('chassis', vec(eye)) + DRIVER + '[[passenger_seat]]\nbody = "chassis"\nat = %s\n\n' % vec((-CAB[0], eye[1] - .72, CAB[2]))
    D = tomllib.loads(text)                                                     # it must read, and stay within what the game allows
    for q in D['body']: assert len(q['shape']) <= 60 and 5 <= q['mass'] <= 100000, q['name']
    assert len(D['control']) <= 32 and len(D['joint']) <= 32 and all(len(p.name) < 32 for p in T.parts)
    for r in D['ram']: assert .001 <= r.get('rate', 1) <= 10 and r['pump'] == 'hand', r
    used = [k.strip() for c in D['control'] for k in c['key'].split(' / ')]; assert len(set(used)) == len(used), used
    assert not set(used) & {'F', 'E', 'R', 'U', 'G', 'T', 'Tab', 'F1', 'F2', 'F3', 'F6', 'M', 'Home', 'F7'}                                         # the game's own and other mods'
    open(f'{out}/{T.item}.toml', 'w').write(text)
    rig = ''.join('[[road_wheel]]\npart = "%s"\nwheel = %d\n\n' % (n, i) for i, n in enumerate(('wheel_fr', 'wheel_fl', 'wheel_rr', 'wheel_rl')))
    for n, f in (('lift', 1), ('elbow', 2)): rig += '[[pinned_ram]]\nbarrel = "%s_barrel"\nrod = "%s_rod"\nframe = %d\nup = "x"\n\n' % (n, n, f)
    open(f'{out}/{T.item}_rig.toml', 'w').write(rig)
