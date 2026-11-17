"""Generate original low-poly dark knight weapon source meshes in centimeters."""
from pathlib import Path
import math
ROOT=Path(__file__).resolve().parent/'ArtSource/Weapons/Knight20261103'
ROOT.mkdir(parents=True,exist_ok=True)
class Obj:
 def __init__(self):self.v=[];self.f=[]
 def poly(self,pts,mat):
  start=len(self.v)+1;self.v.extend(pts);self.f.append((mat,list(range(start,start+len(pts)))))
 def box(self,c,s,mat):
  x,y,z=c;a,b,d=[n/2 for n in s];v=[(x+i*a,y+j*b,z+k*d) for i,j,k in [(-1,-1,-1),(1,-1,-1),(1,1,-1),(-1,1,-1),(-1,-1,1),(1,-1,1),(1,1,1),(-1,1,1)]]
  for ids in [(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]:self.poly([v[i] for i in ids],mat)
 def loft(self,rings,mat):
  for a,b in zip(rings,rings[1:]):
   for i in range(len(a)):j=(i+1)%len(a);self.poly([a[i],a[j],b[j],b[i]],mat)
  self.poly(list(reversed(rings[0])),mat);self.poly(rings[-1],mat)
 def cylinder(self,c,r,h,mat,n=12):
  self.loft([[(c[0]+r*math.cos(2*math.pi*i/n),c[1]+r*math.sin(2*math.pi*i/n),z) for i in range(n)] for z in [c[2]-h/2,c[2]+h/2]],mat)
 def save(self,name):
  lines=['# CelestAbyss authored dark knight prototype, centimeters','mtllib Knight.mtl','o '+name]
  lines+=['v %.6f %.6f %.6f'%v for v in self.v];old=None
  for mat,face in self.f:
   if mat!=old:lines.append('usemtl '+mat);old=mat
   for i in range(1,len(face)-1):lines.append('f %d %d %d'%(face[0],face[i],face[i+1]))
  (ROOT/(name+'.obj')).write_text('\n'.join(lines)+'\n')
# Sword: handle centered at origin, blade along +Z; distinct double edge and central ridge.
s=Obj();rings=[]
for z,w,t in [(8,5.7,.8),(16,5.5,.85),(65,3.9,.65),(78,2.2,.4),(86,.02,.02)]:rings.append([(-w/2,0,z),(0,-t,z),(w/2,0,z),(0,t,z)])
s.loft(rings,'Steel');s.box((0,0,8),(6,2,3),'Trim')
# Swept angular crossguard, ends taper into hooked points.
for side in [-1,1]:
 rings=[]
 for x,z,w,h in [(0,7,2.1,2.1),(5,6.5,2.0,2.0),(10,4,1.6,1.8),(13,7,.1,.1)]:rings.append([(side*x,-w/2,z-h/2),(side*x,w/2,z-h/2),(side*x,w/2,z+h/2),(side*x,-w/2,z+h/2)])
 s.loft(rings,'Trim')
s.cylinder((0,0,-1),1.35,13,'Leather')
for z in [-6,-4,-2,0,2,4]:s.cylinder((0,0,z),1.44,.35,'Trim',10)
s.loft([[(-2,-1,z),(0,-2,z),(2,-1,z),(2,1,z),(0,2,z),(-2,1,z)] for z in [-10,-7]],'Trim');s.loft([[(-1.7,0,-10),(0,-1.5,-10),(1.7,0,-10),(0,1.5,-10)],[(0,0,-14)]*4],'Steel')
# Dark engraved-looking inset down the blade, two narrow accent lines.
for side in [-1,1]:s.poly([(side*.45,-.86,18),(side*.24,-.67,62),(side*.12,-.41,73),(side*.7,-.86,18)],'Black')
s.save('SM_KnightSword')
# Heater shield: +Y is front, +Z up; grip at origin, panel forward of the fist.
h=Obj();outline=[(-24,0,29),(-19,0,34),(19,0,34),(24,0,29),(22,0,-1),(14,0,-20),(0,0,-34),(-14,0,-20),(-22,0,-1)]
# fan center bulge follows a convex front instead of a flat board.
for i,a in enumerate(outline):
 b=outline[(i+1)%len(outline)];inner=lambda p:(p[0]*.89,8,p[2]*.91)
 h.poly([inner(a),inner(b),(0,13,3)],'Panel');h.poly([(a[0],6,a[2]),(b[0],6,b[2]),inner(b),inner(a)],'Trim')
 h.poly([(a[0],3,a[2]),(b[0],3,b[2]),(b[0],6,b[2]),(a[0],6,a[2])],'Steel');h.poly([(a[0],3,a[2]),(0,3,2),(b[0],3,b[2])],'Leather')
 # small faceted rivets at every contour point
 x,z=a[0]*.94,a[2]*.95
 h.loft([[(x+1.0*math.cos(j*math.pi/3),y,z+1.0*math.sin(j*math.pi/3)) for j in range(6)] for y in [6,7.4]],'Steel')
# raised long pointed crest, swept diamond wings; all relief sits ahead of the curved panel.
crest=[(-2,14,23),(0,14,29),(2,14,23),(1.3,14,7),(12,14,13),(7,14,2),(1.2,14,1),(0,14,-25),(-1.2,14,1),(-7,14,2),(-12,14,13),(-1.3,14,7)]
for i,p in enumerate(crest):h.poly([p,crest[(i+1)%len(crest)],(0,15.5,7)],'Trim')
# Rear grip and two broad arm straps; actual hand anchor is at origin.
h.box((0,0,0),(2.7,2.7,13),'Leather')
for z in [-9,9]:h.box((0,1,z),(18,2.2,2),'Trim')
h.save('SM_KnightShield')
(ROOT/'Knight.mtl').write_text('\n'.join('newmtl '+n+'\nKd '+c+'\n' for n,c in [('Steel','0.24 0.28 0.33'),('Trim','0.20 0.16 0.10'),('Leather','0.035 0.022 0.018'),('Panel','0.018 0.028 0.045'),('Black','0.008 0.009 0.012')]))
print(ROOT)
