"""Re-evaluate the existing review actors without rebuilding the level or editing assets."""
import unreal
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
for actor in actors:
 if actor.get_actor_label()=='Crossbow - 04 Fire - reduced recoil':
  clip=unreal.load_asset('/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Fire_Soft')
  mesh=actor.skeletal_mesh_component
  before=mesh.get_socket_location('middle_03_l')
  unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,clip,0.433333333)
  after=mesh.get_socket_location('middle_03_l')
  unreal.log('CROSSBOW_POSE_REFRESHED '+clip.get_path_name()+' middle finger delta cm='+str((after-before).length()))
