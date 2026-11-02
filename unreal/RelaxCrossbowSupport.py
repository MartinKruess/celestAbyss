"""Align the state 04 weapon to character forward and rebake only its left support arm."""
import unreal,math,json
from pathlib import Path
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
for key in ['_crossbow_states_tick','_crossbow_grip_review_tick']:
    if hasattr(unreal,key):unreal.unregister_slate_post_tick_callback(getattr(unreal,key));delattr(unreal,key)
all_actors=actors.get_all_level_actors();a=next(a for a in all_actors if a.get_actor_label()=='Crossbow - 04 Fire - reduced recoil');w=next(a for a in all_actors if a.get_actor_label()=='Dummy crossbow - 04 Fire - reduced recoil');mesh=a.skeletal_mesh_component;root=w.get_editor_property('root_component')
clip=unreal.load_asset('/Game/Combat/Animations/Crossbow/Working/A_Crossbow_Fire_Soft')
backup='/Game/Combat/Animations/Crossbow/ReferenceWork/A_CrossbowFire_BeforeSupportRelax'
source=unreal.load_asset(backup) or unreal.EditorAssetLibrary.duplicate_asset(clip.get_path_name(),backup)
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
options=unreal.AnimPoseEvaluationOptions();frames=unreal.AnimationLibrary.get_num_frames(source)
options.set_editor_property('optional_skeletal_mesh',mesh.get_editor_property('skeletal_mesh_asset'))
poses=[unreal.AnimPoseExtensions.get_anim_pose_at_time(source,i/60.,options) for i in range(frames+1)]
raw_options=unreal.AnimPoseEvaluationOptions();raw_options.set_editor_property('should_retarget',False)
raw_poses=[unreal.AnimPoseExtensions.get_anim_pose_at_time(source,i/60.,raw_options) for i in range(frames+1)]
unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,source,0)
old_relative_q=root.get_editor_property('relative_rotation').quaternion()
new_relative_q=old_relative_q;new_relative_p=root.get_editor_property('relative_location')
contact=unreal.Vector(18,0,-4)
tracks={n:[] for n in ['upperarm_l','lowerarm_l','hand_l']};maximum_error=0.;unreachable=[]
for frame,pose in enumerate(poses):
 rh=world(pose,'hand_r');upper=world(pose,'upperarm_l');lower=world(pose,'lowerarm_l');hand=world(pose,'hand_l');parent=world(pose,'clavicle_l')
 oldq=mul(rh.rotation,old_relative_q);newq=mul(rh.rotation,new_relative_q)
 weapon_p=rh.translation+rotate(rh.rotation,new_relative_p)
 palm=(hand.translation+world(pose,'middle_02_l').translation)*.5
 palm_local=rotate(inv(hand.rotation),palm-hand.translation)
 handq=mul(mul(newq,inv(oldq)),hand.rotation)
 desired_palm=weapon_p+rotate(newq,contact)
 target=desired_palm-rotate(handq,palm_local)
 shoulder=upper.translation;elbow=lower.translation
 l1=(elbow-shoulder).length();l2=(hand.translation-elbow).length();d=(target-shoulder).length()
 # Initial wrist estimate is refined below before checking reach.
 d_clamped=max(abs(l1-l2)+.05,min(l1+l2-.05,d));axis=norm(target-shoulder)
 outward=norm(shoulder-world(pose,'spine_05').translation)
 pole=elbow-shoulder+outward*12
 pole=norm(pole-axis*dot(pole,axis))
 along=(l1*l1-l2*l2+d_clamped*d_clamped)/(2*d_clamped);height=math.sqrt(max(0.,l1*l1-along*along))
 joint=shoulder+axis*along+pole*height
 reached=shoulder+axis*d_clamped
 # Relax wrist by aligning the metacarpal direction with the forearm; iterate for palm offset.
 finger_local=rotate(inv(hand.rotation),world(pose,'middle_01_l').translation-hand.translation)
 for iteration in range(8):
  forward=norm(target-joint)
  handq=mul(between(rotate(handq,finger_local),forward),handq)
  target=desired_palm-rotate(handq,palm_local)
  d=(target-shoulder).length()
  assert d<l1+l2-.1,'Relaxed support target exceeds arm reach'
  axis=norm(target-shoulder);along=(l1*l1-l2*l2+d*d)/(2*d);height=math.sqrt(max(0.,l1*l1-along*along))
  outward=norm(shoulder-world(pose,'spine_05').translation)
  pole=elbow-shoulder+outward*12;pole=norm(pole-axis*dot(pole,axis))
  joint=shoulder+axis*along+pole*height;reached=target
 delta=between(elbow-shoulder,joint-shoulder);uq=mul(delta,upper.rotation)
 lq=mul(between(rotate(delta,hand.translation-elbow),reached-joint),mul(delta,lower.rotation))
 tracks['upperarm_l'].append(mul(inv(parent.rotation),uq));tracks['lowerarm_l'].append(mul(inv(uq),lq));tracks['hand_l'].append(mul(inv(lq),handq))
 maximum_error=max(maximum_error,(reached-target).length())
assert not unreachable,'Support target beyond natural arm reach: '+json.dumps(unreachable)
ctl=clip.get_editor_property('controller');ctl.open_bracket('Align crossbow support arm to forward weapon',False)
try:
 for name,rotations in tracks.items():
  ts=[unreal.AnimPoseExtensions.get_bone_pose(p,name,unreal.AnimPoseSpaces.LOCAL) for p in raw_poses]
  assert ctl.set_bone_track_keys(name,[t.translation for t in ts],rotations,[t.scale3d for t in ts],False)
finally:ctl.close_bracket(False)
unreal.EditorAssetLibrary.set_metadata_tag(clip,'Celest.AimAlignment','Forward +Y in review; left arm chain solved with original elbow pole; bone translations unchanged')
unreal.EditorAssetLibrary.save_loaded_asset(clip,False)
unreal.CelestBreathingEditorLibrary.preview_animation_pose(mesh,clip,0)
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
p=root.get_editor_property('relative_location');r=root.get_editor_property('relative_rotation')
Path('D:/Projects/celestAbyss/tmp/crossbow-support-relax.json').write_text(json.dumps(dict(frames=frames,changedTracks=list(tracks),maxReachErrorCm=maximum_error,unreachable=unreachable,dockLocation=[p.x,p.y,p.z],dockRotation=[r.pitch,r.yaw,r.roll],foregripContactX=18,source=source.get_path_name()),indent=2))
exec(open('D:/Projects/celestAbyss/unreal/ReviewCrossbowAimDock.py').read())
unreal.log('CROSSBOW_SUPPORT_RELAXED')
