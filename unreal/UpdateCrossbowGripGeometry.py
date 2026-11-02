"""Apply the shared grip model revision without changing any state attachment or state 06 pose."""
import unreal,json
from pathlib import Path
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
def beam(a,b,width,depth):
    a=unreal.Vector(*a);b=unreal.Vector(*b);d=b-a
    return unreal.Transform(location=(a+b)*.5,rotation=unreal.MathLibrary.make_rot_from_z(d),scale=unreal.Vector(width/100,depth/100,d.length()/100))
rows=[]
for actor in actors.get_all_level_actors():
    if not actor.get_actor_label().startswith('Dummy crossbow - '):continue
    components={c.get_name():c for c in actor.get_components_by_class(unreal.InstancedStaticMeshComponent)}
    wood=components['WoodStock'];metal=components['MetalLimbsAndFittings']
    wood.update_instance_transform(1,beam((-8,-3,-2),(-9,-3,-15),3.4,4.2),False,True,True)
    if metal.get_instance_count()==119:
        for i in range(115,91,-1):assert metal.remove_instance(i)
    assert metal.get_instance_count()==95,metal.get_instance_count()
    metal.update_instance_transform(92,beam((-3,-3,-3),(-3.8,-3,-6),.45,.6),False,True,True)
    actor.grip_right.set_editor_property('relative_location',unreal.Vector(-8.5,-3,-8.5))
    root=actor.get_editor_property('root_component');t=root.get_editor_property('relative_location');q=root.get_editor_property('relative_rotation')
    rows.append(dict(actor=actor.get_actor_label(),location=[t.x,t.y,t.z],rotation=[q.pitch,q.yaw,q.roll]))
Path('D:/Projects/celestAbyss/tmp/crossbow-preserved-docks.json').write_text(json.dumps(rows,indent=2))
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
exec(open('D:/Projects/celestAbyss/unreal/ProbeCrossbowGrip.py').read())
unreal.log('CROSSBOW_SHARED_GRIP_UPDATED: attachments preserved; state 06 animation untouched')
