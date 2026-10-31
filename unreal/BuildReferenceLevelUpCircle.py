"""Code-drawn reference reconstruction; separate from the first placeholder seal.
Geometry follows the supplied symmetric seal; small rune strokes are hand drawn
approximations, not claimed to be an exact extraction from the reference.
"""
from pathlib import Path
import math,json
from PIL import Image,ImageDraw,ImageFilter,ImageChops
out=Path(__file__).resolve().parent.parent/'tmp/level-up-draft'
out.mkdir(exist_ok=True)
S=2;N=2048*S;C=1024*S
im=Image.new('L',(N,N));d=ImageDraw.Draw(im)
major=Image.new('L',(N,N));g=ImageDraw.Draw(major)
def p(x,y):return(C+x*S,C+y*S)
def stroke(points,w=2,bright=230,glow=False):
    pts=[p(x,y) for x,y in points];d.line(pts,fill=bright,width=max(1,round(w*S)),joint='curve')
    if glow:g.line(pts,fill=255,width=max(1,round(w*S)),joint='curve')
def ring(r,w=2,bright=230,glow=False,center=(0,0)):
    x,y=center;b=(C+(x-r)*S,C+(y-r)*S,C+(x+r)*S,C+(y+r)*S)
    d.ellipse(b,outline=bright,width=round(w*S))
    if glow:g.ellipse(b,outline=255,width=round(w*S))
def dot(x,y,r=2,bright=245):d.ellipse((C+(x-r)*S,C+(y-r)*S,C+(x+r)*S,C+(y+r)*S),fill=bright)
def polar(r,a):return(r*math.cos(a),r*math.sin(a))
def star(x,y,r=12,thin=.20,glow=False):
    pts=[(x+(r if k%2==0 else r*thin)*math.cos(k*math.pi/4),y+(r if k%2==0 else r*thin)*math.sin(k*math.pi/4)) for k in range(9)]
    stroke(pts,2,255,glow)
def curve(points,w=2,glow=False):
    a,b,c,e=points
    stroke([((1-t)**3*a[0]+3*(1-t)**2*t*b[0]+3*(1-t)*t*t*c[0]+t**3*e[0],(1-t)**3*a[1]+3*(1-t)**2*t*b[1]+3*(1-t)*t*t*c[1]+t**3*e[1]) for t in [j/40 for j in range(41)]],w,250,glow)
def filled_star(x,y,r,bright=250,glow=False):
    pts=[]
    for k in range(4):
        a=k*math.pi/2
        for j in range(25):
            t=j/24
            u=(1-t)**3+3*.18*(1-t)**2*t+3*.05*(1-t)*t*t
            v=3*.05*(1-t)**2*t+3*.18*(1-t)*t*t+t**3
            pts.append(p(x+r*(u*math.cos(a)-v*math.sin(a)),y+r*(u*math.sin(a)+v*math.cos(a))))
    d.polygon(pts,fill=bright)
    if glow:g.polygon(pts,fill=255)
def arc(r,a,b,w=2,bright=225):
    stroke([polar(r,a+(b-a)*i/90) for i in range(91)],w,bright)
# Concentric bands: heavy rings glow, fine circles and rune strokes stay crisp.
for r,w,bright,lit in [(880,10,255,True),(864,2,235,False),(779,6,255,True),(761,2,235,False),(664,3,240,False),(470,3,230,False),(328,3,230,False),(152,5,250,True),(120,2,240,False)]:ring(r,w,bright,lit)
# Alternating continuous, interrupted, fine double arcs and dotted tracks.
for quadrant in range(4):
    a=quadrant*math.pi/2
    for r,w,gap in [(942,2,.08),(923,2,.12),(628,2,.14),(555,2,.08),(527,1,.13),(440,1,.18),(370,1,.17),(180,2,.10)]:
        arc(r,a+gap,a+math.pi/2-gap,w)
    for j in range(10):
        start=a+.10+j*.137
        arc(950,start,start+.065,2,200)
        arc(636,start,start+.055,1,175)
        arc(448,start,start+.065,1,180)
# Thin warm bands and the small precise points inside them.
for i in range(192):
    a=i*math.tau/192
    for r in [894,746,575,342]:
        x,y=polar(r,a);dot(x,y,1.8 if r!=894 else 2.1,205)
# Small floating diamonds/stars are intentionally absent from the floor artwork.
# Diverse small geometric runes around the annulus, matching the visual family.
glyphs=[
 [[(-12,-21),(12,21)],[(12,-21),(-12,21)],[(-14,-18),(14,-18)],[(-14,18),(14,18)]],
 [[(-12,21),(-12,-21),(12,-8),(-12,4),(12,21)]],
 [[(0,-22),(-15,0),(0,22),(15,0),(0,-22)],[(-13,-10),(13,10)]],
 [[(-13,-20),(13,-20),(0,22),(-13,-20)],[(0,-20),(0,12)]],
 [[(-12,-22),(-12,22)],[(12,-22),(12,22)],[(-17,0),(17,0)]],
 [[(-10,-22),(10,-11),(-10,0),(10,11),(-10,22)]],
 [[(-12,22),(0,-22),(12,22)],[(-9,7),(9,7)]],
 [[(-14,-19),(14,19)],[(-14,19),(14,-19)],[(0,-25),(0,25)]],
 [[(-12,-22),(12,-10),(-12,2),(12,14),(-12,22)],[(-12,-22),(-12,22)]],
 [[(-13,-22),(-13,22),(13,22)],[(13,-22),(13,22)],[(-13,-5),(13,-5)]],
 [[(0,-22),(14,-8),(0,6),(-14,-8),(0,-22)],[(0,6),(0,22)]]]
for i in range(48):
    a=(i+.5)*math.tau/48
    # Leave the large round cardinal signs clear of glyphs.
    if min(abs(((a-k*math.pi/2+math.pi)%math.tau)-math.pi) for k in range(4))<.095:continue
    cx,cy=polar(821,a);t=(-math.sin(a),math.cos(a));n=(math.cos(a),math.sin(a))
    def local(x,y):return(cx+t[0]*x+n[0]*y,cy+t[1]*x+n[1]*y)
    if i%12==5:
        pts=[local(14*math.cos(v),22*math.sin(v)) for v in [math.pi*.25+j*math.pi*1.5/30 for j in range(31)]]
        stroke(pts,2,205);stroke([local(-4,-18),local(-12,0),local(-4,18)],2,205)
    else:
        for path in glyphs[i%len(glyphs)]:
            stroke([local(x,y) for x,y in path],2,210)
            for x,y in path[::2]:
                px,py=local(x,y);dot(px,py,2,220)
# Fine diagonal structural rays and round intersections.
for i in range(4):
    a=math.pi/4+i*math.pi/2
    stroke([polar(155,a),polar(665,a)],3,235)
    for r in [300,480]:
        x,y=polar(r,a)
        if r==480:ring(22,3,240,False,(x,y))
        else:dot(x,y,10,245)
    # Tapered diagonal spikes around the central medallion.
    tip=polar(304,a);left=polar(165,a-.10);right=polar(165,a+.10)
    d.polygon([p(*q) for q in [tip,left,polar(180,a),right]],fill=245)
# Four ornate radial spears with an integrated circular launch sign.
for i in range(4):
    a=i*math.pi/2
    def local(x,y):return(x*math.cos(a)-y*math.sin(a),x*math.sin(a)+y*math.cos(a))
    def path(points,w=2,lit=False):stroke([local(x,y) for x,y in points],w,255,lit)
    center=local(821,0);ring(66,2,245,False,center);ring(51,1,220,False,center)
    filled_star(*center,43,glow=True)
    path([(1010,0),(916,0),(865,0)],4,True)
    for side in [-1,1]:
        curve([local(1010,0),local(932,side*7),local(971,side*76),local(880,side*43)],7,True)
        curve([local(880,side*43),local(843,side*57),local(819,side*31),local(783,0)],2,False)
        # Four heavy curved arms: flared shoulders, a sculpted lozenge and taper.
        curve([local(783,0),local(694,side*3),local(675,side*22),local(610,side*39)],6,True)
        curve([local(610,side*39),local(555,side*6),local(565,side*2),local(497,0)],6,True)
        curve([local(497,0),local(418,side*2),local(395,side*24),local(345,side*47)],7,True)
        curve([local(345,side*47),local(288,side*17),local(245,side*9),local(152,0)],7,True)
        curve([local(783,0),local(684,side*3),local(667,side*14),local(610,side*23)],2,False)
        curve([local(610,side*23),local(563,side*3),local(555,0),local(497,0)],2,False)
        curve([local(497,0),local(417,side*3),local(390,side*14),local(345,side*29)],2,False)
        curve([local(345,side*29),local(283,side*9),local(232,side*3),local(152,0)],2,False)
    path([(783,0),(152,0)],2,True)
filled_star(0,0,107,glow=True)
# The tiny dark central opening preserves the four-point shape under its glow.
filled_star(0,0,15,bright=0)
# Save the crisp artwork and only the selected structural glow as separate assets.
rgba=Image.new('RGBA',im.size,'white');rgba.putalpha(im)
rgba.save(out/'ReferenceCircle.png')
im.resize((1200,1200),Image.Resampling.LANCZOS).save(out/'ReferenceCircle-lines-review.png')
halo=ImageChops.subtract(major.filter(ImageFilter.GaussianBlur(14*S)),im)
rgba=Image.new('RGBA',im.size,(255,229,185));rgba.putalpha(halo)
rgba.save(out/'ReferenceCircleHalo.png')
(out/'reference-circle.json').write_text(json.dumps({'canvas':2048,'diameterCm':245,'launchRadiusPx':821,'launchRadiusCm':821/2048*245,'launchAngles':[0,math.pi],'handDrawnRuneApproximation':True},indent=2))
print('Reference circle and selective halo drawn; launch signs at radius %.3f cm'%(821/2048*245))
