"""User-directed rigid aim correction; leave the animation and support hand alone."""
import unreal,json,math
from pathlib import Path
all_actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
a=next(a for a in all_actors if a.get_actor_label()=='Crossbow - 04 Fire - reduced recoil')
w=next(a for a in all_actors if a.get_actor_label()=='Dummy crossbow - 04 Fire - reduced recoil')
clip=unreal.load_asset('/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Fire_Soft')
unreal.CelestBreathingEditorLibrary.preview_animation_pose(a.skeletal_mesh_component,clip,0)
root=w.get_editor_property('root_component')
baseline=json.loads(Path('D:/Projects/celestAbyss/tmp/crossbow-aim-alignment.json').read_text())
r=baseline['dockRotation'];root.set_editor_property('relative_rotation',unreal.Rotator(pitch=r[0],yaw=r[1],roll=r[2]));root.set_editor_property('relative_location',unreal.Vector(*baseline['dockLocation']))
right=w.grip_right.get_world_location()
q=unreal.Rotator(pitch=0,yaw=98,roll=0).quaternion()
def cross(a,b):return unreal.Vector(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x)
def rotate(q,v):
 x,y,z,s=q.to_tuple();u=unreal.Vector(x,y,z);t=cross(u,v)*2;return v+t*s+cross(u,t)
w.set_actor_rotation(q.rotator(),False);w.set_actor_location(right-rotate(q,unreal.Vector(-8.5,-3,-8.5)),False,False)
p=root.get_editor_property('relative_location');r=root.get_editor_property('relative_rotation')
report=dict(userCorrection='Tip left in frontal view; support arm left unchanged',worldYaw=98,dockLocation=[p.x,p.y,p.z],dockRotation=[r.pitch,r.yaw,r.roll],rightGripErrorCm=(w.grip_right.get_world_location()-right).length())
Path('D:/Projects/celestAbyss/tmp/crossbow-aim-left-correction.json').write_text(json.dumps(report,indent=2))
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
exec(open('D:/Projects/celestAbyss/unreal/ReviewCrossbowAimDock.py').read())
unreal.log('CROSSBOW_TIP_LEFT_ADJUSTED '+json.dumps(report))
