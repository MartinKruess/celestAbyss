"""Validate the saved new full gesture's timing, contacts and release pose."""
import json, math
from pathlib import Path
import unreal

clip=unreal.load_asset('/Game/Combat/Animations/Prototypes/A_OrbPalmDrive_Draft')
idle=unreal.load_asset('/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle')
assert clip and idle
evaluate=lambda asset,time:unreal.AnimPoseExtensions.get_anim_pose_at_time(asset,time,unreal.AnimPoseEvaluationOptions())
get=lambda pose,bone:unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD)
rest=evaluate(idle,0.)
assert abs(clip.get_play_length()-1.2)<1e-5
assert clip.get_editor_property('data_model_interface').get_number_of_keys()==73
right=get(rest,'upperarm_r').translation-get(rest,'upperarm_l').translation
right.z=0.;right=right.normal()
forward=unreal.Vector(-right.y,right.x,0.)*-1
dot=unreal.MathLibrary.dot_vector_vector
report={'duration':clip.get_play_length(),'keys':73,'release_time':.65,'hold_end':.85,'minimum_toe_z':1000.,'samples':[]}
plant=evaluate(clip,.30)
# Revised base stance is already reached with the hands by frame 10. Check
# the forearm-to-hand axis throughout the build, not only a pleasing endpoint.
bone_ref=evaluate(idle,0.)
hand_rise={}
for suffix in ['r','l']:
    pose=evaluate(clip,10/60.)
    hand_rise[suffix]=get(pose,'hand_'+suffix).translation.z-get(pose,'spine_03').translation.z
    assert hand_rise[suffix]>22., 'Hand still too low for a chest-level sphere: '+suffix
    assert get(pose,'lowerarm_'+suffix).translation.z>get(pose,'upperarm_'+suffix).translation.z-20.,'Charging elbow still hangs down: '+suffix
    local=unreal.AnimPoseExtensions.get_ref_bone_pose(bone_ref,'middle_01_'+suffix,unreal.AnimPoseSpaces.LOCAL).translation.normal()
    for frame in range(1,19):
        pose=evaluate(clip,frame/60.)
        axis=(get(pose,'hand_'+suffix).translation-get(pose,'lowerarm_'+suffix).translation).normal()
        fingers=unreal.MathLibrary.transform_direction(get(pose,'hand_'+suffix),local).normal()
        angle=math.degrees(math.acos(max(-1.,min(1.,dot(axis,fingers)))))
        assert angle<25.2,'Charging wrist bends too sharply at frame '+str(frame)+': '+suffix
report['frame10_hand_height_above_spine03_cm']=hand_rise
for frame in range(73):
    pose=evaluate(clip,frame/60.)
    for bone in ['root','pelvis','spine_03','hand_l','hand_r','foot_l','foot_r']:
        transform=get(pose,bone)
        assert all(math.isfinite(v) for v in transform.translation.to_tuple()+transform.rotation.to_tuple())
    assert (get(pose,'root').translation-get(rest,'root').translation).length()<.001, 'Actor root moved'
    for bone in ['ball_r','ball_l']:
        height=get(pose,bone).translation.z
        report['minimum_toe_z']=min(report['minimum_toe_z'],height)
        assert height>-.2, 'Toe goes through floor: '+bone
    if 18<=frame<=51:
        for bone in (['foot_l','foot_r'] if frame<=25 else ['foot_l']):
            assert (get(pose,bone).translation-get(plant,bone).translation).length()<.01, 'Foot slides during cast: '+bone
    for marker,hand in [('ik_hand_gun','hand_r'),('ik_hand_r','hand_r'),('ik_hand_l','hand_l')]:
        assert (get(pose,marker).translation-get(pose,hand).translation).length()<.01, 'Hand marker mismatch: '+marker

for time in [0.,.30,.45,.65,.85,1.2]:
    pose=evaluate(clip,time)
    report['samples'].append({'time':time,'hands':{side:list(get(pose,'hand_'+side).translation.to_tuple()) for side in ['l','r']},
        'feet':{side:list(get(pose,'foot_'+side).translation.to_tuple()) for side in ['l','r']}})
for time in [0.,1.2]:
    for bone in ['pelvis','foot_l','foot_r','hand_l','hand_r']:
        assert (get(evaluate(clip,time),bone).translation-get(rest,bone).translation).length()<.01,'Does not return to idle: '+bone
width=dot(get(plant,'foot_r').translation-get(plant,'foot_l').translation,right)
idle_width=dot(get(rest,'foot_r').translation-get(rest,'foot_l').translation,right)
assert width>idle_width+15.,'Ankle stance is not broad enough after toe pivot'
toe_width=dot(get(plant,'ball_r').translation-get(plant,'ball_l').translation,right)
idle_toe_width=dot(get(rest,'ball_r').translation-get(rest,'ball_l').translation,right)
assert toe_width>idle_toe_width+31.9,'Floor contacts must widen by 13cm right / 19cm left'
assert dot(get(plant,'foot_l').translation-get(plant,'foot_r').translation,forward)>20.,'Front/back stance missing'
release=evaluate(clip,.65)
shoulder,elbow,wrist=[get(release,bone).translation for bone in ['upperarm_r','lowerarm_r','hand_r']]
reach=(wrist-shoulder).length()/((elbow-shoulder).length()+(wrist-elbow).length())
assert reach>.98,'Casting arm not extended'
palm=unreal.MathLibrary.transform_direction(get(release,'hand_r'),unreal.Vector(0,1,0))
assert dot(palm,forward)>.97,'Release palm not facing target'
assert dot(get(release,'hand_r').translation-get(release,'hand_l').translation,forward)>55.,'Right hand must drive while left withdraws'
assert dot(get(release,'foot_r').translation-get(release,'foot_l').translation,forward)>15.,'Right foot must finish in front'
for frame in range(39,52):
    assert (get(evaluate(clip,frame/60.),'foot_r').translation-get(release,'foot_r').translation).length()<.01,'Right foot slides after planting'
for side in ['r','l']:
    for frame in range(26,52):
        for part in ['hand','lowerarm','upperarm']:
            a=get(evaluate(clip,(frame-1)/60.),part+'_'+side).rotation.to_tuple()
            b=get(evaluate(clip,frame/60.),part+'_'+side).rotation.to_tuple()
            delta=math.degrees(2*math.acos(min(1.,abs(sum(x*y for x,y in zip(a,b))))))
            assert delta<35.,'Arm flips during drive: '+part+' '+side+' frame '+str(frame)+' delta '+str(delta)
for bone in ['hand_l','hand_r','spine_03']:
    assert (get(release,bone).translation-get(evaluate(clip,.85),bone).translation).length()<.001,'Hold phase missing'
profiles=unreal.AnimationLibrary.get_meta_data_of_class(clip,unreal.CelestBreathingProfile)
assert len(profiles)==1 and profiles[0].get_editor_property('style')==unreal.CelestBreathStyle.FORCEFUL
local=lambda pose,bone:unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.LOCAL)
def rotate_inverse(q,v):
    u=unreal.Vector(-q.x,-q.y,-q.z)
    return v+unreal.MathLibrary.cross_vector_vector(u,unreal.MathLibrary.cross_vector_vector(u,v)+v*q.w)*2.
start_pose=evaluate(clip,25/60.)
def elbow_geometry(pose):
    a=(get(pose,'lowerarm_l').translation-get(pose,'upperarm_l').translation).normal()
    b=(get(pose,'hand_l').translation-get(pose,'lowerarm_l').translation).normal()
    normal=unreal.MathLibrary.cross_vector_vector(a,b).normal()
    return math.degrees(math.acos(max(-1.,min(1.,dot(a,b))))),rotate_inverse(get(pose,'upperarm_l').rotation,normal)
start_flex,hinge=elbow_geometry(start_pose)
previous=start_flex
max_head_offset=max(local(start_pose,'head').translation.length(),local(rest,'head').translation.length())
for frame in range(26,52):
    pose=evaluate(clip,frame/60.)
    flex,axis=elbow_geometry(pose)
    assert dot(axis,hinge)>.9999,'Support elbow leaves its hinge plane or reverses bend: '+str(frame)
    assert 9.8<flex<=previous+.05,'Support elbow must gradually extend without hyperextension'
    previous=flex
    assert local(pose,'head').translation.length()<max_head_offset+.01,'Head offset stretches the neck'
assert abs(previous-10.)<.1,'Support elbow must finish almost straight with ten degrees soft bend'
shoulder_back=dot((get(release,'upperarm_l').translation-get(release,'pelvis').translation)-(get(start_pose,'upperarm_l').translation-get(start_pose,'pelvis').translation),forward)
assert shoulder_back<-8.,'Left shoulder does not retract with torso'
report['support_arm']={'initial_flex_degrees':start_flex,'final_flex_degrees':previous,'shoulder_retraction_cm':-shoulder_back,'hinge_plane_preserved':True,'neck_offset_bounded':True}
report.update({'stance_width_cm':width,'idle_width_cm':idle_width,'arm_reach_ratio':reach,'shared_breathing_profile':'Forceful'})
baseline_path=Path('D:/Projects/celestAbyss/tmp/orb-pre-hip-upper-body.json')
if baseline_path.exists():
    baseline=json.loads(baseline_path.read_text())
    for frame in range(19):
        pose=evaluate(clip,frame/60.)
        for bone in ['head','spine_03']:
            previous=unreal.Vector(*baseline[str(frame)][bone]['p'])
            assert (get(pose,bone).translation-previous).length()<.01,'Hip rotation moved the approved upper body: '+bone
        oldq=baseline[str(frame)]['head']['q'];newq=get(pose,'head').rotation.to_tuple()
        assert abs(sum(a*b for a,b in zip(oldq,newq)))>.999999,'Hip rotation changes head orientation'
    a=get(evaluate(clip,10/60.),'pelvis').rotation.to_tuple()
    old=baseline['10']['pelvis']['q'];b=(-old[0],-old[1],-old[2],old[3])
    delta=(a[3]*b[0]+b[3]*a[0]+a[1]*b[2]-a[2]*b[1],
           a[3]*b[1]+b[3]*a[1]+a[2]*b[0]-a[0]*b[2],
           a[3]*b[2]+b[3]*a[2]+a[0]*b[1]-a[1]*b[0],
           a[3]*b[3]-sum(a[i]*b[i] for i in range(3)))
    yaw=math.degrees(math.atan2(2*(delta[3]*delta[2]+delta[0]*delta[1]),1-2*(delta[1]**2+delta[2]**2)))
    assert abs(yaw+5.)<.1,'Hip counterrotation must be -5 degrees'
    report['hip_counterrotation_degrees']=yaw
    report['upper_body_preserved']=True
transfer_path=Path('D:/Projects/celestAbyss/tmp/orb-pre-transfer-body.json')
if transfer_path.exists():
    before=json.loads(transfer_path.read_text())
    def yaw_delta(a,b):
        b=(-b[0],-b[1],-b[2],b[3])
        d=(a[3]*b[0]+b[3]*a[0]+a[1]*b[2]-a[2]*b[1],
           a[3]*b[1]+b[3]*a[1]+a[2]*b[0]-a[0]*b[2],
           a[3]*b[2]+b[3]*a[2]+a[0]*b[1]-a[1]*b[0],
           a[3]*b[3]-sum(a[i]*b[i] for i in range(3)))
        return math.degrees(math.atan2(2*(d[3]*d[2]+d[0]*d[1]),1-2*(d[1]**2+d[2]**2)))
    for frame in range(26):
        pose=evaluate(clip,frame/60.)
        for bone in ['head','foot_l','foot_r']:
            assert (get(pose,bone).translation-unreal.Vector(*before[str(frame)][bone]['p'])).length()<.01,'Transfer changed fixed head/contact: '+bone
        newq=get(pose,'head').rotation.to_tuple();oldq=before[str(frame)]['head']['q']
        assert abs(sum(a*b for a,b in zip(newq,oldq)))>.999999,'Head turns with torso during transfer'
    follow=yaw_delta(get(evaluate(clip,17/60.),'pelvis').rotation.to_tuple(),before['17']['pelvis']['q'])
    neutral=yaw_delta(get(evaluate(clip,25/60.),'pelvis').rotation.to_tuple(),get(rest,'pelvis').rotation.to_tuple())
    extra=yaw_delta(get(evaluate(clip,25/60.),'spine_03').rotation.to_tuple(),before['25']['spine_03']['q'])
    assert abs(follow+1.5)<.1,'Hip must follow the step by 1.5 degrees'
    assert abs(neutral)<.1,'Hip must unwind by position 2 at frame 25'
    assert abs(extra-5.)<.1,'Torso must add five degrees by frame 25'
    report['transfer']={'hip_follow_degrees':follow,'hip_at_frame25_degrees':neutral,'extra_torso_frame25_degrees':extra,'head_and_contacts_preserved':True}
Path('D:/Projects/celestAbyss/tmp/orb-palm-drive-validation.json').write_text(json.dumps(report,indent=2))
unreal.log('[CelestOrbPalm] Validation passed: 1.20s / 73 keys, right palm and right step, left support planted, continuous hand rotations, hold to .85 and shared breathing profile.')
