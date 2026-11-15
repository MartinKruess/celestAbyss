"""Persist the reviewed blade wake and its three skill colour variants."""
from pathlib import Path
import math
import unreal as u

actors = u.get_editor_subsystem(u.EditorActorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
viewport = u.get_editor_subsystem(u.UnrealEditorSubsystem)
seq = u.LevelSequenceEditorBlueprintLibrary
assets = u.EditorAssetLibrary
lib = u.MaterialEditingLibrary
V = u.Vector
folder = "/Game/Combat/VFX/WeaponEnergy"
material = u.load_asset(folder + "/M_WeaponBladeWake")
assert material and not levels.is_in_play_in_editor()
assert str(u.Paths.project_dir()).replace(chr(92), '/').rstrip('/').endswith('/CelestAbyss')
if hasattr(u, "_blade_wake_tick"):
    u.unregister_slate_post_tick_callback(u._blade_wake_tick)
    del u._blade_wake_tick

# Plane thickness carries the authored opacity curve, including in runtime playback.
shape = lib.get_material_property_input_node(material, u.MaterialProperty.MP_EMISSIVE_COLOR)
code = shape.get_editor_property("code")
scale_fade = "saturate(GetPrimitiveData(Parameters).NonUniformScale.z)"
if scale_fade not in code:
    assert "* Fade *" in code
    shape.set_editor_property("code", code.replace("* Fade *", f"* Fade * {scale_fade} *"))
    lib.recompile_material(material)
    assert assets.save_loaded_asset(material, False)

presets = {}
for name, colour in (
    ("Henker", (.57, .012, .022, 1.)),
    ("Schaedelspalter", (1., .045, .026, 1.)),
    ("Schmetterschlag", (1.30, .105, .055, 1.)),
):
    asset_name = "MI_WeaponBladeWake_" + name
    path = folder + "/" + asset_name
    instance = u.load_asset(path) if assets.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(
        asset_name, folder, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    lib.set_material_instance_parent(instance, material)
    lib.set_material_instance_vector_parameter_value(instance, "EnergyTint", u.LinearColor(*colour))
    assert assets.save_loaded_asset(instance, False)
    presets[name] = instance

vertices, edge_ids, slot = [], set(), ""
obj = Path(__file__).parent / "ArtSource/Weapons/CrystalGreataxe/SM_CrystalGreataxe.obj"
for line in obj.read_text().splitlines():
    fields = line.split()
    if line.startswith("v "):
        vertices.append(V(*map(float, fields[1:])))
    elif line.startswith("usemtl "):
        slot = fields[1]
    elif line.startswith("f ") and slot == "Edge":
        edge_ids.update(int(item.split("/")[0])-1 for item in fields[1:])
plane = u.load_asset("/Engine/BasicShapes/Plane")
unit = u.MovieSceneTimeUnit.DISPLAY_RATE

for name, axe_label, preset in (
    ("Schmetterschlag", "96 Kristallaxt", "Schmetterschlag"),
    ("Erdbrecher", "39 Kristallaxt", "Schmetterschlag"),
    ("ZornDesHenkers_TiefesAusholen", "234 Kristallaxt", "Henker"),
):
    path = "/Game/Combat/Animations/CrystalGreataxe/" + name
    sequence = u.load_asset(path + "/LS_" + name)
    assert sequence
    axe_binding = next(binding for binding in sequence.get_bindings() if binding.get_name() == axe_label)
    channels = axe_binding.get_tracks()[0].get_sections()[0].get_all_channels()
    keyed = [{key.get_time(unit).frame_number.value: key.get_value() for key in channel.get_keys()}
             for channel in channels]

    def axe_at(frame):
        x, y, z, roll, pitch, yaw, sx, sy, sz = (axis[frame] for axis in keyed)
        return u.Transform(location=V(x, y, z), rotation=u.Rotator(pitch=pitch, yaw=yaw, roll=roll),
                           scale=V(sx, sy, sz))

    contact = axe_at(49)
    tip = min((vertices[i] for i in edge_ids), key=lambda v: contact.transform_location(v).z)
    sign = math.copysign(1., tip.x)
    side = [vertices[i] for i in edge_ids if sign*vertices[i].x > 10.]
    lo, hi = min(v.z for v in side), max(v.z for v in side)
    samples = []
    for fraction in (.10, .90):
        z = lo + (hi-lo)*fraction
        strip = [v for v in side if abs(v.z-z) < (hi-lo)*.09]
        samples.append(max(strip, key=lambda v: sign*v.x))
    poses = {frame: [axe_at(frame).transform_location(point) for point in samples]
             for frame in range(38, 49)}
    for binding in list(sequence.get_bindings()):
        if binding.get_name().startswith("VFX Klingennebel "):
            binding.remove()
    count = 0
    for frame in range(39, 49):
        previous, current = poses[frame-1], poses[frame]
        a, b = (previous[0]+previous[1])*.5, (current[0]+current[1])*.5
        span, velocity = current[1]-current[0], b-a
        length, width = u.MathLibrary.v_size(velocity), u.MathLibrary.v_size(span)
        if length < .1:
            continue
        rotation = u.MathLibrary.make_rot_from_xy(velocity, span)
        binding = sequence.add_spawnable_from_class(u.StaticMeshActor)
        binding.set_name(f"VFX Klingennebel {frame}")
        component = binding.get_object_template().static_mesh_component
        component.set_static_mesh(plane)
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        component.set_material(0, presets[preset])
        section = binding.add_track(u.MovieScene3DTransformTrack).add_section()
        section.set_range(0, sequence.get_playback_end())
        section.set_editor_property("use_quaternion_interpolation", True)
        position = (a+b)*.5
        transforms = [(0, .0001), (frame-1, .0001)]
        transforms += [(frame+age, max(.0001, min(1.,(frame-38)/4.)*(1.-age/6.)**2)) for age in range(7)]
        transforms.append((sequence.get_playback_end()-1, .0001))
        for key_frame, opacity in transforms:
            values = (*position.to_tuple(), rotation.roll, rotation.pitch, rotation.yaw,
                      length*.019, width*.01, opacity)
            for channel, value in zip(section.get_all_channels(), values, strict=True):
                channel.add_key(u.FrameNumber(key_frame), float(value), 0., unit,
                                u.MovieSceneKeyInterpolation.CONSTANT if key_frame == frame-1 else u.MovieSceneKeyInterpolation.LINEAR)
        count += 1
    assert count == 10, (name, count)
    assert assets.save_loaded_asset(sequence, False)
    u.log(f"BLADE_WAKE_INSTALLED {name} {preset} {count}")
world = viewport.get_editor_world()
if world.get_name() == "L_ZornDesHenkers_TiefesAusholen":
    for actor in u.GameplayStatics.get_all_actors_of_class(world, u.StaticMeshActor):
        label = actor.get_actor_label()
        if label.startswith("Klingenenergie Probe | "):
            actors.destroy_actor(actor)
        elif label in ("234 Waffen-Aura", "234 VFX Schneidenschleier"):
            actor.set_is_temporarily_hidden_in_editor(True)
    assert seq.open_level_sequence(sequence)
    seq.set_current_time(45)
    seq.force_update()
u.log("BLADE_WAKE_PALETTE_READY")
