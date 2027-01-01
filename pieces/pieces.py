"""Makes the models the mod's code draws out of those tools/models.py has written: turned and moved so that they fit the hand and the pole, and
the few small things that are missing there. usage: pieces.py <the folder tools/models.py wrote>
In the hand and on the pole a model has x to the left, y up along the pole, z away from it, and its origin on the pole's surface."""
import math, os, struct, sys
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, '..', 'tools'))
from meshkit import Part, write_mesh
import tomllib

def read(path):
    """Its triangles: ((x, y, z) three times, the normals, the color). Only models of one part."""
    b = open(path, 'rb').read(); _, parts, subs, nv, ni = struct.unpack('<5I', b[4:24]); assert parts == 1, path
    o = 24 + 64 * parts + 20 * subs; v = [struct.unpack('<6f4B', b[o + 28 * i:o + 28 * i + 28]) for i in range(nv)]; ix = struct.unpack('<%dI' % ni, b[o + 28 * nv:o + 28 * nv + 4 * ni])
    return [tuple(v[i] for i in ix[k:k + 3]) for k in range(0, ni, 3)]
def moved(tris, turn=lambda x, y, z: (x, y, z), by=(0, 0, 0), size=1):
    out = []
    for t in tris:
        q = []
        for v in t: p, n = turn(*v[:3]), turn(*v[3:6]); q.append((*(p[k] * size + by[k] for k in range(3)), *n, *v[6:]))
        out.append(tuple(q))
    return out
def write(path, tris):
    verts = b''.join(struct.pack('<6f4B', *v) for t in tris for v in t); n = 3 * len(tris)
    with open(path, 'wb') as f:
        f.write(b'DIGM' + struct.pack('<5I', 2, 1, 1, n, n) + b'body'.ljust(32, b'\0') + struct.pack('<i7f', -1, 0, 0, 0, 0, 0, 0, 1) + struct.pack('<5I', 0, 10, 0, n, 0) + verts + struct.pack('<%dI' % n, *range(n)))
def about_y(deg): c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg)); return lambda x, y, z: (x * c + z * s, y, z * c - x * s)
OUT = lambda x, y, z: (-z, y, x)                                                 # what looks along x looks along z then

GAS_MAIN = '''# Written by pieces/pieces.py: change it there. +x left, +y up, +z forward, the ground at y = 0.
name = "Gas Main Marker"

[model]
file = "util_gas_main.mesh"
color = [0.9, 0.7, 0.15]

[hooks]
bar = [0, 1.05, 0]
ear_x = 0.06
seat_radius = 0.05

[[body]]
name = "thing"
part = "body"
mass = 90
center_of_mass = [0, 0.12, 0]
inertia_box = [0.25, 0.4, 0.25]
friction = 1
damping = { linear = 0.05, angular = 0.35 }
shape = [
  { box = [0.25, 0.1, 0.25], at = [0, 0.1, 0] },
  { box = [0.05, 0.45, 0.05], at = [0, 0.65, 0] },
]
'''
# What the station sells. The other items tools/models.py makes have no work in the mod yet, so they stay out
SOLD = ('service_van service_loop pole_bracket pole_cabinet street_light data_reel traffic_cabinet water_pipe sewer_pipe gas_pipe '
        'fire_hydrant manhole_ring manhole_top manhole_cover gas_main trench_box offmap_source offmap_receiver '
        'handhole water_valve gas_valve water_meter gas_meter catch_basin gas_regulator').split()

OFFMAP = '''# Written by pieces/pieces.py: change it there. +x left, +y up, +z forward, the ground at y = 0.
name = "%s"

[model]
file = "util_%s.mesh"
color = [0.1, 0.11, 0.12]

[hooks]
bar = [0, 2.06, 0]
ear_x = 0.5
seat_radius = 0.05

[[body]]
name = "thing"
part = "body"
mass = 2400
center_of_mass = [0, 0.6, 0]
inertia_box = [0.8, 1, 0.6]
friction = 1
damping = { linear = 0.05, angular = 0.35 }
shape = [
  { box = [0.8, 0.08, 0.6], at = [0, 0.08, 0] },
  { box = [0.76, 0.92, 0.56], at = [0, 1.08, 0] },
]
%s'''
EYE = '''
[[recovery]]
body = "thing"
side = "%s"
at = [%g, 2.06, 0]
through = [0, 0, 1]
drawn = false
name = "%s lifting eye"
'''
def offmap(M, S):
    """The two black boxes: src/offmap.cpp has the places on them. The source's arrow looks up, the receiver's down"""
    BLACK, EDGE, STEEL, GLASS = (24, 26, 29), (58, 62, 67), (178, 184, 188), (120, 60, 44)
    for name, title, band, way in (('offmap_source', 'Off-map Source', (52, 160, 84), 1), ('offmap_receiver', 'Off-map Receiver', (46, 122, 200), -1)):
        p = Part('body'); p.box((0, .08, 0), (.8, .08, .6), EDGE); p.cbox((0, 1.08, 0), (.76, .92, .56), BLACK, .03, 1); p.box((0, .42, 0), (.765, .04, .565), band)
        for x in (-.55, .55)[:1 if way < 0 else 2]: p.cbox((x, 1.2, .575), (.13, .18, .035), EDGE, .012, 2); p.tube((x + .08, 1.2, .60), (x + .08, 1.2, .625), .014, STEEL, 10)      # power, data. The receiver's data box is the one every building gets
        p.box((0, 1.24 - .06 * way, .565), (.05, .14, .01), band)                 # the arrow: a shaft and a head
        tip, wide = 1.24 + .24 * way, 1.24 + .08 * way; a, b, c = (0, tip, .575), (-.15, wide, .575), (.15, wide, .575)
        p.tris += [(a, b, c, band) if way > 0 else (a, c, b, band)]
        for x in (-.5, .5): p.tube((x, 1.99, 0), (x, 2.03, 0), .05, STEEL, 12); p.path([(x, 2.0, -.06), (x, 2.08, -.05), (x, 2.11, 0), (x, 2.08, .05), (x, 2.0, .06)], .014, STEEL)
        for x in (-1.0, 0, 1.0): p.tube((max(-.7, min(.7, x)), .28, -.55), (max(-.7, min(.7, x)), .28, -.62), .07, EDGE, 14)
        if way > 0:
            for x in (-.45, 0, .45): p.tube((x, 1.98, 0), (x, 2.42, 0), .045, EDGE, 12); p.tube((x, 2.42, 0), (x, 2.74, 0), .07, GLASS, 14, r2=.045); p.tube((x, 2.74, 0), (x, 2.79, 0), .03, STEEL, 10)
        else:
            p.tube((-.55, 1.98, 0), (-.55, 3.1, 0), .035, EDGE, 12); p.tube((-.55, 3.1, 0), (-.55, 3.16, .08), .05, EDGE, 12); p.box((0, 1.72, .565), (.36, .07, .012), EDGE)
        write_mesh(f'{S}/util_{name}.mesh', [p])
        with open(f'{S}/util_{name}.toml', 'w') as f: f.write(OFFMAP % (title, name, EYE % ('left', .5, 'left') + EYE % ('right', -.5, 'right')))
    for n, col in (('on', (90, 235, 110)), ('off', (92, 40, 38))):
        p = Part('body'); p.tube((0, 0, -.045), (0, 0, .012), .045, (150, 156, 158), 14); p.tube((0, 0, .012), (0, 0, .03), .036, col, 14); write_mesh(f'{M}/util_lamp_{n}.mesh', [p])

def make(top):
    M, S = f'{top}/utilities/utilities_models', f'{top}/utilities_items/official/utilities'
    f = tomllib.load(open(f'{M}/figures.toml', 'rb')); model = lambda n: read(f'{M}/util_{n}.mesh'); item = lambda n: read(f'{S}/util_{n}.mesh'); put = lambda n, t: write(f'{M}/util_{n}.mesh', t)
    pole, leg = f['pole_bracket']['fits'], 0                                    # to the surface of a pole; a leg is taken by its middle line
    strand = [f['pole_bracket']['strand']['at'][k] - f['pole_bracket']['mount']['at'][k] for k in range(3)]
    assert abs(strand[0] - .42) < .02 and abs(strand[1]) < .03, 'hung.cpp ties cables at .42 m'
    for name, bracket, off in (('pole', 'pole_bracket_hung', pole), ('tower', 'tower_bracket_hung', leg)):
        b = moved(model(bracket), OUT, (0, 0, -off)); put(name + '_bracket_piece', b)
        put(name + '_loop_piece', b + moved(model('service_loop_hung'), OUT, (0, strand[1], strand[0] - off)))
    put('tower_hanger_piece', moved(model('tower_hanger_hung'), OUT))
    box = f['pole_cabinet']; back = (0, 0, -box['fits']); put('pole_box_piece', moved(model('pole_cabinet_hung'), by=back))
    hinge = [box['hinge']['at'][k] - box['mount']['at'][k] for k in range(3)]
    put('pole_box_open_piece', moved(model('pole_cabinet_open'), by=back) + moved(model('pole_cabinet_door'), about_y(box['door_open_deg']), (hinge[0], hinge[1], hinge[2] - box['fits'])))
    for n, new in (('street_light_hung', 'street_light_piece'), ('street_light_glow', 'street_light_glow_piece')): put(new, moved(model(n), by=(0, 0, -f['street_light']['fits'])))
    put('data_reel_piece', moved(model('data_reel_bare'), OUT, size=.44))
    bar = model('data_cable')
    for kind, col in (('water', (28, 84, 150)), ('sewer', (52, 128, 70)), ('gas', (232, 180, 36))):
        put(kind + '_pipe_piece', moved(item(kind + '_pipe'), by=(0, -f[kind + '_pipe']['radius'], 0)))
        for fit in ('coupling', 'elbow', 'tee'): put(f'{kind}_{fit}_piece', moved(item(f'{kind}_{fit}'), by=(0, -f[f'{kind}_{fit}']['pipe_a']['at'][1], 0)))
        put(kind + '_bar', [tuple((v[0] / 2, v[1] / 2, *v[2:6], *col, 255) for v in t) for t in bar])
    put('valve_stem', [tuple((v[0] / 2, v[1] / 2, *v[2:6], 58, 62, 67, 255) for v in t) for t in bar])
    GREY, DARK, STEEL, YELLOW = (150, 156, 158), (52, 57, 62), (178, 184, 188), (246, 196, 40)
    p = Part('body')                                                            # the data box on a building's wall: its back on the wall, z away from it
    p.cbox((0, 0, .05), (.13, .17, .05), GREY, .012, 0); p.box((0, 0, .102), (.112, .150, .003), STEEL); p.tube((.085, -.02, .104), (.085, -.02, .118), .014, DARK, 10); p.tube((0, .17, .05), (0, .23, .05), .022, DARK, 10)
    write_mesh(f'{M}/util_wall_box.mesh', [p])
    p = Part('body'); p.box((0, 0, .008), (.035, .06, .008), STEEL); p.tube((0, .02, .01), (0, .0, .09), .009, STEEL, 8); p.tube((0, 0, .085), (0, .035, .10), .009, STEEL, 8); write_mesh(f'{M}/util_wall_hook.mesh', [p])
    p = Part('body'); p.box((0, .1, 0), (.25, .1, .25), GREY); p.tube((0, .19, 0), (0, 1.02, 0), .05, YELLOW, 16); p.tube((0, 1.02, 0), (0, 1.10, 0), .062, DARK, 16); p.box((0, .74, .052), (.036, .11, .004), DARK)
    write_mesh(f'{S}/util_gas_main.mesh', [p]); open(f'{S}/util_gas_main.toml', 'w').write(GAS_MAIN)
    offmap(M, S)
    # only what is sold goes to the station
    keep = {'util_' + n for n in SOLD}; head = open(f'{S}/mod.toml').read().split('[[item]]')[0]
    for n in keep: assert os.path.exists(f'{S}/{n}.toml'), n
    for x in os.listdir(S):
        base = x.rsplit('.', 1)[0]
        if x != 'mod.toml' and x.endswith(('.toml', '.mesh')) and base not in keep and base != 'util_service_van_rig': os.remove(f'{S}/{x}')
    with open(f'{S}/mod.toml', 'w') as o: o.write(head.rstrip() + '\n' + ''.join('\n[[item]]\nid = "util_%s"\nfile = "util_%s.toml"\n' % (n, n) for n in SOLD))
    for x in ('data_reel_bare', 'handhole_lid', 'handhole_open', 'house_box_lid', 'house_box_open', 'pole_bracket_hung', 'tower_bracket_hung', 'tower_hanger_hung', 'pole_cabinet_door', 'pole_cabinet_hung', 'pole_cabinet_open', 'service_loop_hung',      # drawn into the pieces, or not used
              'splice_closure_open', 'splice_closure_shut', 'street_light_hung', 'street_light_glow', 'traffic_cabinet_door', 'traffic_cabinet_open'): os.path.exists(f'{M}/util_{x}.mesh') and os.remove(f'{M}/util_{x}.mesh')
if __name__ == '__main__':
    if len(sys.argv) != 2: sys.exit(__doc__)
    make(sys.argv[1])
