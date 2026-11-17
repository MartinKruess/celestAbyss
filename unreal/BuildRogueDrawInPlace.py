"""Align the Schurke draw clip to its standing footprint and report the Abenteurer grip dock."""
import unreal as u

assets = u.EditorAssetLibrary
draw = '/Game/Combat/Animations/WeaponDraw/'
opts = u.AnimPoseEvaluationOptions()
opts.set_editor_property('should_retarget', False)

def pose(clip, time):
    return u.AnimPoseExtensions.get_anim_pose_at_time(clip, time, opts)

def bone(frame, name, space=u.AnimPoseSpaces.WORLD):
    return u.AnimPoseExtensions.get_bone_pose(frame, name, space)

sword = assets.load_asset(draw + 'A_Draw_Adventurer')
standing = assets.load_asset('/Game/Combat/Animations/Adventurer/Stances/A_Adventurer_Field_SwordPose')
stand = pose(standing, 0.)
for frame in (60, 72, 76, 80, 84):
    sample = pose(sword, frame / 88.)
    hand_dock = u.Transform(u.Vector(-5.349102, 3.230129, -5.929521),
                            u.Rotator(pitch=7.139399, yaw=90.344485, roll=11.026060))
    world_dock = u.MathLibrary.compose_transforms(hand_dock, bone(sample, 'hand_r'))
    local_dock = u.MathLibrary.make_relative_transform(world_dock, bone(sample, 'spine_03'))
    on_back = u.MathLibrary.compose_transforms(local_dock, bone(stand, 'spine_03'))
    forward = on_back.rotation.rotate_vector(u.Vector(0,0,1))
    u.log(f'DRAW_SWORD_DOCK {frame}: position={local_dock.translation.to_tuple()} rotation={local_dock.rotation.rotator()} world_position={on_back.translation.to_tuple()} blade_dir={forward.to_tuple()}')

source = assets.load_asset(draw + 'A_Draw_DualDaggers')
field = assets.load_asset('/Game/Combat/Animations/Rogue/Stances/A_Rogue_Field')
target = draw + 'A_Draw_DualDaggers_InPlace'

def foot_center(frame):
    return (bone(frame, 'foot_l').translation + bone(frame, 'foot_r').translation) * .5

anchor = foot_center(pose(field, 0.))
rate = source.get_editor_property('data_model_interface').get_frame_rate()
fps = rate.numerator / rate.denominator
count = round(source.get_play_length() * fps)
frames = [pose(source, i / fps) for i in range(count + 1)]
roots = [bone(frame, 'root', u.AnimPoseSpaces.LOCAL) for frame in frames]
offsets = []
for frame, root in zip(frames, roots):
    shift = anchor - foot_center(frame) + root.translation
    shift.z = 0.
    offsets.append(u.MathLibrary.inverse_transform_direction(root, shift))

clip = assets.load_asset(target) if assets.does_asset_exist(target) else assets.duplicate_asset(source.get_path_name(), target)
assert clip, target
mesh = assets.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
component = u.new_object(u.SkeletalMeshComponent)
component.set_skeletal_mesh_asset(mesh)
model = clip.get_editor_property('data_model_interface')
controller = clip.get_editor_property('controller')
controller.open_bracket('Keep dagger draw planted on the Rogue standing footprint', False)
try:
    for name in model.get_bone_track_names():
        is_root = str(name) == 'root'
        if not is_root and str(component.get_parent_bone(name)) != 'root':
            continue
        keys = [bone(frame, name, u.AnimPoseSpaces.LOCAL) for frame in frames]
        positions = [u.Vector(0, 0, key.translation.z) for key in keys] if is_root else [
            key.translation + offset for key, offset in zip(keys, offsets)]
        assert controller.set_bone_track_keys(name, positions, [key.rotation for key in keys],
                                              [key.scale3d for key in keys], False), str(name)
finally:
    controller.close_bracket(False)
clip.set_editor_property('enable_root_motion', False)
if 'WeaponDrawGrip' not in [str(name) for name in u.AnimationLibrary.get_unique_marker_names(clip)]:
    u.AnimationLibrary.add_animation_sync_marker(clip, 'WeaponDrawGrip', 126 / fps, '1')
assert assets.save_loaded_asset(clip, False)
errors = []
for frame in range(count + 1):
    center = foot_center(pose(clip, frame / fps))
    errors.append(((center.x - anchor.x)**2 + (center.y - anchor.y)**2)**.5)
assert max(errors) < 1., max(errors)
u.log(f'DRAW_ROGUE_SAVED {count} frames, maximum horizontal support midpoint error {max(errors):.4f} cm')
