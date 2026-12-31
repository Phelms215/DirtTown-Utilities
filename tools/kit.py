"""Colours, voices and writers for the item files. From power/tools; the numbers of the wheels and the drive are the service van's."""
import math, os
import numpy as np

WHITE, GREY, DARK, BLACK = (232, 234, 232), (150, 156, 158), (52, 57, 62), (26, 28, 31)
ORANGE, YELLOW, RED, STEEL = (236, 112, 26), (246, 196, 40), (186, 32, 26), (178, 184, 188)
GLASSFIB, LAMP, SEAT = (238, 226, 176), (255, 245, 214), (62, 68, 78)
OFFWHITE, WOOD, TREAD, BLUE = (214, 217, 216), (166, 124, 78), (38, 40, 43), (28, 84, 150)

CHROME = (206, 212, 216)

# ---- the item files
def box(h, at, extra=''): return '{ box = [%s], at = [%s]%s }' % (', '.join('%.4g' % v for v in h), ', '.join('%.4g' % v for v in at), extra)
def vec(v): return '[' + ', '.join('%.5g' % x for x in v) + ']'
CALM = ('turret', 'lower', 'mid', 'ext_a', 'ext_b', 'ext_c', 'upper', 'tip', 'head', 'basket')
def body(name, mass, shapes, origin=None, extra=''):
    o = '[[body]]\nname = "%s"\npart = "%s"\n' % (name, 'body' if name == 'chassis' else name)
    if origin is not None: o += 'origin = %s\n' % vec(origin)
    if origin is not None and 'bears' not in extra:   # the game fixes a bearing body's sleep, damping, friction and solver steps itself
        o += 'drawn = "joint"\ninertia = "shapes"\nsleeps = false\nsolver = { velocity_steps = 40, position_steps = 8 }\n'
        if name in CALM: o += 'damping = { linear = 0.0, angular = 0.85 }\n'      # calms the boom's sway
    return o + 'mass = %g\n%sshape = [\n  %s,\n]\n\n' % (mass, extra, ',\n  '.join(shapes))
def joint(name, kind, parent, child, at, axis, lo=None, hi=None):
    """A hinge with no stops turns for ever."""
    d = '_deg' if kind == 'hinge' else ''
    if lo is None: return '[[joint]]\nname = "%s"\nkind = "hinge"\nparent = "%s"\nchild = "%s"\nat = %s\naxis = %s\nturns = true\n\n' % (name, parent, child, vec(at), vec(axis))
    return '[[joint]]\nname = "%s"\nkind = "%s"\nparent = "%s"\nchild = "%s"\nat = %s\naxis = %s\nmin%s = %g\nmax%s = %g\n\n' % (name, kind, parent, child, vec(at), vec(axis), d, lo, d, hi)
def ram(name, rate, relief, inertia=None, deg=True, pump='hand'):
    return '[[ram]]\nname = "%s_ram"\njoint = "%s"\npump = "%s"\n%s = %g\nrelief = %g\n%s\n' % (name, name, pump, 'rate_deg' if deg else 'rate', rate, relief, 'inertia = %g\n' % inertia if inertia else '')
def control(name, label, kind, key, ends=None, extra=''):
    return '[[control]]\nname = "%s"\nlabel = "%s"\nkind = "%s"\n%skey = "%s"\n%s\n' % (name, label, kind, 'ends = ["%s", "%s"]\n' % ends if ends else '', key, extra)

def stout(name, mass, at, shapes, mid, inertia, damp):
    """A small body that a heavy load hangs on: its inertia is given, so that the joints hold."""
    return '[[body]]\nname = "%s"\npart = "%s"\norigin = %s\ndrawn = "joint"\nmass = %g\ncenter_of_mass = %s\ninertia = %s\ndamping = { linear = %g, angular = %g }\nsleeps = false\n%sshape = [\n  %s,\n]\n\n' % (name, name, vec(at), mass, vec(mid), vec(inertia), *damp, FIRM, ',\n  '.join(shapes))
FIRM = 'solver = { velocity_steps = 40, position_steps = 8 }\n'

REVS = (700, 1200, 1800, 2500)
VOICES = '''[warning_light]
part = "body"
at = @BEACON@

[[engine_voice]]
engine = "engine"
name = "diesel"
gain = 0.014
load_lift = 0.2
cylinders = 6
strokes = 4
ignition = "compression"
firing_order = [1, 5, 3, 6, 2, 4]
runners_m = [0.7, 0.6, 0.5, 0.5, 0.6, 0.7]
pipe_m = 1.9
muffler_m = 0.95
muffler_area = 7.0
stack_m = 1.6
packing_hz = 720
outlet_hz = 1000
knock = 0.2
block_modes_hz = [300, 520, 860, 1300, 1900]
valves = 0.2
turbo = 0.065
spool_s = 0.8
fan = 0.2
wander = 0.010
samples = [%s]
sample_gain = 0.55
sample_load_db = 3.0
start = { file = "util_start.wav", gain = 0.5, fade_s = 0.4 }

[[jolt_voice]]
bodies = ["chassis"]
jolt_klonks = ["util_thud_1.wav", "util_thud_2.wav"]
jolt_gain = 0.35
jolt_from = 0.4
jolt_hard = 1.2
crash_from = 1.6
crash_hard = 3.5
crash_gain = 0.25
land_from = 0.6
land_hard = 2.0
land_rattle_s = 0.05

[[drive_voice]]
driveline_whine = 0.006
driveline_hiss = 0.038
driveline_hz = 725
driveline_speed = 8.0

''' % ', '.join('{ file = "util_diesel_%d.wav", rpm = %d }' % (r, r) for r in REVS)

RUN = '''[wheels]
radius = 0.41
width = 0.29
mass = 60
suspension_min = 0.0
suspension_max = 0.17
suspension_freq = 2.0
suspension_damping = 0.9
tyre_freq = 3.0
tyre_damping = 0.6
rim_radius = 0.25
friction = 1.0
wear = 4
tyre_pressure = 450
shear_gain = 2
color = [0.1, 0.1, 0.11]
rolling_resistance = 0.02
compact_depth = 0.3

@AXLES@[[engine]]
name = "engine"
seat = "operator"
start_s = 0.9
idle_rpm = 700
rated_rpm = 2600

[[road_drive]]
name = "drive"
engine = "engine"
axles = ["front", "rear"]
throttle = "throttle.value"
park = "handbrake.value"
steer = "steer.value"
engine_torque = 1400
gear_ratios = [7.5, 5.0, 3.4, 2.4, 1.7, 1.25, 0.95]
reverse_ratios = [-7.0]
differential_ratio = 3.3
four_wheel_drive = true
limited_slip = 1.3
steer_max_deg = 35
steer_rate = 0.9
brake_torque = 9000
max_speed = 32
torque_curve = [0.85, 1.0, 0.8]
torque_peak_at = 0.5
shift_up_frac = 0.9
shift_down_idle = 1.5
engine_inertia = 0.8

'''
def running(rows, axles):
    """Wheels, axles, engine and drive."""
    return RUN.replace('@AXLES@', rows).replace('axles = ["front", "rear"]', 'axles = [%s]' % ', '.join('"%s"' % a for a in axles))
def _driving():
    M = ''
    M += control('throttle', 'Drive', 'axis', 'W / S', ('reverse', 'forward'), 'pad = "RT / LT"\nstick = ["-left y", "pedals x / pedals y"]\n')
    M += control('steer', 'Steer', 'axis', 'A / D', ('right', 'left'), 'pad = "-LS x"\nstick = ["-left x", "-wheel x"]\n')
    M += control('handbrake', 'Brake / handbrake', 'hold', 'Space', extra='pad = "d-pad left"\n')
    return M
DRIVING = _driving()
HEAD = '''# Written by tools/models.py: change it there. +x left, +y up, +z forward, ground at y = 0.
name = "%s"

[model]
file = "@.mesh"
rig = "@_rig.toml"
frames = [{ body = "chassis" }, { body = "turret" }, { body = "lower" }]
color = [0.91, 0.92, 0.91]
trim = [0.2, 0.22, 0.24]

'''
SEAT_ROW = '''[[seat]]
name = "operator"
body = "%s"
part = "cab_seat"
eye = %s
spring = { hz = 2.0, damping = 0.72, travel = 0.003 }
fov_deg = 82
chase_focus = { body = "chassis", at = [0.0, 2.2, -0.4] }
chase_set = "drive"
chase_speed_full = 20
chase_distance_scale = 1.5

'''
AXLE = '''[[axle]]
name = "%s"
body = "chassis"
z = %g
y = 0.518
track = %g

'''
def hitch(z):
    """The coupling at the truck's back, z just behind its bumper."""
    return control('hitch', 'Hitch / unhitch trailer', 'press', 'H') + '[[hitch]]\nname = "pin"\nbody = "chassis"\nat = [0.0, 0.58, %g]\nask_reach = 4.0\nkeep_reach = 8.0\ncouple = "hitch.value"\nbrake = "drive.brake"\nunseated = "brake"\ntakes = ["trailer"]\n\n' % z
DRIVER = '''[[driver]]
seat = "operator"
clip = "Idle_11"
on = "cab_seat"
hands = [{ part = "cab_wheel", mark = "grip_l" }, { part = "cab_wheel", mark = "grip_r" }]
feet = [{}, {}]
[driver.rim]
wheel_ratio = 7.8
wheel_rate_deg = 430

'''
