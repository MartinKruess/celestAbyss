"""Author separate bow hold poses from the supplied four-pose reference."""
from pathlib import Path
import importlib.util, json, math, copy
import unreal
spec=importlib.util.spec_from_file_location('bow_rig',Path(__file__).with_name('GestureRig.py'));r=importlib.util.module_from_spec(spec);spec.loader.exec_module(r)
globals().update({n:getattr(r,n) for n in dir(r) if not n.startswith('_')})
DEST='/Game/Combat/Animations/Bow/Drafts'

def arm(pose,side,goal,pole):
    upper,lower,hand=[n+'_'+side for n in ('upperarm','lowerarm','hand')]
    c=components(pose);a=c[upper]['p'];b=c[lower]['p'];h=c[hand]['p'];l1=length(sub(b,a));l2=length(sub(h,b));d=length(sub(goal,a))
    assert abs(l1-l2)+.1<d<l1+l2-.1,(side,d,l1+l2)
    direction=unit(sub(goal,a));p=unit(sub(pole,mul(direction,dot(pole,direction))))
    along=(l1*l1+d*d-l2*l2)/(2*d)
    elbow=add(add(a,mul(direction,along)),mul(p,math.sqrt(max(0,l1*l1-along*along))))
    turn(pose,upper,between(sub(b,a),sub(elbow,a)));c=components(pose)
    turn(pose,lower,between(sub(c[hand]['p'],c[lower]['p']),sub(goal,c[lower]['p'])))

def world_hand(pose,side,q):
    c=components(pose);pose['hand_'+side]['q']=unit(qmul(inv(c[parents['hand_'+side]]['q']),q))

def point(f,side,z):return add(center,add(mul(forward,f),add(mul(right,side),mul(up,z))))

# One shared hand contract: palm contact (7,-3,0), bow rotated 180 around hand X.
PALM=(7,-3,0)
base_bow_q=axisq(up,math.atan2(forward[1],forward[0]))
hand_to_bow=axisq((1,0,0),math.pi)

def fingers(pose,side):
    # Resolve flexion in the hand frame instead of guessing each bone's local axis.
    c=components(pose);hq=c['hand_'+side]['q'];sign=1 if side=='l' else -1
    for finger in ['index','middle','ring','pinky']:
        angles=(-100,-165,-235) if side=='l' else (-45,-105,-145)
        for part,angle in zip(['01','02','03'],angles):
            bone=f'{finger}_{part}_{side}';c=components(pose)
            desired=rotate(hq,(sign*math.cos(math.radians(angle)),sign*math.sin(math.radians(angle)),0))
            turn(pose,bone,between(rotate(c[bone]['q'],(sign,0,0)),desired))
    if side=='l':
        for part,goal in [('01',(5,-3,-2)),('02',(7,-4,0)),('03',(8,-3,1))]:
            bone='thumb_'+part+'_l';c=components(pose);target=add(c['hand_l']['p'],rotate(hq,goal))
            turn(pose,bone,between(rotate(c[bone]['q'],(1,0,0)),sub(target,c[bone]['p'])))

report=[]
for state in ['Ready','Prepare','Fight']:
    pose=copy.deepcopy(base)
    if state!='Ready':
        # Whole stance turns right; left shoulder faces the shot, head looks at target.
        turn(pose,'pelvis',axisq(up,math.pi/2))
        turn(pose,'neck_01',axisq(up,-math.radians(40)))
        turn(pose,'head',axisq(up,-math.radians(50)))
    lg={'Ready':(12,-30,-49),'Prepare':(43,-8,-17),'Fight':(67,-8,9)}[state]
    arm(pose,'l',point(*lg),add(mul(right,-1),mul(up,-.4)))
    tilt={'Ready':55,'Prepare':28,'Fight':0}[state]
    bow_q=qmul(axisq(right,math.radians(tilt)),base_bow_q)
    world_hand(pose,'l',qmul(bow_q,hand_to_bow))
    c=components(pose);grip=add(c['hand_l']['p'],rotate(c['hand_l']['q'],PALM))
    if state=='Ready':
        # Other arm rests naturally while carrying the bow.
        pass
    else:
        contact=(-77,2.6,7) if state=='Fight' else (-38,2.6,7)
        # Right hand longitudinal axis follows the draw arm; fingertips hook the string.
        rq=qmul(base_bow_q,axisq((0,1,0),math.pi))
        hook=(-9,2,0)
        hand_goal=sub(add(grip,rotate(bow_q,contact)),rotate(rq,hook))
        arm(pose,'r',hand_goal,add(mul(forward,-1),mul(right,.3)))
        world_hand(pose,'r',rq)
        fingers(pose,'r')
    fingers(pose,'l')
    c=components(pose)
    for marker,bone in [('ik_hand_gun','hand_r'),('ik_hand_r','hand_r'),('ik_hand_l','hand_l')]:
        if marker in pose:
            c=components(pose);parent=c[parents[marker]];pose[marker]['p']=rotate(inv(parent['q']),sub(c[bone]['p'],parent['p']));pose[marker]['q']=qmul(inv(parent['q']),c[bone]['q'])
    path=DEST+'/A_Bow'+state+'_Draft'
    anim=unreal.load_asset(path) or unreal.EditorAssetLibrary.duplicate_asset(idle.get_path_name(),path)
    ctl=anim.get_editor_property('controller');ctl.open_bracket('Bow pose '+state,False)
    try:
        ctl.set_frame_rate(unreal.FrameRate(60,1),False);ctl.set_number_of_frames(unreal.FrameNumber(60),False)
        tracks={str(n).lower() for n in anim.get_editor_property('data_model_interface').get_bone_track_names()}
        for n in names:
            if n.lower() not in tracks:ctl.add_bone_curve(n,False)
            assert ctl.set_bone_track_keys(n,[unreal.Vector(*pose[n]['p'])]*61,[unreal.Quat(*pose[n]['q'])]*61,[unreal.Vector(*pose[n]['s'])]*61,False)
    finally:ctl.close_bracket(False)
    assert unreal.EditorAssetLibrary.save_loaded_asset(anim,False)
    c=components(pose)
    report.append({'state':state,'asset':path,'leftHand':c['hand_l']['p'],'rightHand':c['hand_r']['p'],'sideStance':state!='Ready','palmOffset':PALM})
Path(__file__).resolve().parents[1].joinpath('tmp/bow-poses.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
unreal.log('Three separate bow hold pose drafts saved; existing clips retained.')
