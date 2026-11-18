"""Generate the native placement table from the approved frozen art layout."""
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1]
layout = json.loads((root / 'unreal/ArtSource/Creatures/Slime/poison-inclusions.json').read_text())
lines = ['// Frozen approved look-development positions; source: poison-inclusions.json.',
         '#pragma once', 'namespace CelestSlimePoison {',
         'struct FInclusion { float X,Y,Z,RX,RY,RZ; };']
for name, count in [('pigments', 8), ('air', 30)]:
    points = layout[name]
    assert len(points) == count and all(len(p) == 6 and min(p[3:]) > 0 for p in points)
    lines.append('inline constexpr FInclusion ' + ('Air' if name == 'air' else 'Pigments') + '[] = {')
    lines += ['    {' + ','.join(f'{v:.8f}f' for v in point) + '},' for point in points]
    lines.append('};')
lines.append('}')
(root / 'unreal/Plugins/CelestFrontendApi/Source/CelestFrontendApi/Private/CelestSlimePoisonLayout.h').write_text(
    '\n'.join(lines) + '\n', encoding='utf-8')
