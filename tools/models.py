"""Makes every model and item of Utilities from scratch. usage: models.py <folder>
<folder>/utilities_items/official/utilities gets the items of the game's own store, <folder>/utilities/utilities_models what the mod's DLL loads
and figures.toml. Metres, +x left, +y up, +z forward."""
import os, sys, tomllib
sys.dont_write_bytecode = True
import fittings, goods, sounds, van
MOD = 'format = 2\nid = "utilities"\nname = "Utilities"\nauthor = "Phelms215"\nversion = 1\n'

def val(a):
    if isinstance(a, bool): return 'true' if a else 'false'
    if isinstance(a, str): return '"%s"' % a
    if hasattr(a, '__len__'): return '[' + ', '.join(val(x) for x in a) + ']'
    return '%.5g' % (round(float(a), 5) + 0)
def figures(made):
    t = '# Written by tools/models.py: change it there. Metres in the frame of the item: +x left, +y up, +z forward.\n# A point moves with the body named beside it; it is given as it stands with every joint at 0.\n'
    t += '# hung_model, open_model, door_model ...: a model in this folder. A hung one has its origin where the item has its point `mount` or `strand`, y up.\n'
    for T in made:
        n = T.item[5:]; t += '\n[%s]\n' % n + ('kg = %g\n' % T.kg if hasattr(T, 'kg') else '') + ''.join('%s = %s\n' % (k, val(v)) for k, v in T.info.items())
        if getattr(T, 'boom', None): t += ''.join('%s = %s\n' % (k, val(v) if not isinstance(v, dict) else '{ ' + ', '.join('%s = %g' % q for q in v.items()) + ' }') for k, v in T.boom.items())
        t += ''.join('%s = { body = "%s", at = %s }   # %s\n' % (k, b, val(a), note) for k, (b, a, note) in T.points.items())
        if getattr(T, 'guard', None): t += '\n[%s.guard]\n' % n + ''.join('%s = %s\n' % (k, val(v)) for k, v in T.guard.items())
    tomllib.loads(t); return t

def build(top):
    mod, store = f'{top}/utilities/utilities_models', f'{top}/utilities_items/official/utilities'
    for d in (mod, store):
        os.makedirs(d, exist_ok=True)
        for f in os.listdir(d): f.startswith('util_') and os.remove(f'{d}/{f}')
    made = [van.make(store)] + goods.make(store, mod) + fittings.make(store, mod); sounds.make(store)
    with open(f'{mod}/figures.toml', 'w') as f: f.write(figures(made))
    with open(f'{store}/mod.toml', 'w') as f: f.write(MOD + ''.join('\n[[item]]\nid = "%s"\nfile = "%s.toml"\n' % (T.item, T.item) for T in made))
    return made

if __name__ == '__main__':
    if len(sys.argv) != 2: sys.exit(__doc__)
    build(sys.argv[1])
