"""Create four independently editable Gladiator stance drafts in the review project."""
from pathlib import Path
import ast
import math as pymath
import types

import unreal as u

ROOT = Path(__file__).resolve().parent.parent
assert Path(u.Paths.project_dir()).resolve() == ROOT / "tmp/AutoAttackNativeReview"

levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
assets = u.EditorAssetLibrary
V, R = u.Vector, u.Rotator
previews = "/Game/Combat/Previews/"
level = previews + "L_GladiatorFourStances"

quinn = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
mesh = u.load_asset("/Game/Combat/Weapons/MeleeReview/SM_Melee_Handaxe")
assert quinn and mesh
pose_options = u.AnimPoseEvaluationOptions()
math = u.MathLibrary

knight = "/Game/Combat/Animations/Knight/Drafts/"
dual = previews + "GripClips/A_DualWield_KnightBase"
states = (
    ("City", "1  Stadt", knight + "A_Knight_Idle_Draft", False),
    ("Field", "2  Ausserhalb", knight + "A_Knight_Prepare_GripReview", False),
    ("Prepare", "3  Annaeherung", dual, True),
    ("Fight", "4  Kampfbereit", dual, True),
)
if editor.get_editor_world().get_path_name().split(".")[0] != level:
    assert levels.load_level(level) if assets.does_asset_exist(level) else levels.new_level(level)
prefix = "Gladiator-Vorschau | "
for actor in actors.get_all_level_actors():
    if actor.get_actor_label().startswith(prefix):
        assert actors.destroy_actor(actor)


def spawn(cls, name, location, rotation=None):
    actor = actors.spawn_actor_from_class(cls, V(*location), rotation or R())
    assert actor, name
    actor.set_actor_label(prefix + name)
    return actor


def author_stance(clip, standing, grip, body, fight, prepare_docks):
    rig = types.ModuleType("gladiator_pose_math")
    rig.math = pymath
    tree = ast.parse((ROOT / "unreal/GestureRig.py").read_text())
    functions = [node for node in tree.body if isinstance(node, ast.FunctionDef)]
    exec(compile(ast.Module(body=functions, type_ignores=[]), "GestureRig.py", "exec"), rig.__dict__)
    base = u.AnimPoseExtensions.get_anim_pose_at_time(standing, 0., pose_options)
    hands = u.AnimPoseExtensions.get_anim_pose_at_time(grip, 0., pose_options)
    rig.names = [str(name) for name in u.AnimPoseExtensions.get_bone_names(base)]
    rig.parents = {name: str(body.get_parent_bone(name)) for name in rig.names}

    def local(pose, name):
        return rig.packed(u.AnimPoseExtensions.get_bone_pose(pose, name, u.AnimPoseSpaces.LOCAL))

    pose = {name: local(base, name) for name in rig.names}
    rig.rest = rig.components(pose)
    if fight:
        root_rotation = rig.rest[rig.parents["pelvis"]]["q"]
        pelvis_offset = rig.rotate(rig.inv(root_rotation), (8, 9, -28))
        pose["pelvis"]["p"] = rig.add(pose["pelvis"]["p"], pelvis_offset)
        for side, sign, depth in (("r", -1, -25), ("l", 1, 25)):
            ankle = rig.rest["foot_" + side]["p"]
            rig.solve_leg(pose, side, rig.add(ankle, (sign * 18, depth, 0)), (sign * .38, 1, 0))
        rig.turn(pose, "spine_01", rig.axisq((1, 0, 0), pymath.radians(-33)))
        rig.turn(pose, "spine_03", rig.axisq((0, 1, 0), pymath.radians(11)))
    for side, sign in (("r", -1), ("l", 1)):
        for name in rig.names:
            if name.endswith("_" + side) and name.startswith(("thumb_", "index_", "middle_", "ring_", "pinky_")):
                pose[name]["q"] = local(hands, name)["q"]
        upper, lower, hand = [bone + "_" + side for bone in ("upperarm", "lowerarm", "hand")]
        upper_direction = (sign * .24, -.02, -1)
        lower_direction = (sign * .11, .24, -1)
        target = (sign * .67, .20, -.72)
        if fight:
            upper_direction = (sign * .83, -.16 if side == "r" else .22, -.65)
            lower_direction = (.12, .96, -.28)
            target = (.24, .32, -1)
            if side == "r":  # Left side of the front-facing reference.
                upper_direction = (-.55, -1, .08)
                lower_direction = (-.31, -.63, -1)
                target = (-.23, -.55, -1)
        for start, end, direction in (
            (upper, lower, upper_direction),
            (lower, hand, lower_direction),
        ):
            current = rig.components(pose)
            ray = rig.sub(current[end]["p"], current[start]["p"])
            rig.turn(pose, start, rig.between(ray, direction))
        current = rig.components(pose)
        if fight:
            _, _, dock_rotation = prepare_docks[side]
            forearm_axis = rig.sub(current[hand]["p"], current[lower]["p"])
            dock_quat = dock_rotation.quaternion().to_tuple()
            held_shaft = rig.rotate(rig.qmul(current[hand]["q"], dock_quat), (0, 0, 1))
            current_basis = math.make_rot_from_zx(V(*forearm_axis), V(*held_shaft)).quaternion().to_tuple()
            target_basis = math.make_rot_from_zx(V(*forearm_axis), V(*target)).quaternion().to_tuple()
            rig.turn(pose, lower, rig.qmul(target_basis, rig.inv(current_basis)))
            current = rig.components(pose)
            hand_rotation = current[hand]["q"]
            shaft = rig.rotate(rig.qmul(hand_rotation, dock_quat), (0, 0, 1))
            edge = V(-.85, .20, -1) if side == "r" else V(.20, 1, -.16)
            weapon_rotation = math.make_rot_from_zx(V(*shaft), edge).quaternion().to_tuple()
            socket, location, _ = prepare_docks[side]
            fight_docks[side] = (socket, location, u.Quat(*rig.qmul(rig.inv(hand_rotation), weapon_rotation)).rotator())
        else:
            shaft = rig.sub(current["index_01_" + side]["p"], current["pinky_01_" + side]["p"])
            if rig.dot(shaft, target) < 0:
                shaft = rig.mul(shaft, -1)
            rig.turn(pose, hand, rig.between(shaft, target))
    if fight:
        rig.turn(pose, "head", rig.axisq((1, 0, 0), pymath.radians(14)))
    rig.turn(pose, "head", rig.axisq((0, 0, 1), pymath.radians(-24)))
    for marker, hand in (("ik_hand_gun", "hand_r"), ("ik_hand_l", "hand_l"), ("ik_hand_r", "hand_r"),
                         ("ik_foot_l", "foot_l"), ("ik_foot_r", "foot_r")):
        if marker in pose:
            current = rig.components(pose)
            parent = current[rig.parents[marker]]
            inverse = rig.inv(parent["q"])
            pose[marker]["p"] = rig.rotate(inverse, rig.sub(current[hand]["p"], parent["p"]))
            pose[marker]["q"] = rig.qmul(inverse, current[hand]["q"])

    controller = clip.get_editor_property("controller")
    tracks = {str(name) for name in clip.get_editor_property("data_model_interface").get_bone_track_names()}
    controller.open_bracket("Gladiator: Kampfbereit" if fight else "Gladiator: Annäherung", False)
    try:
        for name, transform in pose.items():
            if name not in tracks:
                controller.add_bone_curve(name, False)
            assert controller.set_bone_track_keys(
                name, [V(*transform["p"])] * 2, [u.Quat(*transform["q"])] * 2,
                [V(*transform["s"])] * 2, False,
            ), name
    finally:
        controller.close_bracket(False)


def axe_dock(pose, side, sign, drawn):
    def bone(name):
        return u.AnimPoseExtensions.get_bone_pose(pose, name, u.AnimPoseSpaces.WORLD)

    if drawn:
        socket = "hand_" + side
        index = bone("index_01_" + side).translation
        pinky = bone("pinky_01_" + side).translation
        middle = bone("middle_01_" + side).translation
        finger = bone("middle_02_" + side).translation
        shaft = index - pinky
        if shaft.z > 0:
            shaft = pinky - index
        center = (index + pinky) * .5 + (finger - middle) * .40
        rotation = math.make_rot_from_zx(shaft, V(0, 1, -.35))
    else:
        socket = "spine_03"
        spine = bone(socket).translation
        # Mesh +Z points toward the axe head and +X points toward the cutting edge.
        center = spine + V(sign * 17, -17, 32)
        rotation = math.make_rot_from_zx(V(-sign * .13, -.10, -1), V(sign, -.18, 0))
    parent = bone(socket)
    relative_position = math.inverse_transform_location(parent, center)
    relative_rotation = math.inverse_transform_rotation(parent, rotation)
    return socket, relative_position, relative_rotation


floor = spawn(u.StaticMeshActor, "Boden", (0, 0, -1))
floor.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Plane"))
floor.set_actor_scale3d(V(13, 9, 1))
for index, (pitch, yaw, intensity) in enumerate([(-42, 55, 4.5), (-50, 150, 2.5), (-35, -60, 1.8)]):
    light = spawn(u.DirectionalLight, f"Licht {index + 1}", (0, 0, 330), R(pitch=pitch, yaw=yaw))
    light.light_component.set_editor_property("intensity", intensity)

prepare_docks = {}
fight_docks = {}
for index, (key, title, source, drawn) in enumerate(states):
    destination = previews + "Gladiator/A_Gladiator_" + key + "_Draft"
    clip = u.load_asset(destination) if assets.does_asset_exist(destination) else assets.duplicate_asset(source, destination)
    assert isinstance(clip, u.AnimSequence), source
    x = (index - 1.5) * 176
    figure = spawn(u.SkeletalMeshActor, title, (x, 0, 0))
    body = figure.skeletal_mesh_component
    body.set_skeletal_mesh_asset(quinn)
    if drawn:
        author_stance(clip, u.load_asset(knight + "A_Knight_Prepare_GripReview"), u.load_asset(dual), body,
                      key == "Fight", prepare_docks)
    assert assets.save_loaded_asset(clip, False)
    body.set_editor_property("disable_post_process_blueprint", True)
    body.override_animation_data(clip, False, False, 0., 1.)
    body.set_update_animation_in_editor(True)
    pose = u.AnimPoseExtensions.get_anim_pose_at_time(clip, 0., pose_options)
    for side, sign in (("r", -1), ("l", 1)):
        dock = fight_docks.get(side, prepare_docks[side]) if key == "Fight" else axe_dock(pose, side, sign, drawn)
        if key == "Prepare":
            prepare_docks[side] = dock
        socket, location, rotation = dock
        axe = spawn(u.StaticMeshActor, f"{title} | Axt {side}", (x, 0, 0))
        component = axe.static_mesh_component
        component.set_static_mesh(mesh)
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        rule = u.AttachmentRule.SNAP_TO_TARGET
        assert axe.attach_to_component(body, socket, rule, rule, rule, False)
        axe.set_actor_relative_location(location, False, False)
        axe.set_actor_relative_rotation(rotation, False, False)
    tag = spawn(u.TextRenderActor, title + " | Schild", (x, 62, 14), R(yaw=90))
    tag.text_render.set_text(title)
    tag.text_render.set_world_size(15)
    tag.text_render.set_editor_property("horizontal_alignment", u.HorizTextAligment.EHTA_CENTER)
    u.log(f"GLADIATOR_STANCE {key} {clip.get_path_name()} drawn={drawn}")

eye, target = V(0, 580, 165), V(0, 0, 94)
editor.set_level_viewport_camera_info(eye, u.MathLibrary.find_look_at_rotation(eye, target))
assert levels.save_current_level()
