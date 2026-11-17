"""Replace the skill 227 intake blobs with animated spatial mist streamers."""
from pathlib import Path
import math
import unreal as u

root = Path(__file__).resolve().parent.parent
assert Path(u.Paths.project_dir()).resolve() == root / "tmp/DownloadedAnimationReview"
folder = "/Game/Combat/Animations/CrystalGreataxe/Skill227BladeUpDown/"
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
editor = u.LevelSequenceEditorBlueprintLibrary
sequence = u.load_asset(folder + "LS_DemonischeSchockwelle_SchneidenSenkrecht")
assert sequence and editor.open_level_sequence(sequence)
editor.set_current_time(81)
editor.force_update()
actors = {str(a.get_actor_label()): a for a in
          u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()}
V = u.Vector
impact = actors["227 Crystal greataxe"].get_actor_location()
impact.z = 1.
bindings = {str(b.get_display_name()): b for b in sequence.get_bindings()}

def channels(label):
    section, = bindings[label].get_tracks()[0].get_sections()
    return list(section.get_all_channels())

middle = channels("227 Wave 07")
origin = V(*(float(middle[i].get_keys()[1].get_value()) for i in range(3)))
endpoint = V(*(float(middle[i].get_keys()[-1].get_value()) for i in range(3)))
forward_yaw = math.degrees(math.atan2(endpoint.y-origin.y, endpoint.x-origin.x))
forward = V(math.cos(math.radians(forward_yaw)), math.sin(math.radians(forward_yaw)), 0.)

def stream_mesh():
    name = "SM_227_MistStream"
    existing = u.load_asset(folder+name) if assets.does_asset_exist(folder+name) else None
    if existing:
        return existing
    obj = root / "tmp" / (name+".obj")
    lines = ["o "+name, "s 1"]
    vertices, coords, faces = [], [], []
    slices = 28
    for sheet in range(5):
        start = len(vertices) + 1
        tilt = sheet * math.pi / 5
        for step in range(slices+1):
            t = step/slices
            x = 118*(1-t)**1.4
            y = 19*math.sin(math.pi*t) - 18*t**4
            z = 2 + 9*t + 53*t**3
            width = 5 + 10*math.sin(math.pi*t)
            twist = tilt + t*1.4
            for side in (-1,1):
                vertices.append((x, y+side*width*math.cos(twist), z+side*width*math.sin(twist)))
                coords.append((t, (side+1)/2))
        for step in range(slices):
            a = start+step*2
            faces += [(a,a+1,a+2),(a+1,a+3,a+2)]
    lines += ["v %.5f %.5f %.5f" % v for v in vertices]
    lines += ["vt %.5f %.5f" % uv for uv in coords]
    lines += ["f "+" ".join(f"{i}/{i}" for i in face) for face in faces]
    obj.write_text("\n".join(lines)+"\n", encoding="ascii")
    opts = u.FbxImportUI()
    opts.automated_import_should_detect_type = False
    opts.import_as_skeletal = False
    opts.import_mesh = True
    opts.import_animations = False
    opts.import_materials = False
    opts.import_textures = False
    opts.mesh_type_to_import = u.FBXImportType.FBXIT_STATIC_MESH
    opts.static_mesh_import_data.auto_generate_collision = False
    task = u.AssetImportTask()
    task.filename = str(obj)
    task.destination_path = folder.rstrip("/")
    task.automated = True
    task.save = True
    task.factory = u.FbxFactory()
    task.options = opts
    tools.import_asset_tasks([task])
    mesh = u.load_asset(folder+name)
    assert isinstance(mesh,u.StaticMesh)
    bounds = mesh.get_bounds().box_extent
    assert bounds.x > 50 and bounds.z > 25, bounds
    return mesh

def stream_material():
    name = "M_227_MistStream"
    if assets.does_asset_exist(folder+name):
        return u.load_asset(folder+name)
    m = tools.create_asset(name,folder.rstrip("/"),u.Material,u.MaterialFactoryNew())
    m.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    lib = u.MaterialEditingLibrary
    def node(cls, x, y):
        return lib.create_material_expression(m, getattr(u, "MaterialExpression"+cls),x,y)
    uv = node("TextureCoordinate",-600,-50)
    time = node("Time",-600,60)
    density = node("ScalarParameter",-600,180)
    density.set_editor_property("parameter_name","Mist Density")
    density.set_editor_property("default_value",.37)
    tint = node("VectorParameter",-600,-200)
    tint.set_editor_property("parameter_name","Mist Tint")
    tint.set_editor_property("default_value",u.LinearColor(.58,.43,.30,1.))
    custom = node("Custom",-300,80)
    custom.set_editor_property("output_type",u.CustomMaterialOutputType.CMOT_FLOAT1)
    inputs = []
    for label in ("UV","FlowTime","Density"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name",label)
        inputs.append(pin)
    custom.set_editor_property("inputs",inputs)
    custom.set_editor_property("code", """
        float t = UV.x;
        float v = UV.y;
        float lane = v + 0.11*sin(t*12.0 - FlowTime*5.0)
                       + 0.04*sin(t*27.0 - FlowTime*11.0);
        float edge = saturate(1.0 - abs(2.0*v-1.0));
        float strand = pow(saturate(0.5+0.5*sin(lane*32.0 + t*6.0 - FlowTime*4.0)),2.0);
        float flow = 0.55 + 0.45*sin(t*16.0 - FlowTime*24.0 + v*6.0);
        float ends = smoothstep(0.0,0.18,t)*(1.0-smoothstep(0.82,1.0,t));
        return pow(edge,2.2)*ends*(0.36+0.64*strand)*(0.45+0.55*flow)*Density;
    """)
    for label, value in (("UV",uv),("FlowTime",time),("Density",density)):
        assert lib.connect_material_expressions(value,"",custom,label)
    fade = node("DepthFade",0,80)
    fade.set_editor_property("fade_distance_default",5.)
    assert lib.connect_material_expressions(custom,"",fade,"Opacity")
    assert lib.connect_material_property(fade,"",u.MaterialProperty.MP_OPACITY)
    assert lib.connect_material_property(tint,"",u.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(m)
    assert assets.save_loaded_asset(m,False)
    return m

mesh, material = stream_mesh(), stream_material()
unit = u.MovieSceneTimeUnit.DISPLAY_RATE
linear = u.MovieSceneKeyInterpolation.LINEAR

def key_stream(label, samples):
    component = actors[label].static_mesh_component
    component.set_static_mesh(mesh)
    component.set_material(0, material)
    for axis, channel in enumerate(channels(label)[:9]):
        for key in channel.get_keys():
            channel.remove_key(key)
        for frame, p, yaw, scale in samples:
            channel.add_key(u.FrameNumber(frame),float((*p.to_tuple(),0.,0.,yaw,*scale)[axis]),0.,unit,linear)

angles = (-151.,-112.,-78.,-45.,-10.,24.,58.,92.,136.)
hidden = (.0001,)*3
with u.ScopedEditorTransaction("Replace impact intake with layered mist streams"):
    for i, angle in enumerate(angles):
        label = f"227 Smoke {i:02}"
        delay = i % 3
        yaw = forward_yaw + angle
        outer = V(math.cos(math.radians(yaw)), math.sin(math.radians(yaw)), 0.)
        target = impact + forward*12. + outer*(5.+3.*(i%2))
        approach = target + outer*21.
        travel = 1.+.12*(i%3)
        lift = .80 + .12 * (i % 4)
        bob = V(0.,0.,2.5 * math.sin(i*1.9))
        key_stream(label, [
            (0,approach,yaw,hidden),(78+delay,approach,yaw,hidden),
            (81+delay,approach,yaw-10.,(travel,.82,.30)),
            (84+delay,target+outer*8.,yaw-2.,(.86,.83,.55*lift)),
            (88,target+bob,yaw+12.,(.64,.73,1.04*lift)),
            (90,target+forward*6.,yaw+21.,(.52,.66,.99*lift)),
            (94,target+forward*28.,yaw+29.,(.28,.45,.68)),
            (97,target+forward*48.,yaw+29.,hidden),
        ])

assert assets.save_loaded_asset(sequence,False)
assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level()
editor.set_current_time(88)
editor.force_update()
u.log("BUTCHER_227_SPATIAL_MIST_SAVED")

