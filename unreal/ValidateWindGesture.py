"""Check timing, hold, palm directions, stable support and the forward step."""
import json, math
from pathlib import Path
import unreal

asset=unreal.load_asset('/Game/Combat/Animations/Prototypes/A_WindPalmPush_Draft')
idle=unreal.load_asset('/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle')
assert asset and idle
evaluate=lambda clip,t:unreal.AnimPoseExtensions.get_anim_pose_at_time(clip,t,unreal.AnimPoseEvaluationOptions())
get=lambda pose,bone:unreal.AnimPoseExtensions.get_bone_pose(pose,bone,unreal.AnimPoseSpaces.WORLD)
rest=evaluate(idle,0.)
report={'duration':asset.get_play_length(),'samples':[]}
assert abs(report['duration']-.8)<1e-5
model=asset.get_editor_property('data_model_interface')
assert model.get_number_of_keys()==49
report['model_frame_rate']=str(model.get_frame_rate())
shape=evaluate(asset,.25)
hold=evaluate(asset,.45)
for bone in ['foot_r','foot_l']:
    assert (get(shape,bone).translation-get(hold,bone).translation).length()<.001, 'Breathing moves a planted foot: '+bone
# The charging pose should breathe subtly rather than freeze. Check the
# actual authored clip during the stable arm phase, independent of its maths.
inhale=evaluate(asset,23/60.)
chest_rise=get(inhale,'spine_03').translation.z-get(shape,'spine_03').translation.z
assert .05<chest_rise<.6, 'Breath must lift the chest only a few millimetres'
for bone in ['hand_r','hand_l']:
    excursion=(get(inhale,bone).translation-get(shape,bone).translation).length()
    assert .05<excursion<1.2, 'Breathing arm motion must stay subtle: '+bone
for bone in ['spine_03','hand_r','hand_l']:
    assert (get(inhale,bone).translation-get(evaluate(asset,26/60.),bone).translation).length()<.001, 'Breath hold must be stable: '+bone
report['breath_chest_rise_cm']=chest_rise
report['breath_frames']={'inhale':[13,23],'hold':[23,26],'exhale':[26,33]}
right=get(rest,'upperarm_r').translation-get(rest,'upperarm_l').translation
right.z=0.;right=right.normal()
forward=unreal.Vector(-right.y,right.x,0.)*-1
release_time=34/60.
for t in [0.,.15,.25,.45,release_time,.60,.80]:
    pose=evaluate(asset,t)
    entry={'time':t,'hands':{}}
    assert (get(pose,'root').translation-get(rest,'root').translation).length()<.01, 'Root must stay in place'
    for bone in ['foot_r','foot_l']:
        if t in [.15,.25,.45,release_time,.60]:
            assert abs(get(pose,bone).translation.z-get(rest,bone).translation.z)<.01, 'Planted foot height changed: '+bone
        if t in [0.,.80]:
            assert (get(pose,bone).translation-get(rest,bone).translation).length()<.01, 'Idle feet must match'
    for suffix,side in [('r',1),('l',-1)]:
        hand=get(pose,'hand_'+suffix)
        palm=unreal.MathLibrary.transform_direction(hand,unreal.Vector(0,side,0))
        entry['hands'][suffix]={'position':list(hand.translation.to_tuple()),'palm':list(palm.to_tuple())}
        assert all(math.isfinite(x) for x in hand.translation.to_tuple()+hand.rotation.to_tuple())
        if t==release_time:
            assert unreal.MathLibrary.dot_vector_vector(palm,forward)>.9, 'Release palm faces away from cast direction'
        if t in [.25,.45]: assert palm.z<-.9, 'Shaping palm must face down'
    report['samples'].append(entry)
for frame in range(1,48):
    pose=evaluate(asset,frame/60.)
    for marker,hand in [('ik_hand_gun','hand_r'),('ik_hand_r','hand_r'),('ik_hand_l','hand_l')]:
        assert (get(pose,marker).translation-get(pose,hand).translation).length()<.01, 'Hand IK marker drifts: '+marker
release=evaluate(asset,release_time)
for suffix in ['r','l']:
    shoulder=get(release,'upperarm_'+suffix).translation
    elbow=get(release,'lowerarm_'+suffix).translation
    wrist=get(release,'hand_'+suffix).translation
    reach=(wrist-shoulder).length()/((elbow-shoulder).length()+(wrist-elbow).length())
    assert reach>.99, 'Push arm is not extended: '+suffix
step=get(release,'foot_l').translation-get(hold,'foot_l').translation
assert abs(unreal.MathLibrary.dot_vector_vector(step,forward)-28.)<.05, 'Left foot must step forward 28cm'
assert (get(release,'foot_r').translation-get(hold,'foot_r').translation).length()<.01, 'Supporting right foot must stay planted'
right_start=get(evaluate(asset,10/60.),'foot_r').translation
right_end=get(evaluate(asset,12/60.),'foot_r').translation
assert abs(unreal.MathLibrary.dot_vector_vector(right_end-right_start,forward)-8.)<.05, 'Right plant must move forward during frames 10-12'
assert abs(unreal.MathLibrary.dot_vector_vector(right_end-right_start,right)-6.)<.05, 'Right plant must widen the stance'
assert (get(evaluate(asset,27/60.),'foot_l').translation-get(hold,'foot_l').translation).length()<.01, 'Left push step starts too early'
report['minimum_toe_height']=min(get(evaluate(asset,i/120.),bone).translation.z
    for i in range(97) for bone in ['ball_r','ball_l'])
assert report['minimum_toe_height']>-.2, 'A toe penetrates the floor'
Path('D:/Projects/celestAbyss/tmp/wind-gesture-validation.json').write_text(json.dumps(report,indent=2))
unreal.log('[CelestWind] Validation passed: subtle breath 13-23 / hold to 26 / exhale to 33, foot timings unchanged, .80s total, planted support and extended arms.')
