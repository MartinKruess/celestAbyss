"""Geometry and procedural material details for the close-view arrow."""
import math

PALETTE={
    'Wood':((.16,.055,.018),0,.4),
    'Steel':((.53,.60,.66),1,.22),
    'DarkSteel':((.13,.19,.23),1,.32),
    'Nock':((.025,.014,.009),0,.7),
    'Binding':((.49,.29,.09),.85,.29),
    'FeatherTeal':((.012,.12,.13),0,.56),
    'FeatherIvory':((.65,.54,.31),0,.6),
}

def build(face,cylinder):
    def tube(points,radius,material,sides=6):
        rings=[]
        for i,p in enumerate(points):
            before,after=points[max(0,i-1)],points[min(i+1,len(points)-1)]
            axis=[after[j]-before[j] for j in range(3)]
            length=math.sqrt(sum(v*v for v in axis));axis=[v/length for v in axis]
            ref=(0,0,1) if abs(axis[2])<.9 else (0,1,0)
            u=[axis[1]*ref[2]-axis[2]*ref[1],axis[2]*ref[0]-axis[0]*ref[2],axis[0]*ref[1]-axis[1]*ref[0]]
            length=math.sqrt(sum(v*v for v in u));u=[v/length for v in u]
            v=[axis[1]*u[2]-axis[2]*u[1],axis[2]*u[0]-axis[0]*u[2],axis[0]*u[1]-axis[1]*u[0]]
            rings.append([tuple(p[j]+radius*(u[j]*math.cos(k*2*math.pi/sides)+v[j]*math.sin(k*2*math.pi/sides)) for j in range(3)) for k in range(sides)])
        # Tube winding is checked against radial direction to avoid dark seams.
        for i in range(len(rings)-1):
            for k in range(sides):
                a,b,c,d=rings[i][k],rings[i][(k+1)%sides],rings[i+1][(k+1)%sides],rings[i+1][k]
                u=[b[j]-a[j] for j in range(3)];v=[c[j]-a[j] for j in range(3)]
                n=[u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]]
                center=[(points[i][j]+points[i+1][j])/2 for j in range(3)]
                radial=[(a[j]+b[j]+c[j]+d[j])/4-center[j] for j in range(3)]
                if sum(n[j]*radial[j] for j in range(3))<0:
                    face([d,c,b,a],material)
                else:
                    face([a,b,c,d],material)
    def ring(x,r,width,material):
        cylinder(x-width/2,x+width/2,r,material,32)
        cylinder(x-width/2-.05,x-width/2,r-.04,material,32,end_radius=r)
        cylinder(x+width/2,x+width/2+.05,r,material,32,end_radius=r-.04)

    cylinder(1.2,70.6,.39,'Wood',32,end_radius=.34)
    cylinder(.95,2.0,.47,'DarkSteel',24,end_radius=.41)
    # Two horn prongs form a real open string notch rather than a solid cap.
    # Rear-most half of the nock is split on the Y axis.
    limit=math.acos(.13/.47)
    for center in [0,math.pi]:
        profile=[(.47*math.cos(center-limit+i*2*limit/12),.47*math.sin(center-limit+i*2*limit/12)) for i in range(13)]
        for i in range(1,len(profile)-1):
            p=[(0,*profile[0]),(0,*profile[i+1]),(0,*profile[i])]
            face(p,'DarkSteel')
            face([(.96,*profile[0]),(.96,*profile[i]),(.96,*profile[i+1])],'DarkSteel')
        for i in range(len(profile)):
            a,b=profile[i],profile[(i+1)%len(profile)]
            face([(0,*a),(0,*b),(.96,*b),(.96,*a)],'DarkSteel')
    # Fine bronze collars and raised thread wrapping at both feather ends.
    for x in [2.25,3.35,18.45,19.2,67.6,69.2]:ring(x,.44,.16,'Binding')
    for start,turns in [(2.6,4),(18.6,3),(67.8,4)]:
        points=[]
        for i in range(turns*18+1):
            a=i*2*math.pi/18
            points.append((start+i*.022,.414*math.cos(a),.414*math.sin(a)))
        tube(points,.032,'Nock',5)
    cylinder(69.35,72.4,.45,'DarkSteel',32,end_radius=.31)
    ring(70.0,.47,.14,'Binding')
    ring(71.2,.37,.10,'Binding')

    # Layered, double-bevel broadhead with a distinct dark central ridge.
    outline=[(80,0,0),(73.0,1.75,0),(71.6,.58,0),(70.9,0,0),(71.6,-.58,0),(73.0,-1.75,0)]
    inside=[(79.35,0,.065),(73.1,1.36,.10),(71.85,.46,.10),(71.4,0,.10),(71.85,-.46,.10),(73.1,-1.36,.10)]
    for sign in [1,-1]:
        ridge=(73.65,0,.31*sign)
        inner=[(x,y,z*sign) for x,y,z in inside]
        for i in range(6):
            j=(i+1)%6
            p=[outline[i],outline[j],inner[j],inner[i]]
            face(p if sign==1 else list(reversed(p)),'Steel')
            p=[ridge,inner[i],inner[j]]
            face(p if sign==1 else list(reversed(p)),'DarkSteel')
        # A slim inlaid bronze chevron near the shoulder on each blade face.
        for side in [-1,1]:
            face([(72.45,side*.40,.23*sign),(73.6,side*.13,.325*sign),(73.65,side*.18,.325*sign),(72.5,side*.45,.23*sign)] if sign==1 else [(72.5,side*.45,.23*sign),(73.65,side*.18,.325*sign),(73.6,side*.13,.325*sign),(72.45,side*.40,.23*sign)],'Binding')

    # Curved vanes with a rounded, subtly irregular trimmed silhouette.
    count=22
    for feather in range(3):
        angle=feather*2*math.pi/3+math.pi/6
        material='FeatherIvory' if feather==0 else 'FeatherTeal'
        def point(x,r,t):
            sweep=.10*math.sin((x-4)/14*math.pi)*(r-.4)
            return (x,r*math.cos(angle)-(t+sweep)*math.sin(angle),r*math.sin(angle)+(t+sweep)*math.cos(angle))
        def outer(t):
            return .41+2.10*max(0,math.sin(math.pi*t))**.48*(1-.20*t)+.026*math.sin(t*math.pi*18)
        for i in range(count):
            t0,t1=i/count,(i+1)/count
            x0,x1=4.0+14*t0,4.0+14*t1
            for j in range(3):
                r0,r1=j/3,(j+1)/3
                coords=[(x0,.4+(outer(t0)-.4)*r0),(x1,.4+(outer(t1)-.4)*r0),(x1,.4+(outer(t1)-.4)*r1),(x0,.4+(outer(t0)-.4)*r1)]
                uvs=[(t0,r0),(t1,r0),(t1,r1),(t0,r1)]
                for sign in [1,-1]:
                    p=[point(x,r,.035*sign) for x,r in coords]
                    face(p if sign==1 else list(reversed(p)),material,uvs=uvs if sign==1 else list(reversed(uvs)))
            face([point(x0,outer(t0),.035),point(x0,outer(t0),-.035),point(x1,outer(t1),-.035),point(x1,outer(t1),.035)],material)
        # Raised pale quill and minute barb grooves remain visible in close view.
        tube([point(4+i*14/20,.43,.06) for i in range(21)],.045,'Binding',6)
        for i in range(18):
            t=.07+i*.047
            x=4+14*t
            tip_t=min(.98,t+.08)
            for sign in [-1,1]:
                tube([point(x,.48,.047*sign),point(x+.55,.4+(outer(t)-.4)*.53,.047*sign),point(4+14*tip_t,outer(tip_t)-.08,.047*sign)],.011,'Nock',4)

def detail_material(unreal,material,key):
    if key not in ['Wood','FeatherTeal','FeatherIvory','Steel','DarkSteel']:
        return
    edit=unreal.MaterialEditingLibrary
    uv=edit.create_material_expression(material,unreal.MaterialExpressionTextureCoordinate,-850,-200)
    node=edit.create_material_expression(material,unreal.MaterialExpressionCustom,-600,-200)
    node.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    pin=unreal.CustomInput();pin.set_editor_property('input_name','UV');node.set_editor_property('inputs',[pin])
    if key=='Wood':
        code='''float g=sin(UV.y*105.+sin(UV.x*13.)*1.1+sin(UV.x*37.+UV.y*8.)*.38);
float pores=pow(abs(sin(UV.y*290.+sin(UV.x*9.)*2.)),18.);
float v=saturate(.5+g*.20-pores*.18+sin(UV.y*33.+UV.x*4.)*.12);
return lerp(float3(.045,.012,.004),float3(.22,.095,.027),v);'''
    elif key.startswith('Feather'):
        base='float3(.015,.105,.12)' if key=='FeatherTeal' else 'float3(.58,.46,.26)'
        code='''float barbs=.5+.5*sin(UV.x*240.-UV.y*58.);
float tips=smoothstep(.75,1.,UV.y)*.40;
float3 base=BASE;
return lerp(base*(.70+.30*barbs),float3(.72,.59,.34),tips);'''.replace('BASE',base)
    else:
        base='float3(.48,.55,.62)' if key=='Steel' else 'float3(.12,.18,.22)'
        code='return '+base+'*(.94+.06*sin(UV.y*410.+UV.x*7.));'
    node.set_editor_property('code',code)
    if not edit.connect_material_expressions(uv,'',node,'UV') or not edit.connect_material_property(node,'',unreal.MaterialProperty.MP_BASE_COLOR):
        raise RuntimeError('Could not connect arrow detail shader '+key)
