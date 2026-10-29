"""Red body-strengthening draft; separate from the accepted movement effect."""
import math
import random

DURATION=1.2
MAX_BEAMS=512
MAX_CARDS=192

def smooth(a,b,t):
    x=max(0.,min(1.,(t-a)/(b-a)))
    return x*x*(3-2*x)

# Radius profile follows the user's blue contour; upper cap is rounded.
BODY_PROFILE=((0,71),(30,69),(65,58),(95,44),(118,46),(142,47),(158,38),(175,26))

def body_radius(z):
    if z>=176:
        return 26*math.sqrt(max(0.,1-((z-176)/24)**2))
    if z<=0:return BODY_PROFILE[0][1]
    for (a,ra),(b,rb) in zip(BODY_PROFILE,BODY_PROFILE[1:]):
        if a<=z<b:return ra+(rb-ra)*smooth(a,b,z)
    return 26.

def spiral_start(index):
    return .2 if index==0 else .2+(95-9)/230

def sample(age,frame_class):
    out=frame_class()
    if age<0 or age>=DURATION:return out
    power=smooth(0,.10,age)*(1-smooth(.78,1.2,age))
    burst=smooth(.02,.10,age)*(1-smooth(.15,.38,age))
    out.glow((0,8,126),38,burst*.48)
    # Broad lower aura, waist indentation, full chest and rounded head cap.
    rng=random.Random(9182)
    for j in range(128):
        angle=j*2.399963+rng.uniform(-.22,.22)
        start_z=(10+(j%13)/12*178+rng.uniform(-5,5)) if j%3==0 else rng.triangular(28,170,104)
        radius=body_radius(start_z)*rng.uniform(.30,.95)
        width=rng.uniform(14,25)*(1-.35*start_z/216)
        height=rng.uniform(52,83)
        rise=rng.uniform(22,36)
        outward=rise*math.tan(math.radians(rng.uniform(8,10)))
        strength=rng.uniform(.48,.86)
        # Do not rotate the flame field: upward flow plus a small outward drift.
        z=start_z+age*rise
        r=radius+age*outward
        pos=(math.cos(angle)*r,math.sin(angle)*r*.74,z)
        out.wisps.append((pos,(width,height),j*.91,power*strength))
    # Sparse slender tips; avoid the previous solid cloud behind the head.
    for j in range(8):
        angle=j*math.tau/8+.4
        radius=13+age*2
        pos=(math.cos(angle)*radius,math.sin(angle)*radius*.74,173+age*12)
        out.wisps.append((pos,(12,42),j*1.1,power*.55))
    # Reveal moving spiral heads from below; the second starts at the hip
    # exactly when the first head reaches that height. Positive phase motion
    # moves upward along this left-handed helix rather than winding downward.
    for j in range(2):
        begin=spiral_start(j)
        if age<=begin:continue
        front=(9 if j==0 else 95)+(age-begin)*230
        tail=max(9 if j==0 else 95,front-132)
        fade=smooth(begin,begin+.055,age)*(1-smooth(1.06,1.2,age))
        points=[]
        for i in range(177):
            u=i/176
            z=9+u*187
            angle=j*2.05+.45-math.tau*(.35*u+1.75*u*u)+(age-begin)*1.9
            radius=body_radius(z)*(1.01+.025*math.sin(u*17+j))
            points.append(((math.cos(angle)*radius,math.sin(angle)*radius*.74,z),angle))
        for (a,aa),(b,ab) in zip(points,points[1:]):
            z=(a[2]+b[2])*.5
            edge=smooth(tail-1,tail+7,z)*(1-smooth(front-5,front+1,z))
            # Feathered front/back interruptions, retaining the flowing path.
            gap=1-smooth(.78,.95,abs(math.sin((aa+ab)*.5+.35)))
            strength=fade*edge*gap*.75
            if strength>.002:
                out.beams.append((a,b,(.17 if j==0 else .13)*math.sqrt(strength)))
    # Sparse sparks rising independently from chest/hips and near the feet.
    rng=random.Random(14233)
    for j in range(48):
        birth=rng.uniform(.04,.24)
        life=rng.uniform(.25,.65)
        angle=rng.random()*math.tau
        radial_fraction=rng.uniform(.64,1.)
        base_z=rng.uniform(10,175)
        speed=rng.uniform(24,69)
        size=rng.uniform(2.3,5.8)
        if not birth<age<birth+life:continue
        t=age-birth
        fade=smooth(0,.045,t)*(1-smooth(.48,1,t/life))
        z=base_z+t*speed
        radius=body_radius(z)*radial_fraction
        pos=(math.cos(angle)*radius,math.sin(angle)*radius*.74,z)
        out.stars.append((pos,size,fade))
    # A low pressure flash, broken into three short arcs, dissipates immediately.
    flash=smooth(.02,.08,age)*(1-smooth(.12,.35,age))
    for j in range(3):
        points=[]
        for i in range(17):
            a=j*math.tau/3+i/16*.85
            r=32+age*49
            points.append((r*math.cos(a),r*.78*math.sin(a),5+math.sin(a*4)*.6))
        out.stroke(points,.27,flash*.5)
    return out

def validate(frame_class):
    counts=[0,0,0]
    for i in range(int(DURATION*120)+2):
        f=sample(i/120,frame_class)
        for k,items in enumerate((f.beams,f.stars,f.wisps)):counts[k]=max(counts[k],len(items))
        assert len(f.beams)<=MAX_BEAMS
        assert len(f.stars)<=MAX_CARDS and len(f.wisps)<=MAX_CARDS
        for a,b,w in f.beams:assert w>0 and all(math.isfinite(x) for x in (*a,*b,w))
    assert not sample(DURATION,frame_class).wisps
    assert body_radius(0)>body_radius(95) and body_radius(142)>body_radius(95)
    assert body_radius(200)==0
    assert all(max(a[2],b[2])<8 for a,b,w in sample(.199,frame_class).beams)
    return {'duration':DURATION,'max_beams':counts[0],'max_sparks':counts[1],'max_wisps':counts[2],
            'silhouette':'broad base, indented waist, full chest, rounded cap',
            'helix':'upward heads, base start at .2 s; second starts at hip; soft gaps',
            'second_spiral_start':spiral_start(1),'outward_angle_degrees':[8,10],
            'flame_flow':'mostly upward, slight outward drift, no rotation',
            'scope':'editor draft, no skill binding'}
