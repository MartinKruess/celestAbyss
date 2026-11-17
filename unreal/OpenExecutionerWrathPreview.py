"""Create an isolated visual prototype for Executioner's Wrath in the review project."""
import json
import math
from pathlib import Path

import unreal as u

root = Path(__file__).resolve().parents[1]
assert Path(u.Paths.project_dir()).resolve() == root / "tmp/DownloadedAnimationReview"
review = json.loads((root / "unreal/AnimationWork/CrystalGreataxe/Schmetterschlag/review.json").read_text())
fps = review["fps"]
source_impact = review["impactFrame"]
# Keep the wind-up and recovery. Increase the spacing of the last swing samples.
source_frames = [*range(39), 39, 40, 41, 43, 46, *range(source_impact, review["frames"] + 1)]
impact = source_frames.index(source_impact)
end = len(source_frames)
folder = "/Game/Combat/Animations/CrystalGreataxe/ZornDesHenkers_Riss"
level_path = f"{folder}/L_ZornDesHenkers"
sequence_path = f"{folder}/LS_ZornDesHenkers"
assets = u.EditorAssetLibrary
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
tools = u.AssetToolsHelpers.get_asset_tools()
V = u.Vector

if assets.does_asset_exist(level_path):
    assert levels.load_level(level_path)
    sequence = u.load_asset(sequence_path)
else:
    source = u.load_asset(review["sequence"])
    clip = u.load_asset(review["clip"])
    axe_mesh = u.load_asset("/Game/Combat/Weapons/CrystalGreataxe/Draft/SM_CrystalGreataxe")
    body_mesh = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
    assert all((source, clip, axe_mesh, body_mesh))
    assert levels.new_level(level_path)
    sequence = tools.create_asset("LS_ZornDesHenkers", folder, u.LevelSequence, u.LevelSequenceFactoryNew())
    sequence.set_display_rate(u.FrameRate(review["fps"], 1))
    sequence.set_playback_end(end)

    def spawn(actor_class, label, location=(0, 0, 0)):
        actor = actors.spawn_actor_from_class(actor_class, V(*location))
        actor.set_actor_label(label)
        return actor

    def static(label, mesh, location=(0, 0, 0)):
        actor = spawn(u.StaticMeshActor, label, location)
        component = actor.static_mesh_component
        component.set_static_mesh(mesh)
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        return actor

    def channels(actor):
        section = sequence.add_possessable(actor).add_track(u.MovieScene3DTransformTrack).add_section()
        section.set_range(0, end)
        section.set_editor_property("use_quaternion_interpolation", True)
        return section.get_all_channels()

    def key(channel, frame, value):
        channel.add_key(u.FrameNumber(frame), float(value), 0., u.MovieSceneTimeUnit.DISPLAY_RATE,
                        u.MovieSceneKeyInterpolation.LINEAR)

    floor = static("Boden", u.load_asset("/Engine/BasicShapes/Plane"), (0, 0, -.25))
    floor.set_actor_scale3d(V(18, 18, 1))
    light = spawn(u.DirectionalLight, "Vorschaulicht", (0, 0, 400))
    light.set_actor_rotation(u.Rotator(pitch=-50, yaw=35), False)
    light.light_component.set_editor_property("intensity", 5.)

    baked_path = f"{folder}/A_ZornDesHenkers_Schwung"
    baked = u.load_asset(baked_path) if assets.does_asset_exist(baked_path) else assets.duplicate_asset(
        clip.get_path_name(), baked_path)
    options = u.AnimPoseEvaluationOptions()
    options.set_editor_property("should_retarget", False)
    poses = [u.AnimPoseExtensions.get_anim_pose_at_time(clip, frame / fps, options)
             for frame in source_frames]
    controller = baked.get_editor_property("controller")
    tracks = baked.get_editor_property("data_model_interface").get_bone_track_names()
    controller.open_bracket("Beschleunigter Abschlag", False)
    try:
        controller.set_number_of_frames(u.FrameNumber(end - 1), False)
        for bone in tracks:
            transforms = [u.AnimPoseExtensions.get_bone_pose(pose, bone, u.AnimPoseSpaces.LOCAL)
                          for pose in poses]
            assert controller.set_bone_track_keys(bone, [t.translation for t in transforms],
                [t.rotation for t in transforms], [t.scale3d for t in transforms], False), bone
    finally:
        controller.close_bracket(False)
    assert assets.save_loaded_asset(baked, False)

    body = spawn(u.SkeletalMeshActor, "Butcher – Bewegungsprobe")
    body.skeletal_mesh_component.set_skeletal_mesh_asset(body_mesh)
    body.skeletal_mesh_component.set_editor_property("disable_post_process_blueprint", True)
    section = sequence.add_possessable(body).add_track(u.MovieSceneSkeletalAnimationTrack).add_section()
    params = section.get_editor_property("params")
    params.set_editor_property("animation", baked)
    section.set_editor_property("params", params)
    section.set_range(0, end)

    axe = static("Kristallaxt", axe_mesh)
    binding = next(binding for binding in source.get_bindings() if binding.get_name() == "96 Kristallaxt")
    source_channels = binding.get_tracks()[0].get_sections()[0].get_all_channels()
    for original, target in zip(source_channels, channels(axe), strict=True):
        values = {k.get_time(u.MovieSceneTimeUnit.DISPLAY_RATE).frame_number.value: k.get_value()
                  for k in original.get_keys()}
        for frame, source_frame in enumerate(source_frames):
            key(target, frame, values[source_frame])

    def glow(name, expression, color):
        path = f"{folder}/{name}"
        if assets.does_asset_exist(path):
            return u.load_asset(path)
        material = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
        material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
        material.set_editor_property("two_sided", True)
        lib = u.MaterialEditingLibrary
        uv = lib.create_material_expression(material, u.MaterialExpressionTextureCoordinate, -450, 0)
        node = lib.create_material_expression(material, u.MaterialExpressionCustom, -225, 0)
        uv_input = u.CustomInput()
        uv_input.set_editor_property("input_name", "UV")
        node.set_editor_property("inputs", [uv_input])
        node.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
        node.set_editor_property("code", f"return ({expression}) * float3{color};")
        assert lib.connect_material_expressions(uv, "", node, "UV")
        assert lib.connect_material_property(node, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
        lib.recompile_material(material)
        assert assets.save_loaded_asset(material, False)
        return material

    edge = axe.static_mesh_component.get_material_index("Edge")
    assert edge >= 0
    axe.static_mesh_component.set_material(edge, glow(
        "M_Zorn_GluehendeSchneide", ".38 + .62 * pow(saturate(.5 + .5 * sin(UV.x*39+UV.y*17)), 3)",
        (2.1, .16, .075)))
    energy = glow("M_Zorn_Rissglut", ".42 + .58 * abs(sin(UV.x*21 + UV.y*12))", (3.5, .22, .075))
    dark = u.load_asset("/Game/Combat/Animations/CrystalGreataxe/Schmetterschlag/M_Erdspalte")
    stone = u.load_asset("/Game/Combat/Animations/CrystalGreataxe/Schmetterschlag/M_Bruchkante_Bruch")
    cube = u.load_asset("/Engine/BasicShapes/Cube")
    fragment = u.load_asset("/Game/Combat/Animations/CrystalGreataxe/Erdbrecher/Boden/SM_Erdbrecher_Platte_00")
    assert dark and stone and fragment

    def animate(actor, keys):
        track = channels(actor)
        for frame, position, rotation, scale in keys:
            for channel, value in zip(track, (*position, *rotation, *scale), strict=True):
                key(channel, frame, value)

    x, y, _ = review["contactCm"]
    hidden = (.0001,) * 3
    neutral = (0., 0., 0.)
    for side in (-1, 1):
        points = [(x, y), (x + side * 13, y + 5),
                  (x + side * 24, y + 1), (x + side * 35, y + 10)]
        for index, ((ax, ay), (bx, by)) in enumerate(zip(points, points[1:])):
            mid = ((ax + bx) / 2, (ay + by) / 2)
            length = math.hypot(bx - ax, by - ay)
            yaw = math.degrees(math.atan2(by - ay, bx - ax))
            rotation = (0., 0., yaw)
            start = impact + index
            for label, material, lift, width in (
                ("Bruchkante", dark, .45, 2.5), ("Aufsteigende Glut", energy, 5. - index, .8)
            ):
                position = (*mid, lift)
                strip = static(label, cube, position)
                strip.static_mesh_component.set_material(0, material)
                strip.static_mesh_component.set_cast_shadow(False)
                full = ((length + .5) / 100, width / 100, .015 if material == dark else lift / 75)
                fade = start + (29 if material == dark else 12)
                animate(strip, [(0, position, rotation, hidden), (start - 1, position, rotation, hidden),
                                (start, position, rotation, full), (start + 4, position, rotation, full),
                                (fade, (*mid, -.6), rotation, hidden)])

    for i, (dx, dy, height) in enumerate([(-43, 10, 12), (-28, -20, 8), (-17, 29, 11),
                                           (24, -19, 10), (38, 17, 14), (48, -6, 9)]):
        start = impact + i % 3
        duration = 18 + i % 4
        size = .065 + .018 * (i % 3)
        scale = (size, size, size)
        origin = (x, y, .9)
        rock = static(f"Steinsplitter {i + 1}", fragment, origin)
        for slot in range(rock.static_mesh_component.get_num_materials()):
            rock.static_mesh_component.set_material(slot, stone)
        keys = [(0, origin, neutral, hidden), (start - 1, origin, neutral, hidden)]
        for offset in range(duration + 1):
            t = offset / duration
            position = (x + dx * t, y + dy * t, .9 + 4 * height * t * (1 - t))
            keys.append((start + offset, position, (t * 100, t * 57, t * 115), scale))
        keys.append((min(end - 1, start + duration + 14), (x + dx, y + dy, -1.), neutral, hidden))
        animate(rock, keys)

    assert assets.save_loaded_asset(sequence, False)
    assert levels.save_current_level()

assert sequence
if "-run=pythonscript" not in u.SystemLibrary.get_command_line().lower():
    eye, focus = V(405, 345, 218), V(0, 49, 70)
    u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(
        eye, u.MathLibrary.find_look_at_rotation(eye, focus))
    sequencer = u.LevelSequenceEditorBlueprintLibrary
    assert sequencer.open_level_sequence(sequence)
    sequencer.set_current_time(impact + 6)
    sequencer.force_update()
u.log(f"EXECUTIONER_WRATH_PREVIEW_READY: contact frame {impact} at {review['fps']} fps")

