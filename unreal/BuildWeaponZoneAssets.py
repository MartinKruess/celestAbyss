"""Copy the selected dagger run to the gameplay skeleton; export grip-aligned belt docks.

Existing review clips, poses and levels are never overwritten.
"""
import json
import shutil
from datetime import datetime
from pathlib import Path
import unreal as u

ROOT = Path(globals().get('__file__', 'D:/Projects/celestAbyss/unreal/BuildWeaponZoneAssets.py')).resolve().parents[1]
options = u.AnimPoseEvaluationOptions()
options.set_editor_property('should_retarget', False)
source = u.load_asset('/Game/DualDagger_AnimSet/Animations/UE5/NonCombat_Anims/Running/Anim_running_forward1')
mesh = u.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
assert source and mesh
folder = '/Game/Combat/Animations/Rogue/Locomotion'
path = folder + '/A_Rogue_FieldRun'
file = Path(u.Paths.project_content_dir()) / (path[6:] + '.uasset')
if file.exists():
    backup = ROOT / 'tmp/weapon-zone-asset-backup' / datetime.now().strftime('%Y%m%d-%H%M%S')
    backup.mkdir(parents=True, exist_ok=True)
    shutil.copy2(file, backup / file.name)
factory = u.AnimSequenceFactory()
factory.set_editor_property('target_skeleton', mesh.get_editor_property('skeleton'))
clip = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset('A_Rogue_FieldRun', folder, u.AnimSequence, factory)
model = source.get_editor_property('data_model_interface')
rate = u.FrameRate(60, 1)
fps = 60
clip.get_editor_property('platform_target_frame_rate').set_editor_property('default', rate)
frames = round(source.get_play_length() * fps)
samples = [u.AnimPoseExtensions.get_anim_pose_at_time(source, min(i / fps, source.get_play_length()), options) for i in range(frames + 1)]
controller = clip.get_editor_property('controller')
controller.open_bracket('Bind selected dagger run to gameplay skeleton', False)
try:
    controller.set_frame_rate(rate, False)
    controller.set_number_of_frames(u.FrameNumber(frames), False)
    for name in model.get_bone_track_names():
        keys = [u.AnimPoseExtensions.get_bone_pose(p, name, u.AnimPoseSpaces.LOCAL) for p in samples]
        controller.add_bone_curve(name, False)
        positions = [u.Vector(0, 0, k.translation.z) if str(name) == 'root' else k.translation for k in keys]
        assert controller.set_bone_track_keys(name, positions, [k.rotation for k in keys], [k.scale3d for k in keys], False)
finally:
    controller.close_bracket(False)
clip.set_editor_property('enable_root_motion', False)
assert u.EditorAssetLibrary.save_loaded_asset(clip, False)

draw = u.load_asset('/Game/Combat/Animations/WeaponDraw/A_Draw_DualDaggers_InPlace')
sample = u.AnimPoseExtensions.get_anim_pose_at_time(draw, 126 / 96, options)
bone = lambda name: u.AnimPoseExtensions.get_bone_pose(sample, name, u.AnimPoseSpaces.WORLD)
rows = []
for side, position, angles in (
    ('r', (-11.505758, 1.821971, -.666932), (10.347149, 21.374561, -2.600265)),
    ('l', (11.505336, -1.822268, .666884), (-10.067763, -124.991052, 176.472595))):
    dock = u.Transform(u.Vector(*position), u.Rotator(pitch=angles[0], yaw=angles[1], roll=angles[2]))
    world = u.MathLibrary.compose_transforms(dock, bone('hand_' + side))
    belt = u.MathLibrary.make_relative_transform(world, bone('pelvis'))
    rotation = belt.rotation.rotator()
    rows.append(dict(side=side, socket='pelvis', position=list(belt.translation.to_tuple()),
                     rotation=[rotation.pitch, rotation.yaw, rotation.roll]))
report = dict(run=path, source=source.get_path_name(), skeleton=mesh.get_editor_property('skeleton').get_path_name(),
              frames=frames, fps=fps, gripSeconds=126 / 96, docks=rows)
out = ROOT / 'unreal/AnimationWork/Rogue/weapon-zone-bindings.json'
out.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
zone_path = '/Game/Combat/World/BP_WeaponTransitionZone'
if not u.EditorAssetLibrary.does_asset_exist(zone_path):
    factory = u.BlueprintFactory()
    factory.set_editor_property('parent_class', u.CelestWeaponTransitionZone)
    zone = u.AssetToolsHelpers.get_asset_tools().create_asset('BP_WeaponTransitionZone', '/Game/Combat/World', u.Blueprint, factory)
    assert zone and u.EditorAssetLibrary.save_loaded_asset(zone, False)
u.log('WEAPON_ZONE_ASSETS_SAVED')
