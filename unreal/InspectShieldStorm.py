"""Read shield charge source and matching run poses; never alter assets."""
import json
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss/tmp/shield-storm')
root.mkdir(parents=True,exist_ok=True)
entries=[]
for name in ['Anim_Weapon_Shield_Attack_stormforwards','Anim_Weapon_Shield_Run','Anim_Weapon_Shield_Run_Root']:
    clip=unreal.load_asset('/Game/Weapon_Shield_Animations/Animations/'+name)
    assert clip,name
    model=clip.get_editor_property('data_model_interface')
    names=[str(n) for n in model.get_bone_track_names()]
    rate=model.get_frame_rate()
    fps=rate.numerator/rate.denominator
    frames=[]
    for f in range(round(clip.get_play_length()*fps)+1):
        pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,f/fps,unreal.AnimPoseEvaluationOptions())
        row={}
        for bone in names:
            tr=unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.LOCAL)
            row[bone]={'p':[tr.translation.x,tr.translation.y,tr.translation.z], 'q':[tr.rotation.x,tr.rotation.y,tr.rotation.z,tr.rotation.w], 's':[tr.scale3d.x,tr.scale3d.y,tr.scale3d.z]}
        frames.append(row)
    entry={'name':name,'asset':clip.get_path_name(),'skeleton':clip.get_skeleton().get_path_name(),'fps':fps,'seconds':clip.get_play_length(),'names':names,'frames':frames}
    (root/(name+'.json')).write_text(json.dumps(entry))
    entries.append({k:v for k,v in entry.items() if k not in ('frames','names')})
(root/'inspection.json').write_text(json.dumps(entries,indent=2))
unreal.log('[ShieldStorm] Source and run inspection complete.')
