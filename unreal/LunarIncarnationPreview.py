"""Editor study for the travelling gold light of Lunar Incarnation (206)."""
import math
import random
import unreal as u

from HealerIceReviewMaterials import EDIT, REVIEW, connect, expression, material, output
from IceLanceFacetMaterials import shader
from LightSwordPreview import HOLY_GOLD_CORE, HOLY_GOLD_HIGHLIGHT

FINISH = 5.8
V = u.Vector


def path_material():
    mat, new = material("M_LunarRisingGold", u.BlendMode.BLEND_ADDITIVE, REVIEW)
    if new:
        mat.set_editor_property("two_sided", True)
        mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
        uv = expression(mat, u.MaterialExpressionTextureCoordinate, -600, 0)
        clock = expression(mat, u.MaterialExpressionScalarParameter, -600, 120,
                           parameter_name="Age", default_value=0.)
        layers = expression(mat, u.MaterialExpressionVertexColor, -600, 250)
        glow = shader(mat, f"""
float behind = Age - UV.x;
float reveal = smoothstep(-.025,.025,behind);
float head = exp(-abs(behind)*13.);
float profile = saturate(1.-abs(UV.y));
float3 tint = lerp(float3{HOLY_GOLD_CORE},float3(.33,.30,1.3),Layers.r);
float3 hot = lerp(float3{HOLY_GOLD_HIGHLIGHT},float3(.79,.74,1.7),Layers.r);
float life = saturate(behind/(1.15+.6*frac(UV.x*4.21)));
float particle = step(.9,Layers.b);
float wink = .76+.24*cos(17.*behind+UV.x*19.);
float star = lerp(1.,sin(life*3.14159)*wink,particle);
float glyph = step(.42,Layers.b)*(1.-particle);
float glint = glyph*(.22+.78*pow(saturate(cos(3.7*Age+UV.x*9.)),12.));
return (tint*(.15*profile+1.85*pow(profile,3.))+hot*profile*(head*2.+glint))
    *reveal*Layers.g*star*(1.-smoothstep(5.05,5.8,Age));
""", {"Age":clock, "UV":uv, "Layers":layers})
        output(glow, u.MaterialProperty.MP_EMISSIVE_COLOR)
        drift = shader(mat, """
float t=clamp(Age-UV.x,0.,1.75);
float seed=UV.x*37.;
return step(.9,Layers.b)*float3(5.*(sin(seed+t*2.)-sin(seed)),
    6.*(cos(seed+t*1.4)-cos(seed)),t*(29.+22.*frac(seed)));
""", {"Age":clock, "UV":uv, "Layers":layers})
        output(drift, u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
        one = expression(mat, u.MaterialExpressionConstant, 300, 350, r=1.)
        output(one, u.MaterialProperty.MP_OPACITY)
        EDIT.recompile_material(mat)
    return mat


def moon_object(actors, origin):
    """Closed, almond-section crescent with two tapered horns."""
    actor = actors.spawn_actor_from_class(u.DynamicMeshActor, origin + V(0,0,203))
    actor.set_actor_label("Lunare Inkarnation – schwebende Mondsichel")
    component = actor.get_dynamic_mesh_component()
    component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    points, faces = [], []
    segments, sides = 64, 12
    for i in range(segments + 1):
        t = i / segments
        a = math.radians(132 + 237*t)
        thickness = math.sin(math.pi*t)**1.25
        for j in range(1 if i in (0,segments) else sides):
            theta = math.tau*j/sides
            r = 26 + 7.3*thickness*math.cos(theta)
            points.append(V(r*math.cos(a), 5.7*thickness*math.sin(theta), r*math.sin(a)))
    for j in range(sides):
        k = (j+1)%sides
        faces.append(u.IntVector(0,1+k,1+j))
        for i in range(segments-2):
            start = 1+i*sides
            a,b = start+j,start+k
            faces.extend((u.IntVector(a,b,b+sides),u.IntVector(a,b+sides,a+sides)))
        last = len(points)-1-sides
        faces.append(u.IntVector(last+j,last+k,len(points)-1))
    buffers = u.GeometryScriptSimpleMeshBuffers()
    buffers.vertices,buffers.triangles = points,faces
    mesh = component.get_dynamic_mesh()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh,buffers)
    u.GeometryScript_Normals.set_per_vertex_normals(mesh)
    mat, new = material("M_LunarMoonPearl",u.BlendMode.BLEND_OPAQUE,REVIEW)
    if new:
        mat.set_editor_property("two_sided",True)
        pearl = expression(mat,u.MaterialExpressionConstant3Vector,-450,0,
                           constant=u.LinearColor(.97,.72,.38,1))
        output(pearl,u.MaterialProperty.MP_BASE_COLOR)
        power = expression(mat,u.MaterialExpressionScalarParameter,-450,180,
                           parameter_name="Radiance",default_value=1.)
        light = expression(mat,u.MaterialExpressionMultiply,-180,0)
        connect(pearl,light,"A")
        connect(power,light,"B")
        output(light,u.MaterialProperty.MP_EMISSIVE_COLOR)
        EDIT.recompile_material(mat)
    component.set_material(0,mat)
    return actor, component.create_dynamic_material_instance(0)


def moon_values(age):
    appear=min(1.,max(0.,age/.48))
    fade=min(1.,max(0.,(FINISH-age)/.65))
    pulse=math.exp(-((age-3.98)/.23)**2)
    return .001+.999*appear*fade, (.82+.85*pulse)*appear*fade


class LunarPreview:
    def __init__(self, actors, origin, authoring=False):
        if authoring:
            self.build_geometry(actors,origin)
        else:
            parts = []
            for name,z in (("SM_LunarTrails",0),("SM_LunarMoon",203)):
                actor=actors.spawn_actor_from_class(u.StaticMeshActor,origin+V(0,0,z))
                actor.set_actor_label("Lunare Inkarnation – "+name)
                component=actor.static_mesh_component
                component.set_mobility(u.ComponentMobility.MOVABLE)
                mesh=u.load_asset("/Game/Combat/VFX/HealerSkills/"+name)
                assert mesh,name
                component.set_static_mesh(mesh)
                component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
                component.set_cast_shadow(False)
                parts.append((actor,component.create_dynamic_material_instance(0)))
            (self.actor,self.clock),(self.moon,self.moon_light)=parts
        model=actors.spawn_actor_from_class(u.SkeletalMeshActor,origin+V(77,15,12))
        model.set_actor_label("Lunare Inkarnation – liegendes Ziel")
        model.skeletal_mesh_component.set_skeletal_mesh_asset(u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"))
        model.set_actor_rotation(u.Rotator(roll=-90,yaw=-78),False)

    def build_geometry(self, actors, origin):
        self.actor = actors.spawn_actor_from_class(u.DynamicMeshActor, origin)
        self.actor.set_actor_label("Lunare Inkarnation – goldene Lichtbahn")
        component = self.actor.get_dynamic_mesh_component()
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        vertices, uvs, colors, tris = [], [], [], []
        # UV.x stores the arrival time at each point, interpolated on the GPU.
        def ribbon(points, widths, times, plane=V(0,0,1), cool=0., strength=1., star=0.):
            first = len(vertices)
            for i, point in enumerate(points):
                tangent = points[min(i+1,len(points)-1)] - points[max(0,i-1)]
                axis = tangent.cross(plane)
                axis = axis * (widths[i] / max(.00001, axis.length()))
                for side in (-1,0,1):
                    vertices.append(point + axis*side)
                    uvs.append(u.Vector2D(times[i], side))
                    colors.append(u.LinearColor(cool,strength,star,1))
                n = first+3*i
                if i:
                    for k in (n,n+1):
                        tris.extend((u.IntVector(k-3,k,k-2),u.IntVector(k-2,k,k+1)))

        def trace(curve, width, start, end, plane=V(0,0,1), count=128, **style):
            ts = [i/count for i in range(count+1)]
            ribbon([curve(t) for t in ts], [width(t) for t in ts],
                   [start+(end-start)*t for t in ts], plane, **style)

        def circle(radius, z, turns=1.):
            return lambda t: V(radius*math.cos(math.tau*t*turns),radius*math.sin(math.tau*t*turns),z)

        face = V(0,-1,.25)
        self.moon,self.moon_light = moon_object(actors,origin)
        trace(circle(118,3),lambda t:2.1,.65,1.95)
        trace(circle(118,3.1),lambda t:7.4,.65,1.95,strength=.15)
        trace(circle(125,3),lambda t:1.,.78,2.08,strength=.65)
        for i in range(8):
            angle = math.tau*(i+.5)/8
            def glyph(t):
                a = angle+(.13+.74*t)*math.tau
                return V(104*math.cos(angle)+7*math.cos(a),104*math.sin(angle)+7*math.sin(a),3.2)
            start = .75+1.3*(i+.5)/8
            for width, strength in ((2.7,1.),(6.,.19)):
                trace(glyph,lambda t:.08+width*math.sin(math.pi*t),start,start+.16,
                      count=32,strength=strength,star=.6)

        # Three differently paced paths leave the rim and meet the lower moon.
        for i,(phase,turns,start,end,width) in enumerate((
                (0.,1.16,1.95,3.9,2.5),(2.28,.98,2.23,4.30,1.6),(4.12,1.08,2.52,4.69,1.25))):
            def spiral(t):
                a = phase+math.tau*turns*t
                radius = 117*(1-t)**.84
                return V(radius*math.cos(a),radius*math.sin(a),3+174*t)
            trace(spiral,lambda t:width*(1.-.57*t),start,end,face,strength=1.-.16*i)
            trace(spiral,lambda t:3.2*width*(1.-.57*t),start,end,face,strength=.12)
        trace(circle(59,2.5),lambda t:9.,.08,.65,cool=1.,strength=.26)
        rng=random.Random(206)
        for i in range(145):
            angle=rng.uniform(0,math.tau)
            cool=i%5==0
            radius=rng.uniform(18,56) if cool else rng.uniform(111,126)
            p=V(radius*math.cos(angle),radius*math.sin(angle),rng.uniform(3,8))
            at=(.18 if cool else .65+1.3*angle/math.tau)+rng.uniform(0,2.95)
            size=rng.uniform(.8,3.2)
            for axis in (V(.78,0,0),V(0,0,1),V(0,.78,0)):
                ribbon([p-axis*size,p,p+axis*size],[.03,size*.27,.03],[at]*3,
                       V(1,0,0) if axis.y else face,cool=float(cool),strength=.98,star=1.)
        for _ in range(20):
            x,y=rng.uniform(-39,39),rng.uniform(-28,28)
            height=rng.uniform(45,188)
            trace(lambda t:V(x,y,3+height*t),lambda t:.15+1.4*math.sin(math.pi*t),
                  .7+rng.random()*.5,3.4,face,count=16,cool=.78,strength=.12)
        buffers=u.GeometryScriptSimpleMeshBuffers()
        buffers.vertices,buffers.triangles,buffers.uv0,buffers.vertex_colors=vertices,tris,uvs,colors
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(component.get_dynamic_mesh(),buffers)
        component.set_material(0,path_material())
        self.clock=component.create_dynamic_material_instance(0)
    def update(self, age):
        self.clock.set_scalar_parameter_value("Age",age)
        size,radiance=moon_values(age)
        self.moon.set_is_temporarily_hidden_in_editor(size<=.001)
        self.moon.set_actor_scale3d(V(1,1,1)*size)
        self.moon_light.set_scalar_parameter_value("Radiance",radiance)
