"""Check the baked support contact and preservation of unrelated local bone poses."""
import unreal,json,math
from pathlib import Path
clip=unreal.load_asset('/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Fire_Soft')
source=unreal.load_asset('/Game/Combat/Animations/Crossbow/ReferenceWork/A_CrossbowFire_BeforeSupportRelax')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
a=next(a for a in actors if a.get_actor_label()=='Crossbow - 04 Fire - reduced recoil')
w=next(a for a in actors if a.get_actor_label()=='Dummy crossbow - 04 Fire - reduced recoil')
opts=unreal.AnimPoseEvaluationOptions();modified={'upperarm_l','lowerarm_l','hand_l'}
maximum=0.;other_error=0.;translation_error=0.
for i in range(33):
 before=unreal.AnimPoseExtensions.get_anim_pose_at_time(source,i/60.,opts)
 after=unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,i/60.,opts)
 for n in unreal.AnimPoseExtensions.get_bone_names(before):
  b=unreal.AnimPoseExtensions.get_bone_pose(before,n,unreal.AnimPoseSpaces.LOCAL)
  c=unreal.AnimPoseExtensions.get_bone_pose(after,n,unreal.AnimPoseSpaces.LOCAL)
  if str(n).lower().startswith('vb'):continue
  if i==0 and (b.translation-c.translation).length()>.001:unreal.log('AIM_TRANSLATION_DIFF '+str(n)+' '+str((b.translation-c.translation).length()))
  translation_error=max(translation_error,(b.translation-c.translation).length())
  if str(n) not in modified:
   q=b.rotation.to_tuple();r=c.rotation.to_tuple()
   other_error=max(other_error,min(sum((x-y)**2 for x,y in zip(q,r)),sum((x+y)**2 for x,y in zip(q,r))))
 unreal.CelestBreathingEditorLibrary.preview_animation_pose(a.skeletal_mesh_component,clip,i/60.)
 palm=(a.skeletal_mesh_component.get_socket_location('hand_l')+a.skeletal_mesh_component.get_socket_location('middle_02_l'))*.5
 target=w.get_actor_transform().transform_location(unreal.Vector(18,0,-4))
 maximum=max(maximum,(palm-target).length())
assert translation_error<.001,(translation_error,'bone translations changed')
assert other_error<1e-8,(other_error,'unrelated rotations changed')
assert maximum<.1,(maximum,'support palm missed foregrip')
unreal.CelestBreathingEditorLibrary.preview_animation_pose(a.skeletal_mesh_component,clip,0)
unreal.EditorAssetLibrary.save_loaded_asset(source,False)
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
result=dict(sampledPoses=33,maxSupportContactErrorCm=maximum,maxLocalTranslationErrorCm=translation_error,maxUnrelatedQuaternionErrorSquared=other_error)
Path('D:/Projects/celestAbyss/tmp/crossbow-support-validation.json').write_text(json.dumps(result,indent=2))
unreal.log('CROSSBOW_AIM_VALIDATED '+json.dumps(result))
