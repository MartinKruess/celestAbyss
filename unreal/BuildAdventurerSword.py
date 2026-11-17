"""Author a separate 145 cm two-handed sword; preserve knight sources."""
import ast
import json
import math
from pathlib import Path

BASE = Path(__file__).resolve().parent
ROOT = BASE / 'ArtSource/Weapons/Adventurer20261106'
ROOT.mkdir(parents=True, exist_ok=True)
# Reuse the existing mesh writer without executing its knight generation.
tree = ast.parse((BASE / 'BuildKnightWeaponSources.py').read_text())
writer = next(n for n in tree.body if isinstance(n, ast.ClassDef) and n.name == 'Obj')
exec(compile(ast.Module(body=[writer], type_ignores=[]), str(BASE / 'BuildKnightWeaponSources.py'), 'exec'))
s = Obj()
rings = []
for z, width, thickness in [(16, 8.2, 1.0), (25, 8.0, 1.05), (93, 6.0, .8), (111, 3.7, .55), (122, .02, .02)]:
    rings.append([(-width/2, 0, z), (0, -thickness, z), (width/2, 0, z), (0, thickness, z)])
s.loft(rings, 'Steel')
s.box((0, 0, 16), (8.5, 2.5, 3), 'Trim')
for side in [-1, 1]:
    guard = []
    for x, z, w, h in [(0, 14, 2.8, 2.6), (7, 13, 2.6, 2.6), (12, 11, 2, 2.2), (15, 13, .4, .6)]:
        guard.append([(side*x, -w/2, z-h/2), (side*x, w/2, z-h/2), (side*x, w/2, z+h/2), (side*x, -w/2, z+h/2)])
    s.loft(guard, 'Trim')
s.cylinder((0, 0, -.5), 1.55, 26, 'Leather', 16)
for z in [-12, -9, -6, -3, 0, 3, 6, 9, 12]:
    s.cylinder((0, 0, z), 1.61, .30, 'Black', 16)
for z in [-14, 13]:
    s.cylinder((0, 0, z), 1.8, 1.5, 'Trim', 12)
s.loft([[(-2.5, -1, z), (0, -2, z), (2.5, -1, z), (2.5, 1, z), (0, 2, z), (-2.5, 1, z)] for z in [-20, -15]], 'Trim')
s.loft([[(-2, 0, -20), (0, -1.6, -20), (2, 0, -20), (0, 1.6, -20)], [(0, 0, -23)]*4], 'Steel')
s.save('SM_AdventurerGreatsword')
# The reused writer emits this mtllib filename; only the new folder is written.
(ROOT/'Knight.mtl').write_text('\n'.join('newmtl '+n+'\nKd '+c+'\n' for n,c in [('Steel','0.24 0.28 0.33'),('Trim','0.20 0.16 0.10'),('Leather','0.035 0.022 0.018'),('Black','0.008 0.009 0.012')]))
(ROOT/'design.json').write_text(json.dumps(dict(totalLengthCm=145, bladeMaxWidthCm=8.2, gripLengthCm=26, guardWidthCm=30, knightReference=dict(totalLengthCm=100, bladeMaxWidthCm=5.7, gripLengthCm=13), idle='diagonal on back, grip above right shoulder', status='separate cosmetic draft; no gameplay binding'), indent=2))
print(ROOT)
