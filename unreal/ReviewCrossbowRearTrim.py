"""Rebuild the shortened rear stock without changing weapon docks or animation assets."""
import unreal,json
from pathlib import Path
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
for key in ['_crossbow_states_tick','_crossbow_grip_review_tick']:
    if hasattr(unreal,key):unreal.unregister_slate_post_tick_callback(getattr(unreal,key));delattr(unreal,key)
rows=[]
for actor in actors.get_all_level_actors():
    if not actor.get_actor_label().startswith('Dummy crossbow - '):continue
    actor.set_draw_amount(1)
    assert (actor.grip_right.get_editor_property('relative_location')-unreal.Vector(-8.5,-3,-8.5)).length()<.001
    assert (actor.muzzle.get_editor_property('relative_location')-unreal.Vector(51,0,6)).length()<.001
    assert (actor.shoulder.get_editor_property('relative_location')-unreal.Vector(-32,0,0)).length()<.001
    root=actor.get_editor_property('root_component');p=root.get_editor_property('relative_location');r=root.get_editor_property('relative_rotation')
    rows.append(dict(actor=actor.get_actor_label(),dockLocation=[p.x,p.y,p.z],dockRotation=[r.pitch,r.yaw,r.roll]))
Path('D:/Projects/celestAbyss/tmp/crossbow-rear-trim-review.json').write_text(json.dumps(dict(nominalBodyLengthCm=84,rearTrimCm=11,boltUnchanged=True,docks=rows),indent=2))
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
exec(open('D:/Projects/celestAbyss/unreal/ReviewCrossbowAimDock.py').read())
unreal.log('CROSSBOW_REAR_TRIM_84_READY')
