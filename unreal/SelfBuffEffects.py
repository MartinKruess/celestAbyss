"""Deterministic self-buff VFX geometry for the editor review renderer.

Centimetres, seconds; local X is right, Y is forward, Z is up. No gameplay.
Absolute-age sampling makes pauses, scrubbing and slow-motion reproducible.
"""
import math
import random

STYLES = ('PhysicalAttack','PhysicalGuard','MagicAttack','MagicGuard','Movement')
PRESETS = {
    'PhysicalAttack': {'label':'PHYSICAL / ATTACK','tint':(3.5,.10,.025),'halo':(2.,.035,.009),'duration':.56},
    'PhysicalGuard': {'label':'PHYSICAL / GUARD','tint':(2.8,.65,.22),'halo':(1.5,.14,.025),'duration':.56},
    'MagicAttack': {'label':'MAGIC / ATTACK','tint':(.18,.65,4.),'halo':(.12,.12,2.8),'duration':.56},
    'MagicGuard': {'label':'MAGIC / GUARD','tint':(.25,1.25,4.),'halo':(.18,.16,2.5),'duration':.56},
    'Movement': {'label':'MOVEMENT','tint':(3.5,2.,.15),'halo':(2.,.85,.025),'duration':.56},
}
MAX_BEAMS = 256
MAX_CARDS = 64

def add(a,b): return tuple(x+y for x,y in zip(a,b))
def sub(a,b): return tuple(x-y for x,y in zip(a,b))
def mul(a,s): return tuple(x*s for x in a)
def mix(a,b,t): return add(mul(a,1-t),mul(b,t))
def clamp(x): return max(0.,min(1.,x))
def smooth(a,b,t):
    x=clamp((t-a)/(b-a))
    return x*x*(3-2*x)
def length(a): return math.sqrt(sum(x*x for x in a))

class Frame:
    def __init__(self):
        self.beams=[]
        self.glows=[]
        self.stars=[]
        self.wisps=[]
        self.auras=[]
        self.veils=[]
    def stroke(self,points,width,strength=1.):
        if strength<=.001: return
        count=len(points)-1
        for i,(a,b) in enumerate(zip(points,points[1:])):
            # Taper both ends instead of rendering uniform wire hoops.
            taper=.18+.82*math.sin(math.pi*(i+.5)/count)**.65
            self.beams.append((a,b,width*taper*math.sqrt(strength)))
    def glow(self,p,size,strength=1.):
        if strength>.001:self.glows.append((p,size*math.sqrt(strength)))
    def star(self,p,size,strength=1.):
        if strength>.001:self.stars.append((p,size*math.sqrt(strength)))

def sample(style,age,anchors=None):
    if style not in PRESETS: raise ValueError(style)
    out=Frame()
    duration=PRESETS[style]['duration']
    if age<0 or age>=duration:return out
    anchors=anchors or {'chest':(0,0,135),'hand_r':(33,20,94),'hand_l':(-33,20,94),
                        'foot_r':(16,0,5),'foot_l':(-16,0,5),'pelvis':(0,0,100)}
    chest=anchors['chest']
    p=age/duration
    envelope=smooth(0,.10,age)*(1-smooth(.28,duration,age))
    burst=math.sin(math.pi*clamp(age/.26))**2 if age<.26 else 0.
    rng=random.Random(7041)

    if style=='PhysicalAttack':
        # Broad, broken energy layers; the image is an aura, not a wireframe.
        out.glow(add(chest,(0,19,0)),45,burst)
        out.auras.append((add(chest,(0,0,-12)),(94,78,138)))
        out.auras.append((add(chest,(0,0,-12)),(103,85,148)))
        for j in range(18):
            a=j*2.39996+p*.5
            radius=26+(j%3)*6+8*p
            z=chest[2]-52+(j%6)*17+18*p
            pos=(math.cos(a)*radius,math.sin(a)*radius*.75,z)
            out.veils.append((pos,(27+(j%3)*6,49+(j%4)*8),j*.7,envelope))
        # Short irregular glints embedded in the aura, rather than long rods.
        for j in range(5):
            a=j*math.tau/5+p
            points=[]
            for i in range(9):
                u=i/8
                theta=a+u*.8
                radius=31+8*math.sin(u*3+j)+8*p
                points.append((math.cos(theta)*radius,math.sin(theta)*radius*.75,
                    chest[2]-36+j*13+u*15))
            out.stroke(points,.11,envelope*.55)

    elif style=='PhysicalGuard':
        out.glow(add(chest,(0,12,0)),17,burst*.55)
        # Broken enclosing meridians, close to the shoulders and torso.
        for j in range(6):
            theta=j*math.tau/6+p*.25
            points=[]
            for i in range(17):
                u=i/16
                lat=-1.15+u*2.5
                r=41*math.cos(lat)*(1+.06*math.sin(p*math.pi))
                points.append((math.cos(theta)*r,math.sin(theta)*r*.7,106+82*math.sin(lat)))
            out.stroke(points,.42,envelope)
        # Facets rather than a fully opaque bubble.
        for j in range(4):
            theta=j*math.pi/2+.35
            c=(math.cos(theta)*37,math.sin(theta)*29,132)
            pts=[add(c,(0,0,14)),add(c,(math.cos(theta+math.pi/2)*10,math.sin(theta+math.pi/2)*10,0)),
                 add(c,(0,0,-17)),add(c,(-math.cos(theta+math.pi/2)*10,-math.sin(theta+math.pi/2)*10,0)),add(c,(0,0,14))]
            out.stroke(pts,.30,envelope*.65)

    elif style=='MagicAttack':
        out.glow(add(chest,(0,15,0)),22,burst*.8)
        out.star(add(chest,(0,17,0)),15,envelope)
        for side in ('r','l'):
            hand=anchors['hand_'+side]
            travel=smooth(.04,.25,age)
            for j in range(3):
                points=[]
                for i in range(19):
                    u=i/18
                    base=mix(chest,hand,u*travel)
                    radius=5*math.sin(math.pi*u)+1
                    theta=u*math.tau*1.2+j*math.tau/3-p*4
                    points.append(add(base,(math.cos(theta)*radius,10+math.sin(theta)*radius,math.sin(theta)*3)))
                out.stroke(points,.23,envelope)
            out.glow(add(hand,(0,5,0)),15,envelope*.75*travel)
            out.star(add(hand,(0,6,0)),10,envelope*travel)
        for j in range(7):
            theta=j*math.tau/7+p*.75
            out.star(add(chest,(math.cos(theta)*39,math.sin(theta)*26,math.sin(theta*2)*32)),5+(j%3),envelope*.75)

    elif style=='MagicGuard':
        out.glow(add(chest,(0,12,0)),15,burst*.4)
        # Three open arcs in different planes describe an enclosing volume.
        for j in range(3):
            theta=j*math.tau/3+p*.7
            points=[]
            for i in range(33):
                a=-1.5+i/32*math.tau*.88
                x=53*math.cos(a)
                z=92*math.sin(a)
                points.append((x*math.cos(theta),x*math.sin(theta),104+z))
            out.stroke(points,.29,envelope)
        for j in range(2):
            points=[]
            for i in range(33):
                a=i/32*math.tau*1.35+p*1.8+j*math.pi
                points.append((55*math.cos(a),42*math.sin(a),22+i/32*164))
            out.stroke(points,.23,envelope*.8)
        for j in range(10):
            a=j*2.39996+p*.7
            z=25+j/9*167
            radius=55*math.sqrt(max(.05,1-((z-104)/104)**2))
            out.star((math.cos(a)*radius,math.sin(a)*radius*.8,z),5+(j%3)*1.5,envelope)

    elif style=='Movement':
        # A descending travelling band: pelvis -> legs -> shoes.
        travel=smooth(.01,.42,age)
        for j in range(3):
            points=[]
            for i in range(30):
                u=i/29
                z=112-99*travel+u*31
                a=u*math.tau*.7+j*math.tau/3+travel*math.tau*.65
                r=36+u*5
                points.append((r*math.cos(a),r*.65*math.sin(a),z))
            out.stroke(points,.33,envelope)
        feet=smooth(.21,.38,age)*(1-smooth(.38,.56,age))
        for side in ('r','l'):
            foot=anchors['foot_'+side]
            out.glow(add(foot,(0,0,3)),18,feet*.8)
            out.star(add(foot,(0,5,7)),9,feet*.7)
        for j in range(16):
            theta=j*2.39996
            z=8+((j*17)%105)*(1-travel)
            pos=(math.cos(theta)*rng.uniform(20,43),math.sin(theta)*rng.uniform(16,30),z)
            out.stroke([pos,add(pos,(0,0,6+8*(1-p)))],.22,envelope*.7)

    # Bounded one-shot motes. Magic uses star-shaped cards; physical uses
    # narrow streaks; movement keeps particles on the lower body.
    for j in range(22 if style!='Movement' else 12):
        birth=rng.uniform(.025,.14)
        life=rng.uniform(.15,.32)
        q=clamp((age-birth)/life)
        if not birth<age<birth+life:continue
        theta=rng.uniform(0,math.tau)
        radius=rng.uniform(18,40)+q*rng.uniform(5,23)
        z=(rng.uniform(85,155)+q*22) if style!='Movement' else rng.uniform(7,65)-q*6
        pos=(math.cos(theta)*radius,math.sin(theta)*radius*.7,max(3,z))
        strength=math.sin(math.pi*q)
        if style.startswith('Magic'):
            out.star(pos,rng.uniform(2,4),strength)
        else:
            out.stroke([pos,add(pos,(0,0,rng.uniform(2,6)))],.18,strength)
    assert len(out.beams)<=MAX_BEAMS,(style,len(out.beams))
    assert max(len(out.glows),len(out.stars),len(out.wisps))<=MAX_CARDS
    return out

def validate():
    report={}
    for style in STYLES:
        maximum=0
        for i in range(80):
            frame=sample(style,i/120)
            maximum=max(maximum,len(frame.beams))
            for a,b,width in frame.beams:
                assert all(math.isfinite(v) for v in (*a,*b,width))
                assert width>0 and length(sub(b,a))<40
                assert min(a[2],b[2])>=0
        assert not sample(style,-.01).beams
        end=sample(style,.56)
        assert not any((end.beams,end.glows,end.stars,end.wisps,end.auras,end.veils))
        report[style]={'duration':.56,'max_beams':maximum}
    return report

if __name__=='__main__':
    import json
    print(json.dumps(validate(),indent=2))
