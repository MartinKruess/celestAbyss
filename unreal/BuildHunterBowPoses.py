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

report=[]
for state,lg,rg,tilt in [('Ready',(23,-17,-32),(18,12,-24),55),('Prepare',(37,-16,-15),(19,12,-5),20),('Fight',(52,-15,1),(1,13,9),0)]:
    pose=copy.deepcopy(base)
    arm(pose,'l',point(*lg),add(mul(right,-1),mul(forward,-.15)))
    # Keep bow orientation relative to the authored idle wrist, then tilt it by state.
    world_hand(pose,'l',qmul(axisq(forward,math.radians(tilt)),rest['hand_l']['q']))
    c=components(pose)
    base_bow_q=axisq(up,math.atan2(forward[1],forward[0]))
    bow_relative=qmul(inv(rest['hand_l']['q']),base_bow_q)
    bow_q=qmul(c['hand_l']['q'],bow_relative)
    grip=add(c['hand_l']['p'],rotate(c['hand_l']['q'],(7,0,0)))
    contact=(-62,0,0) if state=='Fight' else ((0,2.6,7) if state=='Prepare' else (2.23,0,17.6))
    hand_goal=sub(add(grip,rotate(bow_q,contact)),rotate(rest['hand_r']['q'],(7,0,0)))
    arm(pose,'r',hand_goal,add(right,mul(forward,-.45)))
    world_hand(pose,'r',rest['hand_r']['q'])
    # Gentle finger curl; final exact grip remains subject to visual review.
    for side in ['l','r']:
        for finger in ['index','middle','ring','pinky']:
            for part in ['01','02','03']:
                bone=f'{finger}_{part}_{side}'
                if bone in pose:pose[bone]['q']=qmul(pose[bone]['q'],axisq((0,0,1),math.radians(18 if side=='l' else 8)))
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
    c=components(pose);assert all(length(sub(c['foot_'+s]['p'],rest['foot_'+s]['p']))<.01 for s in ['l','r'])
    report.append({'state':state,'asset':path,'leftHand':c['hand_l']['p'],'rightHand':c['hand_r']['p'],'feetPreserved':True})
Path(__file__).resolve().parents[1].joinpath('tmp/bow-poses.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
unreal.log('Three separate bow hold pose drafts saved; existing clips retained.')
