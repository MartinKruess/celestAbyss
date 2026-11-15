"""Build the Rogue skill animation comparison map from the class catalog."""
import json
from math import acos, ceil, sin, sqrt
from pathlib import Path

import unreal as u

ROOT = Path(__file__).resolve().parents[1]
FOLDER = '/Game/Combat/Previews/RogueSkills'
MAP = FOLDER + '/L_RogueSkillLoops'
PREFIX = 'RogueReview '
ANIMATIONS = '/Game/Combat/Animations/'
ROGUE = ANIMATIONS + 'Rogue/'
DAGGERS = ANIMATIONS + 'Candidates/DualDaggers/'
FPS = 60
GREAT_SWORD_D = '/Game/SimpleGreatSwordAnim/Animations/Attack/Attack_D/AS_GS_Attack_D_'
SHADOW_DASH = '/Game/SimpleGreatSwordAnim/Animations/Dodge/AS_GS_Dodge_FL'
ROGUE_CROSS_SLASH = ROGUE + 'Skills/A_Rogue_CrossSlash'
DAGGER_DOCKS = (
    ('hand_r', (-11.505758, 1.821971, -.666932), (10.347149, 21.374561, -2.600265)),
    ('hand_l', (11.505336, -1.822268, .666884), (-7.698475, -197.588169, 193.806984)),
)

# Current runtime clips and explicitly selected preview assignments.
SKILL_CLIPS = {
    17: (GREAT_SWORD_D + '02', 1.0, 'Attack D 02 · Dolchfassung'),
    20: (ROGUE_CROSS_SLASH, 1.0, 'Eigener Clip'),
    27: (ROGUE + 'Skills/A_Rogue_Thrust', 1.0, 'Eigener Clip'),
    65: (DAGGERS + 'A_DualDaggers_20_Quinn', 1.0, 'Neu zugeordnet · Anim 20'),
    70: (DAGGERS + 'A_DualWield_25_F27_57_Quinn', 1.6, 'Neu zugeordnet · 3 schnelle Würfe'),
    90: (SHADOW_DASH, 1.0, 'Dodge FL · Kreuzschnitt'),
    92: (ROGUE + 'Skills/A_Rogue_BloodBlade', 1.0, 'Bisheriger Schattendolch-Clip'),
    115: (GREAT_SWORD_D + '01', 1.0, 'Attack D 01'),
    126: (DAGGERS + 'A_DualWield_Spin_Quinn', 1.0, 'Eigener Clip'),
}

NO_CLIP_LABELS = {
    113: 'Angriffsbewegung · kein eigener Clip',
}
assets = u.EditorAssetLibrary
factory = u.AssetToolsHelpers.get_asset_tools()
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)

def load(path):
    asset = assets.load_asset(path)
    assert asset, path
    return asset

def spawn(kind, name, location, rotation=None):
    actor = actors.spawn_actor_from_class(kind, u.Vector(*location), rotation or u.Rotator())
    assert actor, name
    actor.set_actor_label(PREFIX + name)
    return actor

def label(name, message, x, y, z, size, color):
    actor = spawn(u.TextRenderActor, name, (x, y + 12, z), u.Rotator(yaw=90))
    text = actor.text_render
    text.set_text(message)
    text.set_world_size(size)
    text.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    text.set_text_render_color(color)

def slerp(a, b, alpha):
    qa, qb = a.to_tuple(), b.to_tuple()
    dot = sum(x * y for x, y in zip(qa, qb))
    if dot < 0:
        qb = tuple(-value for value in qb)
        dot = -dot
    if dot > .9995:
        values = [(1 - alpha) * x + alpha * y for x, y in zip(qa, qb)]
    else:
        angle = acos(min(dot, 1.0))
        scale = sin(angle)
        values = [(sin((1 - alpha) * angle) * x + sin(alpha * angle) * y) / scale
                  for x, y in zip(qa, qb)]
    length = sqrt(sum(value ** 2 for value in values))
    return u.Quat(*(value / length for value in values))

def blend(a, b, alpha):
    value = u.Transform()
    value.translation = a.translation * (1 - alpha) + b.translation * alpha
    value.rotation = slerp(a.rotation, b.rotation, alpha)
    value.scale3d = a.scale3d * (1 - alpha) + b.scale3d * alpha
    return value

def dot(a, b):
    return a.x * b.x + a.y * b.y + a.z * b.z

def cross(a, b):
    return u.Vector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x)

def unit(vector):
    return vector / vector.length()

def swing(a, b):
    a, b = unit(a), unit(b)
    axis = cross(a, b)
    w = 1 + dot(a, b)
    if w < 1e-7:
        axis = unit(cross(a, u.Vector(0, 1, 0) if abs(a.y) < .9 else u.Vector(1, 0, 0)))
        return u.Quat(axis.x, axis.y, axis.z, 0.)
    norm = sqrt(dot(axis, axis) + w * w)
    return u.Quat(axis.x / norm, axis.y / norm, axis.z / norm, w / norm)

def multiply(a, b):
    av, bv = u.Vector(a.x, a.y, a.z), u.Vector(b.x, b.y, b.z)
    xyz = bv * a.w + av * b.w + cross(av, bv)
    return u.Quat(xyz.x, xyz.y, xyz.z, a.w * b.w - dot(av, bv))

def inverse(q):
    return u.Quat(-q.x, -q.y, -q.z, q.w)

def smooth(value):
    value = max(0., min(1., value))
    return value * value * (3 - 2 * value)

def shadow_cut_pose(pose, frame):
    world = u.AnimPoseSpaces.WORLD
    chest = u.AnimPoseExtensions.get_bone_pose(pose, 'spine_03', world).translation
    rotations = {}
    for socket, _, dock_rotation in DAGGER_DOCKS:
        side = socket[-1]
        left = side == 'l'
        sign = 1 if left else -1
        progress = smooth((frame - (12 if left else 17)) / 10)
        recover = smooth((frame - 29) / 13)
        clavicle, upper, forearm, hand = [
            u.AnimPoseExtensions.get_bone_pose(pose, name + '_' + side, world)
            for name in ('clavicle', 'upperarm', 'lowerarm', 'hand')]
        wrist = chest + u.Vector(sign * (19 + 22 * progress), (48 if left else 39) + 6 * progress,
                                 4 - 20 * progress)
        # Keep the elbow out and down while the wrists converge in front of the chest.
        direction = unit(wrist - upper.translation)
        upper_vec = forearm.translation - upper.translation
        lower_vec = hand.translation - forearm.translation
        a, b = upper_vec.length(), lower_vec.length()
        reach = min((wrist - upper.translation).length(), a + b - 1.)
        along = (a * a - b * b + reach * reach) / (2 * reach)
        pole = u.Vector(sign, -.15, -.8)
        elbow = direction * along + unit(pole - direction * dot(pole, direction)) * sqrt(max(0., a * a - along * along))
        upper_rot = multiply(swing(upper_vec, elbow), upper.rotation)
        forearm_swing = swing(lower_vec, direction * reach - elbow)
        forearm_rot = multiply(forearm_swing, forearm.rotation)
        hand_rot = multiply(forearm_swing, hand.rotation)
        dock_rot = u.Rotator(pitch=dock_rotation[0], yaw=dock_rotation[1], roll=dock_rotation[2]).quaternion()
        axis = dock_rot.rotate_vector(u.Vector(0, 0, 1))
        # The left blade stays in front of the right. Both tips finish out and forward.
        blade = u.Vector(sign *(-.82 + 1.48 * progress), .08 + .53 * progress, .57 - 1.00 * progress)
        hand_rot = multiply(swing(hand_rot.rotate_vector(axis), blade), hand_rot)
        for name, parent, rotation in (
            ('upperarm', clavicle.rotation, upper_rot),
            ('lowerarm', upper_rot, forearm_rot),
            ('hand', forearm_rot, hand_rot),
        ):
            bone = f'{name}_{side}'
            original = u.AnimPoseExtensions.get_bone_pose(pose, bone, u.AnimPoseSpaces.LOCAL)
            original.rotation = slerp(multiply(inverse(parent), rotation), original.rotation, recover)
            rotations[bone] = original
    return rotations

def shadow_upper_body(bone):
    name = str(bone)
    return name.startswith(('spine_', 'neck_', 'clavicle_', 'upperarm_', 'lowerarm_',
                            'hand_', 'index_', 'middle_', 'ring_', 'pinky_', 'thumb_')) or name == 'head'

def bake_loop(code, idle, clip, playback_rate, phase_offset):
    # One continuous preview action prevents Sequencer from changing its pose
    # contribution abruptly when either of the two static sections ends.
    path = FOLDER + '/A_RogueReview_' + str(code)
    baked = load(path) if assets.does_asset_exist(path) else assets.duplicate_asset(idle.get_path_name(), path)
    assert baked, path
    opts = u.AnimPoseEvaluationOptions()
    opts.set_editor_property('should_retarget', False)
    rest = u.AnimPoseExtensions.get_anim_pose_at_time(idle, 0., opts)
    start, end = (0.20, 1.08) if code == 17 else (0., clip.get_play_length())
    if code == 90:
        end = 42 / FPS
    assert 0 <= start < end <= clip.get_play_length()
    frames = ceil((end - start) * FPS / playback_rate)
    sampled = [u.AnimPoseExtensions.get_anim_pose_at_time(
        clip, min(end, start + frame * playback_rate / FPS), opts)
        for frame in range(frames + 1)]
    shadow_cut = [shadow_cut_pose(pose, frame) for frame, pose in enumerate(sampled)] if code == 90 else None
    lead, transition, tail = 30 + phase_offset, (12 if code in (17, 90) else 18), 42
    repeats, repeat_transition = (3, 6) if code == 70 else (1, 0)
    duration = lead + transition * 2 + repeats * frames + (repeats - 1) * repeat_transition + tail
    return_hold = 18
    if shadow_cut:
        duration += return_hold + frames
    model = baked.get_editor_property('data_model_interface')
    source_bones = set(clip.get_editor_property('data_model_interface').get_bone_track_names())
    assert all(u.Name(bone) in source_bones for bone in ('root', 'pelvis', 'hand_l', 'hand_r', 'foot_l', 'foot_r'))
    controller = baked.get_editor_property('controller')
    for kind in (u.RawCurveTrackTypes.RCT_TRANSFORM, u.RawCurveTrackTypes.RCT_FLOAT):
        for curve in u.AnimationLibrary.get_animation_curve_names(baked, kind):
            u.AnimationLibrary.remove_curve(baked, curve, False)
    controller.open_bracket('Bake continuous Rogue review loop', False)
    try:
        controller.set_frame_rate(u.FrameRate(FPS, 1), False)
        controller.set_number_of_frames(u.FrameNumber(duration), False)
        for bone in model.get_bone_track_names():
            home = u.AnimPoseExtensions.get_bone_pose(rest, bone, u.AnimPoseSpaces.LOCAL)
            action = [u.AnimPoseExtensions.get_bone_pose(pose, bone, u.AnimPoseSpaces.LOCAL)
                      if bone in source_bones else home
                      for pose in sampled]
            if shadow_cut and str(bone) in shadow_cut[0]:
                action = [pose[str(bone)] for pose in shadow_cut]
            if shadow_cut and str(bone).startswith(('index_', 'middle_', 'ring_', 'pinky_', 'thumb_')):
                action = [home] * len(action)
            if shadow_cut and shadow_upper_body(bone):
                action = [blend(key, home, smooth((frame - 33) / 9))
                          for frame, key in enumerate(action)]
            if str(bone) == 'root':
                offset = home.translation - action[0].translation
                for key in action:
                    if code == 17:
                        key.translation = u.Vector(home.translation.x, home.translation.y, key.translation.z)
                    else:
                        key.translation = key.translation + u.Vector(offset.x, offset.y, 0)
            if shadow_cut:
                # A backing step resets the preview station between attacks.
                backstep = [home] * frames if shadow_upper_body(bone) else action[-2::-1]
                action = action + [action[-1]] * return_hold + backstep
            if repeats > 1:
                bridge = [blend(action[-1], action[0], (i / repeat_transition) ** 2
                                * (3 - 2 * i / repeat_transition))
                          for i in range(1, repeat_transition)]
                action = action + (bridge + action) * (repeats - 1)
            easing = [(i / transition) ** 2 * (3 - 2 * i / transition)
                      for i in range(1, transition)]
            keys = ([home] * (lead + 1) + [blend(home, action[0], t) for t in easing] + action
                    + [blend(action[-1], home, t) for t in easing] + [home] * (tail + 1))
            assert len(keys) == duration + 1
            assert controller.set_bone_track_keys(bone, [key.translation for key in keys],
                [key.rotation for key in keys], [key.scale3d for key in keys], False), str(bone)
    finally:
        controller.close_bracket(False)
    baked.set_editor_property('enable_root_motion', False)
    assert assets.save_loaded_asset(baked, False)
    assert abs(baked.get_play_length() - duration / FPS) < .01
    first = u.AnimPoseExtensions.get_anim_pose_at_time(baked, .02, opts)
    last = u.AnimPoseExtensions.get_anim_pose_at_time(baked, baked.get_play_length() - .02, opts)
    for bone in ('root', 'pelvis', 'foot_l', 'foot_r', 'hand_l', 'hand_r'):
        a = u.AnimPoseExtensions.get_bone_pose(first, bone, u.AnimPoseSpaces.WORLD)
        b = u.AnimPoseExtensions.get_bone_pose(last, bone, u.AnimPoseSpaces.WORLD)
        assert (a.translation - b.translation).length() < .01, f'{code} loop seam at {bone}'
    if shadow_cut:
        report_shadow_cut(baked, opts, lead, transition, frames)
    u.log(f'ROGUE_REVIEW_LOOP {code} {duration} frames with {transition}-frame entry and exit')
    return baked, duration

def report_shadow_cut(baked, opts, lead, transition, frames):
    world = u.AnimPoseSpaces.WORLD
    clearance = float('inf')
    for frame in range(-transition, frames + 1):
        pose = u.AnimPoseExtensions.get_anim_pose_at_time(baked, (lead + transition + frame) / FPS, opts)
        chest = u.AnimPoseExtensions.get_bone_pose(pose, 'spine_03', world).translation
        thigh = u.AnimPoseExtensions.get_bone_pose(pose, 'thigh_l', world).translation
        knee = u.AnimPoseExtensions.get_bone_pose(pose, 'calf_l', world).translation
        leg = knee - thigh
        for socket, location, rot in DAGGER_DOCKS:
            hand = u.AnimPoseExtensions.get_bone_pose(pose, socket, world)
            dock = u.Rotator(pitch=rot[0], yaw=rot[1], roll=rot[2]).quaternion()
            base = hand.translation + hand.rotation.rotate_vector(u.Vector(*location))
            blade = multiply(hand.rotation, dock)
            tip = base + blade.rotate_vector(u.Vector(4.4, 0, 44))
            for index in range(5):
                point = base + (tip - base) * (.2 + .2 * index)
                along = max(0., min(1., dot(point - thigh, leg) / dot(leg, leg)))
                clearance = min(clearance, (point - (thigh + leg * along)).length())
            if frame in (0, 12, 17, 22, 27):
                u.log(f'SHADOW_CUT {frame} {socket} wrist={hand.translation - chest} tip={tip - chest}')
    u.log(f'SHADOW_CUT minimum distance from blade samples to left thigh centerline: {clearance:.1f} cm')

def sequence_for(code, body, idle, clip, playback_rate, phase_offset):
    animation, duration = bake_loop(code, idle, clip, playback_rate, phase_offset)
    return play_sequence(FOLDER, 'LS_RogueSkill_' + str(code), body, animation, duration)

def play_sequence(folder, name, body, animation, duration):
    path = folder + '/' + name
    sequence = load(path) if assets.does_asset_exist(path) else factory.create_asset(
        name, folder, u.LevelSequence, u.LevelSequenceFactoryNew())
    assert sequence, path
    for binding in sequence.get_bindings():
        binding.remove()

    sequence.set_display_rate(u.FrameRate(FPS, 1))
    sequence.set_playback_start(0)
    sequence.set_playback_end(duration)
    track = sequence.add_possessable(body).add_track(u.MovieSceneSkeletalAnimationTrack)
    section = track.add_section()
    params = section.get_editor_property('params')
    params.set_editor_property('animation', animation)
    section.set_editor_property('params', params)
    section.set_range(0, duration)
    assert assets.save_loaded_asset(sequence, False)

    player = spawn(u.LevelSequenceActor, f'{name} Schleife', (0, 0, 0))
    player.set_sequence(sequence)
    settings = player.get_editor_property('playback_settings')
    settings.set_editor_property('auto_play', True)
    loops = settings.get_editor_property('loop_count')
    loops.set_editor_property('value', -1)
    settings.set_editor_property('loop_count', loops)
    player.set_editor_property('playback_settings', settings)


def build():
    skills = [
        entry for entry in json.loads((ROOT / 'data/skills.json').read_text(encoding='utf-8'))
        if 'Villian' in entry.get('charClass', ())
        and entry.get('type') not in ('passive', 'buff', 'selfBuff')
        and entry['nr'] not in (133, 136, 137)
    ]
    skills.sort(key=lambda entry: (entry['nr'] not in SKILL_CLIPS, entry['nr']))
    assert len(skills) == 12, f'Expected 12 Rogue combat stations, found {len(skills)}'
    assert set(SKILL_CLIPS).issubset(entry['nr'] for entry in skills)
    rows = [
        (entry['nr'], entry['skillName_de'], *SKILL_CLIPS.get(
            entry['nr'], (None, 1.0, NO_CLIP_LABELS.get(entry['nr'], 'Kein eigener Clip'))))
        for entry in skills
    ]

    idle = load(ROGUE + 'Stances/A_Rogue_Fight')
    mesh = load('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
    dagger = load('/Game/Combat/Weapons/MeleeReview/SM_Melee_Dagger')
    clips = {path: load(path) for _, _, path, _, _ in rows if path}

    if assets.does_asset_exist(MAP):
        assert levels.load_level(MAP)
        for actor in actors.get_all_level_actors():
            if actor.get_actor_label().startswith(PREFIX):
                assert actors.destroy_actor(actor)
    else:
        assert levels.new_level(MAP)

    world = editor.get_editor_world()
    world.get_world_settings().set_editor_property('default_game_mode', u.GameModeBase)
    floor = spawn(u.StaticMeshActor, 'Boden', (0, -580, -1))
    floor.static_mesh_component.set_static_mesh(load('/Engine/BasicShapes/Plane'))
    floor.set_actor_scale3d(u.Vector(31, 24, 1))
    light = spawn(u.DirectionalLight, 'Vorschaulicht', (0, 0, 850), u.Rotator(pitch=-58, yaw=-35))
    light.light_component.set_editor_property('intensity', 5.0)

    # Existing fight docks from CelestRogueStances.inl.
    for index, (code, name, path, rate, note) in enumerate(rows):
        x = (index % 6 - 2.5) * 365
        y = -(index // 6) * 405
        body = spawn(u.SkeletalMeshActor, f'{code} {name}', (x, y, -8))
        skel = body.skeletal_mesh_component
        skel.set_skeletal_mesh_asset(mesh)
        skel.set_editor_property('disable_post_process_blueprint', True)
        skel.override_animation_data(idle, True, False, 0.0, 1.0)
        u.CelestBreathingEditorLibrary.preview_animation_pose(skel, idle, 0.0)

        for socket, location, rotation in DAGGER_DOCKS:
            weapon = spawn(u.StaticMeshActor, f'{code} {socket}', (x, y, 0))
            weapon.static_mesh_component.set_static_mesh(dagger)
            weapon.static_mesh_component.set_mobility(u.ComponentMobility.MOVABLE)
            weapon.attach_to_component(skel, socket, u.AttachmentRule.SNAP_TO_TARGET,
                                       u.AttachmentRule.SNAP_TO_TARGET, u.AttachmentRule.KEEP_WORLD, False)
            weapon.set_actor_relative_location(u.Vector(*location), False, False)
            weapon.set_actor_relative_rotation(u.Rotator(pitch=rotation[0], yaw=rotation[1], roll=rotation[2]), False, False)

        heading = f'#{code} {name}' if isinstance(code, int) else name
        label(f'{code} Titel', heading, x, y, 238, 24, u.Color(17, 27, 41))
        label(f'{code} Stand', note, x, y, 205, 16,
              u.Color(19, 77, 69) if path else u.Color(119, 48, 16))
        if path:
            sequence_for(code, body, idle, clips[path], rate, index % 4 * 5)

    eye = u.Vector(0, 1480, 950)
    editor.set_level_viewport_camera_info(eye, u.MathLibrary.find_look_at_rotation(eye, u.Vector(0, -510, 80)))
    assert levels.save_current_level()
    actors_in_map = actors.get_all_level_actors()
    assert sum(isinstance(actor, u.SkeletalMeshActor) for actor in actors_in_map) == len(rows)
    assert sum(isinstance(actor, u.LevelSequenceActor) for actor in actors_in_map) == len(SKILL_CLIPS)
    u.log(f'ROGUE_REVIEW_SAVED {MAP} skills={len(skills)} activeClips={len(SKILL_CLIPS)}')


if __name__ == "__main__":
    build()
