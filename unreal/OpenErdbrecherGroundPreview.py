"""Stage the Erdbrecher ground break against a grass-to-rock surface."""
import json
import math
import random
from pathlib import Path

import unreal as u

root = Path(__file__).resolve().parent.parent
assert Path(u.Paths.project_dir()).resolve() == root / "tmp/DownloadedAnimationReview"
folder = "/Game/Combat/Animations/CrystalGreataxe/Erdbrecher/"
ground_folder = folder + "Boden/"
review = json.loads((root / "unreal/AnimationWork/CrystalGreataxe/Erdbrecher/review.json").read_text())
impact = review["impactFrame"]
cx, cy, _ = review["contactCm"]
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
mesh_editor = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
seq = u.LevelSequenceEditorBlueprintLibrary
V = u.Vector
rng = random.Random(39)

# Shared UVs represent the original position on the intact floor.
# The texture stays on each fragment when its actor moves.
top_path = ground_folder + "M_Erdbrecher_ProbeBoden"
top = assets.load_asset(top_path) if assets.does_asset_exist(top_path) else None
if not top:
    top = tools.create_asset("M_Erdbrecher_ProbeBoden", ground_folder, u.Material, u.MaterialFactoryNew())
    lib = u.MaterialEditingLibrary
    uv = lib.create_material_expression(top, u.MaterialExpressionTextureCoordinate, -400, 0)
    detail = lib.create_material_expression(top, u.MaterialExpressionCustom, -200, 0)
    detail.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
    uv_input = u.CustomInput()
    uv_input.set_editor_property("input_name", "UV")
    detail.set_editor_property("inputs", [uv_input])
    detail.set_editor_property("code", """
float2 p = (UV - .5) * 2000;
float patch = sin(p.x*.035 + sin(p.y*.026)) * 9 + sin(p.y*.062)*5;
float grass = smoothstep(-22, 22, -p.x + .32*(p.y-105)-28 + patch);
float coarse = frac(sin(dot(floor(p*.3),float2(127.1,311.7)))*43758.5453);
float fine = frac(sin(dot(floor(p*2),float2(81.7,157.1)))*43758.5453);
float grain = .73 + .38*coarse + .22*fine;
float3 stone = lerp(float3(.095,.086,.073),float3(.19,.176,.154),coarse);
float3 turf = lerp(float3(.066,.059,.025),float3(.081,.149,.036),fine);
return lerp(stone,turf,grass)*grain;
""")
    assert lib.connect_material_expressions(uv, "", detail, "UV")
    assert lib.connect_material_property(detail, "", u.MaterialProperty.MP_BASE_COLOR)
    roughness = lib.create_material_expression(top, u.MaterialExpressionConstant, -200, 210)
    roughness.set_editor_property("r", .92)
    assert lib.connect_material_property(roughness, "", u.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(top)
    assert assets.save_loaded_asset(top, False)
earth = u.load_asset("/Game/Combat/Animations/CrystalGreataxe/Schmetterschlag/M_Bruchkante_Erde")
stone = u.load_asset("/Game/Combat/Animations/CrystalGreataxe/Schmetterschlag/M_Bruchkante_Bruch")
assert top and earth and stone

half = 122.
sites = [(0., 0.)]
for radius, count, angle in ((34., 5, .18), (72., 8, .43), (117., 10, .11)):
    for i in range(count):
        theta = angle + math.tau*i/count + rng.uniform(-.17, .17)
        distance = radius + rng.uniform(-7., 7.)
        sites.append((distance*math.cos(theta), distance*math.sin(theta)))

def rectangle(x0, y0, x1, y1):
    return [(x0,y0), (x1,y0), (x1,y1), (x0,y1)]

def bisect(polygon, dx, dy, limit):
    result = []
    for a,b in zip(polygon, polygon[1:] + polygon[:1]):
        da, db = a[0]*dx+a[1]*dy-limit, b[0]*dx+b[1]*dy-limit
        if da <= 0.:
            result.append(a)
        if (da < 0. < db) or (db < 0. < da):
            t = da/(da-db)
            result.append(tuple(x+(y-x)*t for x,y in zip(a,b)))
    return result

out = root / "tmp/ErdbrecherMeshes"
out.mkdir(exist_ok=True)
(out / "Surface.mtl").write_text("newmtl Surface\nKd 0.4 0.4 0.4\nnewmtl Fracture\nKd 0.3 0.2 0.1\n")
materials = {"Surface": top, "Fracture": stone}
jobs = []

def prepare(name, polygons, pivot, thickness=0.):
    rows = ["mtllib Surface.mtl", "o " + name, "s off"]
    index = 0

    def face(points, slot, side_uv=None):
        nonlocal index
        for i, (x,y,z) in enumerate(points):
            # The OBJ importer reflects Y and flips the texture V coordinate.
            rows.append(f"v {x-pivot[0]:.5f} {pivot[1]-y:.5f} {z:.5f}")
            uu, vv = side_uv[i] if side_uv else (.5+x/2000., .5-y/2000.)
            rows.append(f"vt {uu:.7f} {vv:.7f}")
        rows.append("usemtl " + slot)
        for i in range(1, len(points)-1):
            rows.append(f"f {index+1}/{index+1} {index+i+2}/{index+i+2} {index+i+1}/{index+i+1}")
        index += len(points)

    for polygon in polygons:
        face([(x,y,0.) for x,y in polygon], "Surface")
        if thickness:
            face([(x,y,-thickness) for x,y in reversed(polygon)], "Fracture")
            for a,b in zip(polygon, polygon[1:] + polygon[:1]):
                face([(*b,0.), (*a,0.), (*a,-thickness), (*b,-thickness)], "Fracture",
                     [(1,0),(0,0),(0,1),(1,1)])
    obj = out / (name + ".obj")
    obj.write_text("\n".join(rows) + "\n")
    options = u.FbxImportUI()
    options.automated_import_should_detect_type = False
    options.import_mesh = True
    options.import_as_skeletal = False
    options.import_materials = False
    options.import_textures = False
    options.static_mesh_import_data.auto_generate_collision = False
    task = u.AssetImportTask()
    task.filename = str(obj)
    task.destination_path = ground_folder.rstrip("/")
    task.automated = True
    task.replace_existing = True
    task.factory = u.FbxFactory()
    task.options = options
    jobs.append(task)

x0,x1,y0,y1 = cx-half,cx+half,cy-half,cy+half
prepare("SM_Erdbrecher_Bodenrand", [
    rectangle(-1000,-1000,x0,1000), rectangle(x1,-1000,1000,1000),
    rectangle(x0,-1000,x1,y0), rectangle(x0,y1,x1,1000),
], (0.,0.))
pieces = []
for i,(sx,sy) in enumerate(sites):
    cell = rectangle(-half,-half,half,half)
    for j,(tx,ty) in enumerate(sites):
        if i != j:
            cell = bisect(cell, tx-sx, ty-sy, (tx*tx+ty*ty-sx*sx-sy*sy)/2.)
    assert len(cell) >= 3
    name = f"SM_Erdbrecher_Platte_{i:02d}"
    pivot = (cx+sx,cy+sy)
    prepare(name, [[(cx+x,cy+y) for x,y in cell]], pivot, thickness=13.)
    pieces.append((name,pivot,sx,sy))
if jobs:
    tools.import_asset_tasks(jobs)

level_path = folder + "L_Erdbrecher"
assert levels.load_level(level_path)
sequence = u.load_asset(folder + "LS_Erdbrecher")
assert sequence
for binding in sequence.get_bindings():
    if str(binding.get_display_name()).startswith("39 Bruchboden "):
        binding.remove()
for actor in actors.get_all_level_actors():
    label = actor.get_actor_label()
    if label.startswith("39 Bruchboden ") or label == "39 Boden":
        actors.destroy_actor(actor)

def place(name, pivot, z=-.25, fragment=False):
    mesh = u.load_asset(ground_folder + name)
    assert mesh, name
    actor = actors.spawn_actor_from_class(u.StaticMeshActor, V(*pivot,z))
    actor.set_actor_label("39 Bruchboden " + name.removeprefix("SM_Erdbrecher_"))
    component = actor.static_mesh_component
    component.set_mobility(u.ComponentMobility.MOVABLE)
    component.set_static_mesh(mesh)
    if fragment:
        assert mesh_editor.set_convex_decomposition_collisions(mesh, 1, 32, 100000), name
        assert mesh_editor.get_convex_collision_count(mesh) == 1, name
    else:
        # The fixed ground frame has an opening. A single box would fill it.
        mesh.get_editor_property("body_setup").set_editor_property(
            "collision_trace_flag", u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    for i,entry in enumerate(mesh.get_editor_property("static_materials")):
        slot = str(entry.get_editor_property("imported_material_slot_name"))
        mesh.set_material(i, materials[slot])
    assert assets.save_loaded_asset(mesh, False)
    component.set_editor_property("generate_overlap_events", False)
    if fragment:
        component.set_collision_object_type(u.CollisionChannel.ECC_WORLD_DYNAMIC)
    component.set_collision_response_to_all_channels(u.CollisionResponseType.ECR_IGNORE)
    component.set_collision_response_to_channel(u.CollisionChannel.ECC_PAWN, u.CollisionResponseType.ECR_BLOCK)
    component.set_collision_enabled(u.CollisionEnabled.QUERY_ONLY)
    return actor

place("SM_Erdbrecher_Bodenrand", (0.,0.))
bed = actors.spawn_actor_from_class(u.StaticMeshActor, V(cx,cy,-13.5))
bed.set_actor_label("39 Bruchboden Mulde")
bed.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Plane"))
bed.static_mesh_component.set_material(0, earth)
bed.static_mesh_component.set_editor_property("generate_overlap_events", False)
bed.static_mesh_component.set_collision_response_to_all_channels(u.CollisionResponseType.ECR_IGNORE)
bed.static_mesh_component.set_collision_response_to_channel(u.CollisionChannel.ECC_PAWN, u.CollisionResponseType.ECR_BLOCK)
bed.static_mesh_component.set_collision_enabled(u.CollisionEnabled.QUERY_ONLY)
bed.set_actor_scale3d(V(2.44,2.44,1))

for i,(name,pivot,sx,sy) in enumerate(pieces):
    actor = place(name, pivot, fragment=True)
    radius = math.hypot(sx,sy)
    if i >= 14:
        continue
    delay = 0 if i == 0 else round(radius / 15)
    start = impact + delay
    distance = rng.uniform(2.,5.) if i else 0.
    dx,dy = (sx*distance/radius,sy*distance/radius) if radius else (0.,0.)
    z = -8. if i == 0 else rng.uniform(-3.,4.)
    roll,pitch = (rng.uniform(-9.,9.),rng.uniform(-9.,9.)) if i else (3.,-2.)
    section = sequence.add_possessable(actor).add_track(u.MovieScene3DTransformTrack).add_section()
    section.set_range(0,91)
    for frame, amount, overshoot in ((0,0.,0.),(start,0.,0.),(start+5,1.,1.5),(start+14,1.,0.),(90,1.,0.)):
        values = (pivot[0]+dx*amount, pivot[1]+dy*amount, -.25+z*amount+overshoot,
                  roll*amount,pitch*amount,0.,1.,1.,1.)
        for channel,value in zip(section.get_all_channels(),values):
            channel.add_key(u.FrameNumber(frame),float(value),0.,u.MovieSceneTimeUnit.DISPLAY_RATE,
                            u.MovieSceneKeyInterpolation.LINEAR)

assert assets.save_loaded_asset(sequence, False)
assert levels.save_current_level()
assert seq.open_level_sequence(sequence)
seq.set_current_time(64)
seq.force_update()
eye, focus = V(290,355,240), V(cx,cy,42)
u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(
    eye,u.MathLibrary.find_look_at_rotation(eye,focus))
u.log("ERDBRECHER_GROUND_OPEN")
