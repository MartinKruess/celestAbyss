"""Compare three sizes of the burning Fireball at station 049."""

import math

import unreal as u

from BuildRitualistFireballMaterials import GRAPH_REVISION, build_fireball_materials
from OpenDruidEffectReview import label, spawn


TAG = "CelestRitualistFireballPreview"
FLAME_TAG = "CelestRitualistFireballFlames"
NAME = "LS_RitualistFireballReview"
FOLDER = "/Game/Combat/Previews"
MATERIAL = "/Game/Combat/Projectiles/Arrow/Fire/M_FireArrow"
START, CONTACT, END = 12, 30, 96
CAST_START = START - 6  # Fireball's 0.1 s cast at 60 fps.
MID_FLIGHT = 21
SIZES = (("1–6", 15), ("7–13", 21), ("14–20", 27))
SIZE_TAG = f"CelestRitualistBurningFireball_{GRAPH_REVISION}_" + "_".join(str(diameter) for _, diameter in SIZES)
FOLDER_LABEL = "Ritualist- und Blutmagier-Skills/049 Feuerball"


def fire_materials(assets):
    edit = u.MaterialEditingLibrary
    tools = u.AssetToolsHelpers.get_asset_tools()
    materials = {}
    for part, fade, heat in (("Flame", .13, .65), ("Spark", .19, .32)):
        parent = u.load_asset(MATERIAL + part)
        name = f"MI_RitualistFireballReview_{part}"
        path = f"{FOLDER}/{name}"
        material = (assets.load_asset(path) if assets.does_asset_exist(path) else
                    tools.create_asset(name, FOLDER, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew()))
        assert parent and material, path
        overrides = (("Fade", fade), ("Heat", heat))
        materials[part] = material
        if material.get_editor_property("parent") == parent and all(
            math.isclose(edit.get_material_instance_scalar_parameter_value(material, key), value, abs_tol=.0001)
            for key, value in overrides
        ):
            continue
        edit.set_material_instance_parent(material, parent)
        edit.update_material_instance(material)
        for key, value in overrides:
            edit.set_material_instance_scalar_parameter_value(material, key, value)
            actual = edit.get_material_instance_scalar_parameter_value(material, key)
            assert math.isclose(actual, value, abs_tol=.0001), (path, key, actual)
        edit.update_material_instance(material)
        assert assets.save_loaded_asset(material, False), path
    return materials


def ensure_fireball(actors, origin):
    existing = [actor for actor in actors.get_all_level_actors()
                if isinstance(actor, u.LevelSequenceActor)
                and TAG in [str(tag) for tag in actor.get_editor_property("tags")]]
    assert len(existing) <= 1, TAG
    player = existing[0] if existing else None
    if player and SIZE_TAG in [str(tag) for tag in player.tags]:
        assert player.get_sequence(), TAG
        return player.get_sequence(), False

    assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
    path = f"{FOLDER}/{NAME}"
    materials = fire_materials(assets)
    materials.update(build_fireball_materials(assets, FOLDER))
    sphere = u.load_asset("/Engine/BasicShapes/Sphere")
    plane = u.load_asset("/Engine/BasicShapes/Plane")
    text = u.load_asset("/Engine/EngineMaterials/DefaultTextMaterialTranslucent")
    assert sphere and plane and text and all(materials.values()), "Fireball preview materials"

    sequence = (player.get_sequence() if player else assets.load_asset(path)
                if assets.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(
                    NAME, FOLDER, u.LevelSequence, u.LevelSequenceFactoryNew()))
    assert sequence, path
    if u.LevelSequenceEditorBlueprintLibrary.get_current_level_sequence() == sequence:
        u.LevelSequenceEditorBlueprintLibrary.close_level_sequence()
    for binding in sequence.get_bindings():
        binding.remove()
    old_parts = {"Feuerball – Kern", "Feuerball – Hülle", "Feuerball – Schweif",
                 "Feuerball – Funke 1", "Feuerball – Funke 2", "Feuerball – Funke 3"}
    for actor in actors.get_all_level_actors():
        if actor != player and str(actor.get_folder_path()) == FOLDER_LABEL:
            if actor.get_actor_label() in old_parts or FLAME_TAG in [str(tag) for tag in actor.tags]:
                assert actors.destroy_actor(actor)

    sequence.set_display_rate(u.FrameRate(60, 1))
    sequence.set_playback_start(0)
    sequence.set_playback_end(END)
    flight = u.Vector(-1, 0, 0)
    def part(actor_label, start, material, mesh, scale, rotation, offset, *, sparks=False):
        middle = start + flight * 120 + offset(MID_FLIGHT)
        actor = spawn(actors, u.StaticMeshActor, actor_label, middle)
        actor.set_folder_path(FOLDER_LABEL)
        actor.set_editor_property("tags", [FLAME_TAG])
        component = actor.static_mesh_component
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_static_mesh(mesh)
        component.set_material(0, materials[material])
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        component.set_editor_property("affect_distance_field_lighting", False)
        actor.set_actor_rotation(rotation, False)
        actor.set_actor_scale3d(scale)

        binding = sequence.add_possessable(actor)
        section = binding.add_track(u.MovieScene3DTransformTrack).add_section()
        section.set_range(0, END)
        flight_frames = range(START, CONTACT + 1) if sparks else (START, CONTACT)
        cast_frames = range(CAST_START, START + 1) if not sparks else (START - 1,)
        frames = sorted({0, *cast_frames, *flight_frames, CONTACT + 1, END - 1})
        for frame in frames:
            elapsed = min(CONTACT - START, max(0, frame - START))
            growth = min(1., max(0., (frame - CAST_START) / (START - CAST_START)))
            if frame > CONTACT or (sparks and frame < START):
                growth = 0.
            position = start + flight * (elapsed * 800 / 60) + offset(frame) * growth
            size = scale * max(.001, growth)
            values = (*position.to_tuple(), rotation.roll, rotation.pitch, rotation.yaw, *size.to_tuple())
            for channel, value in zip(section.get_all_channels(), values, strict=True):
                channel.add_key(u.FrameNumber(frame), float(value), 0.,
                                u.MovieSceneTimeUnit.DISPLAY_RATE, u.MovieSceneKeyInterpolation.LINEAR)

    for lane, (ranks, diameter) in enumerate(SIZES):
        factor = diameter / 12
        x = (1 - lane) * 76
        start = origin + u.Vector(120 + x, 0, 112)
        prefix = f"Feuerball {ranks}"
        ball_scale = u.Vector(.01, .01, .01) * diameter
        part(f"{prefix} – Kern", start, "Core", sphere, ball_scale, u.Rotator(), lambda _frame: u.Vector())
        part(f"{prefix} – Flammenhülle", start, "Envelope", sphere, ball_scale * 1.05,
             u.Rotator(), lambda _frame: u.Vector())
        part(f"{prefix} – Flammenschweif", start, "Flame", plane,
             u.Vector(.16 * factor, .10 * factor, 1),
             u.MathLibrary.make_rot_from_xz(flight, u.Vector(0, -1, .6)),
             lambda _frame: u.Vector(8.5 * factor, 0, 0), sparks=True)
        for index in range(2):
            def spark_offset(frame):
                phase = ((frame - START) / 60 * 2.2 + index / 2) % 1
                angle = phase * 5 + index * 2.094
                radius = (2.5 + 2 * phase) * factor
                return u.Vector((10 + 6 * phase) * factor, math.cos(angle) * radius, math.sin(angle) * radius)

            part(f"{prefix} – Funke {index + 1}", start, "Spark", plane, u.Vector(.035, .035, 1) * factor,
                 u.MathLibrary.make_rot_from_xz(flight, u.Vector(0, -1, .6)),
                 spark_offset, sparks=True)
        heading = label(actors, text, f"Feuerball – Stufe {ranks}", f"{ranks.replace('–', '-')} · {diameter} cm",
                        origin + u.Vector(x, -46, 74),
                        u.MathLibrary.find_look_at_rotation(u.Vector(), u.Vector(0, -330, 210)),
                        10, (255, 215, 151))
        heading.set_folder_path(FOLDER_LABEL)
        heading.set_editor_property("tags", [FLAME_TAG])

    if not player:
        player = spawn(actors, u.LevelSequenceActor, "049 Feuerball – Feuerstruktur", origin)
    player.set_actor_label("049 Feuerball – Feuerstruktur")
    player.set_folder_path(FOLDER_LABEL)
    player.set_editor_property("tags", [TAG])
    player.set_sequence(sequence)
    settings = player.get_editor_property("playback_settings")
    settings.set_editor_property("auto_play", True)
    loops = settings.get_editor_property("loop_count")
    loops.set_editor_property("value", -1)
    settings.set_editor_property("loop_count", loops)
    player.set_editor_property("playback_settings", settings)
    binding_count = len(sequence.get_bindings())
    assert binding_count == 15 and assets.save_loaded_asset(sequence, False), path
    player.set_editor_property("tags", [TAG, SIZE_TAG])
    diameters = ",".join(str(diameter) for _, diameter in SIZES)
    u.log(f"RITUALIST_FIREBALL_FLAMES_READY core_cm={diameters} cast=0.1s flight=800cm/s bindings={binding_count}")
    return sequence, True
