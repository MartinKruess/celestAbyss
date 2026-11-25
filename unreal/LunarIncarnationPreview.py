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
    mat, new = material("M_LunarIncarnationTrail", u.BlendMode.BLEND_ADDITIVE, REVIEW)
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
float star = 1.+Layers.b*.35*sin(Age*4.+UV.x*27.);
float filament = Layers.b > .4 && Layers.b < .6 ? exp(-5.*max(0.,behind)) : 1.;
return (tint*(.12*profile+1.9*pow(profile,3.))+hot*head*profile*3.)
    *reveal*Layers.g*star*filament*(1.-smoothstep(5.05,5.8,Age));
""", {"Age":clock, "UV":uv, "Layers":layers})
        output(glow, u.MaterialProperty.MP_EMISSIVE_COLOR)
        one = expression(mat, u.MaterialExpressionConstant, 300, 350, r=1.)
        output(one, u.MaterialProperty.MP_OPACITY)
        EDIT.recompile_material(mat)
    return mat


class LunarPreview:
    def __init__(self, actors, origin):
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
        trace(circle(118,3),lambda t:2.6,0,1.35)
        trace(circle(125,3),lambda t:1.,.12,1.47,strength=.65)
        for i in range(8):
            angle = math.tau*(i+.5)/8
            def glyph(t):
                a = angle+(.13+.74*t)*math.tau
                return V(105*math.cos(angle)+6*math.cos(a),105*math.sin(angle)+6*math.sin(a),3.2)
            trace(glyph,lambda t:.1+2*math.sin(math.pi*t),.14+1.35*i/8,.4+1.35*i/8,count=26)
        def spiral(t):
            a = math.tau*t*1.5
            radius = 118-61*t-23*math.sin(math.pi*t)**2
            return V(radius*math.cos(a),radius*math.sin(a),3+172*t)
        trace(spiral,lambda t:2.8+1.3*math.sin(math.pi*t),1.35,3.35,face)
        trace(lambda t:spiral(t)+V(0,0,4*math.sin(math.pi*t)**2),
              lambda t:1.05,1.42,3.42,face,strength=.58)
        trace(lambda t:circle(57,175)(t+.5),lambda t:1.8,3.35,4.)
        # From the rim, an ascending filament leads directly into the first horn.
        trace(lambda t:V(-57+41*t*t,10*math.sin(math.pi*t),175+45*t),
              lambda t:.9,4.,4.19,face,count=24,star=.5)
        def moon(t):
            a=math.radians(130+230*t)
            return V(25*math.cos(a),0,201+25*math.sin(a))
        trace(moon,lambda t:.12+7.5*math.sin(math.pi*t)**1.35,4.19,4.85,face,count=86)
        trace(circle(59,2.5),lambda t:7.,.23,1.14,cool=1.,strength=.32)
        rng=random.Random(206)
        for _ in range(68):
            t=rng.random()
            p=spiral(t)+V(rng.uniform(-14,14),rng.uniform(-14,14),rng.uniform(-8,9))
            size=rng.uniform(1.2,4.3)
            at=1.27+2*t+rng.uniform(-.14,.2)
            for axis in (V(.69,0,0),V(0,0,1)):
                ribbon([p-axis*size,p,p+axis*size],[.04,size*.22,.04],[at]*3,face,
                       cool=float(rng.random()<.18),strength=.9,star=1.)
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
        model=actors.spawn_actor_from_class(u.SkeletalMeshActor,origin+V(77,15,12))
        model.set_actor_label("Lunare Inkarnation – liegendes Ziel")
        model.skeletal_mesh_component.set_skeletal_mesh_asset(u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"))
        model.set_actor_rotation(u.Rotator(roll=-90,yaw=-78),False)

    def update(self, age):
        self.clock.set_scalar_parameter_value("Age",age)
