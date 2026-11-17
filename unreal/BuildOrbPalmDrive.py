"""New full orb / separation / single-palm drive reference draft. No VFX.

Does not modify the approved two-palm wind gesture or create shortened variants.
Run from the Unreal Python console or the Python commandlet.
"""
import importlib.util
import json
import sys
from pathlib import Path
import unreal

sys.dont_write_bytecode=True
spec=importlib.util.spec_from_file_location('orb_gesture_rig',Path(__file__).with_name('GestureRig.py'))
rig=importlib.util.module_from_spec(spec)
spec.loader.exec_module(rig)
globals().update({name:getattr(rig,name) for name in dir(rig) if not name.startswith('_')})

ASSET='/Game/Combat/Animations/Prototypes/A_OrbPalmDrive_Draft'
FPS=60
DURATION=1.20
PHASES=[(0.,'idle'),(10/FPS,'orb'),(.30,'orb'),(.45,'separate'),(.65,'drive'),(.85,'drive'),(1.20,'idle')]

def ease(start,end,time):
    t=max(0.,min(1.,(time-start)/(end-start)))
    return t*t*t*(t*(t*6-15)+10)

def point(side,depth,height):
    return add(add(add(center,mul(right,side)),mul(forward,depth)),mul(up,height))

def sync_markers(pose):
    for marker,bone in [('ik_foot_r','foot_r'),('ik_foot_l','foot_l'),
                        ('ik_hand_gun','hand_r'),('ik_hand_r','hand_r'),('ik_hand_l','hand_l')]:
        if marker not in pose: continue
        c=components(pose);parent=c[parents[marker]]
        pose[marker]['p']=rotate(inv(parent['q']),sub(c[bone]['p'],parent['p']))
        pose[marker]['q']=unit(qmul(inv(parent['q']),c[bone]['q']))

def set_fingers(pose,suffix,openness):
    for n in names:
        if not n.endswith('_'+suffix): continue
        if any(n.startswith(digit+'_') for digit in ('thumb','index','middle','ring','pinky')):
            # Retain an organic curl while cupping the sphere; open on release.
            amount=(.75 if n.startswith('thumb_01') else .25 if n.startswith('thumb_') else .15)
            amount=amount+(1-openness)*(.65-amount)
            pose[n]['q']=slerp((0,0,0,1),reference[n]['q'],amount)

def aim_hand(pose,suffix,goal,fingers,palm,openness=1.,reach=False,raised_elbow=False,elbow_back=0.,pole_hint=None,limit_roll=False):
    side=1 if suffix=='r' else -1
    upper,lower,hand=[b+'_'+suffix for b in ('upperarm','lowerarm','hand')]
    c=components(pose);shoulder=c[upper]['p'];old_elbow=c[lower]['p'];old_hand=c[hand]['p']
    a,b=length(sub(old_elbow,shoulder)),length(sub(old_hand,old_elbow))
    if reach:
        direction=unit(add(forward,mul(up,-.035)))
        goal=add(shoulder,mul(direction,(a+b)*.994))
    direction=unit(sub(goal,shoulder));dist=min(a+b-.15,max(abs(a-b)+.1,length(sub(goal,shoulder))))
    goal=add(shoulder,mul(direction,dist))
    pole=add(add(mul(right,side*(1.3 if raised_elbow else .85)),mul(forward,-.15 if raised_elbow else .14)),mul(up,-.25 if raised_elbow else -1))
    if pole_hint is not None: pole=pole_hint
    pole=unit(sub(pole,mul(direction,dot(pole,direction))))
    along=(a*a+dist*dist-b*b)/(2*dist)
    elbow=add(add(shoulder,mul(direction,along)),mul(pole,math.sqrt(max(0,a*a-along*along))))
    if elbow_back:
        # Retract the elbow hint by the requested centimetres, then project
        # onto the valid elbow circle so neither arm segment changes length.
        circle_center=add(shoulder,mul(direction,along))
        hint=sub(sub(elbow,mul(forward,elbow_back)),circle_center)
        hint=unit(sub(hint,mul(direction,dot(hint,direction))))
        elbow=add(circle_center,mul(hint,math.sqrt(max(0,a*a-along*along))))
    turn(pose,upper,between(sub(old_elbow,shoulder),sub(elbow,shoulder)))
    c=components(pose)
    turn(pose,lower,between(sub(c[hand]['p'],c[lower]['p']),sub(goal,c[lower]['p'])))
    c=components(pose);forearm=unit(sub(c[hand]['p'],c[lower]['p']))
    # The charging pose carries its hands along the forearms, instead of
    # independently forcing fingers world-up/forward and folding the wrists.
    fingers=unit(add(mul(forearm,.8),mul(unit(sub(point(0,34,0),goal)),.2))) if raised_elbow else unit(fingers)
    palm=unit(sub(palm,mul(fingers,dot(palm,fingers))))
    # Divide palm rotation between forearm and hand, as in the approved push.
    palm_local=(0,side,0)
    projected=unit(sub(palm,mul(forearm,dot(palm,forearm))))
    old_palm=rotate(c[hand]['q'],palm_local)
    old_palm=unit(sub(old_palm,mul(forearm,dot(old_palm,forearm))))
    roll=math.atan2(dot(forearm,cross(old_palm,projected)),dot(old_palm,projected))
    if raised_elbow or limit_roll: roll=max(-math.pi/2,min(math.pi/2,roll))
    turn(pose,lower,axisq(forearm,roll))
    c=components(pose)
    finger_local=unit(reference['middle_01_'+suffix]['p'])
    handq=between(finger_local,fingers)
    mapped=rotate(handq,palm_local)
    roll=math.atan2(dot(fingers,cross(mapped,palm)),dot(mapped,palm))
    handq=unit(qmul(axisq(fingers,roll),handq))
    pose[hand]['q']=unit(qmul(inv(c[parents[hand]]['q']),handq))
    set_fingers(pose,suffix,openness)

def pose_for(stage):
    pose=copy.deepcopy(base)
    yaw,lean={'orb':(5.,3.),'separate':(20.,5.),'drive':(34.,9.)}[stage]
    for bone,weight in [('spine_01',.30),('spine_02',.40),('spine_03',.30)]:
        turn(pose,bone,axisq(up,math.radians(yaw*weight)))
        turn(pose,bone,axisq(right,math.radians(lean*weight)))
    turn(pose,'head',axisq(up,math.radians(-yaw*.75)))
    turn(pose,'head',axisq(right,math.radians(-lean*.4)))
    if stage=='orb':
        # One sphere between both hands in front of the chest, not at the hip.
        turn(pose,'clavicle_r',axisq(up,math.radians(12.)))
        aim_hand(pose,'r',point(25,30,4),forward,mul(right,-1),.68,raised_elbow=True,elbow_back=10.)
        aim_hand(pose,'l',point(-25,36,-3),forward,right,.68,raised_elbow=True)
        # A small finger fan and gentle curl read as holding a sphere, not
        # two flat boards. Thumb opposition is retained from the rig.
        for suffix,side in [('r',1),('l',-1)]:
            c=components(pose);normal=rotate(c['hand_'+suffix]['q'],(0,side,0))
            for digit,spread in [('index',-4.),('middle',0.),('ring',3.),('pinky',6.)]:
                turn(pose,digit+'_01_'+suffix,axisq(normal,math.radians(spread*side)))
    elif stage=='separate':
        # Casting hand leads; rear hand withdraws naturally, without the exaggerated spread.
        aim_hand(pose,'l',point(-21,42,-13),add(up,mul(forward,.3)),forward,.85)
        aim_hand(pose,'r',point(31,1,-12),add(up,mul(forward,.4)),forward,.55)
    else:
        # Scapular protraction completes the long forward left-arm thrust.
        turn(pose,'clavicle_l',axisq(up,math.radians(10.)))
        aim_hand(pose,'l',point(-20,55,-7),add(up,mul(forward,.12)),forward,1.,True)
        aim_hand(pose,'r',point(29,-15,-44),add(mul(up,-1),mul(forward,-.3)),mul(forward,-1),.55)
    return pose

poses={'idle':base,**{stage:pose_for(stage) for stage in ['orb','separate','drive']}}

def grounded_stance(pose,time):
    # Right foot steps out/back first; left foot then establishes the front
    # support. During arm separation and drive BOTH contacts stay planted.
    # Power comes from weight transfer and torso turn, not foot sliding.
    r=ease(.025,.145,time)*(1-ease(1.025,1.20,time))
    l=ease(.145,.29,time)*(1-ease(.85,1.025,time))
    plant=max(r,l)
    drive=ease(.45,.65,time)*(1-ease(.85,1.05,time))
    orb=ease(0,.30,time)*(1-ease(.30,.45,time))
    # Let the pelvis follow the late planting step, then unwind into position 2.
    hip_turn=(-5.*ease(0,10/FPS,time)-1.5*ease(10/FPS,17/FPS,time))*(1-ease(18/FPS,25/FPS,time))
    # Counter-rotate pelvis while keeping the authored upper-body world pose
    # (including head and gaze) exactly unchanged. Legs are solved afterwards.
    upper_before=components(pose)['spine_01']
    turn(pose,'pelvis',axisq(up,math.radians(hip_turn)))
    hip_parent=components(pose)[parents['spine_01']]
    pose['spine_01']['q']=unit(qmul(inv(hip_parent['q']),upper_before['q']))
    pose['spine_01']['p']=rotate(inv(hip_parent['q']),sub(upper_before['p'],hip_parent['p']))
    head_before=components(pose)['head']
    torso_extra=5.*ease(18/FPS,25/FPS,time)*(1-ease(27/FPS,39/FPS,time))
    for bone,weight in [('spine_01',.30),('spine_02',.40),('spine_03',.30)]:
        turn(pose,bone,axisq(up,math.radians(torso_extra*weight)))
    # Keep the target fixation through the additional torso turn.
    head_parent=components(pose)[parents['head']]
    pose['head']['q']=unit(qmul(inv(head_parent['q']),head_before['q']))
    pose['head']['p']=rotate(inv(head_parent['q']),sub(head_before['p'],head_parent['p']))
    c=components(pose)
    shift=add(add(mul(up,-11.*plant),mul(forward,7.*drive)),mul(right,2.5*orb-3.*drive))
    pose['pelvis']['p']=add(pose['pelvis']['p'],rotate(inv(c[parents['pelvis']]['q']),shift))
    def lift(start,end):
        # Zero contact velocity at either end of the step.
        if not start<time<end: return 0.
        t=(time-start)/(end-start)
        return 3.*math.sin(math.pi*t)**2
    for suffix,side,amount,depth,angle,step,back in [
        ('r',1,r,-13.,14.,(.025,.145),(1.025,1.20)),
        ('l',-1,l,-1.,-5.,(.145,.29),(.85,1.025))]:
        foot='foot_'+suffix;ball='ball_'+suffix
        orientation=axisq(up,math.radians(angle*amount))
        # Pivot around the ball's floor contact, accounting for foot rotation.
        toe_offset=sub(rest[ball]['p'],rest[foot]['p'])
        width=19. if suffix=='l' else 13.
        toe_goal=add(add(rest[ball]['p'],mul(right,side*width*amount)),mul(forward,depth*amount))
        goal=sub(toe_goal,rotate(orientation,toe_offset))
        goal=add(goal,mul(up,lift(*step)+lift(*back)))
        toe_forward=rotate(orientation,toe_offset)
        toe_forward=unit((toe_forward[0],toe_forward[1],0.))
        solve_leg(pose,suffix,goal,toe_forward)
        c=components(pose)
        pose[foot]['q']=unit(qmul(inv(c[parents[foot]]['q']),qmul(orientation,rest[foot]['q'])))

def ease_initial_wrist(pose,suffix):
    c=components(pose)
    hand='hand_'+suffix;lower='lowerarm_'+suffix
    forearm=unit(sub(c[hand]['p'],c[lower]['p']))
    finger_axis=unit(reference['middle_01_'+suffix]['p'])
    fingers=rotate(c[hand]['q'],finger_axis)
    angle=math.acos(max(-1.,min(1.,dot(forearm,fingers))))
    if angle>math.radians(25.):
        rotation=between(fingers,forearm)
        turn(pose,hand,slerp((0,0,0,1),rotation,1-math.radians(25.)/angle))

frames=[]
for frame in range(73):
    time=frame/FPS
    segment=next((i for i in range(len(PHASES)-1) if time<=PHASES[i+1][0]),len(PHASES)-2)
    start,end=PHASES[segment],PHASES[segment+1]
    t=ease(start[0],end[0],time)
    p,q=poses[start[1]],poses[end[1]]
    pose={n:{'p':add(mul(p[n]['p'],1-t),mul(q[n]['p'],t)),
             'q':slerp(p[n]['q'],q[n]['q'],t),'s':base[n]['s']} for n in names}
    if 0<frame<72: grounded_stance(pose,time)
    # Safeguard intermediate frames as well as the endpoint of the build-up.
    if 0<frame<=18:
        for side in ['r','l']: ease_initial_wrist(pose,side)
    sync_markers(pose)
    frames.append(pose)

# Preserve the reviewed buildup exactly. Author the new drive in component
# space from frame 25, rather than blending through the old left-hand release.
transfer_pose=copy.deepcopy(frames[25])
transfer=components(transfer_pose)
def mix(a,b,t): return add(mul(a,1-t),mul(b,t))
# Derive the support elbow's hinge from the reviewed pose. During extension
# its local rotation may ONLY change around this axis, never sideways.
left_upper0=unit(sub(transfer['lowerarm_l']['p'],transfer['upperarm_l']['p']))
left_fore0=unit(sub(transfer['hand_l']['p'],transfer['lowerarm_l']['p']))
left_hinge=rotate(inv(transfer['upperarm_l']['q']),unit(cross(left_upper0,left_fore0)))
left_flex0=math.acos(max(-1.,min(1.,dot(left_upper0,left_fore0))))
left_upper_end=unit(add(add(mul(right,-.65),mul(forward,-.65)),mul(up,-.30)))
left_upper_q_end=unit(qmul(between(left_upper0,left_upper_end),transfer['upperarm_l']['q']))
for frame in range(26,52):
    time=frame/FPS;t=ease(25/FPS,39/FPS,time)
    pose=copy.deepcopy(transfer_pose)
    shift=add(mul(forward,12*t),mul(right,3*t))
    turn(pose,'pelvis',axisq(up,math.radians(-18*t)))
    pose['pelvis']['p']=add(pose['pelvis']['p'],shift)
    for bone,weight in [('spine_01',.30),('spine_02',.40),('spine_03',.30)]:
        turn(pose,bone,axisq(up,math.radians(-36*t*weight)))
        turn(pose,bone,axisq(right,math.radians(4*t*weight)))
    # The neck keeps its bone offsets. Counterturn is shared by neck/head;
    # never translate the skull to a fixed world point across a moving torso.
    for bone,angle in [('neck_01',22.),('neck_02',12.)]:
        if bone in pose: turn(pose,bone,axisq(up,math.radians(angle*t)))
    pose['head']['p']=mix(transfer_pose['head']['p'],base['head']['p'],t)
    c=components(pose);parent=c[parents['head']]
    pose['head']['q']=unit(qmul(inv(parent['q']),transfer['head']['q']))
    # Both shoulder girdles participate. The left shoulder retracts with the
    # torso, carrying its elbow around the outside of the rib cage.
    turn(pose,'clavicle_r',axisq(up,math.radians(-8*t)))
    turn(pose,'clavicle_l',axisq(up,math.radians(-24*t)))
    c=components(pose)
    left_world=slerp(transfer['upperarm_l']['q'],left_upper_q_end,t)
    pose['upperarm_l']['q']=unit(qmul(inv(c[parents['upperarm_l']]['q']),left_world))
    extend=ease(27/FPS,39/FPS,time)
    pose['lowerarm_l']['q']=unit(qmul(axisq(left_hinge,-(left_flex0-math.radians(10.))*extend),transfer_pose['lowerarm_l']['q']))
    pose['hand_l']['q']=slerp(transfer_pose['hand_l']['q'],base['hand_l']['q'],t)
    set_fingers(pose,'l',.85)
    c=components(pose);shoulder=c['upperarm_r']['p']
    arm_length=length(sub(c['lowerarm_r']['p'],shoulder))+length(sub(c['hand_r']['p'],c['lowerarm_r']['p']))
    right_goal=add(shoulder,mul(unit(add(forward,mul(up,-.035))),arm_length*.994))
    old=transfer['hand_r'];fingers0=rotate(old['q'],unit(reference['middle_01_r']['p']))
    palm0=rotate(old['q'],(0,1,0))
    pole0=sub(transfer['lowerarm_r']['p'],transfer['upperarm_r']['p'])
    pole=mix(pole0,mul(unit(add(right,mul(up,-.7))),length(pole0)),t)
    aim_hand(pose,'r',mix(old['p'],right_goal,t),unit(mix(fingers0,unit(add(up,mul(forward,.12))),t)),
             unit(mix(palm0,forward,t)),1.,pole_hint=pole,limit_roll=True)
    # Retain the reviewed right step and the fixed left support contact.
    for suffix in ['r','l']:
        goal=transfer['foot_'+suffix]['p']
        if suffix=='r': goal=add(goal,add(mul(forward,58*t),mul(up,5*math.sin(math.pi*t)**2)))
        toe=sub(transfer['ball_'+suffix]['p'],transfer['foot_'+suffix]['p'])
        solve_leg(pose,suffix,goal,unit((toe[0],toe[1],0.)))
        c=components(pose)
        pose['foot_'+suffix]['q']=unit(qmul(inv(c[parents['foot_'+suffix]]['q']),transfer['foot_'+suffix]['q']))
    sync_markers(pose);frames[frame]=pose
end_hands=components(frames[51])
for frame in range(26,52):
    pose=frames[frame];t=ease(25/FPS,39/FPS,frame/FPS)
    targets=components(pose)
    for bone,child in [('upperarm_r','lowerarm_r'),('lowerarm_r','hand_r')]:
        desired=unit(sub(targets[child]['p'],targets[bone]['p']))
        candidate=components(frames[frame-1])[bone]['q']
        worldq=unit(qmul(between(rotate(candidate,unit(pose[child]['p'])),desired),candidate))
        c=components(pose)
        pose[bone]['q']=unit(qmul(inv(c[parents[bone]]['q']),worldq))
    c=components(pose)
    pose['hand_r']['q']=unit(qmul(inv(c[parents['hand_r']]['q']),slerp(transfer['hand_r']['q'],end_hands['hand_r']['q'],t)))
    sync_markers(pose)
drive_pose=copy.deepcopy(frames[51])
for frame in range(52,73):
    t=ease(51/FPS,72/FPS,frame/FPS)
    pose={n:{'p':mix(drive_pose[n]['p'],base[n]['p'],t),
             'q':slerp(drive_pose[n]['q'],base[n]['q'],t),'s':base[n]['s']} for n in names}
    # Re-solve legs to lift and plant, rather than dragging feet through the floor.
    for suffix,start,end in [('r',51/FPS,63/FPS),('l',60/FPS,72/FPS)]:
        c0=components(drive_pose);c1=components(base);step=ease(start,end,frame/FPS)
        goal=mix(c0['foot_'+suffix]['p'],c1['foot_'+suffix]['p'],step)
        goal=add(goal,mul(up,4*math.sin(math.pi*step)**2))
        toe=sub(rest['ball_'+suffix]['p'],rest['foot_'+suffix]['p'])
        solve_leg(pose,suffix,goal,unit((toe[0],toe[1],0.)))
        c=components(pose)
        pose['foot_'+suffix]['q']=unit(qmul(inv(c[parents['foot_'+suffix]]['q']),slerp(c0['foot_'+suffix]['q'],c1['foot_'+suffix]['q'],step)))
    if frame==72: pose=copy.deepcopy(base)
    sync_markers(pose);frames[frame]=pose

animation=unreal.load_asset(ASSET) if unreal.EditorAssetLibrary.does_asset_exist(ASSET) else unreal.EditorAssetLibrary.duplicate_asset(idle.get_path_name(),ASSET)
if not animation: raise RuntimeError('Could not create the separate orb/palm draft.')
animation.get_editor_property('platform_target_frame_rate').set_editor_property('default',unreal.FrameRate(FPS,1))
controller=animation.get_editor_property('controller')
controller.open_bracket('Author orb separation and single-palm drive',False)
try:
    controller.set_frame_rate(unreal.FrameRate(FPS,1),False)
    controller.set_number_of_frames(unreal.FrameNumber(72),False)
    existing={str(n).lower() for n in animation.get_editor_property('data_model_interface').get_bone_track_names()}
    for n in names:
        if n.lower() not in existing: controller.add_bone_curve(n,False)
        if not controller.set_bone_track_keys(n,[unreal.Vector(*f[n]['p']) for f in frames],
            [unreal.Quat(*f[n]['q']) for f in frames],[unreal.Vector(*f[n]['s']) for f in frames],False):
            raise RuntimeError('Could not write track '+n)
finally:
    controller.close_bracket(False)

# Use the shared breathing system for this new family instead of baking a
# second independent breath. Quiet/effort transitions follow montage playback.
profiles=unreal.AnimationLibrary.get_meta_data_of_class(animation,unreal.CelestBreathingProfile)
profile=profiles[0] if profiles else unreal.AnimationLibrary.add_meta_data(animation,unreal.CelestBreathingProfile)
profile.set_editor_property('style',unreal.CelestBreathStyle.FORCEFUL)
for prop,time in [('inhale_start',.04),('inhale_end',.30),('exhale_start',.45),('exhale_end',.65)]:
    profile.set_editor_property(prop,time/DURATION)
profile.set_editor_property('strength',1.)
if not unreal.EditorAssetLibrary.save_loaded_asset(animation,False): raise RuntimeError('Draft save failed.')
report={'asset':ASSET,'fps':FPS,'duration':DURATION,'release_seconds':.65,'hold_end_seconds':.85,'position2_frame':25,
        'phases':PHASES,'casting_hand':'right','rear_hand':'left, relaxed behind torso',
        'foot_contacts':'reviewed stance to frame25; right advances 58cm to frame39, left planted',
        'breathing':'shared Forceful profile, no baked breath','poses':{}}
for name,frame in [('idle',0),('base10',10),('step17',17),('orb',18),('position2',25),('separate',27),('arc28',28),('arc31',31),('arc35',35),('drive',39),('hold',51),('end',72)]:
    c=components(frames[frame]);report['poses'][name]={n:c[n] for n in ['pelvis','spine_01','spine_03','head','foot_l','foot_r','ball_l','ball_r','thigh_l','thigh_r','calf_l','calf_r','clavicle_l','clavicle_r','upperarm_l','upperarm_r','lowerarm_l','lowerarm_r','hand_l','hand_r']}
Path('D:/Projects/celestAbyss/tmp/orb-palm-drive-report.json').write_text(json.dumps(report,indent=2))
if '-run=' not in unreal.SystemLibrary.get_command_line().lower():
    unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).open_editor_for_assets([animation])
unreal.log('[CelestOrbPalm] Saved NEW full draft: .30 build, .15 separate, .20 drive, .20 hold, .35 recovery. No VFX, damage or short variants.')
