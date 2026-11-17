import unreal,json
from pathlib import Path
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if hasattr(unreal,'_crossbow_states_tick'):
    unreal.unregister_slate_post_tick_callback(unreal._crossbow_states_tick);delattr(unreal,'_crossbow_states_tick')
a=next(a for a in actors.get_all_level_actors() if a.get_actor_label()=='Crossbow - 02 Outside - drawn idle')
w=next(a for a in actors.get_all_level_actors() if a.get_actor_label()=='Dummy crossbow - 02 Outside - drawn idle')
clip=unreal.load_asset('/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Idle_Drawn')
unreal.CelestBreathingEditorLibrary.preview_animation_pose(a.skeletal_mesh_component,clip,0)
mesh=a.skeletal_mesh_component;wt=w.get_actor_transform()
names=['hand_r','hand_l','lowerarm_r','lowerarm_l']+[f'{finger}_{i:02d}_{side}' for side in ['r','l'] for finger in ['thumb','index','middle','ring','pinky'] for i in [1,2,3]]
rows={}
for n in names:
    t=mesh.get_socket_transform(n,unreal.RelativeTransformSpace.RTS_WORLD)
    p=wt.inverse_transform_location(t.translation)
    rows[n]=dict(weapon=[p.x,p.y,p.z],world=[t.translation.x,t.translation.y,t.translation.z])
Path('D:/Projects/celestAbyss/tmp/crossbow-grip-probe.json').write_text(json.dumps(rows,indent=2))
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
center=mesh.get_socket_location('hand_r');eye=center+unreal.Vector(-65,55,25)
editor.set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,center))
unreal.log('CROSSBOW_GRIP_PROBE_READY')
