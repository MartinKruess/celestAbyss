"""Build the reusable dust material and blend the wave lobes in the skill 227 preview."""
from pathlib import Path
import unreal as u

root = Path(__file__).resolve().parent.parent
assert Path(u.Paths.project_dir()).resolve() == root / "tmp/DownloadedAnimationReview"
folder = "/Game/Combat/Animations/CrystalGreataxe/Skill227BladeUpDown/"
assets = u.EditorAssetLibrary
sequencer = u.LevelSequenceEditorBlueprintLibrary
sequence = u.load_asset(folder + "LS_DemonischeSchockwelle_SchneidenSenkrecht")
assert sequence and sequencer.open_level_sequence(sequence)
material = u.load_asset(folder + "M_227_DustPreview")
assert material
lib = u.MaterialEditingLibrary
lib.delete_all_material_expressions(material)

def node(kind, x, y, **properties):
    result = lib.create_material_expression(material, getattr(u, "MaterialExpression" + kind), x, y)
    assert result
    for key, value in properties.items():
        result.set_editor_property(key, value)
    return result

def wire(source, target, name=""):
    assert lib.connect_material_expressions(source, "", target, name)

tint = node("VectorParameter", -590, -300, parameter_name="Dust Tint",
            default_value=u.LinearColor(.47,.30,.165,1.))
density = node("ScalarParameter", -580, 270, parameter_name="Dust Density", default_value=.63)
facing = node("Fresnel", -950, -50, exponent=1.4, base_reflect_fraction=0.)
soft = node("OneMinus", -700, -50)
wire(facing, soft)
noise = node("Noise", -920, 130, scale=.063, levels=2, output_min=.24, output_max=1.)
billow = node("Multiply", -440, 60)
wire(soft, billow, "A")
wire(noise, billow, "B")
opacity = node("Multiply", -200, 60)
wire(billow, opacity, "A")
wire(density, opacity, "B")
fade = node("DepthFade", 50, 60, fade_distance_default=11.)
wire(opacity, fade, "Opacity")
assert lib.connect_material_property(fade, "", u.MaterialProperty.MP_OPACITY)
assert lib.connect_material_property(tint, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
lib.recompile_material(material)
assert assets.save_loaded_asset(material, False)

wave_bindings = [b for b in sequence.get_bindings() if str(b.get_display_name()).startswith("227 Wave ")]
assert len(wave_bindings) == 15
for i, binding in enumerate(wave_bindings):
    section, = binding.get_tracks()[0].get_sections()
    channels = list(section.get_all_channels())
    for channel_index, values in (
        (6,(.18,.37,.65,.54)),
        (7,(.12,.23,.28,.20)),
        (8,(.13,.23,.32,.25)),
    ):
        keys = channels[channel_index].get_keys()
        assert len(keys) == 7
        for key, value in zip(keys[2:6], values):
            key.set_value(value * (1. + .13 * ((i % 3) - 1)))
assert assets.save_loaded_asset(sequence, False)
sequencer.set_current_time(101)
sequencer.force_update()
u.log("BUTCHER_227_EARTH_DUST_SAVED")

