"""Author the first effect-free, two-handed wind gesture on the existing idle rig.

Run in the Unreal editor's Python console. Only A_WindPalmPush_Draft is saved.
The user-specified cast phases total .55s; recovery ends at .80s.
"""
import copy
import json
import math
from pathlib import Path
import unreal

ASSET = '/Game/Combat/Animations/Prototypes/A_WindPalmPush_Draft'
FPS = 60
RIGHT_PLANT = (10 / FPS, 12 / FPS)
LEFT_PUSH_STEP = (27.5 / FPS, 34 / FPS)
LEFT_STEP_DISTANCE = 28.
# Trial layer: set to 0.0 to restore the original motion without breathing.
BREATH_STRENGTH = 1.0
BREATH_FRAMES = (13., 23., 26., 33.)
PHASES = [(0., 'idle'), (.15, 'transition'), (.25, 'shape'),
          (.45, 'shape'), (.55, 'release'), (.60, 'release'), (.80, 'idle')]

def add(a,b): return tuple(x+y for x,y in zip(a,b))
def sub(a,b): return tuple(x-y for x,y in zip(a,b))
def mul(a,s): return tuple(x*s for x in a)
def dot(a,b): return sum(x*y for x,y in zip(a,b))
def cross(a,b): return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def length(a): return math.sqrt(dot(a,a))
def unit(a): return mul(a,1./max(1e-10,length(a)))
def qmul(a,b):
    return (*add(add(mul(b[:3],a[3]),mul(a[:3],b[3])),cross(a[:3],b[:3])),a[3]*b[3]-dot(a[:3],b[:3]))
def inv(q): return (-q[0],-q[1],-q[2],q[3])
def rotate(q,v): return qmul(qmul(q,(*v,0)),inv(q))[:3]
def axisq(axis,angle): return (*mul(unit(axis),math.sin(angle/2)),math.cos(angle/2))
def between(a,b):
    a,b=unit(a),unit(b)
    d=max(-1.,min(1.,dot(a,b)))
    if d < -.999999:
        pole=cross(a,(0,0,1))
        if length(pole)<.001: pole=cross(a,(0,1,0))
        return axisq(pole,math.pi)
    return unit((*cross(a,b),1.+d))
def slerp(a,b,t):
    d=dot(a,b)
    if d<0: b=mul(b,-1);d=-d
    if d>.9995: return unit(add(mul(a,1-t),mul(b,t)))
    angle=math.acos(max(-1,min(1,d)))
    return add(mul(a,math.sin((1-t)*angle)/math.sin(angle)),mul(b,math.sin(t*angle)/math.sin(angle)))

if unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world():
    raise RuntimeError('Stop PIE before authoring the wind draft.')
idle=unreal.load_asset('/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle')
if not idle: raise RuntimeError('The existing unarmed idle is missing.')
sample=unreal.AnimPoseExtensions.get_anim_pose_at_time(idle,0.,unreal.AnimPoseEvaluationOptions())
names=[str(n) for n in unreal.AnimPoseExtensions.get_bone_names(sample)]
mesh=unreal.new_object(unreal.SkeletalMeshComponent)
mesh.set_skeletal_mesh_asset(unreal.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple'))
parents={n:str(mesh.get_parent_bone(n)) for n in names}
def packed(t): return {'p':tuple(t.translation.to_tuple()),'q':tuple(t.rotation.to_tuple()),'s':tuple(t.scale3d.to_tuple())}
base={n:packed(unreal.AnimPoseExtensions.get_bone_pose(sample,n,unreal.AnimPoseSpaces.LOCAL)) for n in names}
reference={n:packed(unreal.AnimPoseExtensions.get_ref_bone_pose(sample,n,unreal.AnimPoseSpaces.LOCAL)) for n in names}
def components(pose):
    result={}
    def visit(n):
        if n in result: return result[n]
        t=pose[n];parent=parents[n]
        if parent not in pose: result[n]={'p':t['p'],'q':t['q']}
        else:
            p=visit(parent)
            result[n]={'p':add(p['p'],rotate(p['q'],t['p'])),'q':unit(qmul(p['q'],t['q']))}
        return result[n]
    for name in names: visit(name)
    return result
def turn(pose,bone,delta):
    c=components(pose);parent=parents[bone]
    world=unit(qmul(delta,c[bone]['q']))
    pose[bone]['q']=unit(qmul(inv(c[parent]['q']),world)) if parent in c else world

rest=components(base)
right=unit(mul(sub(rest['upperarm_r']['p'],rest['upperarm_l']['p']),1))
right=unit((right[0],right[1],0))
up=(0,0,1);forward=unit(cross(right,up))
center=mul(add(rest['upperarm_r']['p'],rest['upperarm_l']['p']),.5)
def gesture(width,depth,height,palm_turn,lean,shoulder_forward=0,reach=False):
    pose=copy.deepcopy(base)
    # Spread the lean over the torso instead of bending only at the chest.
    for bone,weight in [('spine_01',.35),('spine_02',.40),('spine_03',.25)]:
        turn(pose,bone,axisq(right,math.radians(lean*weight)))
    if 'head' in pose:
        turn(pose,'head',axisq(right,math.radians(-lean*.45)))
    # Scapular protraction is part of a two-handed push: shoulders travel with
    # the arms rather than staying pinned behind the chest.
    for suffix,side in [('r',1),('l',-1)]:
        clavicle='clavicle_'+suffix
        if clavicle in pose:
            turn(pose,clavicle,axisq(up,math.radians(-side*shoulder_forward)))
            turn(pose,clavicle,axisq(forward,math.radians(-side*shoulder_forward*.25)))
    for n in names:
        if any(n.startswith(digit+'_') for digit in ('thumb','index','middle','ring','pinky')):
            # The mannequin reference fingers are curled. Open them for a palm
            # gesture while retaining a little flex and the thumb's opposition.
            amount=.75 if n.startswith('thumb_01') else .25 if n.startswith('thumb_') else .15
            pose[n]['q']=slerp((0,0,0,1),reference[n]['q'],amount)
    for suffix,side in (('r',1),('l',-1)):
        upper,lower,hand=['%s_%s'%(b,suffix) for b in ('upperarm','lowerarm','hand')]
        c=components(pose);shoulder=c[upper]['p'];old_elbow=c[lower]['p'];old_hand=c[hand]['p']
        a,b=length(sub(old_elbow,shoulder)),length(sub(old_hand,old_elbow))
        goal=add(add(add(center,mul(right,side*width)),mul(forward,depth)),mul(up,height))
        if reach:
            # Measure from the animated shoulder. A fixed world target would
            # shorten the reach as the torso leans forward, keeping elbows bent.
            goal=add(add(shoulder,mul(forward,(a+b)*.997)),mul(right,side*2.))
        direction=unit(sub(goal,shoulder));dist=min(a+b-.10,max(abs(a-b)+.1,length(sub(goal,shoulder))))
        goal=add(shoulder,mul(direction,dist))
        pole=add(add(mul(right,side*.85),mul(forward,.12)),mul(up,-1))
        pole=unit(sub(pole,mul(direction,dot(pole,direction))))
        along=(a*a+dist*dist-b*b)/(2*dist)
        elbow=add(add(shoulder,mul(direction,along)),mul(pole,math.sqrt(max(0,a*a-along*along))))
        turn(pose,upper,between(sub(old_elbow,shoulder),sub(elbow,shoulder)))
        c=components(pose)
        turn(pose,lower,between(sub(c[hand]['p'],c[lower]['p']),sub(goal,c[lower]['p'])))
        c=components(pose);forearm=unit(sub(c[hand]['p'],c[lower]['p']))
        fingers=unit(add(mul(forward,1-palm_turn*.65),mul(up,palm_turn)))
        desired_palm=unit(add(mul(up,-(1-palm_turn)),mul(forward,palm_turn)))
        desired_palm=unit(sub(desired_palm,mul(fingers,dot(desired_palm,fingers))))
        palm_local=(0,side,0)
        projected=unit(sub(desired_palm,mul(forearm,dot(desired_palm,forearm))))
        old_palm=rotate(c[hand]['q'],palm_local)
        old_palm=unit(sub(old_palm,mul(forearm,dot(old_palm,forearm))))
        roll=math.atan2(dot(forearm,cross(old_palm,projected)),dot(old_palm,projected))
        turn(pose,lower,axisq(forearm,roll))
        c=components(pose)
        finger_local=unit(reference['middle_01_'+suffix]['p'])
        handq=between(finger_local,fingers)
        mapped_palm=rotate(handq,palm_local)
        roll=math.atan2(dot(fingers,cross(mapped_palm,desired_palm)),dot(mapped_palm,desired_palm))
        handq=unit(qmul(axisq(fingers,roll),handq))
        pose[hand]['q']=unit(qmul(inv(c[parents[hand]]['q']),handq))
    # Keep IK marker tracks consistent with their animated hands.
    c=components(pose)
    for marker,hand in [('ik_hand_gun','hand_r'),('ik_hand_r','hand_r'),('ik_hand_l','hand_l')]:
        if marker in pose:
            parent=c[parents[marker]]
            pose[marker]['p']=rotate(inv(parent['q']),sub(c[hand]['p'],parent['p']))
            pose[marker]['q']=unit(qmul(inv(parent['q']),c[hand]['q']))
            c=components(pose)
    return pose

poses={'idle':base,'transition':gesture(31,18,-34,0,6,4),
       'shape':gesture(25,32,-30,0,12,6),'release':gesture(23,49,-4,1,12,15,True)}

def smooth(start,end,time):
    t=max(0.,min(1.,(time-start)/(end-start)))
    return t*t*(3-2*t)

def breathing(pose,time):
    start,full,exhale,end=BREATH_FRAMES
    frame=time*FPS
    def ease(a,b):
        t=max(0.,min(1.,(frame-a)/(b-a)))
        return t*t*t*(t*(t*6-15)+10)
    amount=BREATH_STRENGTH*ease(start,full)*(1-ease(exhale,end))
    if amount<=0: return
    # A tiny chest expansion carries the shoulders and arms together. The
    # quintic envelope reaches each phase with zero velocity/acceleration.
    for bone,weight in [('spine_02',.45),('spine_03',.55)]:
        turn(pose,bone,axisq(right,math.radians(-.45*amount*weight)))
    c=components(pose)
    expansion=add(mul(up,.30*amount),mul(forward,.08*amount))
    pose['spine_03']['p']=add(pose['spine_03']['p'],rotate(inv(c[parents['spine_03']]['q']),expansion))
    if 'head' in pose:
        turn(pose,'head',axisq(right,math.radians(.20*amount)))

def solve_leg(pose,suffix,goal):
    upper,lower,foot=['%s_%s'%(b,suffix) for b in ('thigh','calf','foot')]
    c=components(pose);hip=c[upper]['p'];knee=c[lower]['p'];ankle=c[foot]['p']
    a,b=length(sub(knee,hip)),length(sub(ankle,knee))
    direction=unit(sub(goal,hip));distance=length(sub(goal,hip))
    if distance>a+b-.05: raise RuntimeError('Foot target exceeds leg reach: '+suffix)
    pole=add(forward,mul(right,.12 if suffix=='r' else -.12))
    pole=unit(sub(pole,mul(direction,dot(pole,direction))))
    along=(a*a+distance*distance-b*b)/(2*distance)
    target_knee=add(add(hip,mul(direction,along)),mul(pole,math.sqrt(max(0,a*a-along*along))))
    turn(pose,upper,between(sub(knee,hip),sub(target_knee,hip)))
    c=components(pose)
    turn(pose,lower,between(sub(c[foot]['p'],c[lower]['p']),sub(goal,c[lower]['p'])))
    c=components(pose)
    pose[foot]['q']=unit(qmul(inv(c[parents[foot]]['q']),rest[foot]['q']))

def support_and_step(pose,time):
    # Shift each foot separately so the other supports the body. Plant both
    # during shaping, then step with the left foot exactly into the release.
    right_stance=smooth(0,.075,time)*(1-smooth(.72,.80,time))
    left_stance=smooth(.075,.15,time)*(1-smooth(.60,.72,time))
    right_plant=smooth(*RIGHT_PLANT,time)*(1-smooth(.72,.80,time))
    step=smooth(*LEFT_PUSH_STEP,time)*(1-smooth(.60,.72,time))
    stance=max(right_stance,left_stance)
    delta=add(mul(forward,step*9.),mul(up,-9.*stance))
    c=components(pose)
    pose['pelvis']['p']=add(pose['pelvis']['p'],rotate(inv(c[parents['pelvis']]['q']),delta))
    def arc(start,end,height):
        if time<=start or time>=end: return 0.
        return height*math.sin(math.pi*(time-start)/(end-start))
    for suffix,side,amount in [('r',1,right_stance),('l',-1,left_stance)]:
        goal=add(rest['foot_'+suffix]['p'],mul(right,side*8.*amount))
        goal=add(goal,mul(forward,(-3. if suffix=='r' else 3.)*amount))
        if suffix=='l':
            goal=add(goal,mul(forward,LEFT_STEP_DISTANCE*step))
            lift=arc(.075,.15,2.)+arc(*LEFT_PUSH_STEP,6.)+arc(.60,.72,6.)
        else:
            # Arrow 1: after the initial widening, plant the right foot a
            # little farther outward and forward between frames 10 and 12.
            goal=add(add(goal,mul(right,6.*right_plant)),mul(forward,8.*right_plant))
            lift=arc(0,.075,2.)+arc(*RIGHT_PLANT,2.5)+arc(.72,.80,2.)
        solve_leg(pose,suffix,add(goal,mul(up,lift)))
    # Match all end-effector markers after the pelvis and leg movement.
    c=components(pose)
    for marker,bone in [('ik_foot_r','foot_r'),('ik_foot_l','foot_l'),('ik_hand_gun','hand_r'),('ik_hand_r','hand_r'),('ik_hand_l','hand_l')]:
        if marker in pose:
            parent=c[parents[marker]]
            pose[marker]['p']=rotate(inv(parent['q']),sub(c[bone]['p'],parent['p']))
            pose[marker]['q']=unit(qmul(inv(parent['q']),c[bone]['q']))
            c=components(pose)

frames=[]
for frame in range(49):
    time=frame/FPS
    segment=next((i for i in range(len(PHASES)-1) if time<=PHASES[i+1][0]),len(PHASES)-2)
    start,end=PHASES[segment],PHASES[segment+1]
    t=max(0.,min(1.,(time-start[0])/(end[0]-start[0])));t=t*t*(3-2*t)
    p,q=poses[start[1]],poses[end[1]]
    frame_pose={n:{'p':add(mul(p[n]['p'],1-t),mul(q[n]['p'],t)),
                  'q':slerp(p[n]['q'],q[n]['q'],t),'s':base[n]['s']} for n in names}
    if 0<frame<48:
        breathing(frame_pose,time)
        support_and_step(frame_pose,time)
    frames.append(frame_pose)

animation=unreal.load_asset(ASSET) if unreal.EditorAssetLibrary.does_asset_exist(ASSET) else unreal.EditorAssetLibrary.duplicate_asset(idle.get_path_name(),ASSET)
if not animation: raise RuntimeError('Could not create the wind draft.')
target_rate=animation.get_editor_property('platform_target_frame_rate')
target_rate.set_editor_property('default',unreal.FrameRate(FPS,1))
controller=animation.get_editor_property('controller')
if not controller:
    controller=unreal.AnimDataController()
    controller.set_model(animation.get_editor_property('data_model_interface'))
controller.open_bracket('Author two-handed wind draft',False)
try:
    controller.set_frame_rate(unreal.FrameRate(60,1),False)
    controller.set_number_of_frames(unreal.FrameNumber(48),False)
    existing={str(n).lower() for n in animation.get_editor_property('data_model_interface').get_bone_track_names()}
    for n in names:
        if n.lower() not in existing: controller.add_bone_curve(n,False)
        if not controller.set_bone_track_keys(n,[unreal.Vector(*f[n]['p']) for f in frames],
                [unreal.Quat(*f[n]['q']) for f in frames],[unreal.Vector(*f[n]['s']) for f in frames],False):
            raise RuntimeError('Could not write track '+n)
finally:
    controller.close_bracket(False)
# Preserve the no-double-breath contract on every regeneration after installing
# the common runtime layer. Older plugin builds can still author the draft.
if hasattr(unreal,'CelestBreathingProfile'):
    breath_profiles=unreal.AnimationLibrary.get_meta_data_of_class(animation,unreal.CelestBreathingProfile)
    breath_profile=breath_profiles[0] if breath_profiles else unreal.AnimationLibrary.add_meta_data(animation,unreal.CelestBreathingProfile)
    breath_profile.set_editor_property('style',unreal.CelestBreathStyle.AUTHORED if BREATH_STRENGTH else unreal.CelestBreathStyle.QUIET)
if not unreal.EditorAssetLibrary.save_loaded_asset(animation,False): raise RuntimeError('Wind draft save failed.')
report={'asset':ASSET,'fps':FPS,'cast_seconds':.55,'recovery_seconds':.25,'duration':animation.get_play_length(),
        'phases':PHASES,'right_plant_frames':[10,12],'left_push_step_frames':[27.5,34],
        'breathing':{'strength':BREATH_STRENGTH,'inhale_frames':[13,23],'hold_frames':[23,26],'exhale_frames':[26,33]},
        'left_step_cm':LEFT_STEP_DISTANCE,'bones':len(names),'frames':len(frames),'poses':{}}
for name,frame in [('idle',0),('transition',9),('shape',15),('release',34)]:
    c=components(frames[frame])
    report['poses'][name]={n:c[n] for n in ('pelvis','spine_03','foot_r','foot_l','upperarm_r','lowerarm_r','hand_r','upperarm_l','lowerarm_l','hand_l')}
Path('D:/Projects/celestAbyss/tmp/wind-gesture-report.json').write_text(json.dumps(report,indent=2))
if '-run=' not in unreal.SystemLibrary.get_command_line().lower():
    unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).open_editor_for_assets([animation])
unreal.log('[CelestWind] New wind draft saved: cast .55s, recovery .25s; no effects or damage.')
