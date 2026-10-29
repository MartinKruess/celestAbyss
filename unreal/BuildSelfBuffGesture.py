"""One-second self-buff review draft. No gameplay assignments or other-target buffs.

Run in the editor Python console, with PIE stopped. Reuses the existing idle rig.
"""
import importlib.util
import json
import math
import sys
import shutil
from pathlib import Path
import unreal

sys.dont_write_bytecode = True
spec = importlib.util.spec_from_file_location('self_buff_rig', Path(__file__).with_name('GestureRig.py'))
rig = importlib.util.module_from_spec(spec)
spec.loader.exec_module(rig)
globals().update({n: getattr(rig, n) for n in dir(rig) if not n.startswith('_')})

ASSET = '/Game/Combat/Animations/Prototypes/A_SelfBuffGather_Draft'
FPS = 60

def ease(a, b, t):
    x = max(0., min(1., (t-a)/(b-a)))
    return x*x*x*(10+x*(-15+6*x))

def sync_markers(pose):
    for marker, bone in [('ik_foot_r','foot_r'), ('ik_foot_l','foot_l'),
                         ('ik_hand_gun','hand_r'), ('ik_hand_r','hand_r'), ('ik_hand_l','hand_l')]:
        if marker in pose:
            c = components(pose)
            parent = c[parents[marker]]
            pose[marker]['p'] = rotate(inv(parent['q']), sub(c[bone]['p'], parent['p']))
            pose[marker]['q'] = unit(qmul(inv(parent['q']), c[bone]['q']))

frames = []
for frame in range(61):
    t = frame/FPS
    gather = ease(0., .35, t)*(1-ease(.55, 1., t))
    breath = ease(.10, .38, t)*(1-ease(.48, .94, t))
    pose = copy.deepcopy(base)
    if frame not in (0, 60):
        c = components(pose)
        delta = add(mul(forward, -2.5*gather), mul(up, -1.5*gather))
        pose['pelvis']['p'] = add(pose['pelvis']['p'], rotate(inv(c[parents['pelvis']]['q']), delta))
        # Small chest opening; no translation of the head or bone stretching.
        for bone, angle in [('spine_01', -.35), ('spine_02', -.55), ('spine_03', -.65)]:
            turn(pose, bone, axisq(right, math.radians(angle*breath)))
        for suffix, side in [('r', 1), ('l', -1)]:
            turn(pose, 'clavicle_'+suffix, axisq(forward, math.radians(-side*1.2*breath)))
            upper, lower, hand = [n+'_'+suffix for n in ('upperarm','lowerarm','hand')]
            c = components(pose)
            # Shoulder leads the small forward arm lift. Then flex the elbow
            # around its idle bend plane, retaining the forearm's natural roll.
            turn(pose, upper, axisq(right, math.radians(-9*gather)))
            c = components(pose)
            hinge = unit(cross(sub(c[lower]['p'], c[upper]['p']), sub(c[hand]['p'], c[lower]['p'])))
            turn(pose, lower, axisq(hinge, math.radians(22*gather)))
            for n in names:
                if n.endswith('_'+suffix) and any(n.startswith(d+'_') for d in ('thumb','index','middle','ring','pinky')):
                    # Retain the reference's thumb opposition and finger spread.
                    pose[n]['q'] = slerp(base[n]['q'], reference[n]['q'], gather)
            c = components(pose)
            palm = rotate(c[hand]['q'], (0,side,0))
            for digit in ('index','middle','ring','pinky'):
                c = components(pose)
                direction = sub(c[digit+'_02_'+suffix]['p'],c[digit+'_01_'+suffix]['p'])
                curl_axis = unit(cross(direction,palm))
                for joint, angle in [(1,35.),(2,45.),(3,30.)]:
                    bone = '%s_%02d_%s'%(digit,joint,suffix)
                    turn(pose,bone,axisq(curl_axis,math.radians(angle*gather)))
            solve_leg(pose, suffix, rest['foot_'+suffix]['p'])
        sync_markers(pose)
    frames.append(pose)

animation = unreal.load_asset(ASSET)
if animation:
    source = Path(unreal.Paths.project_content_dir())/'Combat/Animations/Prototypes/A_SelfBuffGather_Draft.uasset'
    backup = Path('D:/Projects/celestAbyss/tmp/self-buff-backups')
    backup.mkdir(exist_ok=True)
    import time
    shutil.copy2(source,backup/('A_SelfBuffGather_Draft-'+str(time.time_ns())+'.uasset'))
else:
    animation = unreal.EditorAssetLibrary.duplicate_asset(idle.get_path_name(), ASSET)
rate = animation.get_editor_property('platform_target_frame_rate')
rate.set_editor_property('default', unreal.FrameRate(FPS, 1))
controller = animation.get_editor_property('controller')
controller.open_bracket('Author self buff gather draft', False)
try:
    controller.set_frame_rate(unreal.FrameRate(FPS, 1), False)
    controller.set_number_of_frames(unreal.FrameNumber(60), False)
    existing = {str(n).lower() for n in animation.get_editor_property('data_model_interface').get_bone_track_names()}
    for n in names:
        if n.lower() not in existing:
            controller.add_bone_curve(n, False)
        if not controller.set_bone_track_keys(n, [unreal.Vector(*f[n]['p']) for f in frames],
                [unreal.Quat(*f[n]['q']) for f in frames], [unreal.Vector(*f[n]['s']) for f in frames], False):
            raise RuntimeError('Failed track '+n)
finally:
    controller.close_bracket(False)
if hasattr(unreal, 'CelestBreathingProfile'):
    profiles = unreal.AnimationLibrary.get_meta_data_of_class(animation, unreal.CelestBreathingProfile)
    profile = profiles[0] if profiles else unreal.AnimationLibrary.add_meta_data(animation, unreal.CelestBreathingProfile)
    profile.set_editor_property('style', unreal.CelestBreathStyle.AUTHORED)

# Check the authored transforms before saving. These checks do not replace
# front/side/top visual review or mesh-intersection assessment.
max_foot_error = 0.
max_bone_length_error = 0.
for pose in frames:
    c = components(pose)
    for suffix in ('r','l'):
        max_foot_error = max(max_foot_error, length(sub(c['foot_'+suffix]['p'], rest['foot_'+suffix]['p'])))
    for n in names:
        max_bone_length_error = max(max_bone_length_error, abs(length(pose[n]['p'])-length(base[n]['p']))) if n != 'pelvis' and not n.startswith('ik_') else max_bone_length_error
assert max_foot_error < .01, max_foot_error
assert max_bone_length_error < .001, max_bone_length_error
assert frames[0] == base and frames[-1] == base
assert unreal.EditorAssetLibrary.save_loaded_asset(animation, False)
report = {'asset': ASSET, 'duration': animation.get_play_length(), 'frames': 61, 'fps': FPS,
          'scope': 'self-buff review only; no gameplay assignment',
          'foot_error_cm': max_foot_error, 'bone_length_error_cm': max_bone_length_error,
          'phases': {'gather': [0,.35], 'hold': [.35,.55], 'return': [.55,1.]}}
Path('D:/Projects/celestAbyss/tmp/self-buff-report.json').write_text(json.dumps(report, indent=2))
if not hasattr(unreal,'_celest_self_buff'):
    unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).open_editor_for_assets([animation])
unreal.log('[CelestSelfBuff] Saved one-second self-buff draft; technical checks passed. Visual acceptance pending.')
