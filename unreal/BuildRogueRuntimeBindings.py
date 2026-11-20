"""Extract gameplay actions from the selected review loops, without station waits/reset steps."""
import json
import shutil
from datetime import datetime, timezone
from pathlib import Path
import sys

import unreal as u

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'unreal'))
from BuildRogueSkillLoops import blend, smooth

FPS = 60
FOLDER = '/Game/Combat/Animations/Rogue/Skills'
REVIEW = '/Game/Combat/Previews/RogueSkills/A_RogueReview_'
SELECTION = (17, 20, 27, 65, 70, 90, 92, 115, 126)
OPTIONS = u.AnimPoseEvaluationOptions()
OPTIONS.set_editor_property('should_retarget', False)
SPACE = u.AnimPoseSpaces


def pose(clip, frame):
    return u.AnimPoseExtensions.get_anim_pose_at_time(clip, frame / FPS, OPTIONS)


def bone(sample, name, space=SPACE.LOCAL):
    return u.AnimPoseExtensions.get_bone_pose(sample, name, space)


def build():
    assert Path(u.Paths.project_dir()).resolve() == ROOT / 'unreal/FrontendApiHost'
    mesh = u.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple')
    component = u.new_object(u.SkeletalMeshComponent)
    component.set_skeletal_mesh_asset(mesh)
    reports = []
    for number in (17, 20, 65, 70, 90, 92, 115):
        source = u.load_asset(REVIEW + str(number))
        assert source and source.get_editor_property('skeleton') == mesh.get_editor_property('skeleton'), number
        total = round(source.get_play_length() * FPS)
        lead = 30 + SELECTION.index(number) % 4 * 5
        transition = 12 if number in (17, 90) else 18
        action = total - lead - 2 * transition - 42
        if number == 70:
            assert (action - 12) % 3 == 0
            action = (action - 12) // 3  # One real activation throws once; the review demonstrates three uses.
        if number == 90:
            assert (action - 18) % 2 == 0
            action = (action - 18) // 2  # Omit the preview hold and backwards reset step.
        assert action > 0
        samples = [pose(source, i) for i in range(lead, lead + transition + action + 1)]
        exit_samples = [pose(source, lead + transition + action + i)
                        for i in range(1, transition + 1)] if number not in (70, 90) else []
        home = samples[0]
        name = f'A_RogueSkill_{number:03d}_Game'
        path = FOLDER + '/' + name
        if u.EditorAssetLibrary.does_asset_exist(path):
            file = Path(u.Paths.project_content_dir()) / (path[6:] + '.uasset')
            backup = ROOT / 'tmp/rogue-bindings-before-rebuild' / datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%f')
            backup.mkdir(parents=True, exist_ok=True)
            shutil.copy2(file, backup / file.name)
            clip = u.load_asset(path)
        else:
            clip = u.EditorAssetLibrary.duplicate_asset(source.get_path_name(), path)
        controller = clip.get_editor_property('controller')
        frames = transition + action + transition
        controller.open_bracket('Extract selected Rogue action for gameplay', False)
        try:
            controller.set_frame_rate(u.FrameRate(FPS, 1), False)
            controller.set_number_of_frames(u.FrameNumber(frames), False)
            for track in clip.get_editor_property('data_model_interface').get_bone_track_names():
                keys = [bone(sample, track) for sample in samples]
                if number in (70, 90):
                    keys += [blend(keys[-1], bone(home, track), smooth(i / transition))
                             for i in range(1, transition + 1)]
                else:
                    keys += [bone(sample, track) for sample in exit_samples]
                if str(track) == 'root':
                    anchor = keys[0].translation
                    for key in keys:
                        key.translation = u.Vector(anchor.x, anchor.y, key.translation.z)
                assert len(keys) == frames + 1
                assert controller.set_bone_track_keys(track, [key.translation for key in keys],
                    [key.rotation for key in keys], [key.scale3d for key in keys], False)
        finally:
            controller.close_bracket(False)
        clip.set_editor_property('enable_root_motion', False)
        # The authored feet are authoritative for the post-process foot markers.
        sampled = [pose(clip, i) for i in range(frames + 1)]
        controller.open_bracket('Match gameplay foot markers to authored feet', False)
        try:
            for side in ('l', 'r'):
                marker = 'ik_foot_' + side
                parent = component.get_parent_bone(marker)
                keys = [u.MathLibrary.make_relative_transform(bone(sample, 'foot_' + side, SPACE.WORLD),
                        bone(sample, parent, SPACE.WORLD)) for sample in sampled]
                assert controller.set_bone_track_keys(marker, [key.translation for key in keys],
                    [key.rotation for key in keys], [key.scale3d for key in keys], False)
        finally:
            controller.close_bracket(False)
        assert u.EditorAssetLibrary.save_loaded_asset(clip, False)
        first, last = pose(clip, 0), pose(clip, frames)
        for name in ('root', 'pelvis', 'hand_l', 'hand_r', 'foot_l', 'foot_r'):
            assert (bone(first, name, SPACE.WORLD).translation - bone(last, name, SPACE.WORLD).translation).length() < .1
        root = bone(first, 'root').translation
        marker_error = root_drift = hand_motion = 0.
        for frame in range(frames + 1):
            sample = pose(clip, frame)
            point = bone(sample, 'root').translation
            root_drift = max(root_drift, ((point.x - root.x)**2 + (point.y - root.y)**2)**.5)
            for side in ('l', 'r'):
                marker_error = max(marker_error, (bone(sample, 'ik_foot_' + side, SPACE.WORLD).translation -
                                   bone(sample, 'foot_' + side, SPACE.WORLD).translation).length())
                hand_motion = max(hand_motion, (bone(sample, 'hand_' + side, SPACE.WORLD).translation -
                                  bone(first, 'hand_' + side, SPACE.WORLD).translation).length())
        assert root_drift < .01 and marker_error < .1 and hand_motion > 5, (number, root_drift, marker_error, hand_motion)
        report = dict(skill=number, asset=path, source=source.get_path_name(), frames=frames,
                      seconds=frames / FPS, previewLead=lead, actionFrames=action,
                      footMarkerErrorCm=marker_error, horizontalRootDriftCm=root_drift,
                      handMotionCm=hand_motion, throwsPerActivation=1 if number == 70 else None)
        reports.append(report)
        u.log('ROGUE_RUNTIME_BINDING ' + json.dumps(report))
    output = ROOT / 'unreal/AnimationWork/Rogue/runtime-bindings.json'
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(reports, indent=2) + '\n', encoding='utf-8')
    u.log('ROGUE_RUNTIME_BINDINGS_VALID 7 gameplay clips')


if __name__ == '__main__':
    build()
