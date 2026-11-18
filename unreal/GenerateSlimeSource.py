"""Closed, smooth Z-up centimetre mesh, retained as OBJ for Blender editing."""
import json
import math
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEST = ROOT / 'unreal/ArtSource/Creatures/Slime'


def generate():
    segments, rings = 64, 40
    vertices = [(0., 0., 76.)]
    for j in range(1, rings):
        theta = math.pi * j / rings
        h = (1 + math.cos(theta)) / 2
        z = 76 * h ** 1.65
        radius = math.sin(theta) * (1 + .25 * (1 - h))
        for k in range(segments):
            phi = 2 * math.pi * k / segments
            organic = 1 + .027 * math.sin(3 * phi + .6) * math.sin(theta) ** 2
            vertices.append((52 * radius * organic * math.cos(phi),
                             46 * radius * organic * math.sin(phi), z))
    bottom = len(vertices)
    vertices.append((0., 0., 0.))
    faces = []
    for k in range(segments):
        faces.append((0, 1 + k, 1 + (k + 1) % segments))
    for j in range(rings - 2):
        for k in range(segments):
            a = 1 + j * segments + k
            b = 1 + j * segments + (k + 1) % segments
            c, d = a + segments, b + segments
            faces.extend(((a, c, b), (b, c, d)))
    start = 1 + (rings - 2) * segments
    for k in range(segments):
        faces.append((start + k, bottom, start + (k + 1) % segments))
    normals = [[0., 0., 0.] for _ in vertices]
    edges = Counter()
    volume = 0.
    for face in faces:
        a, b, c = [vertices[i] for i in face]
        ab, ac = [b[i] - a[i] for i in range(3)], [c[i] - a[i] for i in range(3)]
        n = (ab[1]*ac[2]-ab[2]*ac[1], ab[2]*ac[0]-ab[0]*ac[2], ab[0]*ac[1]-ab[1]*ac[0])
        assert sum(v*v for v in n) > 1e-9
        volume += sum(a[i]*n[i] for i in range(3)) / 6
        for index in face:
            for i in range(3):
                normals[index][i] += n[i]
        for a, b in zip(face, face[1:] + face[:1]):
            edges[tuple(sorted((a, b)))] += 1
    assert set(edges.values()) == {2}, 'Mesh must be watertight'
    assert volume > 0, 'Outward winding required'
    DEST.mkdir(parents=True, exist_ok=True)
    lines = ['# CelestAbyss blue wild slime; centimetres; Z up; origin on ground', 'o SM_Slime_Body', 's 1']
    lines += ['v %.7f %.7f %.7f' % v for v in vertices]
    for n in normals:
        length = math.sqrt(sum(v*v for v in n))
        lines.append('vn %.7f %.7f %.7f' % tuple(v / length for v in n))
    lines += ['f ' + ' '.join(f'{i+1}//{i+1}' for i in face) for face in faces]
    (DEST / 'SM_Slime_Body.obj').write_text('\n'.join(lines) + '\n', encoding='utf-8')
    facts = {'vertices': len(vertices), 'triangles': len(faces), 'watertight': True,
             'volumeCm3': volume, 'heightCm': 76, 'units': 'cm', 'up': 'Z',
             'pivot': 'ground', 'wildHasFace': False, 'nominalOpacity': .8,
             'edgeOpacity': .97, 'status': 'visual prototype; no gameplay binding'}
    (DEST / 'source.json').write_text(json.dumps(facts, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(facts))


if __name__ == '__main__':
    generate()
