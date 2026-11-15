"""Shape the skill 227 preview dust as a connected ground mist and rolling front."""
from pathlib import Path
import math
import unreal as u

root = Path(__file__).resolve().parent.parent
assert Path(u.Paths.project_dir()).resolve() == root / "tmp/DownloadedAnimationReview"
folder = "/Game/Combat/Animations/CrystalGreataxe/Skill227BladeUpDown/"
editor = u.LevelSequenceEditorBlueprintLibrary
sequence = u.load_asset(folder + "LS_DemonischeSchockwelle_SchneidenSenkrecht")
assert sequence and editor.open_level_sequence(sequence)
editor.set_current_time(81)
editor.force_update()
actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
axe = next(a for a in actors if str(a.get_actor_label()) == "227 Crystal greataxe")
V = u.Vector
impact = axe.get_actor_location()
impact.z = 0.
bindings = {str(b.get_display_name()): b for b in sequence.get_bindings()}

def channels(label):
    section, = bindings[label].get_tracks()[0].get_sections()
    return list(section.get_all_channels())

middle = channels("227 Wave 07")
wave_origin = V(*(float(middle[i].get_keys()[1].get_value()) for i in range(3)))
wave_end = V(*(float(middle[i].get_keys()[-1].get_value()) for i in range(3)))
forward = wave_end - wave_origin
forward.z = 0.
forward = forward * (1. / math.hypot(forward.x, forward.y))
right = V(-forward.y, forward.x, 0.)
hidden = (.0001,)*3
time_unit = u.MovieSceneTimeUnit.DISPLAY_RATE
linear = u.MovieSceneKeyInterpolation.LINEAR

def rewrite(channel, keys):
    for key in channel.get_keys():
        channel.remove_key(key)
    for frame, value in keys:
        channel.add_key(u.FrameNumber(frame), float(value), 0., time_unit, linear)

with u.ScopedEditorTransaction("Connect the ground mist and wave front"):
    for index in range(9):
        angle = math.tau * index / 9
        radial = forward * math.cos(angle) + right * math.sin(angle)
        across = 7.5 * (index - 4)
        origin = impact + radial * (45. + 4. * (index % 2)) + V(0,0,3.)
        gather = impact + forward * 12. + radial * 14. + V(0,0,5.)
        face = impact + forward * 15. + right * across
        variation = (index % 3 - 1) * 4.
        keys = [
            (0, origin, hidden), (79, origin, hidden),
            (81, origin, (.61,.48,.055)),
            (84, gather, (.46,.36,.075)),
            (87, face + V(0,0,24.+variation), (.31,.26,.31)),
            (89, face + V(0,0,wave_origin.z-7.+variation), (.33,.28,.38)),
            (90, face + V(0,0,wave_origin.z+variation), (.35,.28,.31)),
            (94, face + forward*26. + V(0,0,wave_origin.z+variation), (.24,.19,.21)),
            (98, face + forward*47. + V(0,0,wave_origin.z+variation), hidden),
        ]
        tracks = channels(f"227 Smoke {index:02}")
        for axis in range(3):
            rewrite(tracks[axis], [(f,p.to_tuple()[axis]) for f,p,s in keys])
            rewrite(tracks[6+axis], [(f,s[axis]) for f,p,s in keys])
    for index in range(15):
        tracks = channels(f"227 Wave {index:02}")
        for axis, sizes in enumerate(((.29,.53,.91,.77),(.17,.28,.37,.28),(.22,.35,.46,.38))):
            keys = tracks[6+axis].get_keys()
            assert len(keys) == 7
            for key, size in zip(keys[2:6], sizes):
                key.set_value(size * (1. + .07 * (index % 3 - 1)))

assert u.EditorAssetLibrary.save_loaded_asset(sequence, False)
editor.set_current_time(89)
editor.force_update()
u.log("BUTCHER_227_MIST_WALL_SAVED")

