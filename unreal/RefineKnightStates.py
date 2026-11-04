"""Refine only right-arm holds; keep standing/leg animation and reviewed sources intact."""
import unreal,types,json,math
from pathlib import Path
root=Path('D:/Projects/celestAbyss');rows=json.loads((root/'tmp/knight-four-states.json').read_text());rig=types.ModuleType('rig')
s=(root/'unreal/GestureRig.py').read_text().replace('/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle','/Game/Combat/Animations/Knight/Drafts/A_Knight_Idle_Draft');exec(compile(s,'GestureRig.py','exec'),rig.__dict__)
ns={k:v for k,v in rig.__dict__.items() if not k.startswith('_')};helpers=(root/'unreal/BuildHunterBowPoses.py').read_text();exec(helpers[helpers.index('def arm('):helpers.index('def world_hand(')],ns)
ready=unreal.load_asset(rows[2]['asset']);fight=unreal.AssetToolsHelpers.get_asset_tools().duplicate_asset('A_Knight_Fight_Review','/Game/Combat/Animations/Knight/Drafts',ready);assert fight
source=unreal.load_asset('/Game/Combat/Animations/Knight/Candidates/A_Knight_SourceIdle_04')
# Candidate source is available in the host; copy selected arm local transforms there beforehand.
arm_source=json.loads((root/'tmp/knight-fight-arm.json').read_text())
for state,clip in [('Prepare',unreal.load_asset(rows[1]['asset'])),('Fight',fight)]:
 count=unreal.AnimationLibrary.get_num_frames(clip);keys={b:[] for b in ['upperarm_r','lowerarm_r','hand_r']}
 for i in range(count+1):
  sample=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,clip.get_play_length()*i/count,unreal.AnimPoseEvaluationOptions());pose={b:rig.packed(unreal.AnimPoseExtensions.get_bone_pose(sample,b,unreal.AnimPoseSpaces.LOCAL)) for b in rig.names}
  if state=='Prepare':
   goal=rig.add(rig.components(rig.base)['hand_r']['p'],rig.add(rig.mul(rig.forward,8),rig.mul(rig.up,5)))
   ns['arm'](pose,'r',goal,rig.add(rig.right,rig.mul(rig.forward,.2)))
  else:
   for b in keys:pose[b]=arm_source[b]
  for b in keys:keys[b].append(pose[b])
 ctl=clip.get_editor_property('controller');ctl.open_bracket('Knight '+state+' right arm only',False)
 try:
  for b,transforms in keys.items():assert ctl.set_bone_track_keys(b,[unreal.Vector(*f['p']) for f in transforms],[unreal.Quat(*f['q']) for f in transforms],[unreal.Vector(*f['s']) for f in transforms],False)
 finally:ctl.close_bracket(False)
 unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
 if state=='Fight':rows[3].update(asset=clip.get_path_name(),seconds=clip.get_play_length(),source=ready.get_path_name())
(root/'tmp/knight-four-states.json').write_text(json.dumps(rows,indent=2));unreal.SystemLibrary.quit_editor()
