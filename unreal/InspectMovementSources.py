"""Inspect authored root displacement without editing any animation."""
import json
from pathlib import Path
import unreal
rows=[]
for path in ['/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Dash','/Game/Combat/Animations/Shield/A_ShieldStorm_Run_Quinn','/Game/Weapon_Shield_Animations/Animations/Anim_Weapon_Shield_Run_Root']:
    clip=unreal.load_asset(path);assert clip,path
    samples=[]
    for t in [0,clip.get_play_length()*.25,clip.get_play_length()*.5,clip.get_play_length()*.75,clip.get_play_length()]:
        pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,t,unreal.AnimPoseEvaluationOptions())
        root=unreal.AnimPoseExtensions.get_bone_pose(pose,'root',unreal.AnimPoseSpaces.LOCAL).translation
        samples.append({'seconds':t,'root':[root.x,root.y,root.z]})
    rows.append({'asset':path,'seconds':clip.get_play_length(),'enableRootMotion':clip.get_editor_property('enable_root_motion'),'forceRootLock':clip.get_editor_property('force_root_lock'),'samples':samples})
Path('D:/Projects/celestAbyss/tmp/shield-storm/root-motion-inspection.json').write_text(json.dumps(rows,indent=2))
unreal.log('[ShieldCharge] Root movement inspected; no assets changed.')
