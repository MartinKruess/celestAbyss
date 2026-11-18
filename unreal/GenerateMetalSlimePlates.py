"""Head scutes grown from the existing slime surface; centimetres, +X front."""
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEST = ROOT / 'unreal/ArtSource/Creatures/Slime/Metal'

def height(x, y):
    rho = math.sqrt((x/52.)**2 + (y/46.)**2)
    # Match the upper hemisphere of GenerateSlimeSource, conservatively inset.
    lo, hi = 0., math.pi*.58
    for _ in range(40):
        theta=(lo+hi)*.5
        h=(1+math.cos(theta))*.5
        radius=math.sin(theta)*(1+.25*(1-h))
        if radius < rho: lo=theta
        else: hi=theta
    return 76*((1+math.cos((lo+hi)*.5))*.5)**1.65

def generate():
    verts, faces = [], []
    for cx,cy,rx,ry in [(21,0,24,19),(-8,-25,25,14),(-8,25,25,14),(-30,0,18,18)]:
        z0=height(cx,cy)+4.5
        gx=(height(cx+.1,cy)-height(cx-.1,cy))/.2
        gy=(height(cx,cy+.1)-height(cx,cy-.1))/.2
        start=len(verts)
        verts.append((cx,cy,z0))
        n=32
        for r in [.64,.84,1.]:
            for k in range(n):
                a=math.tau*k/n
                # Angular crown shape with rounded bevel; no rivets or separate armour.
                shape=1+.065*math.cos(4*a)
                x,y=cx+rx*r*shape*math.cos(a),cy+ry*r*shape*math.sin(a)
                plane=z0+gx*(x-cx)+gy*(y-cy)
                z=plane if r<.8 else plane*.6+(height(x,y)+1.5)*.4 if r<1 else height(x,y)-1.2
                verts.append((x,y,z))
        for k in range(n):faces.append((start,start+1+k,start+1+(k+1)%n))
        for ring in range(2):
            for k in range(n):
                a=start+1+ring*n+k;b=start+1+ring*n+(k+1)%n
                c,d=a+n,b+n
                faces.extend([(a,c,b),(b,c,d)])
        bottom=len(verts);verts.append((cx,cy,height(cx,cy)-8))
        for k in range(n):faces.append((start+1+2*n+k,bottom,start+1+2*n+(k+1)%n))
    normals=[[0.,0.,0.] for _ in verts]
    for face in faces:
        a,b,c=[verts[i] for i in face]
        ab=[b[i]-a[i] for i in range(3)];ac=[c[i]-a[i] for i in range(3)]
        normal=(ab[1]*ac[2]-ab[2]*ac[1],ab[2]*ac[0]-ab[0]*ac[2],ab[0]*ac[1]-ab[1]*ac[0])
        for index in face:
            for j in range(3):normals[index][j]+=normal[j]
    lines=['# Metal slime head scutes, submerged rims; cm Z up +X front','o SM_Metal_HeadScutes','s 1']
    lines+=['v %.7f %.7f %.7f'%v for v in verts]
    for n in normals:
        length=math.sqrt(sum(v*v for v in n))
        assert length>1e-8
        lines.append('vn %.7f %.7f %.7f'%tuple(v/length for v in n))
    lines+=['f '+' '.join(f'{i+1}//{i+1}' for i in face) for face in faces]
    DEST.mkdir(parents=True,exist_ok=True)
    (DEST/'SM_Metal_HeadScutes.obj').write_text('\n'.join(lines)+'\n',encoding='utf-8')
    return {'plates':4,'vertices':len(verts),'triangles':len(faces)}

if __name__=='__main__':print(generate())
