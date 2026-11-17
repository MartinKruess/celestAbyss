"""Build an isolated Deadly Dance animation preview with eight practice targets."""
from math import atan2, cos, degrees, sin, tau
from pathlib import Path
from random import Random
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from BuildRogueSkillLoops import (
    DAGGER_DOCKS, FPS, ROGUE, ROGUE_CROSS_SLASH, SHADOW_DASH,
    actors, assets, blend, editor, label, levels, load, play_sequence, shadow_upper_body, slerp, smooth, spawn,
)

CENTER_START = '-DeadlyDanceCenter' in u.SystemLibrary.get_command_line().split()
FOLDER = '/Game/Combat/Previews/DeadlyDance' + ('Search' if CENTER_START else '')
MAP = FOLDER + '/L_DeadlyDanceReview'
TARGETS = [
    (-440, -120), (-218, -177), (0, -125), (215, -174),
    (430, -84), (330, 141), (100, 209), (-141, 171),
]
CONTACTS = [
    (-440, -198), (-218, -255), (0, -203), (215, -252),
    (510, -84), (400, 187), (100, 287), (-225, 171),
]
AROUND_TARGET = {5: (505, -165), 8: (-162, 280)}
START = (-115, 0) if CENTER_START else (-640, -235)
LEAD, HIT, HOLD = 36, 16, 66
TAKE_FRAMES = LEAD + HIT * len(TARGETS) + HOLD
TAKES = 4 if CENTER_START else 1
DURATION = TAKES * TAKE_FRAMES
EYE = u.Vector(70, -1220, 1450)
LOOK = u.Vector(-30, 20, 70)

def point(xy):
    return u.Vector(*xy, 0)

def facing(delta):
    return u.Rotator(yaw=degrees(atan2(-delta.x, delta.y))).quaternion()

def safe_dash(start, end, targets):
    delta = end - start
    length_squared = sum(value ** 2 for value in delta.to_tuple())
    for target in targets:
        relative = target - start
        along = sum(a * b for a, b in zip(delta.to_tuple(), relative.to_tuple())) / length_squared
        closest = start + delta * max(0., min(1., along))
        if (target - closest).length() < 65:
            return False
    return True

def find_chain(rng):
    targets = [point(xy) for xy in TARGETS]
    start = point(START)
    hits = [0] * len(targets)
    chain = []
    for _ in targets:
        reachable = []
        for index, target in enumerate(targets):
            if (target - start).length() > 350:
                continue
            # Find a clear contact point on the approach side of each puppet.
            angle = atan2(start.y - target.y, start.x - target.x)
            for offset in (0, 1, -1, 2, -2, 3, -3, 4):
                bearing = angle + offset * tau / 8
                end = target + u.Vector(cos(bearing) * 80, sin(bearing) * 80, 0)
                if (end - start).length() >= 30 and safe_dash(start, end, targets):
                    reachable.append((index, target, end))
                    break
        assert reachable, 'No reachable puppet in preview route'
        lowest = min(hits[index] for index, _, _ in reachable)
        index, target, end = rng.choice([item for item in reachable if hits[item[0]] == lowest])
        hits[index] += 1
        chain.append((index + 1, target, end, None))
        start = end
    return chain

def route(chain):
    start = point(START)
    heading = facing(chain[0][1] - start)
    route_keys = [(start, heading)] * LEAD
    for number, target, end, waypoint in chain:
        assert (target - start).length() <= 350, number
        corner = waypoint if waypoint is not None else start + (end - start) * .72
        travel = facing(end - start)
        strike = facing(target - end)
        for frame in range(HIT):
            progress = smooth(frame / 12)
            if progress < .72:
                position = start + (corner - start) * (progress / .72)
            else:
                position = corner + (end - corner) * ((progress - .72) / .28)
            rotation = slerp(heading, travel, smooth(frame / 4))
            rotation = slerp(rotation, strike, smooth((frame - 7) / 5))
            assert all((position - point(dummy)).length() >= 65 for dummy in TARGETS), (number, frame)
            route_keys.append((position, rotation))
        start, heading = end, strike
    return route_keys + [(start, heading)] * HOLD

def bake(idle):
    path = FOLDER + '/A_DeadlyDanceReview'
    animation = load(path) if assets.does_asset_exist(path) else assets.duplicate_asset(idle.get_path_name(), path)
    assert animation, path
    opts = u.AnimPoseEvaluationOptions()
    opts.set_editor_property('should_retarget', False)
    def sample(clip, time):
        return u.AnimPoseExtensions.get_anim_pose_at_time(clip, time, opts)
    home = sample(idle, 0)
    dodge, cut = load(SHADOW_DASH), load(ROGUE_CROSS_SLASH)
    dash_poses = [sample(dodge, .04 + .46 * smooth(frame / 12)) for frame in range(HIT)]
    cut_poses = [sample(cut, .76 + .36 * smooth((frame - 8) / 7)) for frame in range(HIT)]
    if CENTER_START:
        rng = Random(113)
        chains = [find_chain(rng) for _ in range(TAKES)]
        assert len({tuple(number for number, *_ in chain) for chain in chains}) == TAKES
        for chain in chains:
            u.log('DEADLY_DANCE_CHAIN ' + ' -> '.join(str(number) for number, *_ in chain))
    else:
        chains = [[(number, point(target), point(contact),
                    point(AROUND_TARGET[number]) if number in AROUND_TARGET else None)
                   for number, (target, contact) in enumerate(zip(TARGETS, CONTACTS), 1)]]
    path_keys = [key for chain in chains for key in route(chain)]
    path_keys.append(path_keys[-1])
    assert len(path_keys) == DURATION + 1
    local = u.AnimPoseSpaces.LOCAL
    model = animation.get_editor_property('data_model_interface')
    controller = animation.get_editor_property('controller')
    controller.open_bracket('Bake eight-target Deadly Dance preview', False)
    try:
        controller.set_frame_rate(u.FrameRate(FPS, 1), False)
        controller.set_number_of_frames(u.FrameNumber(DURATION), False)
        for bone in model.get_bone_track_names():
            rest = u.AnimPoseExtensions.get_bone_pose(home, bone, local)
            if str(bone) == 'root':
                keys = []
                for position, rotation in path_keys:
                    root = u.Transform()
                    root.translation = rest.translation + position
                    root.rotation = rotation
                    root.scale3d = rest.scale3d
                    keys.append(root)
            else:
                action = []
                for frame, pose in enumerate(dash_poses):
                    dash_key = u.AnimPoseExtensions.get_bone_pose(pose, bone, local)
                    key = blend(rest, dash_key, smooth(frame / 3) * (1 - smooth((frame - 10) / 5)))
                    if shadow_upper_body(bone):
                        cut_key = u.AnimPoseExtensions.get_bone_pose(cut_poses[frame], bone, local)
                        key = blend(key, cut_key, smooth((frame - 7) / 4) * (1 - smooth((frame - 13) / 3)))
                    action.append(key)
                settle = [blend(action[-1], rest, smooth(i / 6)) for i in range(1, 7)]
                take = [rest] * LEAD + action * len(TARGETS) + settle + [rest] * (HOLD - len(settle))
                keys = take * TAKES + [rest]
            assert len(keys) == DURATION + 1
            assert controller.set_bone_track_keys(
                bone, [key.translation for key in keys], [key.rotation for key in keys],
                [key.scale3d for key in keys], False), str(bone)
    finally:
        controller.close_bracket(False)
    animation.set_editor_property('enable_root_motion', False)
    assert assets.save_loaded_asset(animation, False)
    assert abs(animation.get_play_length() - DURATION / FPS) < .01
    expected = path_keys[-1][0] - path_keys[0][0]
    first = u.AnimPoseExtensions.get_bone_pose(sample(animation, 0), 'root', local).translation
    last = u.AnimPoseExtensions.get_bone_pose(sample(animation, DURATION / FPS), 'root', local).translation
    assert (last - first - expected).length() < 1
    for take, chain in enumerate(chains):
        for index, (_, _, contact, _) in enumerate(chain, 1):
            t = (take * TAKE_FRAMES + LEAD + index * HIT - 2) / FPS
            hit = u.AnimPoseExtensions.get_bone_pose(sample(animation, t), 'root', local).translation
            assert (hit - first - (contact - point(START))).length() < 1, (take, index)
    return animation

def mesh_actor(name, asset, position, scale):
    actor = spawn(u.StaticMeshActor, name, position)
    actor.static_mesh_component.set_static_mesh(asset)
    actor.set_actor_scale3d(u.Vector(*scale))
    return actor

def build():
    if assets.does_asset_exist(MAP):
        assert levels.load_level(MAP)
        for actor in actors.get_all_level_actors():
            if actor.get_actor_label().startswith('RogueReview '):
                assert actors.destroy_actor(actor)
    else:
        assert levels.new_level(MAP)
    editor.get_editor_world().get_world_settings().set_editor_property('default_game_mode', u.GameModeBase)
    idle = load(ROGUE + 'Stances/A_Rogue_Fight')
    dummy_pose = load(ROGUE + 'Stances/A_Rogue_Field')
    mesh = load('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
    dagger = load('/Game/Combat/Weapons/MeleeReview/SM_Melee_Dagger')
    plane = load('/Engine/BasicShapes/Plane')
    cylinder = load('/Engine/BasicShapes/Cylinder')
    mesh_actor('Boden', plane, (0, 0, -4), (19, 11, 1))
    light = spawn(u.DirectionalLight, 'Licht', (0, 0, 800), u.Rotator(pitch=-64, yaw=-35))
    light.light_component.set_editor_property('intensity', 5.0)

    for index, (x, y) in enumerate(TARGETS, 1):
        mesh_actor(f'Podest {index}', cylinder, (x, y, 0), (.72, .72, .08))
        dummy = spawn(u.SkeletalMeshActor, f'Übungspuppe {index}', (x, y, 2))
        skel = dummy.skeletal_mesh_component
        skel.set_skeletal_mesh_asset(mesh)
        skel.set_editor_property('disable_post_process_blueprint', True)
        skel.override_animation_data(dummy_pose, True, False, 0., 1.)
        u.CelestBreathingEditorLibrary.preview_animation_pose(skel, dummy_pose, 0.)
        label(f'Zielnummer {index}', str(index), x, y - 42, 204, 30, u.Color(19, 45, 72))

    body = spawn(u.SkeletalMeshActor, 'Schurke', (0, 0, -8))
    skel = body.skeletal_mesh_component
    skel.set_skeletal_mesh_asset(mesh)
    skel.set_editor_property('disable_post_process_blueprint', True)
    animation = bake(idle)
    skel.override_animation_data(animation, True, False, 0., 1.)
    u.CelestBreathingEditorLibrary.preview_animation_pose(skel, animation, 0.)
    for socket, location, angles in DAGGER_DOCKS:
        weapon = spawn(u.StaticMeshActor, socket, (0, 0, 0))
        weapon.static_mesh_component.set_static_mesh(dagger)
        weapon.static_mesh_component.set_mobility(u.ComponentMobility.MOVABLE)
        weapon.attach_to_component(skel, socket, u.AttachmentRule.SNAP_TO_TARGET,
                                   u.AttachmentRule.SNAP_TO_TARGET, u.AttachmentRule.KEEP_WORLD, False)
        weapon.set_actor_relative_location(u.Vector(*location), False, False)
        weapon.set_actor_relative_rotation(u.Rotator(pitch=angles[0], yaw=angles[1], roll=angles[2]), False, False)
    play_sequence(FOLDER, 'LS_DeadlyDanceReview', body, animation, DURATION)
    editor.set_level_viewport_camera_info(EYE, u.MathLibrary.find_look_at_rotation(EYE, LOOK))
    assert levels.save_current_level()
    assert sum('bungspuppe' in actor.get_actor_label() for actor in actors.get_all_level_actors()) == 8
    u.log(f'DEADLY_DANCE_SAVED {MAP} targets=8 attack_seconds={8 * HIT / FPS:.2f}')

build()
