"""Shared jagged glass fractures, with actual 5 cm fragment thickness."""
import json, math, random
from pathlib import Path
root=Path(__file__).resolve().parent/'ArtSource/VFX/ArmorBreakGlassV6'
root.mkdir(parents=True,exist_ok=True)
(root/'SpectralGlass.mtl').write_text('\n'.join('newmtl '+name+'\nKd 0.7 0.1 0.05\nd 1.0\n' for name in ['Glass','CutEdge','Crack','Rim']))
outline=[(-62,64),(-31,73),(0,94),(31,73),(62,64),(59,-12),(37,-58),(0,-93),(-37,-58),(-59,-12)]
rng=random.Random(1945)
def clip(poly,nx,ny,d):
    result=[]
    for a,b in zip(poly,poly[1:]+poly[:1]):
        da=a[0]*nx+a[1]*ny-d;db=b[0]*nx+b[1]*ny-d
        if da<=1e-7:result.append(a)
        if (da<0)!=(db<0):
            t=da/(da-db);result.append((a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t))
    return result
def inside(p):
    signs=[(b[0]-a[0])*(p[1]-a[1])-(b[1]-a[1])*(p[0]-a[0]) for a,b in zip(outline,outline[1:]+outline[:1])]
    return min(signs)>=0 or max(signs)<=0
impact=(-11,9);cells=[outline]
# Long radial failures around the impact, followed by irregular transverse cracks.
# This produces glass splinters instead of evenly spaced Voronoi honeycombs.
for degrees in [7,43,91,139]:
    nx=math.cos(math.radians(degrees));ny=math.sin(math.radians(degrees))
    d=nx*impact[0]+ny*impact[1]+rng.uniform(-3,3);next_cells=[]
    for poly in cells:
        for piece in [clip(poly,nx,ny,d),clip(poly,-nx,-ny,-d)]:
            if len(piece)>=3:next_cells.append(piece)
    cells=next_cells
pieces=[]
for poly in cells:
    cy=sum(p[0] for p in poly)/len(poly);cz=sum(p[1] for p in poly)/len(poly)
    dx=cy-impact[0];dz=cz-impact[1];length=math.hypot(dx,dz)
    nx,nz=dx/length,dz/length
    remaining=poly
    for distance in sorted([rng.uniform(16,30),rng.uniform(39,64)]):
        d=nx*impact[0]+nz*impact[1]+distance
        inner=clip(remaining,nx,nz,d);outer=clip(remaining,-nx,-nz,-d)
        if len(inner)>=3 and len(outer)>=3:pieces.append(inner);remaining=outer
    pieces.append(remaining)
cells=pieces
vertices=[p for poly in cells for p in poly]
noded=[]
for poly in cells:
    boundary=[]
    for a,b in zip(poly,poly[1:]+poly[:1]):
        dx=b[0]-a[0];dy=b[1]-a[1];squared=dx*dx+dy*dy
        nodes={0.:a}
        for p in vertices:
            t=((p[0]-a[0])*dx+(p[1]-a[1])*dy)/squared
            if 1e-6<t<1-1e-6 and abs(dx*(p[1]-a[1])-dy*(p[0]-a[0]))<1e-5:nodes[round(t,8)]=p
        boundary.extend(nodes[t] for t in sorted(nodes))
    noded.append(boundary)
cells=noded
def jagged(a,b):
    # Canonical direction gives adjacent cells identical, reversed fracture edges.
    a=tuple(round(x,5) for x in a);b=tuple(round(x,5) for x in b)
    reverse=a>b
    if reverse:a,b=b,a
    dx=b[0]-a[0];dy=b[1]-a[1];length=math.hypot(dx,dy)
    on_border=any(abs((v[0]-u[0])*(a[1]-u[1])-(v[1]-u[1])*(a[0]-u[0]))<.01 and abs((v[0]-u[0])*(b[1]-u[1])-(v[1]-u[1])*(b[0]-u[0]))<.01 for u,v in zip(outline,outline[1:]+outline[:1]))
    points=[a]
    if length>7 and not on_border:
        local=random.Random(repr((a,b)));count=max(2,min(8,int(length/8)))
        for k in range(1,count):
            t=(k+local.uniform(-.25,.25))/count;offset=local.uniform(-1.6,1.6)*math.sin(math.pi*t)
            points.append((a[0]+dx*t-dy/length*offset,a[1]+dy*t+dx/length*offset))
    points.append(b)
    return list(reversed(points)) if reverse else points
class Obj:
    def __init__(self,name):self.lines=['# Original CelestAbyss glass; centimeters','mtllib SpectralGlass.mtl','o '+name];self.count=0;self.cy=0;self.cz=0
    def tri(self,points,mat,depth=0):
        # Subdivide before bending, keeping the shared UVs and material boundaries.
        if depth<4 and max(math.dist(a,b) for a,b in zip(points,points[1:]+points[:1]))>9:
            a,b,c=points;ab=tuple((x+y)*.5 for x,y in zip(a,b));bc=tuple((x+y)*.5 for x,y in zip(b,c));ca=tuple((x+y)*.5 for x,y in zip(c,a))
            for t in [[a,ab,ca],[ab,b,bc],[ca,bc,c],[ab,bc,ca]]:self.tri(t,mat,depth+1)
            return
        self.lines.append('usemtl '+mat)
        for x,y,z in points:
            bend=12*(1-((y+self.cy)/70)**2)+2*(1-((z+self.cz)/100)**2)
            self.lines.append(f'v {x+bend:.6f} {-y:.6f} {z:.6f}')
        for x,y,z in points:
            rear=2 if mat=='Glass' and all(v[0]<0 for v in points) else 0
            self.lines.append(f'vt {(y+self.cy+70)/140+rear:.6f} {(z+self.cz+100)/200:.6f}')
        self.lines.append('f %d/%d %d/%d %d/%d'%tuple(v for k in range(1,4) for v in (self.count+k,self.count+k)));self.count+=3
    def save(self,name):(root/(name+'.obj')).write_text('\n'.join(self.lines)+'\n')
manifest=[]
for i,poly in enumerate(cells):
    s=(sum(p[0] for p in poly)/len(poly),sum(p[1] for p in poly)/len(poly))
    assert len(poly)>=3
    boundary=[]
    for a,b in zip(poly,poly[1:]+poly[:1]):boundary.extend(jagged(a,b)[:-1])
    cy,cz=s;name=f'SM_ArmorGlassV6_{i:02d}';obj=Obj(name);obj.cy=cy;obj.cz=cz
    for a,b in zip(boundary,boundary[1:]+boundary[:1]):
        ay,az=a[0]-cy,a[1]-cz;by,bz=b[0]-cy,b[1]-cz
        obj.tri([(2.5,0,0),(2.5,ay,az),(2.5,by,bz)],'Glass')
        obj.tri([(-2.5,0,0),(-2.5,by,bz),(-2.5,ay,az)],'Glass')
        obj.tri([(2.5,ay,az),(-2.5,ay,az),(-2.5,by,bz)],'CutEdge')
        obj.tri([(2.5,ay,az),(-2.5,by,bz),(2.5,by,bz)],'CutEdge')
        dx=by-ay;dz=bz-az;length=math.hypot(dx,dz)
        if length<1e-5:continue
        edge_rng=random.Random(repr(sorted([tuple(round(v,3) for v in a),tuple(round(v,3) for v in b)])))
        width=edge_rng.uniform(.13,.36)
        ny=-dz/length*width;nz=dx/length*width
        for x in [2.55,-2.55]:
            p=[(x,ay+ny,az+nz),(x,by+ny,bz+nz),(x,by-ny,bz-nz),(x,ay-ny,az-nz)]
            obj.tri(p[:3],'Crack');obj.tri([p[0],p[2],p[3]],'Crack')
    # Border pieces carry their own faceted, irregular rim all the way through shatter.
    for a,b in zip(boundary,boundary[1:]+boundary[:1]):
        midpoint=((a[0]+b[0])*.5,(a[1]+b[1])*.5)
        on_border=any(abs((v[0]-u[0])*(midpoint[1]-u[1])-(v[1]-u[1])*(midpoint[0]-u[0]))<.02 for u,v in zip(outline,outline[1:]+outline[:1]))
        if not on_border:continue
        # Rounded outline segments with unequal facets rather than parallel neon bands.
        bands=[(1.,.986,2.5,3.8,'Crack'),(.986,.958,3.8,5.1,'Rim'),(.958,.925,5.1,4.4,'Rim'),(.925,.897,4.4,2.5,'Rim')]
        for scale0,scale1,x0,x1,mat in bands:
            for side in [-1,1]:
                p=[(side*x0,a[0]*scale0-cy,a[1]*scale0-cz),(side*x0,b[0]*scale0-cy,b[1]*scale0-cz),(side*x1,b[0]*scale1-cy,b[1]*scale1-cz),(side*x1,a[0]*scale1-cy,a[1]*scale1-cz)]
                obj.tri(p[:3],mat);obj.tri([p[0],p[2],p[3]],mat)
    obj.save(name)
    manifest.append(dict(name=name,center=[0,cy,cz],chip=i>5 and i%8==0,seed=rng.random(),firstCrack=math.dist(s,(-11,9))<39))
rim=Obj('SM_ArmorGlass_Rim')
# Four bevel bands: a broad translucent frame and two narrow bright ridges.
for a,b in zip(outline,outline[1:]+outline[:1]):
    for scale0,scale1,x0,x1,mat in [(1.,.975,2.5,4.,'Crack'),(.975,.925,4.,4.,'Rim'),(.925,.895,4.,2.5,'Crack')]:
        for side in [-1,1]:
            p=[(side*x0,a[0]*scale0,a[1]*scale0),(side*x0,b[0]*scale0,b[1]*scale0),(side*x1,b[0]*scale1,b[1]*scale1),(side*x1,a[0]*scale1,a[1]*scale1)]
            rim.tri(p[:3],mat);rim.tri([p[0],p[2],p[3]],mat)
    rim.tri([(-2.5,*a),(2.5,*a),(2.5,*b)],'CutEdge');rim.tri([(-2.5,*a),(2.5,*b),(-2.5,*b)],'CutEdge')
rim.save('SM_ArmorGlass_Rim')
(root/'fragments.json').write_text(json.dumps(dict(widthCm=130,heightCm=175,thicknessCm=5,centerBowCm=14,fragments=manifest),indent=2))
print(f'Wrote {len(manifest)} jagged glass fragments, 5 cm thick.')
