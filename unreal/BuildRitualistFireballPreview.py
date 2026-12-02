"""Compare three sizes of the burning Fireball at station 049."""

import unreal as u

from BuildRitualistFireballMaterials import GRAPH_REVISION, VOLUME_EXTENTS, VOLUME_SHIFT, build_fireball_material
from OpenDruidEffectReview import label, spawn


TAG = "CelestRitualistFireballPreview"
FLAME_TAG = "CelestRitualistFireballFlames"
NAME = "LS_RitualistFireballReview"
FOLDER = "/Game/Combat/Previews"
START, CONTACT, END = 12, 30, 96
CAST_START = START - 6  # Fireball's 0.1 s cast at 60 fps.
MID_FLIGHT = 21
AIRFLOW_FULL = START + 6
SIZES = (("1–6", 15), ("7–13", 21), ("14–20", 27))
SIZE_TAG = f"CelestRitualistBurningFireball_{GRAPH_REVISION}_" + "_".join(str(diameter) for _, diameter in SIZES)
FOLDER_LABEL = "Ritualist- und Blutmagier-Skills/049 Feuerball"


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
    material = build_fireball_material(assets, FOLDER)
    cube = u.load_asset("/Engine/BasicShapes/Cube")
    text = u.load_asset("/Engine/EngineMaterials/DefaultTextMaterialTranslucent")
    assert cube and text, "Fireball preview meshes and labels"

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
    tick_rate = sequence.get_tick_resolution()
    flight = u.Vector(-1, 0, 0)

    def add_fireball(actor_label, start, scale, offset):
        middle = start + flight * 120 + offset
        actor = spawn(actors, u.StaticMeshActor, actor_label, middle)
        actor.set_folder_path(FOLDER_LABEL)
        actor.set_editor_property("tags", [FLAME_TAG])
        component = actor.static_mesh_component
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_static_mesh(cube)
        component.set_material(0, material)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        component.set_editor_property("affect_distance_field_lighting", False)
        actor.set_actor_scale3d(scale)

        binding = sequence.add_possessable(actor)
        section = binding.add_track(u.MovieScene3DTransformTrack).add_section()
        section.set_range(0, END)
        for frame in (0, *range(CAST_START, START + 1), CONTACT, CONTACT + 1, END - 1):
            elapsed = min(CONTACT - START, max(0, frame - START))
            growth = min(1., max(0., (frame - CAST_START) / (START - CAST_START)))
            if frame > CONTACT:
                growth = 0.
            position = start + flight * (elapsed * 800 / 60) + offset * max(.001, growth)
            size = scale * max(.001, growth)
            values = (*position.to_tuple(), 0., 0., 0., *size.to_tuple())
            for channel, value in zip(section.get_all_channels(), values, strict=True):
                channel.add_key(u.FrameNumber(frame), float(value), 0.,
                                u.MovieSceneTimeUnit.DISPLAY_RATE, u.MovieSceneKeyInterpolation.LINEAR)

        binding_component = sequence.add_possessable(component)
        binding_component.set_parent(binding)
        material_track = binding_component.add_track(u.MovieSceneComponentMaterialTrack)
        material_track.set_material_index(0)
        airflow = material_track.add_section()
        airflow.set_range(0, END)
        parameter = u.MaterialParameterInfo(name="Flight")
        for frame, value in ((0, 0.), (START, 0.), (START + 3, .65), (AIRFLOW_FULL, 1.), (END - 1, 1.)):
            tick = u.FrameNumber(round(frame * tick_rate.numerator / (60 * tick_rate.denominator)))
            airflow.add_scalar_parameter_key(parameter, tick, value, "", "", u.MovieSceneKeyInterpolation.LINEAR)

    for lane, (ranks, diameter) in enumerate(SIZES):
        x = (1 - lane) * 76
        start = origin + u.Vector(120 + x, 0, 112)
        volume_scale = u.Vector(*VOLUME_EXTENTS) * (diameter / 100)
        offset = u.Vector(VOLUME_SHIFT * diameter / 2, 0, 0)
        add_fireball(f"Feuerball {ranks} – Kern", start, volume_scale, offset)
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
    assert binding_count == 2 * len(SIZES) and assets.save_loaded_asset(sequence, False), path
    player.set_editor_property("tags", [TAG, SIZE_TAG])
    diameters = ",".join(str(diameter) for _, diameter in SIZES)
    u.log(f"RITUALIST_FIREBALL_FLAMES_READY core_cm={diameters} cast=0.1s flight=800cm/s bindings={binding_count}")
    return sequence, True
