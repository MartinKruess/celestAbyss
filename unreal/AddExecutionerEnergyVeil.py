"""Add a short cutting veil and dispersing impact energy to the active Henker review."""
import json
import math
from pathlib import Path
import unreal as u

root = Path(__file__).resolve().parents[1]
name = "ZornDesHenkers_TiefesAusholen"
folder = f"/Game/Combat/Animations/CrystalGreataxe/{name}"
review = json.loads((root / "unreal/AnimationWork/CrystalGreataxe" / name / "review.json").read_text())
seq = u.LevelSequenceEditorBlueprintLibrary
sequence = seq.get_current_level_sequence()
assert sequence and sequence.get_path_name().startswith(f"{folder}/LS_"), "Open the Henker sequence first"
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
axe = next(a for a in actors.get_all_level_actors() if a.get_actor_label() == "234 Kristallaxt")
blade = axe.static_mesh_component
edge = blade.get_material_index("Edge")
assert edge >= 0
V, R = u.Vector, u.Rotator
fps, hit, stop = review["fps"], review["impactFrame"], review["frames"] + 1
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.MaterialEditingLibrary

def material(name, code, additive=True):
    path = f"{folder}/{name}"
    if assets.does_asset_exist(path):
        return u.load_asset(path)
    mat = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)
    if additive:
        mat.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE)
    uv = lib.create_material_expression(mat, u.MaterialExpressionTextureCoordinate, -400, 0)
    node = lib.create_material_expression(mat, u.MaterialExpressionCustom, -200, 0)
    arg = u.CustomInput()
    arg.set_editor_property("input_name", "UV")
    node.set_editor_property("inputs", [arg])
    node.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
    node.set_editor_property("code", code)
    assert lib.connect_material_expressions(uv, "", node, "UV")
    assert lib.connect_material_property(node, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(mat)
    assert assets.save_loaded_asset(mat, False)
    return mat

veil = material("M_Henker_Energieschleier", """
float x = sin(3.14159*saturate(UV.x));
float y = abs(UV.y-.5 + .07*sin(UV.x*16));
float fringe = exp(-8*y) * pow(saturate(1-2*y),2);
float core = exp(-65*y);
return pow(x,1.6) * (.66+.34*sin(UV.x*29+UV.y*9))
    * (fringe*float3(.72,.017,.027) + core*float3(1.6,.095,.042));
""")
glow = material("M_Henker_RoteSchneide", """
float ember = .42 + .58*pow(saturate(.5+.5*sin(UV.x*37+UV.y*21)),3);
return ember*float3(2.05,.08,.045);
""", False)
dark = u.load_asset("/Game/Combat/Animations/CrystalGreataxe/Schmetterschlag/M_Erdspalte")
plane = u.load_asset("/Engine/BasicShapes/Plane")
cube = u.load_asset("/Engine/BasicShapes/Cube")
stone = u.load_asset("/Game/Combat/Animations/CrystalGreataxe/Schmetterschlag/M_Bruchkante_Bruch")
fragment = u.load_asset("/Game/Combat/Animations/CrystalGreataxe/Erdbrecher/Boden/SM_Erdbrecher_Platte_00")
assert all((dark, plane, cube, stone, fragment))
prefix = "234 VFX "
assert not any(a.get_actor_label().startswith(prefix) for a in actors.get_all_level_actors()), "Henker effects already present"
hidden = (.0001,) * 3
neutral = (0., 0., 0.)
unit = u.MovieSceneTimeUnit.DISPLAY_RATE

def track(label, mesh, surface, poses):
    actor = actors.spawn_actor_from_class(u.StaticMeshActor, V(0, 0, -50))
    actor.set_actor_label(prefix + label)
    c = actor.static_mesh_component
    c.set_static_mesh(mesh)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    c.set_cast_shadow(False)
    for slot in range(c.get_num_materials()):
        c.set_material(slot, surface)
    section = sequence.add_possessable(actor).add_track(u.MovieScene3DTransformTrack).add_section()
    section.set_range(0, stop)
    section.set_editor_property("use_quaternion_interpolation", True)
    channels = section.get_all_channels()
    for frame, position, rotation, scale in poses:
        for channel, value in zip(channels, (*position, *rotation, *scale), strict=True):
            channel.add_key(u.FrameNumber(frame), float(value), 0., unit,
                            u.MovieSceneKeyInterpolation.LINEAR)

# Use the animated weapon and its actual blade geometry to place the trail.
obj = root / "unreal/ArtSource/Weapons/CrystalGreataxe/SM_CrystalGreataxe.obj"
vertices, edge_indices, slot = [], set(), ""
for line in obj.read_text().splitlines():
    fields = line.split()
    if line.startswith("v "):
        vertices.append(V(*map(float, fields[1:])))
    elif line.startswith("usemtl "):
        slot = fields[1]
    elif slot == "Edge" and line.startswith("f "):
        edge_indices.update(int(field.split("/")[0])-1 for field in fields[1:])
seq.set_current_time(hit)
seq.force_update()
local_edge = min((vertices[i] for i in edge_indices),
                 key=lambda p: axe.get_actor_transform().transform_location(p).z)
edge_points = {}
for frame in range(hit-8, hit+1):
    seq.set_current_time(frame)
    seq.force_update()
    edge_points[frame] = axe.get_actor_transform().transform_location(local_edge)
blade.set_material(edge, glow)
for frame in range(hit-7, hit):
    a, b = edge_points[frame-1], edge_points[frame]
    delta = b-a
    orientation = u.MathLibrary.make_rot_from_xz(delta, V(1, 0, 0))
    position = ((a+b)*.5).to_tuple()
    rotation = (orientation.roll, orientation.pitch, orientation.yaw)
    length = max(.035, u.MathLibrary.v_size(delta)/100.)
    track("Schneidenschleier", plane, veil, [(0,position,rotation,hidden),
        (frame-1,position,rotation,hidden), (frame,position,rotation,(length*1.18,.105,1)),
        (frame+4,position,rotation,(length,.042,1)), (frame+7,position,rotation,hidden)])

x, y, _ = review["contactCm"]
for side in (-1, 1):
    points = [(x, y), (x+side*13, y+5), (x+side*25, y+1), (x+side*37, y+10)]
    for i, ((ax, ay), (bx, by)) in enumerate(zip(points, points[1:])):
        mid = ((ax+bx)/2, (ay+by)/2)
        yaw = math.degrees(math.atan2(by-ay, bx-ax))
        length = math.hypot(bx-ax, by-ay)/100.
        start = hit+i
        p = (*mid,.35)
        r = (0.,0.,yaw)
        track("Riss", cube, dark, [(0,p,r,hidden),(start-1,p,r,hidden),
            (start,p,r,(length+.012,.023,.013)), (start+22,p,r,(length+.012,.023,.013)),
            (start+32,(*mid,-1.),r,hidden)])
        for air in (False, True):
            p = (*mid,2. if air else 1.)
            r = (56. if air else 0., 0., yaw)
            peak = (mid[0]+side*(8 if air else 3),mid[1]+4,11.+i*2 if air else 1.)
            end = (mid[0]+side*(19 if air else 7),mid[1]+9,26.+i*3 if air else 1.)
            track("Glut in der Luft" if air else "Glut am Boden", plane, veil,
                [(0,p,r,hidden),(start-1,p,r,hidden),(start,p,r,(length,.09,1)),
                 (start+6,peak,r,(length*1.5,.14 if air else .13,1)),
                 (start+(22 if air else 14),end,r,hidden)])

for i,(dx,dy,h) in enumerate([(-43,10,12),(-28,-20,8),(-17,29,11),(24,-19,10),(38,17,14),(48,-6,9)]):
    start = hit+i%3
    duration = 18+i%4
    size = (.07+.014*(i%3),)*3
    p = (x,y,1.)
    keys = [(0,p,neutral,hidden),(start-1,p,neutral,hidden)]
    for f in range(duration+1):
        t = f/duration
        keys.append((start+f,(x+dx*t,y+dy*t,1.+4*h*t*(1-t)),(t*88,t*57,t*103),size))
    keys.append((start+duration+12,(x+dx,y+dy,-1.),(88.,57.,103.),hidden))
    track("Steinsplitter", fragment, stone, keys)

assert assets.save_loaded_asset(sequence, False)
assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level()
seq.set_current_time(hit+5)
seq.force_update()
u.log("HENKER_VEIL_READY")
