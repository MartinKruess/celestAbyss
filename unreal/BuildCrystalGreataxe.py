"""Build the first textured crystal greataxe draft in centimeters."""
from pathlib import Path
from math import cos, sin, tau
import json

out = Path(__file__).resolve().parent / "ArtSource/Weapons/CrystalGreataxe"
out.mkdir(parents=True, exist_ok=True)
name = "SM_CrystalGreataxe"
scale = 165 / 1364
vertices, uv, faces = [], [], []

def triangle(points, coordinates, material):
    start = len(vertices) + 1
    vertices.extend(points)
    uv.extend(coordinates)
    faces.append((material, start))

def world(pixel, depth):
    x, y = pixel
    return ((x - 560.5) * scale, depth, (846 - y) * scale)

def texture(pixel):
    return (pixel[0] / 1122, 1 - pixel[1] / 1402)

def cross(a, b, c):
    return (b[0]-a[0])*(c[1]-a[1]) - (b[1]-a[1])*(c[0]-a[0])

def triangulate(points):
    indices = list(range(len(points)))
    if sum(a[0]*b[1]-b[0]*a[1] for a,b in zip(points,points[1:]+points[:1])) < 0:
        indices.reverse()
    while len(indices) > 3:
        for offset, middle in enumerate(indices):
            start, end = indices[offset-1], indices[(offset+1)%len(indices)]
            a,b,c = (points[i] for i in (start,middle,end))
            if cross(a,b,c) <= 0:
                continue
            if any(min(cross(a,b,points[i]),cross(b,c,points[i]),cross(c,a,points[i])) >= 0
                   for i in indices if i not in (start,middle,end)):
                continue
            yield start,middle,end
            del indices[offset]
            break
        else:
            raise ValueError("Non-simple contour")
    yield tuple(indices)

def relief(points, thickness, material="Head", bevel=.05):
    indices = list(triangulate(points))
    cx = sum(x for x,y in points)/len(points)
    cy = sum(y for x,y in points)/len(points)
    inner = [(x+(cx-x)*bevel,y+(cy-y)*bevel) for x,y in points]
    ccw = cross(*(points[i] for i in (0,1,2))) > 0
    area = sum(a[0]*b[1]-b[0]*a[1] for a,b in zip(points,points[1:]+points[:1]))
    for side in (-1,1):
        for ids in indices:
            ids = ids[::-1] if side < 0 else ids
            triangle([world(inner[i],side*thickness) for i in ids],
                     [texture(inner[i]) for i in ids],material)
        for i in range(len(points)):
            j=(i+1)%len(points)
            corners=[(points[i],side*.15),(points[j],side*.15),
                     (inner[j],side*thickness),(inner[i],side*thickness)]
            if (side < 0) == (area > 0):
                corners.reverse()
            for ids in ((0,1,2),(0,2,3)):
                triangle([world(*corners[k]) for k in ids],[texture(corners[k][0]) for k in ids],material)
            if side == 1:
                corners=[(points[i],-.15),(points[j],-.15),(points[j],.15),(points[i],.15)]
                if area < 0:
                    corners.reverse()
                for ids in ((0,1,2),(0,2,3)):
                    triangle([world(*corners[k]) for k in ids],[texture(corners[k][0]) for k in ids],"Edge")

right_blade = [(737,15),(785,38),(824,68),(857,103),(883,145),(901,194),(911,239),(915,274),
 (910,313),(897,358),(879,398),(852,440),(817,478),(779,513),(739,537),(756,506),(766,468),
 (767,430),(757,397),(742,373),(731,362),(739,346),(741,324),(734,303),(720,284),(698,271),
 (672,263),(647,264),(631,275),(617,261),(624,220),(655,187),(681,189),(709,183),(732,169),
 (750,146),(758,122),(759,103),(745,96),(753,82),(755,61),(750,38)]
relief(right_blade,2.1)
relief([(1121-x,y) for x,y in right_blade],2.1)
head = [(560,19),(569,56),(578,78),(593,94),(583,105),(581,122),(591,140),(617,136),(610,156),
 (628,174),(649,161),(661,187),(682,200),(709,209),(706,229),(678,243),(655,278),(641,259),
 (622,263),(603,279),(590,312),(589,339),(611,362),(593,376),(583,394),(538,394),(528,377),
 (507,364),(528,338),(530,311),(517,282),(499,264),(481,260),(468,277),(451,249),(425,236),
 (414,219),(441,205),(462,185),(468,161),(492,174),(507,156),(500,137),(527,140),(539,122),
 (538,104),(526,94),(541,80),(550,55)]
relief(head,3.2,bevel=.025)
pommel = [(531,1175),(589,1175),(591,1202),(606,1224),(625,1237),(600,1254),(586,1279),
 (578,1315),(560,1376),(543,1315),(535,1279),(522,1254),(495,1237),(515,1224),(529,1202)]
relief(pommel,2.25,bevel=.04)

def sleeve(y_start,y_end,radius,material,atlas):
    left,top,right,bottom=atlas
    z_low,z_high=world((560,y_end),0)[2],world((560,y_start),0)[2]
    segments=24
    for i in range(segments):
        j=i+1
        a,b=tau*i/segments,tau*j/segments
        points=[(radius*cos(a),radius*sin(a),z_low),(radius*cos(b),radius*sin(b),z_low),
                (radius*cos(b),radius*sin(b),z_high),(radius*cos(a),radius*sin(a),z_high)]
        u1=(left+(right-left)*i/segments)/1254
        u2=(left+(right-left)*j/segments)/1254
        low,high=1-bottom/1254,1-top/1254
        coords=[(u1,low),(u2,low),(u2,high),(u1,high)]
        for ids in ((0,1,2),(0,2,3)):
            triangle([points[k] for k in ids],[coords[k] for k in ids],material)

sleeve(382,1190,1.92,"Metalwork",(128,986,392,1038))
sleeve(635,1078,2.15,"Grip",(24,751,1228,866))
for a,b in [(389,401),(449,471),(474,490),(615,639),(846,870),(1071,1100),(1171,1191)]:
    sleeve(a,b,2.62,"Metalwork",(849,916,1008,950))

for x,y,dx,dy,base in [(560,212,30,43,3.26),(560,1236,19,24,2.30)]:
    diamond=[(x,y-dy),(x+dx,y),(x,y+dy),(x-dx,y)]
    for side in (-1,1):
        for i in range(4):
            a,b=diamond[i],diamond[(i+1)%4]
            if side<0:
                a,b=b,a
            triangle([world(a,side*base),world(b,side*base),world((x,y),side*(base+1.85))],
                     [texture(a),texture(b),texture((x,y))],"Crystal")

materials={"Head":("HeadReference.png",(.65,.65,.65)),"Edge":(None,(.36,.38,.42)),
           "Metalwork":("TrimAtlas.png",(.55,.45,.28)),"Grip":("TrimAtlas.png",(.045,.085,.16)),
           "Crystal":("HeadReference.png",(.04,.22,.65))}
lines=["# centimeter scale; shaft along +Z; grip-centered pivot","mtllib CrystalGreataxe.mtl","o "+name]
lines+=["v %.6f %.6f %.6f"%point for point in vertices]
lines+=["vt %.8f %.8f"%point for point in uv]
current=None
for material,start in faces:
    if material!=current:
        lines.append("usemtl "+material)
        current=material
    lines.append("f "+" ".join(f"{i}/{i}" for i in range(start,start+3)))
(out/(name+".obj")).write_text("\n".join(lines)+"\n")
(out/"CrystalGreataxe.mtl").write_text("".join(f"newmtl {key}\nKd {rgb[0]} {rgb[1]} {rgb[2]}\n"+(f"map_Kd {tex}\n" if tex else "") for key,(tex,rgb) in materials.items()))
(out/"design.json").write_text(json.dumps(dict(heightCm=165,headWidthCm=round(709*scale,1),wrappedGripCm=round(443*scale,1),gripDiameterCm=4.3,triangles=len(faces)),indent=2)+"\n")
