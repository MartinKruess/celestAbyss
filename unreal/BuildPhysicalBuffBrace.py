"""Separate physical-buff stance from the user's small-footstep description."""
import importlib.util
import json
import math
from pathlib import Path
import shutil
import time
import unreal

spec=importlib.util.spec_from_file_location('physical_brace_rig',Path(__file__).with_name('GestureRig.py'))
rig=importlib.util.module_from_spec(spec);spec.loader.exec_module(rig)
globals().update({n:getattr(rig,n) for n in dir(rig) if not n.startswith('_')})
ASSET='/Game/Combat/Animations/Prototypes/A_PhysicalBuffBrace_Draft'
FPS=60
DURATION=.9

def ease(a,b,t):
    x=max(0.,min(1.,(t-a)/(b-a)))
    return x*x*x*(10+x*(-15+6*x))

def lift(a,b,t,height):
    return height*math.sin(math.pi*(t-a)/(b-a))**2 if a<t<b else 0.

def sync_markers(pose):
    for marker,bone in [('ik_foot_r','foot_r'),('ik_foot_l','foot_l'),
                        ('ik_hand_gun','hand_r'),('ik_hand_r','hand_r'),('ik_hand_l','hand_l')]:
        if marker in pose:
            c=components(pose);parent=c[parents[marker]]
            pose[marker]['p']=rotate(inv(parent['q']),sub(c[bone]['p'],parent['p']))
            pose[marker]['q']=unit(qmul(inv(parent['q']),c[bone]['q']))

frames=[];foot_goals=[];max_foot_error=0.;max_bone_error=0.
max_knee_angle=0.;max_left_back=0.;max_outward={'l':0.,'r':0.}
for frame in range(55):
    t=frame/FPS
    left=ease(0,.18,t)*(1-ease(.70,.90,t))
    right_step=ease(.18,.31,t)*(1-ease(.54,.69,t))
    brace=ease(.04,.29,t)*(1-ease(.55,.90,t))
    pose=copy.deepcopy(base)
    goals={
        'l':add(rest['foot_l']['p'],add(add(mul(forward,-7*left),mul(right,-3.5*left)),
                 mul(up,lift(0,.18,t,1.8)+lift(.70,.90,t,1.8)))),
        'r':add(rest['foot_r']['p'],add(mul(right,3.5*right_step),
                 mul(up,lift(.18,.31,t,1.1)+lift(.54,.69,t,1.1))))}
    if frame not in (0,54):
        # Move weight onto the planted leg during each small placement.
        weight=lift(0,.18,t,2)-lift(.18,.31,t,2)-lift(.54,.69,t,2)+lift(.70,.90,t,2)
        delta=add(add(mul(forward,-1.75*(left+right_step)),mul(right,weight)),mul(up,-1.35*brace))
        c=components(pose)
        pose['pelvis']['p']=add(pose['pelvis']['p'],rotate(inv(c[parents['pelvis']]['q']),delta))
        for suffix,side in [('r',1),('l',-1)]:
            upper,lower,hand=[n+'_'+suffix for n in ('upperarm','lowerarm','hand')]
            turn(pose,'clavicle_'+suffix,axisq(forward,math.radians(side*.5*brace)))
            turn(pose,upper,axisq(forward,math.radians(side*4.5*brace)))
            turn(pose,upper,axisq(right,math.radians(-2*brace)))
            c=components(pose)
            hinge=unit(cross(sub(c[lower]['p'],c[upper]['p']),sub(c[hand]['p'],c[lower]['p'])))
            turn(pose,lower,axisq(hinge,math.radians(8*brace)))
            solve_leg(pose,suffix,goals[suffix])
        sync_markers(pose)
    c=components(pose)
    # At most one foot is airborne, including the return steps.
    assert not (goals['l'][2]-rest['foot_l']['p'][2]>.01 and goals['r'][2]-rest['foot_r']['p'][2]>.01)
    for suffix in ('l','r'):
        max_foot_error=max(max_foot_error,length(sub(c['foot_'+suffix]['p'],goals[suffix])))
        outward=dot(sub(c['foot_'+suffix]['p'],rest['foot_'+suffix]['p']),right)*(1 if suffix=='r' else -1)
        max_outward[suffix]=max(max_outward[suffix],outward)
        a=unit(sub(c['thigh_'+suffix]['p'],c['calf_'+suffix]['p']))
        b=unit(sub(c['foot_'+suffix]['p'],c['calf_'+suffix]['p']))
        max_knee_angle=max(max_knee_angle,180-math.degrees(math.acos(max(-1,min(1,dot(a,b))))))
    max_left_back=max(max_left_back,-dot(sub(c['foot_l']['p'],rest['foot_l']['p']),forward))
    for n in names:
        if n!='pelvis' and not n.startswith('ik_'):
            max_bone_error=max(max_bone_error,abs(length(pose[n]['p'])-length(base[n]['p'])))
    frames.append(pose);foot_goals.append(goals)
assert max_foot_error<.01 and max_bone_error<.001
assert frames[0]==base and frames[-1]==base
assert abs(max_left_back-7)<.01 and all(abs(v-3.5)<.01 for v in max_outward.values())
assert max_knee_angle<45
animation=unreal.load_asset(ASSET)
if animation:
    source=Path(unreal.Paths.project_content_dir())/'Combat/Animations/Prototypes/A_PhysicalBuffBrace_Draft.uasset'
    backup=Path('D:/Projects/celestAbyss/tmp/physical-buff-backups');backup.mkdir(exist_ok=True)
    shutil.copy2(source,backup/('A_PhysicalBuffBrace_Draft-'+str(time.time_ns())+'.uasset'))
else:animation=unreal.EditorAssetLibrary.duplicate_asset(idle.get_path_name(),ASSET)
controller=animation.get_editor_property('controller')
controller.open_bracket('Physical buff brace with small supported steps',False)
try:
    controller.set_frame_rate(unreal.FrameRate(FPS,1),False)
    controller.set_number_of_frames(unreal.FrameNumber(54),False)
    existing={str(n).lower() for n in animation.get_editor_property('data_model_interface').get_bone_track_names()}
    for n in names:
        if n.lower() not in existing:controller.add_bone_curve(n,False)
        assert controller.set_bone_track_keys(n,[unreal.Vector(*f[n]['p']) for f in frames],
            [unreal.Quat(*f[n]['q']) for f in frames],[unreal.Vector(*f[n]['s']) for f in frames],False),n
finally:controller.close_bracket(False)
if hasattr(unreal,'CelestBreathingProfile'):
    profiles=unreal.AnimationLibrary.get_meta_data_of_class(animation,unreal.CelestBreathingProfile)
    profile=profiles[0] if profiles else unreal.AnimationLibrary.add_meta_data(animation,unreal.CelestBreathingProfile)
    profile.set_editor_property('style',unreal.CelestBreathStyle.AUTHORED)
assert unreal.EditorAssetLibrary.save_loaded_asset(animation,False)
report={'asset':ASSET,'duration':animation.get_play_length(),'frames':55,'fps':FPS,
        'left_back_cm':max_left_back,'outward_cm':max_outward,'foot_target_error_cm':max_foot_error,
        'bone_length_error_cm':max_bone_error,'max_knee_flex_degrees':max_knee_angle,
        'support':'never both feet airborne','scope':'separate preview; no runtime or weapon assignment'}
Path('D:/Projects/celestAbyss/tmp/physical-buff-brace-report.json').write_text(json.dumps(report,indent=2))
unreal.log('[CelestPhysicalBuff] Separate supported brace draft saved; front, side and top review pending.')
