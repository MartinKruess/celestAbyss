import unreal,json
from pathlib import Path
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
a=next(a for a in actors if a.get_actor_label()=='Crossbow - 04 Fire - reduced recoil')
w=next(a for a in actors if a.get_actor_label()=='Dummy crossbow - 04 Fire - reduced recoil')
mesh=a.skeletal_mesh_component;clip=unreal.load_asset('/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Fire_Soft')
def geometry():
 result={}
 for c in w.get_components_by_class(unreal.SceneComponent):
  item=dict(location=str(c.get_editor_property('relative_location')),rotation=str(c.get_editor_property('relative_rotation')),scale=str(c.get_editor_property('relative_scale3d')))
  if isinstance(c,unreal.InstancedStaticMeshComponent):item['instances']=[str(c.get_instance_transform(i,False)) for i in range(c.get_instance_count())]
  result[c.get_name()]=item
 return result
before=geometry();oldw=str(w.get_actor_transform());oldhand=mesh.get_socket_location('hand_l')
unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,clip,.433333333)
after=geometry();neww=str(w.get_actor_transform());newhand=mesh.get_socket_location('hand_l')
changed={k:dict(before=before[k],after=after[k]) for k in before if before[k]!=after[k]}
report=dict(weaponGeometryUnchanged=before==after,weaponWorldTransformUnchanged=oldw==neww,leftHandMovementCm=(newhand-oldhand).length(),componentCount=len(before),changedComponents=changed)
Path('D:/Projects/celestAbyss/tmp/crossbow-user-edit-check.json').write_text(json.dumps(report,indent=2))
center=mesh.get_socket_location('hand_l');eye=center+unreal.Vector(-65,45,70)
unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,center))
unreal.log('CROSSBOW_USER_EDIT_CHECK '+json.dumps(report))
