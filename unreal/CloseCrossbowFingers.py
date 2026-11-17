import unreal,math,json
from pathlib import Path
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
a=next(a for a in actors if a.get_actor_label()=='Crossbow - 04 Fire - reduced recoil');w=next(a for a in actors if a.get_actor_label()=='Dummy crossbow - 04 Fire - reduced recoil');mesh=a.skeletal_mesh_component
clip=unreal.load_asset('/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Fire_Soft')
backup='/Game/Combat/Animations/Crossbow/ReferenceWork/A_CrossbowFire_BeforeFingerClose'
source=unreal.load_asset(backup) or unreal.EditorAssetLibrary.duplicate_asset(clip.get_path_name(),backup)
unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,source,0)
def dot(a,b):return a.x*b.x+a.y*b.y+a.z*b.z
def cross(a,b):return unreal.Vector(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x)
def norm(v):return v/max(v.length(),1e-9)
def mul(a,b):
 x,y,z,s=a.to_tuple();i,j,k,t=b.to_tuple();return unreal.Quat(s*i+x*t+y*k-z*j,s*j-x*k+y*t+z*i,s*k+x*j-y*i+z*t,s*t-x*i-y*j-z*k)
def inv(q):
 x,y,z,s=q.to_tuple();return unreal.Quat(-x,-y,-z,s)
def rotate(q,v):
 x,y,z,s=q.to_tuple();u=unreal.Vector(x,y,z);t=cross(u,v)*2;return v+t*s+cross(u,t)
def between(a,b):
 a=norm(a);b=norm(b);c=cross(a,b);s=1+dot(a,b);n=math.sqrt(dot(c,c)+s*s)
 assert n>1e-6,'Ambiguous 180 degree limb rotation'
 return unreal.Quat(c.x/n,c.y/n,c.z/n,s/n)
def world(p,n):return unreal.AnimPoseExtensions.get_bone_pose(p,n,unreal.AnimPoseSpaces.WORLD)

options=unreal.AnimPoseEvaluationOptions();options.set_editor_property('optional_skeletal_mesh',mesh.get_editor_property('skeletal_mesh_asset'))
raw=unreal.AnimPoseEvaluationOptions();raw.set_editor_property('should_retarget',False)
frames=unreal.AnimationLibrary.get_num_frames(source)
tracks={f'{finger}_{j:02d}_l':[] for finger in ['index','middle','ring','pinky'] for j in [1,2,3]}
rawposes=[];travel=[]
for frame in range(frames+1):
 pose=unreal.AnimPoseExtensions.get_anim_pose_at_time(source,frame/60.,options);rawposes.append(unreal.AnimPoseExtensions.get_anim_pose_at_time(source,frame/60.,raw))
 # Convert the unchanged weapon dock to component space for this frame.
 rh=world(pose,'hand_r');root=w.get_editor_property('root_component');wq=mul(rh.rotation,root.get_editor_property('relative_rotation').quaternion());wp=rh.translation+rotate(rh.rotation,root.get_editor_property('relative_location'))
 for finger in ['index','middle','ring','pinky']:
  names=[f'{finger}_{j:02d}_l' for j in [1,2,3]];ts=[world(pose,n) for n in names];ps=[t.translation for t in ts];qs=[t.rotation for t in ts]
  tip=ps[2]+norm(ps[2]-ps[1])*2.;start=tip
  local=rotate(inv(wq),tip-wp);axispoint=wp+rotate(wq,unreal.Vector(local.x,0,-1.5));distance=(axispoint-tip).length()
  target=tip+norm(axispoint-tip)*min(2.5,max(0.,distance-2.4))
  for iteration in range(6):
   for joint in [2,1,0]:
    v=norm(tip-ps[joint]);u=norm(target-ps[joint]);angle=math.acos(max(-1.,min(1.,dot(v,u))));angle=min(angle,math.radians(7))
    axis=cross(v,u)
    if axis.length()<1e-6:continue
    axis=norm(axis);d=unreal.Quat(axis.x*math.sin(angle/2),axis.y*math.sin(angle/2),axis.z*math.sin(angle/2),math.cos(angle/2))
    for k in range(joint,3):
     qs[k]=mul(d,qs[k])
     if k>joint:ps[k]=ps[joint]+rotate(d,ps[k]-ps[joint])
    tip=ps[joint]+rotate(d,tip-ps[joint])
  travel.append((tip-start).length())
  parent=world(pose,'hand_l').rotation
  # MCP is parented to its metacarpal on Quinn.
  metacarpal=f'{finger}_metacarpal_l'
  if metacarpal in [str(n) for n in unreal.AnimPoseExtensions.get_bone_names(pose)]:parent=world(pose,metacarpal).rotation
  for j,n in enumerate(names):tracks[n].append(mul(inv(parent if j==0 else qs[j-1]),qs[j]))
ctl=clip.get_editor_property('controller');ctl.open_bracket('Close left support fingers around crossbow',False)
try:
 for n,rotations in tracks.items():
  ts=[unreal.AnimPoseExtensions.get_bone_pose(p,n,unreal.AnimPoseSpaces.LOCAL) for p in rawposes]
  assert ctl.set_bone_track_keys(n,[t.translation for t in ts],rotations,[t.scale3d for t in ts],False)
finally:ctl.close_bracket(False)
unreal.EditorAssetLibrary.save_loaded_asset(source,False);unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,clip,0)
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
Path('D:/Projects/celestAbyss/tmp/crossbow-finger-close.json').write_text(json.dumps(dict(changedTracks=list(tracks),minTipTravelCm=min(travel),maxTipTravelCm=max(travel)),indent=2))
exec(open('D:/Projects/celestAbyss/unreal/ReviewCrossbowAimDock.py').read())
unreal.log('CROSSBOW_FINGERS_CLOSED')
