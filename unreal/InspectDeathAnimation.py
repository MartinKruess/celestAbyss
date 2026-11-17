"""Read available existing death clips without changing assets or play state."""
import json
from pathlib import Path
import unreal
rows=[]
mesh=unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
for path in ('/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01','/Game/Characters/Mannequins/Anims/Death/MM_Death_Back_01','/Game/Characters/Mannequins/Anims/Death/MM_Death_Right_01','/Game/Combat/Animations/Wizard/A_Herby_DieAnim'):
    clip=unreal.load_asset(path)
    if clip:rows.append({'asset':clip.get_path_name(),'seconds':clip.get_play_length(),
        'compatible':clip.get_skeleton()==mesh.get_editor_property('skeleton'),
        'samples':[{'time':t,'bones':{b:str(unreal.AnimPoseExtensions.get_bone_pose(unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,t,unreal.AnimPoseEvaluationOptions()),b,unreal.AnimPoseSpaces.WORLD)) for b in ('pelvis','head')}} for t in (0,clip.get_play_length()*.5,clip.get_play_length()-.001)]})
Path('D:/Projects/celestAbyss/tmp/death-animation-inspection.json').write_text(json.dumps(rows,indent=2))
unreal.log('[CelestDeath] Existing animation metadata inspected.')
