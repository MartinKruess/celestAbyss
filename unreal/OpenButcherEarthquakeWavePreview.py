"""Build a Sequencer preview of the installed Butcher Erdbeben presentation."""
import math
from pathlib import Path
import unreal as u

slam = "/Game/Combat/Animations/CrystalGreataxe/Schmetterschlag/"
folder = "/Game/Combat/Animations/CrystalGreataxe/Erdbeben/"
clip = u.load_asset(slam + "A_Schmetterschlag_Draft")
source = u.load_asset(slam + "LS_Schmetterschlag")

assert clip and source
asset_tools = u.AssetToolsHelpers.get_asset_tools()
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
sequencer = u.LevelSequenceEditorBlueprintLibrary
V, R, F = u.Vector, u.Rotator, u.FrameNumber
level_path = folder + "L_Erdbeben_Staubwellen"
sequence_path = folder + "LS_Erdbeben_Staubwellen"
assets = u.EditorAssetLibrary
if assets.does_asset_exist(level_path):
    assert levels.load_level(level_path)
    sequence = u.load_asset(sequence_path)
else:
    assert levels.new_level(level_path)
    sequence = asset_tools.create_asset("LS_Erdbeben_Staubwellen", folder, u.LevelSequence, u.LevelSequenceFactoryNew())
    sequence.set_display_rate(u.FrameRate(60, 1))
    sequence.set_playback_start(0)
    sequence.set_playback_end(91)

    def spawn(cls, label, position=(0, 0, 0)):
        actor = actors.spawn_actor_from_class(cls, V(*position))
        actor.set_actor_label(label)
        return actor

    def static(label, mesh_path, position=(0, 0, 0)):
        actor = spawn(u.StaticMeshActor, label, position)
        mesh = actor.static_mesh_component
        mesh.set_static_mesh(u.load_asset(mesh_path))
        mesh.set_mobility(u.ComponentMobility.MOVABLE)
        mesh.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        return actor

    def transform_section(actor):
        section = sequence.add_possessable(actor).add_track(u.MovieScene3DTransformTrack).add_section()
        section.set_range(0, 91)
        section.set_editor_property("use_quaternion_interpolation", True)
        return section

    def key(channel, frame, value):
        channel.add_key(F(frame), float(value), 0., u.MovieSceneTimeUnit.DISPLAY_RATE,
                        u.MovieSceneKeyInterpolation.LINEAR)

    floor = static("Erdbeben – Boden", "/Engine/BasicShapes/Plane", (0, 0, -.25))
    floor.set_actor_scale3d(V(22, 22, 1))
    light = spawn(u.DirectionalLight, "Erdbeben – Licht", (0, 0, 400))
    light.set_actor_rotation(R(pitch=-55, yaw=45), False)
    light.light_component.set_mobility(u.ComponentMobility.MOVABLE)
    light.light_component.set_editor_property("intensity", 5.)
    body = spawn(u.SkeletalMeshActor, "Butcher")
    body.skeletal_mesh_component.set_skeletal_mesh_asset(
        u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"))
    body.skeletal_mesh_component.set_editor_property("disable_post_process_blueprint", True)
    section = sequence.add_possessable(body).add_track(u.MovieSceneSkeletalAnimationTrack).add_section()
    params = section.get_editor_property("params")
    params.set_editor_property("animation", clip)
    section.set_editor_property("params", params)
    section.set_range(0, 91)

    axe = static("Kristallaxt", "/Game/Combat/Weapons/CrystalGreataxe/Draft/SM_CrystalGreataxe")
    source_axe = next(binding for binding in source.get_bindings() if binding.get_name() == "96 Kristallaxt")
    source_channels = source_axe.get_tracks()[0].get_sections()[0].get_all_channels()
    for old, new in zip(source_channels, transform_section(axe).get_all_channels()):
        for old_key in old.get_keys():
            key(new, old_key.get_time(u.MovieSceneTimeUnit.DISPLAY_RATE).frame_number.value, old_key.get_value())

    # A low continuous crest with a trailing skirt and ragged silhouette.
    mesh_name = "SM_Erdbeben_Staubwellen"
    mesh_path = folder + mesh_name
    if not assets.does_asset_exist(mesh_path):
        obj = Path(__file__).resolve().parent.parent / "tmp" / (mesh_name + ".obj")
        radial_steps = 144
        profile = ((-20, 0), (-13, 4), (-7, 12), (0, 20), (5, 11), (9, 0))
        vertices, uv, faces = [], [], []
        for step in range(radial_steps + 1):
            angle = math.tau * step / radial_steps
            roughness = 2.6 * math.sin(11 * angle) + 1.1 * math.cos(23 * angle)
            height = 1 + .24 * math.sin(7 * angle) + .13 * math.sin(19 * angle)
            for column, (offset, z) in enumerate(profile):
                radius = 100 + roughness + offset
                vertices.append(f"v {radius*math.cos(angle):.5f} {radius*math.sin(angle):.5f} {z*height:.5f}")
                uv.append(f"vt {step/radial_steps:.6f} {column/(len(profile)-1):.6f}")
                if step and column:
                    i = step * len(profile) + column + 1
                    corners = (i - len(profile) - 1, i - 1, i, i - len(profile))
                    faces.append("f " + " ".join(f"{v}/{v}" for v in corners))
        obj.write_text("\n".join(["o " + mesh_name, *vertices, *uv, "s 1", *faces]) + "\n")
        options = u.FbxImportUI()
        options.automated_import_should_detect_type = False
        options.import_mesh = True
        options.import_as_skeletal = False
        options.import_materials = False
        options.import_textures = False
        options.mesh_type_to_import = u.FBXImportType.FBXIT_STATIC_MESH
        options.static_mesh_import_data.auto_generate_collision = False
        task = u.AssetImportTask()
        task.filename = str(obj)
        task.destination_path = folder.rstrip("/")
        task.automated = True
        task.save = True
        task.factory = u.FbxFactory()
        task.options = options
        asset_tools.import_asset_tasks([task])
    ring = u.load_asset(mesh_path)
    assert ring, mesh_path
    extent = ring.get_bounds().box_extent
    assert extent.z < extent.x * .2 and extent.z < extent.y * .2, extent

    material_name = "M_Erdbeben_Staubwellen"
    material_path = folder + material_name
    material = u.load_asset(material_path) if assets.does_asset_exist(material_path) else None
    if not material:
        material = asset_tools.create_asset(material_name, folder, u.Material, u.MaterialFactoryNew())
        material.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
        material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
        material.set_editor_property("two_sided", True)
        lib = u.MaterialEditingLibrary
        uv_node = lib.create_material_expression(material, u.MaterialExpressionTextureCoordinate, -520, 0)
        opacity = lib.create_material_expression(material, u.MaterialExpressionCustom, -260, 0)
        uv_input = u.CustomInput()
        uv_input.set_editor_property('input_name', 'UV')
        opacity.set_editor_property('inputs', [uv_input])
        opacity.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT1)
        opacity.set_editor_property("code", """
float edge = pow(saturate(sin(3.141593 * UV.y)), 1.35);
float a = 6.283185 * UV.x;
float wisps = .55 + .21*sin(31*a+9*UV.y+2*sin(7*a)) + .14*sin(71*a-18*UV.y);
float breakup = .78 + .22*sin(13*a+5*sin(17*a+7*UV.y));
return saturate(edge * wisps * breakup * .62);
""")
        lib.connect_material_expressions(uv_node, "", opacity, "UV")
        lib.connect_material_property(opacity, "", u.MaterialProperty.MP_OPACITY)
        color = lib.create_material_expression(material, u.MaterialExpressionConstant3Vector, -260, -150)
        color.set_editor_property("constant", u.LinearColor(.46, .34, .23, 1))
        lib.connect_material_property(color, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
        lib.recompile_material(material)
        assert assets.save_loaded_asset(material, False)

    for wave in range(3):
        actor = static(f"Staubfront {wave + 1}", mesh_path)
        actor.static_mesh_component.set_material(0, material)
        actor.static_mesh_component.set_cast_shadow(False)
        actor.set_actor_scale3d(V(.0001, .0001, .0001))
        channels = transform_section(actor).get_all_channels()
        for frame in [0, *range(49, 91)]:
            phase = ((frame - 49) / 60 - wave * .13) / .39
            if 0. < phase < 1.:
                radius = 30. + 470. * (1. - (1. - phase)**1.45)
                crest = math.sin(math.pi * phase)**.65 * (1. - .16 * wave)
                width = radius / 100.
                values = (0., 0., .4, 0., 0., 19. * wave, width, width, crest)
            else:
                values = (0., 0., -120., 0., 0., 19. * wave, .0001, .0001, .0001)
            for channel, value in zip(channels, values):
                key(channel, frame, value)
    assert assets.save_loaded_asset(sequence, False)
    assert levels.save_current_level()

eye, focus = V(660, 590, 480), V(0, 25, 25)
u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(
    eye, u.MathLibrary.find_look_at_rotation(eye, focus))
assert sequencer.open_level_sequence(sequence)
sequencer.set_current_time(68)
sequencer.force_update()
u.log("EARTHQUAKE_CONTINUOUS_PREVIEW_OPEN")


