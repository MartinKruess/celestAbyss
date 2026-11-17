"""Retiming and material pass for the approved skill 227 preview."""
from pathlib import Path
import json
import math
import unreal as u

root = Path(__file__).resolve().parent.parent
assert Path(u.Paths.project_dir()).resolve() == root / "tmp/DownloadedAnimationReview"
folder = "/Game/Combat/Animations/CrystalGreataxe/Skill227BladeUpDown/"
sequencer = u.LevelSequenceEditorBlueprintLibrary
sequence = sequencer.get_current_level_sequence()
if not sequence:
    sequence = u.load_asset(folder + "LS_DemonischeSchockwelle_SchneidenSenkrecht")
    assert sequencer.open_level_sequence(sequence)
assert sequence and sequence.get_path_name().startswith(folder + "LS_")
sequencer.set_current_time(81)
sequencer.force_update()
actor_subsystem = u.get_editor_subsystem(u.EditorActorSubsystem)
actors = {str(a.get_actor_label()): a for a in actor_subsystem.get_all_level_actors()}
axe = actors["227 Crystal greataxe"].get_actor_transform()
V = u.Vector
blade_axis = axe.rotation.rotate_vector(V(1,0,0))
report = root / "unreal/AnimationWork/CrystalGreataxe/DemonicShockwave/review-schneiden-senkrecht.json"
data = json.loads(report.read_text())
height = data["waveHeightCm"]
impact = V(axe.translation.x, axe.translation.y, 0.)
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()

def dust_material():
    path = folder + "M_227_DustPreview"
    if assets.does_asset_exist(path):
        mat = u.load_asset(path)
        u.MaterialEditingLibrary.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset("M_227_DustPreview", folder.rstrip("/"), u.Material, u.MaterialFactoryNew())
    mat.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    lib = u.MaterialEditingLibrary
    color = lib.create_material_expression(mat, u.MaterialExpressionConstant3Vector, -440, -160)
    color.set_editor_property("constant", u.LinearColor(.38,.285,.185,1.))
    facing = lib.create_material_expression(mat, u.MaterialExpressionFresnel, -680, 80)
    facing.set_editor_property("exponent", 1.15)
    facing.set_editor_property("base_reflect_fraction", 0.)
    soft = lib.create_material_expression(mat, u.MaterialExpressionOneMinus, -470, 80)
    assert lib.connect_material_expressions(facing, "", soft, "")
    opacity = lib.create_material_expression(mat, u.MaterialExpressionMultiply, -230, 80)
    opacity.set_editor_property("const_b", .34)
    lib.connect_material_expressions(soft, "", opacity, "A")
    lib.connect_material_property(opacity, "", u.MaterialProperty.MP_OPACITY)
    lib.connect_material_property(color, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(mat)
    assert assets.save_loaded_asset(mat, False)
    return mat

dust = dust_material()
if "dustPreview" in data:
    sequencer.set_current_time(96)
    sequencer.force_update()
    u.log("BUTCHER_227_DUST_MATERIAL_SAVED")

else:
    hidden = (.0001,)*3
    display = u.MovieSceneTimeUnit.DISPLAY_RATE
    linear = u.MovieSceneKeyInterpolation.LINEAR
    bindings = {str(b.get_display_name()): b for b in sequence.get_bindings()}

    def set_dust(label, keys):
        actor = actors[label]
        actor.static_mesh_component.set_material(0, dust)
        section, = bindings[label].get_tracks()[0].get_sections()
        channels = list(section.get_all_channels())
        for index in (0,1,2,6,7,8):
            channel = channels[index]
            for key in channel.get_keys():
                channel.remove_key(key)
            for frame, position, scale in keys:
                value = (*position.to_tuple(), 0.,0.,0., *scale)[index]
                channel.add_key(u.FrameNumber(frame), float(value), 0., display, linear)

    with u.ScopedEditorTransaction("Draw impact dust toward the blade and out with the wave"):
        for i in range(9):
            angle = i * math.tau / 9.
            radial = V(math.cos(angle), math.sin(angle), 0.)
            side = -1. if u.MathLibrary.dot_vector_vector(radial, blade_axis) < 0. else 1.
            start = impact + radial * (39. + 4. * (i % 3)) + V(0,0,3.)
            foot = impact + blade_axis * (side * 38.) + V(0,0,5.)
            rise = foot + V(0,0,23. + 3. * (i % 3))
            top = impact + blade_axis * (side * 27.) + V(0,0,height)
            set_dust(f"227 Smoke {i:02}", [
                (0,start,hidden),(79,start,hidden),(81,start,(.14,.10,.038)),
                (84,foot,(.12,.12,.085)),(87,rise,(.10,.10,.19)),
                (90,top,(.15,.14,.14)),(96,top + radial*13.,hidden)])
        for i in range(15):
            label = f"227 Wave {i:02}"
            channels = list(bindings[label].get_tracks()[0].get_sections()[0].get_all_channels())
            endpoint = V(*(float(channels[k].get_keys()[-1].get_value()) for k in range(3)))
            tip = impact + V(0,0,height)
            delta = endpoint - tip
            # Stagger the lobes so the front reads as dust carried by one expanding wave.
            rise = (i % 3 - 1) * 7.
            set_dust(label, [(0,tip,hidden),(89,tip,hidden),(90,tip+delta*.045,(.13,.10,.085)),
                (96,tip+delta*.38+V(0,0,rise),(.28,.16,.16)),
                (105,tip+delta*.77+V(0,0,rise+5.),(.43,.19,.22)),
                (111,endpoint+V(0,0,rise+9.),(.35,.15,.16)),
                (114,endpoint+V(0,0,rise+11.),hidden)])
    assert assets.save_loaded_asset(sequence, False)
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level()
    data["dustPreview"] = {"groundDrawFrame":80,"bladeRiseFrames":[84,90],"frontReleaseFrame":90}
    report.write_text(json.dumps(data, indent=2) + "\n")
    sequencer.set_current_time(96)
    sequencer.force_update()
    u.log("BUTCHER_227_DUST_SAVED")


