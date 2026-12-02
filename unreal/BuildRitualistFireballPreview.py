"""Stage the installed Fireball projectile look at station 049."""

import math

import unreal as u

from OpenDruidEffectReview import spawn


TAG = "CelestRitualistFireballPreview"
NAME = "LS_RitualistFireballReview"
FOLDER = "/Game/Combat/Previews"
MATERIAL = "/Game/Combat/Materials/AutoAttacks/MI_AutoAttack_Luminet_"
START, CONTACT, END = 12, 30, 96
MID_FLIGHT = 21


def ensure_fireball(actors, origin):
    existing = [actor for actor in actors.get_all_level_actors()
                if isinstance(actor, u.LevelSequenceActor)
                and TAG in [str(tag) for tag in actor.get_editor_property("tags")]]
    if existing:
        assert len(existing) == 1 and existing[0].get_sequence(), TAG
        return existing[0].get_sequence(), False

    assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
    path = f"{FOLDER}/{NAME}"
    assert not assets.does_asset_exist(path), f"{path} exists without its map actor"
    materials = {part: u.load_asset(MATERIAL + part) for part in ("Core", "Glow", "Tail")}
    sphere = u.load_asset("/Engine/BasicShapes/Sphere")
    cone = u.load_asset("/Engine/BasicShapes/Cone")
    assert sphere and cone and all(materials.values()), "Fireball preview materials"

    sequence = u.AssetToolsHelpers.get_asset_tools().create_asset(
        NAME, FOLDER, u.LevelSequence, u.LevelSequenceFactoryNew())
    assert sequence, path
    sequence.set_display_rate(u.FrameRate(60, 1))
    sequence.set_playback_start(0)
    sequence.set_playback_end(END)
    flight = u.Vector(-1, 0, 0)
    start = origin + u.Vector(120, 0, 112)
    folder = "Ritualist- und Blutmagier-Skills/049 Feuerball"

    def part(label, material, mesh, scale, rotation, offset, frames):
        middle = start + flight * 120 + offset(MID_FLIGHT)
        actor = spawn(actors, u.StaticMeshActor, label, middle)
        actor.set_folder_path(folder)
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
        for frame in (0, START - 1, *frames, CONTACT + 1, END - 1):
            elapsed = min(CONTACT - START, max(0, frame - START))
            position = start + flight * (elapsed * 800 / 60) + offset(frame)
            size = scale if START <= frame <= CONTACT else scale * .001
            values = (*position.to_tuple(), rotation.roll, rotation.pitch, rotation.yaw, *size.to_tuple())
            for channel, value in zip(section.get_all_channels(), values, strict=True):
                channel.add_key(u.FrameNumber(frame), float(value), 0.,
                                u.MovieSceneTimeUnit.DISPLAY_RATE, u.MovieSceneKeyInterpolation.LINEAR)

    edge_frames = (START, CONTACT)
    part("Feuerball – Kern", "Core", sphere, u.Vector(.12, .12, .12),
         u.Rotator(), lambda _frame: u.Vector(), edge_frames)
    part("Feuerball – Hülle", "Glow", sphere, u.Vector(.13, .13, .13),
         u.Rotator(), lambda _frame: u.Vector(), edge_frames)
    part("Feuerball – Schweif", "Tail", cone, u.Vector(.07, .07, .06),
         u.MathLibrary.make_rot_from_z(flight * -1), lambda _frame: flight * -7, edge_frames)

    for index in range(3):
        def spark_offset(frame):
            phase = ((frame - START) / 60 * 2.2 + index / 3) % 1
            angle = phase * 5 + index * 2.094
            radius = 2 * (1.1 + .8 * phase)
            return u.Vector(2 * (2 + 2.7 * phase), math.cos(angle) * radius, math.sin(angle) * radius)

        part(f"Feuerball – Funke {index + 1}", "Glow", sphere, u.Vector(.01, .01, .01),
             u.Rotator(), spark_offset, range(START, CONTACT + 1))

    player = spawn(actors, u.LevelSequenceActor, "049 Feuerball – aktuelle Spieloptik", origin)
    player.set_folder_path(folder)
    player.set_editor_property("tags", [TAG])
    player.set_sequence(sequence)
    settings = player.get_editor_property("playback_settings")
    settings.set_editor_property("auto_play", True)
    loops = settings.get_editor_property("loop_count")
    loops.set_editor_property("value", -1)
    settings.set_editor_property("loop_count", loops)
    player.set_editor_property("playback_settings", settings)
    assert len(sequence.get_bindings()) == 6 and assets.save_loaded_asset(sequence, False), path
    u.log("RITUALIST_FIREBALL_READY core=12cm flight=800cm/s bindings=6")
    return sequence, True
