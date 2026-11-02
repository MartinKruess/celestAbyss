"""Repair only state 02 finger/metacarpal tracks from the existing Quinn Rifle grip."""
import unreal,json
from pathlib import Path
clip=unreal.load_asset('/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Idle_Drawn')
reference=unreal.load_asset('/Game/Characters/Mannequins/Anims/Rifle/MF_Rifle_Idle_ADS')
pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(reference,0,unreal.AnimPoseEvaluationOptions())
names=[n for n in unreal.AnimPoseExtensions.get_bone_names(pose) if str(n).startswith(('thumb_','index_','middle_','ring_','pinky_'))]
frames=unreal.AnimationLibrary.get_num_frames(clip)
ctl=clip.get_editor_property('controller');ctl.open_bracket('Repair crossbow state 02 finger anatomy',False)
try:
    tracks={str(n).lower() for n in clip.get_editor_property('data_model_interface').get_bone_track_names()}
    for n in names:
        if str(n).lower() not in tracks:ctl.add_bone_curve(n,False)
        t=unreal.AnimPoseExtensions.get_bone_pose(pose,n,unreal.AnimPoseSpaces.LOCAL)
        assert ctl.set_bone_track_keys(n,[t.translation]*(frames+1),[t.rotation]*(frames+1),[t.scale3d]*(frames+1),False)
finally:ctl.close_bracket(False)
unreal.EditorAssetLibrary.set_metadata_tag(clip,'Celest.GripCorrection','State 02 only: Quinn Rifle ADS finger and metacarpal local transforms; source preserved')
unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
Path('D:/Projects/celestAbyss/tmp/crossbow-finger-repair.json').write_text(json.dumps(dict(asset=clip.get_path_name(),bones=[str(n) for n in names],frames=frames,state06Modified=False),indent=2))
exec(open('D:/Projects/celestAbyss/unreal/ProbeCrossbowGrip.py').read())
