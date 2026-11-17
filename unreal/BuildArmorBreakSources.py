"""Original spectral heater-shield geometry; individually pivoted glass fragments."""
import json, math, random
from pathlib import Path

root=Path(__file__).resolve().parent/'ArtSource/VFX/ArmorBreakDraft'
root.mkdir(parents=True,exist_ok=True)
outline=[(-54,82),(54,82),(65,64),(60,-12),(37,-58),(0,-93),(-37,-58),(-60,-12),(-65,64)]
center=(-7,10)
rng=random.Random(1904)
rings=[]
for radius in [.38,.72,1.]:
    rings.append([(center[0]+(p[0]-center[0])*radius+(rng.uniform(-5,5) if radius<1 else 0),
                   center[1]+(p[1]-center[1])*radius+(rng.uniform(-5,5) if radius<1 else 0)) for p in outline])
triangles=[]
for i in range(9):triangles.append([center,rings[0][i],rings[0][(i+1)%9]])
for inner,outer in zip(rings,rings[1:]):
    for i in range(9):
        j=(i+1)%9
        triangles.extend([[inner[i],outer[i],outer[j]],[inner[i],outer[j],inner[j]]])
manifest=[]
for i,points in enumerate(triangles):
    cy=sum(p[0] for p in points)/3;cz=sum(p[1] for p in points)/3
    name=f'SM_ArmorGlass_{i:02d}'
    lines=['# Original CelestAbyss spectral shield fragment, centimeters','o '+name]
    # OBJ import reflects its right-handed Y axis into Unreal's coordinates.
    lines += [f'v 0 {-(y-cy):.6f} {z-cz:.6f}' for y,z in points]
    lines += ['vt 0 0','vt 1 0','vt 0 1','f 1/1 2/2 3/3']
    (root/(name+'.obj')).write_text('\n'.join(lines)+'\n')
    manifest.append(dict(name=name,center=[0,cy,cz],chip=i>=27 and i%4==0,seed=rng.random()))
# A narrow continuous perimeter makes the intact silhouette readable before cracks.
lines=['o SM_ArmorGlass_Rim'];vertex=0
for i,a in enumerate(outline):
    b=outline[(i+1)%9];dy=b[0]-a[0];dz=b[1]-a[1];length=math.hypot(dy,dz)
    ny=-dz/length*.65;nz=dy/length*.65
    for y,z in [(a[0]+ny,a[1]+nz),(b[0]+ny,b[1]+nz),(b[0]-ny,b[1]-nz),(a[0]-ny,a[1]-nz)]:lines.append(f'v 0 {-y:.6f} {z:.6f}')
    lines+=['f %d %d %d'%(vertex+1,vertex+2,vertex+3),'f %d %d %d'%(vertex+1,vertex+3,vertex+4)];vertex+=4
(root/'SM_ArmorGlass_Rim.obj').write_text('\n'.join(lines)+'\n')
(root/'fragments.json').write_text(json.dumps(dict(widthCm=130,heightCm=175,fragments=manifest),indent=2))
print(f'Wrote {len(manifest)} original shield fragments and rim.')
