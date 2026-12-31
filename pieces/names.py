"""Looks whether everything the code and the data files name is there: models, items, prices. usage: names.py <mod folder> <items folder>"""
import os, re, sys, tomllib
M, I = sys.argv[1:]; bad = []
S = f'{I}/official/utilities'; sold = {i['id'] for i in tomllib.load(open(f'{S}/mod.toml', 'rb'))['item']}
src = ''.join(open(os.path.join(d, f)).read() for d, _, fs in os.walk('src') for f in fs)
kinds = ('water', 'sewer', 'gas')
want = set(re.findall(r'"(util_\w+\.mesh)"', src)) | {f'util_{k}{x}' for k in kinds for x in re.findall(r's \+ "(_\w+\.mesh)"', src)}
bad += ['no model ' + w for w in want if not os.path.exists(f'{M}/utilities_models/{w}')]
bad += ['model of no use ' + f for f in os.listdir(f'{M}/utilities_models') if f.endswith('.mesh') and f not in want]
items = {x for x in re.findall(r'"(util_\w+)"', src)} - {'util_', 'util_data', 'util_water', 'util_gas'}
bad += ['no item ' + w for w in items if w not in sold]
for i in sold:
    t = tomllib.load(open(f'{S}/{i}.toml', 'rb'))
    bad += [f'{i} has no model'] * (not os.path.exists(f"{S}/{t['model']['file']}"))
p = tomllib.load(open(f'{M}/dirttown_utilities.prices.toml', 'rb')); priced = {**p['machines'], **p['goods']}
w = tomllib.load(open(f'{M}/dirttown_utilities.web.toml', 'rb'))['place']; l = tomllib.load(open(f'{M}/dirttown_utilities.planner.toml', 'rb'))['items']
for what, has in (('price', priced), ('name', p['names']), ('about', p['about']), ('shop', w)): bad += [f'{i} has no {what}' for i in sold - set(has)] + [f'{what} for {i}, which is not sold' for i in set(has) - sold]
bad += [f'planner says {v} for {i}' for i, v in l.items() if not i.startswith('later_') and (i not in sold or v[1] != priced.get(i) or v[0] != p['names'].get(i))]
planned = set(re.findall(r'"((?:later|util)_\w+)"', open('src/net/plans.cpp').read())) - {'util_data', 'util_water', 'util_gas'}
bad += [f'planner has no name for {i}' for i in planned if i not in l] + [f'planner names {i}, which nothing takes' for i in l if i.startswith('later_') and i not in planned]
bad += ['a place for %s, which is not sold' % q['item'] for q in tomllib.load(open(f'{M}/dirttown_utilities.places.toml', 'rb'))['place'] if q['item'].startswith('util_') and q['item'] not in sold]
if bad: sys.exit('\n'.join(sorted(bad)))
