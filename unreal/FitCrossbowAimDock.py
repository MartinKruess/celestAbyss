"""Fit only state 04's rigid weapon attachment using the corrected state 02 grip."""
import unreal,json,math
from pathlib import Path
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
for key in ['_crossbow_states_tick','_crossbow_grip_review_tick']:
    if hasattr(unreal,key):unreal.unregister_slate_post_tick_callback(getattr(unreal,key));delattr(unreal,key)
all_actors=actors.get_all_level_actors()
a=next(a for a in all_actors if a.get_actor_label()=='Crossbow - 04 Fire - reduced recoil')
w=next(a for a in all_actors if a.get_actor_label()=='Dummy crossbow - 04 Fire - reduced recoil')
reference=next(a for a in all_actors if a.get_actor_label()=='Dummy crossbow - 02 Outside - drawn idle')
clip=unreal.load_asset('/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Fire_Soft')
unreal.CelestBreathingEditorLibrary.preview_animation_pose(a.skeletal_mesh_component,clip,0)
root=w.get_editor_property('root_component');rr=reference.get_editor_property('root_component')
def dock(component):
    p=component.get_editor_property('relative_location');r=component.get_editor_property('relative_rotation')
    return dict(location=[p.x,p.y,p.z],rotation=[r.pitch,r.yaw,r.roll])
def metrics():
    mesh=a.skeletal_mesh_component;wt=w.get_actor_transform()
    axis=w.muzzle.get_world_location()-w.shoulder.get_world_location()
    return dict(dock=dock(root),forwardYawDegrees=math.degrees(math.atan2(axis.y,axis.x)),rightGrip=[*w.grip_right.get_world_location().to_tuple()],leftSupportDistanceCm=(w.support_left.get_world_location()-mesh.get_socket_location('hand_l')).length(),shoulderToUpperArmCm=(w.shoulder.get_world_location()-mesh.get_socket_location('upperarm_r')).length())
before=metrics()
Path('D:/Projects/celestAbyss/tmp/crossbow-aim-dock-before.json').write_text(json.dumps(before,indent=2))
root.set_editor_property('relative_location',rr.get_editor_property('relative_location'))
root.set_editor_property('relative_rotation',rr.get_editor_property('relative_rotation'))
Path('D:/Projects/celestAbyss/tmp/crossbow-aim-dock-fit.json').write_text(json.dumps(dict(before=before,after=metrics(),animationModified=False,weaponModelModified=False),indent=2))
center=(a.skeletal_mesh_component.get_socket_location('hand_r')+a.skeletal_mesh_component.get_socket_location('hand_l'))*.5
eye=center+unreal.Vector(-90,65,30)
editor.set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,center))
unreal.log('CROSSBOW_AIM_DOCK_FIT_READY')
