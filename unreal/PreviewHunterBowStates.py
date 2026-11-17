"""Front/side/top review of the four bow states; no gameplay or old clip edits."""
import math, unreal, os
from pathlib import Path
import importlib.util
spec=importlib.util.spec_from_file_location('bow_review_rig',Path(__file__).with_name('GestureRig.py'));r=importlib.util.module_from_spec(spec);spec.loader.exec_module(r)
levels=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem);actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
level='/Game/Combat/Previews/L_HunterBowStates'
if unreal.EditorAssetLibrary.does_asset_exist(level):
 levels.load_level(level)
 for a in actors.get_all_level_actors():
  if isinstance(a,(unreal.SkeletalMeshActor,unreal.CelestPrototypeBow,unreal.StaticMeshActor,unreal.DirectionalLight,unreal.SkyLight)):actors.destroy_actor(a)
else:assert levels.new_level(level)
def spawn(cls,p):return actors.spawn_actor_from_class(cls,unreal.Vector(*p))
floor=spawn(unreal.StaticMeshActor,(0,0,-2));floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Plane'));floor.set_actor_scale3d(unreal.Vector(20,20,1))
light=spawn(unreal.DirectionalLight,(0,0,500));light.set_actor_rotation(unreal.Rotator(pitch=-35,yaw=-30),False);light.light_component.set_editor_property('intensity',5.)
sky=spawn(unreal.SkyLight,(0,0,500));sky.light_component.set_editor_property('intensity',1.)
base_bow_q=r.axisq(r.up,math.atan2(r.forward[1],r.forward[0]));bow_relative=r.axisq((1,0,0),math.pi)
for index,state in enumerate(['Idle','Ready','Prepare','Fight']):
 offset=r.mul(r.right,index*180.)
 a=spawn(unreal.SkeletalMeshActor,offset);a.set_actor_label('Bow state - '+state);c=a.skeletal_mesh_component;c.set_skeletal_mesh_asset(unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple'))
 anim=r.idle if state=='Idle' else unreal.load_asset('/Game/Combat/Animations/Bow/Drafts/A_Bow'+state+'_Draft')
 c.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE);c.set_animation(anim);c.set_update_animation_in_editor(True);c.play(False);c.set_play_rate(0.);c.set_position(0.,False)
 sample=unreal.AnimPoseExtensions.get_anim_pose_at_time(anim,0.,unreal.AnimPoseEvaluationOptions());hand=unreal.AnimPoseExtensions.get_bone_pose(sample,'hand_l',unreal.AnimPoseSpaces.WORLD)
 if state=='Idle':q=r.qmul(base_bow_q,tuple(unreal.Rotator(pitch=25,yaw=90,roll=0).quaternion().to_tuple()));p=r.add(offset,r.add(r.mul(r.forward,-24),r.mul(r.up,135)))
 else:q=r.qmul(tuple(hand.rotation.to_tuple()),bow_relative);p=r.add(offset,r.add(tuple(hand.translation.to_tuple()),r.rotate(tuple(hand.rotation.to_tuple()),(7,-3,0))))
 bow=spawn(unreal.CelestPrototypeBow,p);bow.set_actor_label('Bow weapon - '+state);bow.set_actor_rotation(unreal.Quat(*q).rotator(),False);bow.set_draw_amount(1. if state=='Fight' else .4 if state=='Prepare' else 0.)
mid=r.add(r.mul(r.right,270),r.mul(r.up,100))
views=[]
for eye in [r.add(mid,r.mul(r.forward,670)),r.add(mid,r.mul(r.right,670)),r.add(mid,r.mul(r.up,650))]:views.append((unreal.Vector(*eye),unreal.MathLibrary.find_look_at_rotation(unreal.Vector(*eye),unreal.Vector(*mid))))
unreal._celest_bow_review_views=views
unreal._celest_bow_review_camera=lambda i:editor.set_level_viewport_camera_info(*views[i])
focus=r.add(offset,r.add(tuple(hand.translation.to_tuple()),r.rotate(tuple(hand.rotation.to_tuple()),(7,-3,0))))
views.append((unreal.Vector(*r.add(focus,r.add(r.mul(r.forward,45),r.add(r.mul(r.right,-45),r.mul(r.up,12))))),unreal.MathLibrary.find_look_at_rotation(unreal.Vector(*r.add(focus,r.add(r.mul(r.forward,45),r.add(r.mul(r.right,-45),r.mul(r.up,12))))),unreal.Vector(*focus))))
unreal._celest_bow_review_camera(3 if os.environ.get('CELEST_BOW_REVIEW')=='grip' else 0)
actors.clear_actor_selection_set();unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True,True)
for cmd in ['r.EyeAdaptationQuality 0','ShowFlag.Grid 0','ShowFlag.SelectionOutline 0']:unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),cmd)
