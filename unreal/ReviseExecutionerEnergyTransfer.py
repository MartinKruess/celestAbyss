"""Revise the Henker energy transfer in the existing editable review sequence."""
import math
from pathlib import Path
import json
import random
import unreal as u

seq = u.LevelSequenceEditorBlueprintLibrary
sequence = seq.get_current_level_sequence()
name = "ZornDesHenkers_TiefesAusholen"
folder = f"/Game/Combat/Animations/CrystalGreataxe/{name}"
assert sequence and sequence.get_path_name().startswith(f"{folder}/LS_")
root = Path(__file__).resolve().parents[1]
report = json.loads((root / "unreal/AnimationWork/CrystalGreataxe" / name / "review.json").read_text())
hit = report["impactFrame"]
end = report["frames"] + 1
x, y, _ = report["contactCm"]
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
by_label = {a.get_actor_label(): a for a in actors.get_all_level_actors()}
axe, aura = by_label["234 Kristallaxt"], by_label["234 Waffen-Aura"]
assets = u.EditorAssetLibrary
lib = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
V = u.Vector
unit = u.MovieSceneTimeUnit.DISPLAY_RATE
zero = (0., 0., 0.)
hidden = (.0001,) * 3
plane = u.load_asset("/Engine/BasicShapes/Plane")

def surface(name, code, blend, output=u.MaterialProperty.MP_EMISSIVE_COLOR, opacity=None):
    path = f"{folder}/{name}"
    if assets.does_asset_exist(path):
        return u.load_asset(path)
    mat = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("blend_mode", blend)
    mat.set_editor_property("two_sided", True)
    uv = lib.create_material_expression(mat, u.MaterialExpressionTextureCoordinate, -420, 0)
    time = lib.create_material_expression(mat, u.MaterialExpressionTime, -420, 130)
    for i, (channel, hlsl) in enumerate([(output,code)] + ([(u.MaterialProperty.MP_OPACITY,opacity)] if opacity else [])):
        node = lib.create_material_expression(mat, u.MaterialExpressionCustom, -180, 160*i)
        inputs = []
        for key in ("UV", "Clock"):
            item = u.CustomInput()
            item.set_editor_property("input_name", key)
            inputs.append(item)
        node.set_editor_property("inputs", inputs)
        node.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT1
                                 if channel == u.MaterialProperty.MP_OPACITY else u.CustomMaterialOutputType.CMOT_FLOAT3)
        node.set_editor_property("code", hlsl)
        assert lib.connect_material_expressions(uv, "", node, "UV")
        assert lib.connect_material_expressions(time, "", node, "Clock")
        assert lib.connect_material_property(node, "", channel)
    lib.recompile_material(mat)
    assert assets.save_loaded_asset(mat, False)
    return mat

def keys(section, poses):
    channels = section.get_all_channels()
    for frame, pos, rot, scale in poses:
        for channel,value in zip(channels, (*pos,*rot,*scale), strict=True):
            channel.add_key(u.FrameNumber(frame),float(value),0.,unit,u.MovieSceneKeyInterpolation.LINEAR)

if __name__ == "__main__":
    soft = surface("M_Henker_WeicherSchleier", """
    float taper = pow(saturate(sin(UV.x*3.14159)),1.6);
    float d = UV.y-.5 + .06*sin(UV.x*8.0-Clock*2.2);
    float soft = exp(-21.0*d*d) * pow(saturate(1-2*abs(UV.y-.5)),1.2);
    float drift = .74 + .26*sin(UV.x*10+UV.y*6-Clock*3.4);
    return float3(.66,.025,.047)*taper*soft*drift;
    """, u.BlendMode.BLEND_ADDITIVE)
    flow = surface("M_Henker_Energieabfluss", """
    float taper = pow(saturate(sin(UV.x*3.14159)),1.15);
    float y = UV.y-.5 + .13*sin(UV.x*10-Clock*3.2);
    float fog = exp(-20*y*y) * saturate(1-2*abs(UV.y-.5));
    float fold = .38+.62*pow(.5+.5*sin(UV.x*16+UV.y*8-Clock*5),2);
    return (float3(2.35,.081,.038)*fold+float3(.49,.015,.055))*fog*taper;
    """, u.BlendMode.BLEND_ADDITIVE)
    bowl = surface("M_Henker_Einschlagmulde", """
    float2 p = UV*2-1;
    float r = length(p);
    float a = atan2(p.y,p.x);
    float lip = exp(-125*pow(r-.77-.035*sin(a*5),2));
    float grit = .014*sin(76*p.x+sin(43*p.y)*2)*sin(68*p.y);
    float3 soil = lerp(float3(.031,.023,.019),float3(.13,.107,.088),saturate(r));
    return soil + grit + lip*(.028+.025*p.y);
    """, u.BlendMode.BLEND_TRANSLUCENT, opacity="""
    float2 p = UV*2-1;
    float a = atan2(p.y,p.x);
    float r = length(p) + .039*sin(a*5+.3) + .026*sin(a*9);
    return (1-smoothstep(.75,.99,r))*.95;
    """)

    def motion(actor, poses):
        binding = sequence.add_possessable(actor)
        section = binding.add_track(u.MovieScene3DTransformTrack).add_section()
        section.set_range(0,end)
        section.set_editor_property("use_quaternion_interpolation", True)
        keys(section,poses)

    def static(label, mesh, material, poses):
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, V(0,0,-60))
        actor.set_actor_label("234 VFX "+label)
        c = actor.static_mesh_component
        c.set_static_mesh(mesh)
        c.set_mobility(u.ComponentMobility.MOVABLE)
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        c.set_cast_shadow(False)
        for slot in range(c.get_num_materials()):
            c.set_material(slot,material)
        motion(actor,poses)

    def hide_old(binding):
        for section in binding.get_tracks()[0].get_sections():
            for channel in section.get_all_channels()[6:9]:
                for key in channel.get_keys():
                    key.set_value(.0001)

    blade = axe.static_mesh_component
    index = blade.get_material_index("Edge")
    blade.set_material(index, blade.get_editor_property("static_mesh").get_material(index))
    for actor in actors.get_all_level_actors():
        if actor.get_actor_label() == "234 VFX Schneidenschleier":
            actor.static_mesh_component.set_material(0, soft)
    for binding in sequence.get_bindings():
        label = binding.get_name()
        if label in ("234 VFX Riss","234 VFX Glut am Boden","234 VFX Glut in der Luft","234 VFX Steinsplitter"):
            hide_old(binding)

    # The attached shell becomes occluded by the weapon as it contracts after contact.
    motion(aura, [(0,zero,zero,hidden),(29,zero,zero,hidden),(30,zero,zero,(1.,)*3),
                  (hit,zero,zero,(1.,)*3),(hit+4,zero,zero,(.975,)*3),
                  (hit+9,zero,zero,(.88,)*3),(hit+10,zero,zero,hidden)])

    p = (x,y,.22)
    static("Flache Einschlagmulde",plane,bowl,[(0,p,zero,hidden),(hit-1,p,zero,hidden),
        (hit,p,zero,(.57,.40,1)),(hit+5,p,zero,(.73,.52,1)),(end-1,p,zero,(.73,.52,1))])

    rng = random.Random(234)
    for i in range(9):
        angle = (i/9)*math.tau + rng.uniform(-.23,.23)
        dx,dy = math.cos(angle),math.sin(angle)
        reach = rng.uniform(23.,42.)
        lift = rng.uniform(16.,38.)
        r = (rng.uniform(28.,62.),rng.uniform(-23.,23.),math.degrees(angle))
        floor_r = (0.,0.,r[2])
        initial = (x+dx*4,y+dy*4,1.7)
        ground = (x+dx*reach,y+dy*reach,1.7)
        mid = (x+dx*reach*.55,y+dy*reach*.55,5.+lift*.28)
        air = (x+dx*(reach+9),y+dy*(reach+9),lift)
        start = hit+i%3
        static("Energieabfluss",plane,flow,[(0,initial,floor_r,hidden),(start-1,initial,floor_r,hidden),
            (start,initial,floor_r,(.13,.075,1)),(start+4,mid,floor_r,(.35,.14,1)),
            (start+9,ground,floor_r,(.28,.095,1)),(start+16,ground,floor_r,hidden)])
        static("Aufsteigender Schleier",plane,flow,[(0,initial,r,hidden),(start+1,initial,r,hidden),
            (start+5,mid,r,(.23,.095,1)),(start+11,air,r,(.34,.11,1)),
            (start+23,(air[0]+dx*9,air[1]+dy*9,air[2]+17),r,hidden)])

    stone = u.load_asset("/Game/Combat/Animations/CrystalGreataxe/Schmetterschlag/M_Bruchkante_Bruch")
    assert stone
    for i in range(9):
        fragment = u.load_asset(f"/Game/Combat/Animations/CrystalGreataxe/Erdbrecher/Boden/SM_Erdbrecher_Platte_{i:02d}")
        assert fragment
        angle = math.tau*i/9 + rng.uniform(-.36,.36)
        distance = rng.uniform(19.,49.)
        dx,dy = math.cos(angle)*distance,math.sin(angle)*distance
        start = hit+i%4
        duration = rng.randrange(15,23)
        height = rng.uniform(8.,21.)
        size = (.052,.085,.144,.068,.105,.057,.117,.076,.090)[i]
        p = (x,y,1.3)
        spin = tuple(rng.uniform(-145.,145.) for _ in range(3))
        poses = [(0,p,zero,hidden),(start-1,p,zero,hidden)]
        for step in range(duration+1):
            t = step/duration
            poses.append((start+step,(x+dx*t,y+dy*t,1.3+4*height*t*(1-t)),
                          tuple(v*t for v in spin),(size,)*3))
        poses.append((end-1,(x+dx,y+dy,1.3),spin,(size,)*3))
        static("Bruchstein",fragment,stone,poses)

    seq.set_current_time(hit+6)
    seq.force_update()
    assert assets.save_loaded_asset(sequence,False)
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level()
    u.log("HENKER_ENERGY_TRANSFER_READY")

