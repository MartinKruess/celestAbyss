"""Create the class-by-class auto-attack staging level in the review project."""
from pathlib import Path
import json
import re

import unreal as u

root = Path(__file__).resolve().parent.parent
assert Path(u.Paths.project_dir()).resolve() == root / "tmp/AutoAttackNativeReview"
level_path = "/Game/Combat/Previews/L_AutoAttackWeaponStances"
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
assets = u.EditorAssetLibrary
assert levels.load_level(level_path) if assets.does_asset_exist(level_path) else levels.new_level(level_path)

prefix = "Auto-Attack | "
for actor in actors.get_all_level_actors():
    if actor.get_actor_label().startswith(prefix):
        assert actors.destroy_actor(actor)

def spawn(cls, label, position, yaw=0):
    actor = actors.spawn_actor_from_class(cls, u.Vector(*position), u.Rotator(yaw=yaw))
    assert actor
    actor.set_actor_label(prefix + label)
    return actor

def static(label, mesh, position, scale=(1, 1, 1)):
    actor = spawn(u.StaticMeshActor, label, position)
    actor.static_mesh_component.set_static_mesh(mesh)
    actor.set_actor_scale3d(u.Vector(*scale))
    return actor

quinn = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
cube = u.load_asset("/Engine/BasicShapes/Cube")
sphere = u.load_asset("/Engine/BasicShapes/Sphere")
assert quinn and cube and sphere
plugin = root / "unreal/Plugins/CelestFrontendApi/Source/CelestFrontendApi"
knight = (plugin / "Public/CelestKnightPose.h").read_text()
knight_docks = re.findall(r"FTransform\(FQuat\(([^)]+)\),FVector\(([^)]+)\)", knight)[-2:]
crossbow = (plugin / "Private/CelestCrossbowPose.h").read_text()
crossbow_dock = re.search(r"case 4: return FTransform\(FRotator\(([^)]+)\),FVector\(([^)]+)\)", crossbow).groups()
axe_dock = json.loads((root / "unreal/ArtSource/Weapons/CrystalGreataxe/stances.json").read_text())["states"][-1]

def numbers(values):
    return tuple(float(value) for value in values.split(","))

def inverse_quat(rotation):
    x, y, z, w = rotation.to_tuple()
    return u.Quat(-x, -y, -z, w)

def mirror_quat(rotation):
    x, y, z, w = rotation.to_tuple()
    return u.Quat(x, -y, -z, w)
weapon_root = "/Game/Combat/Weapons/"
staff = "MeleeReview/SM_Melee_MageStaff"
axe = "MeleeReview/SM_Melee_Handaxe"
dagger = "MeleeReview/SM_Melee_Dagger"
mace = "MeleeReview/SM_Melee_ArcaneMace"
dual_wield = {"Gladiator", "Schurke", "Schamane"}
two_handed = {"Heiler", "Luminet", "Ritualist", "Kräuterkundler", "Druide"}
stations = [
    ("Heiler", (staff,)),
    ("Luminet", (staff,)),
    ("Ritualist", (staff,)),
    ("Kräuterkundler", (staff,)),
    ("Gladiator", (axe, axe)),
    ("Schurke", (dagger, dagger)),
    ("Druide", ("MeleeReview/SM_Melee_ArcaneGreatmace",)),
    ("Schamane", (mace, mace)),
    ("Ritter", ("Knight/Prototype/SM_KnightSword", "Knight/Prototype/SM_KnightShield")),
    ("Abenteurer", ("Adventurer/Draft/SM_AdventurerGreatsword",)),
    ("Butcher", ("CrystalGreataxe/Draft/SM_CrystalGreataxe",)),
    ("Jäger", ("Bows/Prototype/BP_PrototypeBow",)),
    ("Nachtjäger", ("Crossbows/Prototype/BP_PrototypeCrossbow",)),
]

animations = {
    "Abenteurer": "/Game/Combat/Animations/Adventurer/Candidates/A_Standing_Melee_Combo_Attack_Ver_2",
    "Butcher": "/Game/Combat/Animations/Adventurer/Candidates/A_Standing_Melee_Combo_Attack_Ver_2",
    "Ritter": "/Game/Weapon_Shield_Animations/Animations/Downloads/A_OneHand_ClubCombo_Quinn",
    "Jäger": "/Game/Combat/Animations/Bow/ReferenceWork/A_BowFight_ReferenceWork",
    "Nachtjäger": "/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Fire_Soft",
}
grip_poses = {
    "Ritter": "/Game/Combat/Animations/Knight/Drafts/A_Knight_Fight_GripReview",
    "Abenteurer": "/Game/Combat/Animations/Adventurer/Stances/A_Adventurer_Fight_SwordPose",
    "Butcher": "/Game/Combat/Animations/CrystalGreataxe/Stances/A_CrystalGreataxe_Fight",
}

def apply_saved_fingers(clip, name, reference_path):
    reference = u.load_asset(reference_path)
    assert isinstance(reference, u.AnimSequence), reference_path
    destination = "/Game/Combat/Previews/GripClips/A_" + name + "_GripReview"
    if assets.does_asset_exist(destination):
        return u.load_asset(destination)
    result = assets.duplicate_asset(clip.get_path_name(), destination)
    options = u.AnimPoseEvaluationOptions()
    pose = u.AnimPoseExtensions.get_anim_pose_at_time(reference, 0., options)
    controller = result.get_editor_property("controller")
    model = result.get_editor_property("data_model_interface")
    track_names = {str(bone) for bone in model.get_bone_track_names()}
    key_count = u.AnimationLibrary.get_num_frames(result)
    controller.open_bracket("Reuse authored grip fingers", False)
    try:
        for bone in u.AnimPoseExtensions.get_bone_names(pose):
            if not re.match(r"^(thumb|index|middle|ring|pinky|metacarpal)", str(bone)):
                continue
            transform = u.AnimPoseExtensions.get_bone_pose(pose, bone, u.AnimPoseSpaces.LOCAL)
            if str(bone) not in track_names:
                controller.add_bone_curve(bone, False)
            assert controller.set_bone_track_keys(bone, [transform.translation] * key_count,
                                                  [transform.rotation] * key_count,
                                                  [transform.scale3d] * key_count, False)
    finally:
        controller.close_bracket(False)
    assert assets.save_loaded_asset(result, False)
    return result

def mirrored_knight_stance(body):
    reference = u.load_asset(grip_poses["Ritter"])
    options = u.AnimPoseEvaluationOptions()
    pose = u.AnimPoseExtensions.get_anim_pose_at_time(reference, 0., options)
    destination = "/Game/Combat/Previews/GripClips/A_DualWield_KnightBase"
    if assets.does_asset_exist(destination):
        return u.load_asset(destination)
    clip = assets.duplicate_asset(reference.get_path_name(), destination)
    controller = clip.get_editor_property("controller")
    tracks = {str(bone) for bone in clip.get_editor_property("data_model_interface").get_bone_track_names()}
    bones = [str(bone) for bone in u.AnimPoseExtensions.get_bone_names(pose)]
    bone_set = set(bones)
    component_rotations = {}
    controller.open_bracket("Mirror the knight weapon arm for the off hand", False)
    try:
        for curve in u.AnimationLibrary.get_animation_curve_names(clip, u.RawCurveTrackTypes.RCT_TRANSFORM):
            u.AnimationLibrary.remove_curve(clip, curve, False)
        controller.set_frame_rate(u.FrameRate(60, 1), False)
        controller.set_number_of_frames(u.FrameNumber(1), False)
        for bone in bones:
            transform = u.AnimPoseExtensions.get_bone_pose(pose, bone, u.AnimPoseSpaces.LOCAL)
            rotation = transform.rotation
            parent = str(body.get_parent_bone(bone))
            parent_rotation = component_rotations.get(parent, u.Quat(0, 0, 0, 1))
            right = bone[:-1] + "r"
            if bone.endswith("_l") and right in bone_set and re.match(
                    r"^(clavicle|upperarm|lowerarm|hand|thumb|index|middle|ring|pinky)", bone):
                rest_right = body.get_socket_transform(right).rotation
                rest_left = body.get_socket_transform(bone).rotation
                authored = u.AnimPoseExtensions.get_bone_pose(pose, right, u.AnimPoseSpaces.WORLD).rotation
                mirrored = mirror_quat(authored * inverse_quat(rest_right)) * rest_left
                rotation = inverse_quat(parent_rotation) * mirrored
            component_rotations[bone] = parent_rotation * rotation
            if bone not in tracks:
                controller.add_bone_curve(bone, False)
            assert controller.set_bone_track_keys(bone, [transform.translation] * 2,
                                                  [rotation] * 2, [transform.scale3d] * 2, False), bone
    finally:
        controller.close_bracket(False)
    assert assets.save_loaded_asset(clip, False)
    return clip

dual_stance = None
static("Boden", cube, (920, 1350, -15), (26, 40, .3))
for index, (name, weapon_paths) in enumerate(stations):
    row, column = divmod(index, 4)
    x, y = column * 620, row * 870
    ranged = index < 4 or index >= 11
    distance = 420 if ranged else 155
    character = spawn(u.SkeletalMeshActor, name + " | Charakter", (x, y, 1))
    body = character.skeletal_mesh_component
    body.set_skeletal_mesh_asset(quinn)
    if name in dual_wield or name in two_handed:
        if name in dual_wield:
            if dual_stance is None:
                dual_stance = mirrored_knight_stance(body)
            clip = dual_stance
        else:
            clip = u.load_asset(grip_poses["Butcher"])
        assert isinstance(clip, u.AnimSequence), name
        body.set_editor_property("disable_post_process_blueprint", True)
        body.override_animation_data(clip, False, False, 0., 1.)
        body.set_update_animation_in_editor(True)
    elif name in animations:
        clip = u.load_asset(animations[name])
        assert isinstance(clip, u.AnimSequence), animations[name]
        if name in grip_poses:
            clip = apply_saved_fingers(clip, name, grip_poses[name])
        body.set_editor_property("disable_post_process_blueprint", True)
        body.override_animation_data(clip, True, True, 0., 1.)
        body.set_update_animation_in_editor(True)
    character.tags = [u.Name("AutoAttackCharacter")]
    target_y = y + distance
    stand = static(name + " | Übungspuppe", cube, (x, target_y, 49), (.18, .18, .98))
    stand.tags = [u.Name("AutoAttackDummy")]
    static(name + " | Puppenrumpf", cube, (x, target_y, 111), (.55, .26, .66))
    static(name + " | Puppenkopf", sphere, (x, target_y, 157), (.29, .29, .29))
    sign = spawn(u.TextRenderActor, name + " | Schild", (x + 125, y + 115, 190), -90)
    sign.text_render.set_text(name)
    sign.text_render.set_world_size(32)
    for slot, path in enumerate(weapon_paths):
        label = name + f" | Testwaffe {slot + 1}"
        if "/BP_" in path:
            weapon_class = assets.load_blueprint_class(weapon_root + path)
            assert weapon_class, path
            weapon_actor = spawn(weapon_class, label, (x, y, 82))
        else:
            weapon = u.load_asset(weapon_root + path)
            assert weapon, path
            weapon_actor = static(label, weapon, (x, y, 82))
            weapon_actor.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        left = slot == 1 or name == "Jäger"
        socket = "hand_l" if left else "hand_r"
        location = u.Vector()
        rotation = u.Rotator(roll=90 if left else -90)
        if name == "Ritter":
            quat, offset = knight_docks[slot]
            socket = "lowerarm_l" if slot == 1 else "hand_r"
            rotation, location = u.Quat(*numbers(quat)).rotator(), u.Vector(*numbers(offset))
        elif name == "Jäger":
            rotation, location = u.Rotator(roll=180), u.Vector(7, -3, 0)
        elif name == "Nachtjäger":
            angles, offset = crossbow_dock
            pitch, yaw, roll = numbers(angles)
            rotation = u.Rotator(pitch=pitch, yaw=yaw, roll=roll)
            location = u.Vector(*numbers(offset))
        elif name == "Butcher" or name in two_handed:
            rotation, location = u.Rotator(*axe_dock["rotation"]), u.Vector(*axe_dock["position"])
        elif name == "Abenteurer":
            rotation = u.Rotator(pitch=-7.139466, yaw=-89.655490, roll=-11.026072)
            location = u.Vector(-5.334180, .749573, -6.240226)
        elif name in dual_wield:
            quat, offset = knight_docks[0]
            rotation, location = u.Quat(*numbers(quat)).rotator(), u.Vector(*numbers(offset))
            pose = u.AnimPoseExtensions.get_anim_pose_at_time(dual_stance, 0., u.AnimPoseEvaluationOptions())
            right_hand = u.AnimPoseExtensions.get_bone_pose(pose, "hand_r", u.AnimPoseSpaces.WORLD)
            left_hand = u.AnimPoseExtensions.get_bone_pose(pose, "hand_l", u.AnimPoseSpaces.WORLD)
            world_rotation = right_hand.rotation * rotation.quaternion()
            if left:
                world_rotation = mirror_quat(world_rotation)
                local_offset = u.MathLibrary.transform_direction(right_hand, location)
                mirrored_offset = u.Vector(-local_offset.x, local_offset.y, local_offset.z)
                location = u.MathLibrary.inverse_transform_direction(left_hand, mirrored_offset)
            if name in {"Gladiator", "Schurke"}:
                shaft = u.MathLibrary.get_up_vector(world_rotation.rotator())
                world_rotation = u.MathLibrary.make_rot_from_zx(shaft, u.Vector(0, 1, -.65)).quaternion()
            hand = left_hand if left else right_hand
            rotation = (inverse_quat(hand.rotation) * world_rotation).rotator()
        snap = u.AttachmentRule.SNAP_TO_TARGET
        weapon_actor.root_component.set_mobility(u.ComponentMobility.MOVABLE)
        assert weapon_actor.attach_to_component(body, socket, snap, snap, snap, False)
        weapon_actor.set_actor_relative_location(location, False, False)
        weapon_actor.set_actor_relative_rotation(rotation, False, False)
        weapon_actor.tags = [u.Name("AutoAttackWeapon")]
    u.log(f"AUTO_ATTACK_STATION {name} distance_cm={distance} weapons={len(weapon_paths)}")

light = spawn(u.DirectionalLight, "Licht", (0, 0, 400))
light.set_actor_rotation(u.Rotator(pitch=-55, yaw=-40), False)
light.light_component.set_mobility(u.ComponentMobility.MOVABLE)
light.light_component.set_editor_property("intensity", 5.)
eye = u.Vector(1040, -1750, 2400)
focus = u.Vector(890, 1090, 0)
u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(
    eye, u.MathLibrary.find_look_at_rotation(eye, focus))
assert levels.save_current_level()
assert levels.load_level(level_path)
placed = actors.get_all_level_actors()
for tag in ("AutoAttackCharacter", "AutoAttackDummy"):
    assert sum(u.Name(tag) in actor.tags for actor in placed) == len(stations)
weapons = [actor for actor in placed if u.Name("AutoAttackWeapon") in actor.tags]
assert len(weapons) == sum(len(paths) for _, paths in stations)
assert all(actor.get_attach_parent_actor() for actor in weapons)
u.log(f"AUTO_ATTACK_REVIEW_SAVED {level_path} stations={len(stations)}")
