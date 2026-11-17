"""Movement ribbons: layered upper traces, braided lower tracks, rising motes."""
import math
import random
DURATION=1.35
MAX_BEAMS=512
MAX_CARDS=192

def smooth(a,b,t):
    x=max(0.,min(1.,(t-a)/(b-a)))
    return x*x*(3-2*x)

def gap(angle):
    return 1-smooth(.81,.965,abs(math.sin(angle)))

def upper_end_height(radius):
    # Spatial stopping envelope, not a force pulling particles into the head.
    return 201-61*min(1.,radius/44.)**1.6

def path(region,band,angle,age):
    if region==0:
        radius=39+band*2
        z=102+band*3+2.2*math.sin(angle+band)
    elif region==1:
        radius=48+band
        z=33+band*2+3*math.sin(angle-.3)+3*max(0.,-math.sin(angle))
    else:
        phase=band*math.tau/3
        blend=smooth(.2,.52,age)
        radius=48+2*math.sin(angle*2+phase+age*1.2)*blend
        z=9+(band-1)*3*(1-blend)+4*math.sin(angle*2+phase+age*1.2)*blend
        z+=4*max(0.,-math.sin(angle))
    return (radius*math.cos(angle),radius*.76*math.sin(angle),z)

def particle_seeds():
    rng=random.Random(32029)
    particles=[]
    for group,count in [('upper',44),('middle',84),('feet',28)]:
        for i in range(count):
            birth=.3+rng.random()*.33
            lifetime=min(rng.uniform(.48,.80),DURATION-birth)
            angle=rng.random()*math.tau
            if group=='upper':
                radius=rng.uniform(17,23) if i%5==0 else rng.uniform(25,42)
                base_z=103+rng.uniform(-3,4)
                speed=rng.uniform(85,110)
            elif group=='middle':
                radius=rng.uniform(19,47)
                base_z=33+rng.uniform(-5,8)
                speed=rng.uniform(67,95)
            else:
                radius=rng.uniform(27,49)
                base_z=10+rng.uniform(-3,5)
                speed=rng.uniform(40,63)
            particles.append((group,birth,lifetime,angle,radius,base_z,speed,rng.uniform(6,12)))
    # Remove five lateral lower-body emitters; retain every central emitter.
    lateral=sorted((i for i,p in enumerate(particles) if p[0]!='upper' and abs(p[4]*math.cos(p[3]))>31),
                   key=lambda i:abs(particles[i][4]*math.cos(particles[i][3])),reverse=True)
    omitted=set(lateral[:5])
    return [p for i,p in enumerate(particles) if i not in omitted]

def sample(age,frame_class):
    frame=frame_class()
    if age<0 or age>=DURATION:return frame
    for region,begin,end,bands in [(0,0.,.8,2),(1,.2,.9,2),(2,.2,.9,3)]:
        fade=smooth(begin,begin+.2,age)*(1-smooth(end-.15,end,age))
        if fade<=.001:continue
        for band in range(bands):
            base_width=(.25 if band==0 else .66) if region<2 else (.40,.62,.30)[band]
            count=64
            spin=age*(3.6 if region==0 else -3.)+band*1.7
            for i in range(count):
                a=i*math.tau/count;b=(i+1)*math.tau/count
                cut=gap((a+b)*.5) if region>0 else 1.
                hot=(.5+.5*math.cos(a-spin))**14
                sheen=(.5+.5*math.sin(a*3-spin*1.4))**4
                strength=fade*cut*(.30+.60*hot+.10*sheen)
                if strength<.002:continue
                width=base_width*(1+.6*hot)*math.sqrt(strength)
                frame.beams.append((path(region,band,a,age),path(region,band,b,age),width))
            for j in range(3):
                a=spin+j*math.tau/3
                cut=gap(a) if region>0 else 1.
                frame.glow(path(region,band,a,age),11 if region<2 else 9,fade*cut*.7)
    particles=particle_seeds()
    for i,(group,birth,lifetime,angle,radius,base_z,speed,size) in enumerate(particles):
        if not birth<age<birth+lifetime:continue
        t=age-birth;u=t/lifetime
        angle+=t*.12
        z=base_z+t*speed
        pos=(radius*math.cos(angle),radius*.76*math.sin(angle),z)
        spatial_fade=1.
        if group=='upper':
            limit=upper_end_height(radius)
            spatial_fade=1-smooth(limit-5.,limit+1.5,z)
        fade=smooth(0,.07,t)*(1-smooth(.6,1,u))*spatial_fade
        if fade>.001:
            # Retain reference dimensions; provide a separate fade weight to the renderer.
            frame.stars.append((pos,size,fade))
    return frame

def validate(frame_class):
    max_beams=max_motes=0
    for i in range(171):
        age=i/120;frame=sample(age,frame_class)
        max_beams=max(max_beams,len(frame.beams));max_motes=max(max_motes,len(frame.stars))
        assert len(frame.beams)<=MAX_BEAMS and len(frame.stars)<=MAX_CARDS
        if age<.3:assert not frame.stars
        if age>=.8:assert all(a[2]<45 for a,b,w in frame.beams)
        if age>=.9:assert not frame.beams
        for a,b,w in frame.beams:
            assert w>0 and min(a[2],b[2])>=0
            assert all(math.isfinite(x) for x in (*a,*b,w))
        for pos,size,opacity in frame.stars:
            assert 6<=size<=12 and 0<opacity<=1
    assert not sample(DURATION,frame_class).stars
    for region in (1,2):
        assert gap(math.pi/2)==0 and gap(-math.pi/2)==0 and gap(0)==1
        for i in range(101):
            p=path(region,0,i/100*math.tau,.5)
            assert math.hypot(p[0],p[1]/.76)<=50.001
    return {'duration':DURATION,'upper_ring':[0,.2,.8],'lower_rings':[.2,.4,.9],
        'motes_start':.3,'particle_shape':'unchanged','lower_tracks':3,
        'front_back_gaps':True,'max_beams':max_beams,'max_motes':max_motes,
        'upper_envelope':'radial height limit, 5 cm soft fade, no inward attraction',
        'lateral_emitters_removed':5,'particle_opacity':.72,'speed_changed':False}

