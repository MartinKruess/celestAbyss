import unreal,json,math
from pathlib import Path
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
all_actors=actors.get_all_level_actors();a=next(a for a in all_actors if a.get_actor_label()=='Crossbow - 04 Fire - reduced recoil');w=next(a for a in all_actors if a.get_actor_label()=='Dummy crossbow - 04 Fire - reduced recoil');root=w.get_editor_property('root_component');mesh=a.skeletal_mesh_component
# The trial copied state 02's dock: its physical grip is the right-hand contact target.
right=w.grip_right.get_world_location();left=(mesh.get_socket_location('hand_l')+mesh.get_socket_location('middle_02_l'))*.5
before=json.loads(Path('D:/Projects/celestAbyss/tmp/crossbow-aim-dock-before.json').read_text())
p=before['dock']['location'];r=before['dock']['rotation'];root.set_editor_property('relative_location',unreal.Vector(*p));root.set_editor_property('relative_rotation',unreal.Rotator(pitch=r[0],yaw=r[1],roll=r[2]))
def cross(a,b):return unreal.Vector(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x)
def dot(a,b):return a.x*b.x+a.y*b.y+a.z*b.z
def rotate(q,v):
    x,y,z,s=q.to_tuple();u=unreal.Vector(x,y,z);t=cross(u,v)*2;return v+t*s+cross(u,t)
def multiply(a,b):
    x,y,z,s=a.to_tuple();i,j,k,t=b.to_tuple();return unreal.Quat(s*i+x*t+y*k-z*j,s*j-x*k+y*t+z*i,s*k+x*j-y*i+z*t,s*t-x*i-y*j-z*k)
local_right=unreal.Vector(-8.5,-3,-8.5)
span=(left-right).length();support_x=max(-2.,min(32.,math.sqrt(max(1.,span*span-3*3-4.5*4.5))-8.5))
local_left=unreal.Vector(support_x,0,-4)
oldq=w.get_actor_rotation().quaternion();u=rotate(oldq,local_left-local_right);u=u/u.length();v=(left-right);v=v/v.length();c=cross(u,v);s=1+dot(u,v);n=math.sqrt(c.x*c.x+c.y*c.y+c.z*c.z+s*s);delta=unreal.Quat(c.x/n,c.y/n,c.z/n,s/n);q=multiply(delta,oldq)
w.set_actor_rotation(q.rotator(),False);w.set_actor_location(right-rotate(q,local_right),False,False)
p=root.get_editor_property('relative_location');r=root.get_editor_property('relative_rotation')
result=dict(location=[p.x,p.y,p.z],rotation=[r.pitch,r.yaw,r.roll],foregripContactX=support_x,rightGripErrorCm=(w.grip_right.get_world_location()-right).length(),leftGripErrorCm=(w.get_actor_transform().transform_location(local_left)-left).length(),shoulderToUpperArmCm=(w.shoulder.get_world_location()-mesh.get_socket_location('upperarm_r')).length())
Path('D:/Projects/celestAbyss/tmp/crossbow-aim-dock-final.json').write_text(json.dumps(result,indent=2))
center=(right+left)*.5;eye=center+unreal.Vector(-90,65,30);editor.set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,center))
unreal.log('CROSSBOW_TWO_HAND_DOCK_READY '+json.dumps(result))
