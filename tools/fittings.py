"""What goes on a pipe or beside it: shutoff valves, meters, the catch basin and the regulator station. models.py calls it. Metres; +x left, +y up,
+z forward. A valve has its origin on the pipe's middle line, which runs along z; a meter at the foot of the pipe that comes up to it."""
import math
import numpy as np
from goods import SELF, Thing, V, arm, bolt, clamp, eye, keep, save, shade
from goods import BRASS, CONC, CONC2, DARK, GALV, GAS, HOLE, IRON, IRON2, PALE, SEWER, STEEL, WATER, WHITE
from meshkit import Part
NAMES = (('water', 'Water', WATER, .080), ('gas', 'Gas', GAS, .055))            # the pipes' outer radius: goods.py KINDS
TALL = .60                                                                      # m from the pipe to the lid as it is delivered: pushed together

# ---- the shutoff valve: its body on the pipe, a tube up to the ground, and a lid one turns
def valve_body(p, col, r):
    a = r + .012; p.lathe((0, 0, 0), (0, 0, 1), [(-.17, r + .001, IRON2), (-.17, a + .022, IRON), (-.145, a + .022, IRON), (-.145, a, col), (-.075, a, col), (-.045, a + .018, col), (.045, a + .018, col), (.075, a, col), (.145, a, col), (.145, a + .022, IRON), (.17, a + .022, IRON), (.17, r + .001, IRON2)], 20)
    p.tube((0, r * .6, 0), (0, a + .075, 0), .050, col, 16); p.tube((0, a + .075, 0), (0, a + .095, 0), .066, IRON, 16)
    for k in range(4): t = math.pi / 4 + k * math.pi / 2; bolt(p, (.052 * math.cos(t), a + .095, .052 * math.sin(t)), (0, 1, 0), .009, .009)
def valve_cap(p, col, y=0):
    """Its origin is level with the ground. The bar on it runs along the pipe: along z it is open."""
    p.tube((0, y - .20, 0), (0, y - .012, 0), .070, IRON, 18); p.lathe((0, y, 0), (0, 1, 0), [(-.03, .070, IRON), (-.03, .105, IRON), (.008, .105, IRON2), (.008, .092, col), (.014, .088, col), (.014, 0, col)], 24)
    p.cbox((0, y + .021, 0), (.013, .008, .070), WHITE, .004, 2); p.box((0, y + .0215, .062), (.024, .0065, .009), WHITE)
def valve(p, col, r):
    valve_body(p, col, r); p.tube((0, 0, -.168), (0, 0, .168), r + .002, HOLE, 20); p.tube((0, r + .10, 0), (0, TALL - .15, 0), .040, IRON, 14); valve_cap(p, col, TALL)

# ---- the bracket under a chord of a tower's crossarm: the chord runs along x through the origin, the strand along z, DROP below it
DROP = .36
def hanger(p):
    for s in (1, -1):
        p.box((0, 0, s * .078), (.07, .09, .008), GALV)
        for x in (-.045, .045): bolt(p, (x, .075, s * .086), (0, 0, s), .012, .012); bolt(p, (x, -.075, s * .086), (0, 0, s), .012, .012)
    for x in (-.045, .045): p.tube((x, .075, -.088), (x, .075, .088), .008, STEEL, 6)
    p.box((0, -.098, 0), (.07, .008, .086), GALV); p.tube((0, -.10, 0), (0, -DROP + .01, 0), .026, GALV, 12); p.box((.062, -DROP, 0), (.088, .030, .012), GALV)
    q = Part('q'); arm(q, .141, .42); clamp(q, .42, 0); p.add(q, SELF, (0, -DROP, 0))

# ---- the meters. The pipe comes up at x 0, goes through the meter, and down again at x WIDE
WIDE, RISE = .38, .0165
def legs(p, col, y):
    for x in (0, WIDE): p.tube((x, .004, 0), (x, y, 0), RISE + .003, col, 12); p.tube((x, .0, 0), (x, .018, 0), .045, IRON, 14)
def water_meter(p):
    c = WIDE / 2; y = .46; legs(p, WATER, y - .066)
    for x, d in ((0, 1), (WIDE, -1)): p.path([(x, y - .06, 0), (x, y - .025, 0), (x + d * .012, y - .008, 0), (x + d * .03, y, 0), (x + d * .07, y, 0)], RISE + .004, BRASS, 12); p.tube((x, y - .085, 0), (x, y - .05, 0), .030, BRASS, 6)
    for d in (1, -1): p.tube((c - d * .13, y, 0), (c - d * .085, y, 0), .032, BRASS, 6)
    p.tube((c - .088, y, 0), (c + .088, y, 0), .040, BRASS, 16); p.lathe((c, y, 0), (0, 1, 0), [(-.062, 0, BRASS), (-.062, .050, BRASS), (-.045, .072, BRASS), (.030, .072, BRASS), (.040, .078, WATER), (.075, .078, WATER), (.085, .068, WATER), (.085, .060, PALE), (.082, .058, PALE), (.082, 0, PALE)], 24)
    p.box((c, y + .0835, .022), (.026, .0012, .009), DARK); p.box((c + .004, y + .0835, -.018), (.003, .0012, .022), (190, 40, 36)); p.box((c, y + .055, .079), (.030, .012, .003), WHITE)
    p.box((.0, .24, .035), (.007, .009, .030), STEEL); p.tube((0, .215, 0), (0, .265, 0), .031, BRASS, 8)
def gas_meter(p):
    c = WIDE / 2; G, G2 = (198, 203, 200), (170, 176, 174); y = .69; legs(p, GAS, y - .07)
    for x, d in ((0, 1), (WIDE, -1)): p.path([(x, y - .07, 0), (x, y - .035, 0), (x + d * .012, y - .010, 0), (x + d * .035, y, 0), (x + d * .075, y, 0), (x + d * .098, y - .010, 0), (x + d * .110, y - .035, 0), (x + d * .110, y - .10, 0)], RISE + .003, GAS, 12); p.tube((x + d * .110, y - .095, 0), (x + d * .110, y - .06, 0), .028, IRON2, 6)
    p.cbox((c, .455, 0), (.122, .120, .078), G, .025, 2); p.cbox((c, .585, 0), (.110, .022, .066), G2, .015, 0); p.box((c, .50, .0800), (.078, .040, .003), DARK)
    for k in range(4): p.lathe((c - .048 + k * .032, .502, .0835), (0, 0, 1), [(0, .0125, PALE), (.0015, .0125, PALE), (.0015, 0, PALE)], 10)
    p.box((c, .395, .0785), (.055, .016, .0012), GAS); p.tube((0, .215, 0), (0, .265, 0), .029, IRON2, 8); p.box((0, .24, .032), (.007, .009, .028), BRASS)
    p.lathe((0, .37, 0), (0, 0, 1), [(-.026, 0, G2), (-.026, .034, G2), (-.010, .060, G2), (.010, .060, G2), (.026, .034, G2), (.026, .020, G2), (.062, .020, G2), (.062, 0, G2)], 18)

# ---- the catch basin: a concrete box that goes into the ground up to its grate
BX, BZ, BH, BW = .45, .35, .80, .08
def basin(p):
    low = shade(CONC, .62)
    for s in (1, -1): p.box((s * (BX - BW / 2), BH / 2 - .04, 0), (BW / 2, BH / 2 - .04, BZ), CONC); p.box((0, BH / 2 - .04, s * (BZ - BW / 2)), (BX - BW, BH / 2 - .04, BW / 2), CONC2)
    p.box((0, .04, 0), (BX - BW, .04, BZ - BW), low)
    p.tube((0, .20, BZ - .001), (0, .20, BZ + .05), .125, SEWER, 20); p.tube((0, .20, BZ + .05), (0, .20, BZ + .053), .108, HOLE, 20); p.tube((0, .20, -BZ + BW), (0, .20, -BZ + BW + .002), .02, low, 6)
    y = BH - .08
    for s in (1, -1):                                                           # the iron frame, and the bars of the grate in it
        p.box((s * (BX - .035), y + .04, 0), (.035, .04, BZ), IRON); p.box((0, y + .04, s * (BZ - .035)), (BX - .07, .04, .035), IRON)
        p.path([(s * (BX + .001), .55, -.05), (s * (BX + .05), .53, -.05), (s * (BX + .05), .53, .05), (s * (BX + .001), .55, .05)], .012, STEEL, 6)
    for i in range(11): p.box((-.35 + i * .07, y + .052, 0), (.013, .024, BZ - .071), IRON2)
    for z in (-.14, .14): p.box((0, y + .046, z), (BX - .071, .012, .012), IRON)

# ---- the regulator station: gas comes in behind, goes through a filter and a regulator, and out ahead
SX, SZ = .60, .90
def station(p):
    P, G2 = (222, 224, 220), (150, 158, 160); r = .055; y = .62
    p.box((0, .06, 0), (SX, .06, SZ), CONC)
    for s in (1, -1): p.box((s * .40, .15, 0), (.035, .03, SZ - .10), DARK)
    for z in (-.52, .52): p.box((0, .195, z), (.42, .015, .05), DARK); p.box((0, .36, z * .62), (.02, .16, .02), DARK); p.box((0, .528, z * .62), (.07, .008, .03), DARK)
    for s in (1, -1): p.path([(0, .115, s * .72), (0, y - .16, s * .72), (0, y - .06, s * .70), (0, y - .012, s * .65), (0, y, s * .56), (0, y, s * .40)], r, GAS, 14); p.tube((0, .12, s * .72), (0, .14, s * .72), .10, IRON, 16)
    p.tube((0, y, -.41), (0, y, .41), r - .004, GAS, 16)
    for z in (-.40, -.10, .12, .40): p.tube((0, y, z - .018), (0, y, z + .018), .095, IRON, 18); [bolt(p, (.078 * math.cos(t), y + .078 * math.sin(t), z + .018), (0, 0, 1), .009, .008) for t in np.arange(6) * math.pi / 3]
    p.lathe((0, y, -.25), (0, 1, 0), [(-.20, 0, P), (-.20, .06, P), (-.17, .085, P), (.13, .085, P), (.13, .105, IRON2), (.16, .105, IRON2), (.16, 0, IRON2)], 20)      # the filter
    p.lathe((0, y, .26), (0, 1, 0), [(0, .07, G2), (.10, .055, G2), (.13, .055, G2), (.14, .20, G2), (.19, .22, G2), (.21, .22, G2), (.27, .17, G2), (.29, .06, G2), (.40, .05, G2), (.42, .03, G2), (.42, 0, G2)], 24); p.lathe((0, y, .26), (0, 1, 0), [(-.09, 0, G2), (-.09, .06, G2), (0, .075, G2)], 20)      # the regulator with its flat round case
    for z in (-.10, .12): p.tube((0, y + .05, z), (0, y + .14, z), .010, BRASS, 8); p.lathe((0, y + .175, z), (1, 0, 0), [(-.018, 0, DARK), (-.018, .045, DARK), (.014, .045, DARK), (.014, .038, WHITE), (.012, 0, WHITE)], 16)      # what it is before and behind
    for s in (1, -1):                                                           # its two lifting eyes, on posts beside the pipe
        p.box((s * .40, .56, 0), (.022, .38, .022), DARK); eye(p, (s * .40, .985, 0), .055, 'z')
    p.box((.424, .60, 0), (.003, .07, .13), GAS); p.box((.4275, .60, 0), (.001, .012, .09), DARK)

def make(out, mod):
    A = []; keep(mod, 'util_tower_hanger_hung', hanger)
    for k, name, col, r in NAMES:
        T = Thing('util_%s_valve' % k, '%s Shutoff Valve' % name, 'Goes on a %s pipe in the trench. Its lid comes level with the ground, and is turned there.' % k, np.array(((1, 0, 0), (0, 0, 1), (0, -1, 0)), float), (0, .172, -TALL / 2)); T.point('pipe', (0, 0, 0), 'the middle line of the pipe'); T.info.update(tall=TALL)
        A.append(save(out, T, lambda p: valve(p, col, r), 16 if k == 'water' else 13, (0, .2, 0), [((.10, .10, .17), (0, .02, 0)), ((.07, .24, .07), (0, .32, 0)), ((.105, .025, .105), (0, TALL - .01, 0))]))
        keep(mod, 'util_%s_valve_piece' % k, valve, col, r); keep(mod, 'util_%s_valve_body' % k, valve_body, col, r); keep(mod, 'util_%s_valve_cap' % k, valve_cap, col)
    for k, name, draw, kg, h in (('water', 'Water', water_meter, 11, .55), ('gas', 'Gas', gas_meter, 15, .71)):
        T = Thing('util_%s_meter' % k, '%s Meter' % name, 'Goes where the pipe comes to a building, and shows whether it runs.', at=(-WIDE / 2, 0, 0)); T.point('pipe', (0, 0, 0), 'the pipe comes up here'); T.info.update(wide=WIDE, tall=h)
        A.append(save(out, T, draw, kg, (WIDE / 2, h / 2, 0), [((.025, h / 2 - .05, .025), (x, h / 2 - .05, 0)) for x in (0, WIDE)] + [((WIDE / 2, .09, .08), (WIDE / 2, h - .13, 0))])); keep(mod, 'util_%s_meter_piece' % k, draw)
    T = Thing('util_catch_basin', 'Catch Basin', 'Goes into a hole 80 cm deep, its grate level with the ground. Sewer pipe is joined to it.')
    for s, n in ((1, 'left'), (-1, 'right')): T.eye('%s lifting eye' % n, n, (s * (BX + .05), .53, 0), (0, 0, 1))
    T.info.update(size_in_ground=BH); A.append(save(out, T, basin, 680, (0, .35, 0), [((BW / 2, BH / 2, BZ), (s * (BX - BW / 2), BH / 2, 0)) for s in (1, -1)] + [((BX - BW, BH / 2, BW / 2), (0, BH / 2, s * (BZ - BW / 2))) for s in (1, -1)] + [((BX - BW, .04, BZ - BW), (0, .04, 0)), ((BX - BW, .035, BZ - BW), (0, BH - .035, 0))]))
    T = Thing('util_gas_regulator', 'Gas Regulator Station', 'Between the gas main and the pipe of the street. Gas pipe is joined to it behind and ahead.')
    for s, n in ((1, 'left'), (-1, 'right')): T.eye('%s lifting eye' % n, n, (s * .40, .985, 0), (0, 0, 1))
    A.append(save(out, T, station, 900, (0, .3, 0), [((SX, .06, SZ), (0, .06, 0)), ((.44, .05, SZ - .10), (0, .16, 0)), ((.10, .22, .74), (0, .43, 0)), ((.22, .16, .22), (0, .84, .26)), ((.10, .19, .10), (0, .59, -.25))] + [((.03, .43, .03), (s * .40, .56, 0)) for s in (1, -1)])); return A
