"""Remove horizontal root travel from the two breaker clips, preserving pose keys."""
import json, math, shutil, time
from pathlib import Path
import unreal

workspace = Path('D:/Projects/celestAbyss')
project = Path(unreal.Paths.project_dir()).resolve()
assert project == (workspace/'tmp/DownloadedAnimationReview').resolve()
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world(), 'Stop PIE first'
backup = workspace / 'unreal/AnimationWork/Knight' / ('AutoAttackBeforeInPlace-' + str(time.time_ns()))
backup.mkdir(parents=True)
report = []
for name in ['A_OneHand_ClubCombo_Quinn']:
    asset = '/Game/Weapon_Shield_Animations/Animations/Downloads/' + name
    clip = unreal.load_asset(asset)
    assert clip
    file = project / 'Content/Weapon_Shield_Animations/Animations/Downloads' / (name + '.uasset')
    assert asset not in [p.get_path_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()], 'Save pending animation changes first'
    shutil.copy2(file, backup / file.name)
    count = unreal.AnimationLibrary.get_num_frames(clip)
    options = unreal.AnimPoseEvaluationOptions()
    options.set_editor_property('evaluate_curves', False)
    names = [str(n) for n in clip.get_editor_property('data_model_interface').get_bone_track_names()]
    frames = []
    for i in range(count + 1):
        pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(clip, clip.get_play_length()*i/count, options)
        frames.append({bone: unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.LOCAL) for bone in names})
    roots = [frame['root'] for frame in frames]
    start = roots[0].translation
    travel = max(math.hypot(t.translation.x-start.x, t.translation.y-start.y) for t in roots)
    controller = clip.get_editor_property('controller')
    controller.open_bracket('Remove knight autoattack horizontal root travel', False)
    try:
        assert controller.set_bone_track_keys('root',
            [unreal.Vector(start.x, start.y, t.translation.z) for t in roots],
            [t.rotation for t in roots], [t.scale3d for t in roots], False)
    finally:
        controller.close_bracket(False)
    max_xy = max_z = max_other = max_rotation = 0.
    for i, before in enumerate(frames):
        pose = unreal.AnimPoseExtensions.get_anim_pose_at_time(clip, clip.get_play_length()*i/count, options)
        for bone in names:
            after = unreal.AnimPoseExtensions.get_bone_pose(pose, bone, unreal.AnimPoseSpaces.LOCAL)
            old = before[bone]
            if bone == 'root':
                max_xy = max(max_xy, math.hypot(after.translation.x-start.x, after.translation.y-start.y))
                max_z = max(max_z, abs(after.translation.z-old.translation.z))
            else:
                max_other = max(max_other, (after.translation-old.translation).length())
            dot = abs(sum(a*b for a,b in zip(after.rotation.to_tuple(), old.rotation.to_tuple())))
            max_rotation = max(max_rotation, 2*math.acos(min(1.,dot)))
    assert max_xy < .01 and max_z < .01 and max_other < .01 and max_rotation < .002, (max_xy,max_z,max_other,max_rotation)
    unreal.EditorAssetLibrary.set_metadata_tag(clip, 'Celest.InPlace', 'Horizontal root travel removed; source rotation/height and body tracks preserved')
    assert unreal.EditorAssetLibrary.save_loaded_asset(clip, False)
    report.append(dict(asset=asset, frames=count+1, beforeHorizontalTravelCm=travel,
        afterHorizontalTravelCm=max_xy, maxRootHeightChangeCm=max_z,
        maxOtherLocalPositionChangeCm=max_other, maxRotationChangeRadians=max_rotation))
(workspace/'unreal/AnimationWork/Knight/autoattack-in-place.json').write_text(json.dumps(dict(backup=str(backup), clips=report), indent=2))
unreal.log('[BreakersInPlace] Saved and verified knight autoattack')

unreal.SystemLibrary.quit_editor()
