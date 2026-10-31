"""Procedural draft graphics, not edits of the supplied reference image."""
from pathlib import Path
import math
from PIL import Image,ImageDraw,ImageFont,ImageFilter
root=Path(__file__).resolve().parent.parent
out=root/'tmp/level-up-draft';out.mkdir(parents=True,exist_ok=True)
im=Image.new('RGBA',(2048,2048));d=ImageDraw.Draw(im)
C=1024
def point(r,a):return (C+math.cos(a)*r,C+math.sin(a)*r)
def line(points,w=3):d.line(points,fill='white',width=w,joint='curve')
def ring(r,w=3):d.ellipse((C-r,C-r,C+r,C+r),outline='white',width=w)
for r,w in [(944,4),(926,2),(866,3),(842,3),(810,2),(725,4),(698,2),(650,3),(524,2),(500,4),(476,2)]:ring(r,w)
for i in range(64):
    a=i*math.tau/64
    line([point(866,a),point(921 if i%4==0 else 891,a)],3)
    # Geometric rune strokes, awaiting the user's close-up for exact symbols.
    r=769;v=point(r,a);t=(-math.sin(a),math.cos(a));n=(math.cos(a),math.sin(a))
    def p(x,y):return(v[0]+t[0]*x+n[0]*y,v[1]+t[1]*x+n[1]*y)
    line([p(-13,-20),p(-13,20),p(13,7),p(-13,-4),p(11,-17)],2)
    if i%3==0:line([p(3,-13),p(3,19)],2)
for n,r in [(3,641),(4,503)]:
    for shift in [0,math.pi/n]:
        line([point(r,shift+i*math.tau/n) for i in range(n+1)],3)
for i in range(8):
    a=i*math.tau/8
    if i%2==0:
        # Four cardinal spear/arrow tips. Preserve the accepted inner circle.
        polygon=[point(1014,a),point(898,a+.047),point(932,a),point(898,a-.047)]
        d.polygon(polygon,fill='white')
        line([point(867,a),point(987,a)],5)
        line([point(911,a-.033),point(966,a),point(911,a+.033)],3)
    else:
        polygon=[point(985,a),point(924,a+.024),point(868,a),point(924,a-.024)]
        d.polygon(polygon,fill='white')
    x,y=point(590,a);d.ellipse((x-25,y-25,x+25,y+25),outline='white',width=2)
# Sharp core and a separately controlled outer halo.
from PIL import ImageChops
alpha=im.getchannel('A')
im.save(out/'Circle.png')
glow=ImageChops.subtract(alpha.filter(ImageFilter.GaussianBlur(18)),alpha)
halo=Image.new('RGBA',im.size,'white');halo.putalpha(glow);halo.save(out/'CircleHalo.png')
font=ImageFont.truetype(str(root/'unreal/UI/Fonts/Cinzel/Cinzel-SemiBold.ttf'),132)
number=ImageFont.truetype(str(root/'unreal/UI/Fonts/Cinzel/Cinzel-SemiBold.ttf'),142)
im=Image.new('RGBA',(1536,768));d=ImageDraw.Draw(im)
def l(pts,w=4):d.line(pts,fill='white',width=w,joint='curve')
def diamond(x,y,r=12):l([(x,y-r),(x+r,y),(x,y+r),(x-r,y),(x,y-r)])
d.text((768,145),'LEVEL UP',font=font,fill='white',anchor='mt')
d.text((768,350),'25',font=number,fill='white',anchor='mt')
def faded_line(y,left,right):
    for x in range(left,right):
        a=int(255*min(1,(x-left)/100,(right-x)/100))
        d.line([(x,y),(x,y+3)],fill=(255,255,255,a),width=2)
for y,left,right in [(114,282,723),(114,813,1254),(317,522,1014),(437,262,580),(437,956,1274),(561,612,924)]:faded_line(y,left,right)
for x,y,r in [(386,114,6),(1150,114,6),(768,317,7),(550,437,14),(986,437,14),(768,561,10)]:diamond(x,y,r)
# Crystal crest and balanced leaf flourishes above the heading.
l([(768,26),(750,64),(768,140),(786,64),(768,26)],3);l([(768,26),(768,140)],2)
for side in [-1,1]:
    for y in [78,102]:
        l([(768,y+22),(768+side*38,y-6),(768+side*28,y+16),(768,y+22)],2)
    l([(768+side*28,114),(768+side*55,101),(768+side*78,114),(768+side*105,114)],2)
im.save(out/'Heading25.png')
alpha=im.getchannel('A')
glow=ImageChops.subtract(alpha.filter(ImageFilter.GaussianBlur(12)),alpha)
halo=Image.new('RGBA',im.size,'white');halo.putalpha(glow);halo.save(out/'Heading25Halo.png')
print(out)
