"""Read-only metadata review in the 5.2 test project; no PIE or asset saves."""
import json
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_content_dir()).resolve()
report={'animations':[],'mesh':{},'warnings':[]}
for file in sorted((root/'StoneGolem/Animations').glob('*.uasset')):
    name='/Game/'+file.relative_to(root).with_suffix('').as_posix()
    asset=unreal.load_asset(name)
    if not isinstance(asset,unreal.AnimSequence):
        raise RuntimeError('Not an animation: '+name)
    tracks=unreal.AnimationLibrary.get_animation_track_names(asset)
    entry={'name':file.stem,'seconds':asset.get_play_length(),'frames':unreal.AnimationLibrary.get_num_frames(asset),'tracks':len(tracks),'skeleton':asset.get_editor_property('skeleton').get_path_name(),'root_motion_enabled':asset.get_editor_property('enable_root_motion')}
    if tracks:
        first=unreal.AnimationLibrary.get_bone_pose_for_frame(asset,tracks[0],0,False)
        last=unreal.AnimationLibrary.get_bone_pose_for_frame(asset,tracks[0],entry['frames'],False)
        entry['first_track']=str(tracks[0])
        entry['first_track_displacement']=list((last.translation-first.translation).to_tuple())
    report['animations'].append(entry)
mesh=unreal.load_asset('/Game/StoneGolem/Mesh/SKM_StoneGolem')
report['mesh']['name']=mesh.get_path_name()
report['mesh']['materials']=len(mesh.get_editor_property('materials'))
report['mesh']['lod_count']=len(mesh.get_editor_property('lod_info'))
report['mesh']['physics_asset']=str(mesh.get_editor_property('physics_asset'))
Path('D:/Projects/celestAbyss/tmp/golem-review52.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
unreal.log('[CelestGolemReview] Metadata inspection complete; no assets modified.')
