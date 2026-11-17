"""Separate Prepare/Fight candidates from the user's 2026-11-02 reference.

Does not replace the existing bow assets or gameplay assignments.
Run in the open editor, outside PIE. Review before accepting.
"""
from pathlib import Path
import importlib.util, copy, math, json
import unreal

ROOT=Path('D:/Projects/celestAbyss')
spec=importlib.util.spec_from_file_location('bow_reference_rig',ROOT/'unreal/GestureRig.py')
r=importlib.util.module_from_spec(spec);spec.loader.exec_module(r)
globals().update({n:getattr(r,n) for n in dir(r) if not n.startswith('_')})
# Reuse the established hand/arm helpers, without running the old pose generator.
helpers=(ROOT/'unreal/BuildHunterBowPoses.py').read_text().split('report=[]')[0]
exec(compile(helpers,str(ROOT/'unreal/BuildHunterBowPoses.py'),'exec'))
DEST='/Game/Combat/Animations/Bow/ReferenceWork'
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assert not editor.get_game_world()
grip_probe=next(a.skeletal_mesh_component for a in actors.get_all_level_actors() if a.get_actor_label()=='Bow state - Fight')
assert grip_probe.does_socket_exist('HandGrip_L')
PALM=tuple(grip_probe.get_socket_transform('HandGrip_L',unreal.RelativeTransformSpace.RTS_PARENT_BONE_SPACE).translation.to_tuple())
results={'Fight':json.loads((ROOT/'unreal/AnimationWork/Bow/Accepted-20261102/poses.json').read_text())['Fight']}
def place_arm(pose,side,elbow,goal):
    upper,lower,hand=[n+'_'+side for n in ['upperarm','lowerarm','hand']]
    c=components(pose);a=c[upper]['p'];b=c[lower]['p'];h=c[hand]['p']
    old_normal=unit(cross(sub(b,a),sub(h,b)))
    new_normal=unit(cross(sub(elbow,a),sub(goal,elbow)))
    align=between(sub(b,a),sub(elbow,a));axis=unit(sub(elbow,a))
    n=rotate(align,old_normal)
    twist=math.atan2(dot(axis,cross(n,new_normal)),dot(n,new_normal))
    turn(pose,upper,qmul(axisq(axis,twist),align))
    c=components(pose)
    turn(pose,lower,between(sub(c[hand]['p'],c[lower]['p']),sub(goal,c[lower]['p'])))

def straight_bow_arm(pose):
    c=components(pose);a=c['upperarm_l']['p'];b=c['lowerarm_l']['p'];h=c['hand_l']['p']
    l1=length(sub(b,a));l2=length(sub(h,b))
    # Small positive flexion; preserve the natural elbow hinge plane.
    d=math.sqrt(l1*l1+l2*l2+2*l1*l2*math.cos(math.radians(14)))
    side_delta=10-dot(sub(a,center),right)
    height=3.
    f=math.sqrt(d*d-side_delta*side_delta-height*height)
    goal=add(a,add(mul(forward,f),add(mul(right,side_delta),mul(up,height))))
    axis=unit(sub(goal,a));pole=mul(right,-1)
    pole=unit(sub(pole,mul(axis,dot(pole,axis))))
    along=(l1*l1+d*d-l2*l2)/(2*d)
    elbow=add(a,add(mul(axis,along),mul(pole,math.sqrt(max(0,l1*l1-along*along)))))
    place_arm(pose,'l',elbow,goal)

def draw_arm(pose,goal,height,back_shift=0.):
    c=components(pose);a=c['upperarm_r']['p'];b=c['lowerarm_r']['p'];h=c['hand_r']['p']
    l1=length(sub(b,a));l2=length(sub(h,b));d=length(sub(goal,a));axis=unit(sub(goal,a))
    along=(l1*l1+d*d-l2*l2)/(2*d)
    center_elbow=add(a,mul(axis,along));radius=math.sqrt(max(0,l1*l1-along*along))
    vertical=sub(up,mul(axis,dot(up,axis)));v=unit(vertical)
    amount=max(-radius,min(radius,(a[2]+height-center_elbow[2])/max(.001,dot(v,up))))
    sideways=unit(cross(axis,v));remaining=math.sqrt(max(0,radius*radius-amount*amount))
    candidates=[add(center_elbow,add(mul(v,amount),mul(sideways,s*remaining))) for s in [-1,1]]
    elbow=min(candidates,key=lambda p:dot(p,forward))
    if back_shift:
        candidate=sub(sub(elbow,mul(right,back_shift)),center_elbow)
        candidate=sub(candidate,mul(axis,dot(candidate,axis)))
        elbow=add(center_elbow,mul(unit(candidate),radius))
    place_arm(pose,'r',elbow,goal)
    return elbow
for state in ['Prepare']:
    pose=copy.deepcopy(base)
    turn(pose,'pelvis',axisq(up,math.radians(30)))
    pose['pelvis']['p']=add(pose['pelvis']['p'],(0,0,-3))
    # Feet follow the side stance, with room for the hips and slight knee flexion.
    c=components(pose)
    for side,sign in [('l',1),('r',-1)]:
        foot='foot_'+side
        goal=add(c[foot]['p'],add(mul(forward,sign*7),mul(up,3)))
        footq=c[foot]['q']
        solve_leg(pose,side,goal,rotate(axisq(up,math.radians(30)),forward))
        cc=components(pose)
        pose[foot]['q']=qmul(inv(cc[parents[foot]]['q']),footq)
    turn(pose,'spine_03',axisq(up,math.radians(5)))
    turn(pose,'neck_01',axisq(up,-math.radians(15)))
    turn(pose,'head',axisq(up,-math.radians(20)))
    # Positive forward is the sight/arrow direction; arrow plane stays outside torso.
    tilt=2.5 if state=='Fight' else 38
    bowq=qmul(axisq(right,math.radians(tilt)),base_bow_q)
    if state=='Prepare':bowq=qmul(axisq(forward,math.radians(32)),bowq)
    if state=='Fight':bowq=qmul(axisq(up,math.radians(-2)),bowq)
    # User correction: sweep the bow arm towards the character's right so the
    # string/arrow plane reaches the right cheek, in front of the torso.
    left_goal=point(64,13,7) if state=='Fight' else point(43,-10,-38)
    if state=='Fight':straight_bow_arm(pose)
    else:arm(pose,'l',left_goal,add(mul(right,-1),mul(up,-.35)))
    world_hand(pose,'l',qmul(bowq,hand_to_bow))
    c=components(pose)
    grip=add(c['hand_l']['p'],rotate(c['hand_l']['q'],PALM))
    # Let the drawing hand follow the rearward upper-arm sweep along the
    # arrow/string axis, instead of locking the elbow into the old arm triangle.
    draw=max(0.,min(1.,(dot(sub(grip,center),forward)-15.)/65.)) if state=='Fight' else .28
    pull=(-12-65*draw,2.6,7)
    rq=qmul(bowq,axisq((0,1,0),math.pi))
    rq=qmul(rq,axisq((1,0,0),math.pi))
    hook=(-9,2,0)
    if state in ['Fight','Prepare']:
        world_hand(pose,'r',rq)
        fingers(pose,'r')
        cc=components(pose);hand=cc['hand_r']
        # Use the inside of the curled middle finger, beyond the palm.
        contact=mul(add(cc['middle_02_r']['p'],cc['middle_03_r']['p']),.5)
        hook=add(rotate(inv(hand['q']),sub(contact,hand['p'])),(0,-.7,0))
    string_contact=add(grip,rotate(bowq,pull))
    for iteration in range(5):
        right_goal=sub(string_contact,rotate(rq,hook))
        # Sweep the upper arm at its shoulder joint; shoulder girdle stays put.
        # Project the desired rearward elbow direction onto the fixed-length
        # arm solution, then bend the forearm back towards the string contact.
        if state=='Prepare':
            arm(pose,'r',right_goal,add(right,mul(up,-.25)))
            elbow=components(pose)['lowerarm_r']['p']
        else:elbow=draw_arm(pose,right_goal,12,0.)
        rq=qmul(between(rotate(rq,(-1,0,0)),unit(sub(right_goal,elbow))),rq)
    if state=='Fight':
        # Forearm pronation carries the palm turn; do not twist the wrist alone.
        cc=components(pose);axis=unit(sub(cc['hand_r']['p'],cc['lowerarm_r']['p']))
        n=rotate(cc['hand_r']['q'],(0,0,1));wanted=rotate(rq,(0,0,1))
        n=unit(sub(n,mul(axis,dot(n,axis))));wanted=unit(sub(wanted,mul(axis,dot(wanted,axis))))
        roll=math.atan2(dot(axis,cross(n,wanted)),dot(n,wanted))
        # Keep the elbow hinge itself stable; distribute pronation into the
        # mannequin's forearm twist bones towards the rotating hand.
        for twist_bone,weight in [('lowerarm_twist_01_r',.7),('lowerarm_twist_02_r',.35)]:
            if twist_bone in pose:turn(pose,twist_bone,axisq(axis,roll*weight))
    world_hand(pose,'r',rq)
    fingers(pose,'l');fingers(pose,'r')
    if state in ['Fight','Prepare']:
        # Curl around the socket instead of folding the proximal joint backwards.
        hq=components(pose)['hand_l']['q']
        for finger in ['index','middle','ring','pinky']:
            for part,angle in zip(['01','02','03'],[-40,-118,-195]):
                bone=f'{finger}_{part}_l';cc=components(pose)
                desired=rotate(hq,(math.cos(math.radians(angle)),math.sin(math.radians(angle)),0))
                turn(pose,bone,between(rotate(cc[bone]['q'],(1,0,0)),desired))
    if state=='Fight':
        # Keep the accepted draw-hand contact fixed while sweeping the bow arm.
        fixed_contact=add(grip,rotate(bowq,(-12-65*draw,2.6,7)))
        turn(pose,'upperarm_l',axisq(up,math.radians(-6.8)))
        cc=components(pose)
        upper_direction=unit(sub(cc['lowerarm_l']['p'],cc['upperarm_l']['p']))
        lower_direction=unit(sub(cc['hand_l']['p'],cc['lowerarm_l']['p']))
        turn(pose,'lowerarm_l',axisq(cross(lower_direction,upper_direction),math.radians(4)))
        cc=components(pose)
        upper_direction=unit(sub(cc['lowerarm_l']['p'],cc['upperarm_l']['p']))
        turn(pose,'upperarm_l',axisq(cross(upper_direction,up),math.radians(2)))
        for contact_iteration in range(24):
            world_hand(pose,'l',qmul(bowq,hand_to_bow))
            cc=components(pose)
            grip=add(cc['hand_l']['p'],rotate(cc['hand_l']['q'],PALM))
            to_contact=sub(fixed_contact,grip)
            pull_length=math.sqrt(max(0.,dot(to_contact,to_contact)-2.6**2-7**2))
            draw=(pull_length-12.)/65.
            bowq=qmul(between(rotate(bowq,(-pull_length,2.6,7)),to_contact),bowq)
        assert 0.<=draw<=1.,('Bow sweep exceeds draw reserve',draw)
        world_hand(pose,'l',qmul(bowq,hand_to_bow))
        cc=components(pose)
        grip=add(cc['hand_l']['p'],rotate(cc['hand_l']['q'],PALM))
        assert length(sub(add(grip,rotate(bowq,(-12-65*draw,2.6,7))),fixed_contact))<.01
        # Two-degree pelvis experiment from the accepted pre-aim-correction pose.
        cc=components(pose)
        planted={side:(cc['foot_'+side]['p'],cc['foot_'+side]['q']) for side in ['l','r']}
        hip_delta=axisq(up,math.radians(-2))
        turn(pose,'pelvis',hip_delta)
        turn(pose,'head',axisq(up,math.radians(2)))
        for side,(footp,footq) in planted.items():
            solve_leg(pose,side,footp,rotate(axisq(up,math.radians(78)),forward))
            cc=components(pose)
            pose['foot_'+side]['q']=qmul(inv(cc[parents['foot_'+side]]['q']),footq)
        bowq=qmul(hip_delta,bowq)
        # Final bow-only yaw about the palm grip: arrow tip towards archer's left.
        bowq=qmul(axisq(up,math.radians(-3)),bowq)
        cc=components(pose)
        grip=add(cc['hand_l']['p'],rotate(cc['hand_l']['q'],PALM))
    for marker,bone in [('ik_hand_gun','hand_r'),('ik_hand_r','hand_r'),('ik_hand_l','hand_l')]:
        if marker in pose:
            cc=components(pose);par=cc[parents[marker]]
            pose[marker]['p']=rotate(inv(par['q']),sub(cc[bone]['p'],par['p']))
            pose[marker]['q']=qmul(inv(par['q']),cc[bone]['q'])
    path=DEST+'/A_Bow'+state+'_ReferenceWork'
    anim=unreal.load_asset(path) or unreal.EditorAssetLibrary.duplicate_asset(idle.get_path_name(),path)
    ctl=anim.get_editor_property('controller');ctl.open_bracket('Reference bow pose',False)
    try:
        ctl.set_frame_rate(unreal.FrameRate(60,1),False)
        ctl.set_number_of_frames(unreal.FrameNumber(60),False)
        tracks={str(n).lower() for n in anim.get_editor_property('data_model_interface').get_bone_track_names()}
        for n in names:
            if n.lower() not in tracks:ctl.add_bone_curve(n,False)
            assert ctl.set_bone_track_keys(n,[unreal.Vector(*pose[n]['p'])]*61,[unreal.Quat(*pose[n]['q'])]*61,[unreal.Vector(*pose[n]['s'])]*61,False)
    finally:ctl.close_bracket(False)
    assert unreal.EditorAssetLibrary.save_loaded_asset(anim,False)
    results[state]={'asset':path,'pose':pose,'grip':grip,'bowq':bowq,'draw':draw}

# Existing level actors provide lighting and spacing. Only transient preview state changes.
preview=[]
bow_bindings=[]
for a in actors.get_all_level_actors():
    label=a.get_actor_label()
    for state in results:
        item=results[state]
        if label=='Bow state - '+state:
            c=a.skeletal_mesh_component
            c.set_editor_property('disable_post_process_blueprint',True)
            c.set_update_animation_in_editor(True)
            c.set_editor_property('visibility_based_anim_tick_option',unreal.VisibilityBasedAnimTickOption.ALWAYS_TICK_POSE_AND_REFRESH_BONES)
            anim=unreal.load_asset(item['asset'])
            c.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
            c.override_animation_data(anim,False,False,0.,0.)
            preview.append((c,anim))
            item['actor']=a
for a in actors.get_all_level_actors():
    for state,item in results.items():
        if a.get_actor_label()=='Bow weapon - '+state:
            location=item['actor'].get_actor_location()
            a.set_actor_location(location+unreal.Vector(*item['grip']),False,False)
            a.set_actor_rotation(unreal.Quat(*item['bowq']).rotator(),False)
            a.set_draw_amount(item['draw'])
            bow_bindings.append((a,item['actor'].skeletal_mesh_component))
if hasattr(unreal,'_bow_reference_tick'):unreal.unregister_slate_post_tick_callback(unreal._bow_reference_tick)
def refresh(delta):
    for c,a in preview:unreal.CelestBreathingEditorLibrary.preview_animation_pose(c,a,0.)
    for bow,c in bow_bindings:bow.set_actor_location(c.get_socket_location('HandGrip_L'),False,False)
unreal._bow_reference_tick=unreal.register_slate_post_tick_callback(refresh)
focus=results['Fight']['actor'].get_actor_location()+unreal.Vector(0,0,100)
eye=focus+unreal.Vector(*add(mul(forward,180),add(mul(right,320),mul(up,40))))
editor.set_level_viewport_camera_info(eye,unreal.MathLibrary.find_look_at_rotation(eye,focus))
actors.clear_actor_selection_set()
for cmd in ['r.EyeAdaptationQuality 0','ShowFlag.Grid 0','ShowFlag.SelectionOutline 0']:
    unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),cmd)
(ROOT/'tmp/bow-reference-work.json').write_text(json.dumps({s:{k:v for k,v in d.items() if k!='actor'} for s,d in results.items()},indent=2))
unreal.log('BOW_REFERENCE_WORK_READY: separate candidates; original animations unchanged')
