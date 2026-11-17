"""Retune the Henker veil to span the active blade and expose its tint."""
from pathlib import Path
import unreal as u

seq = u.LevelSequenceEditorBlueprintLibrary
sequence = seq.get_current_level_sequence()
folder = "/Game/Combat/Animations/CrystalGreataxe/ZornDesHenkers_TiefesAusholen"
assert sequence and sequence.get_path_name().startswith(f"{folder}/LS_")
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
axe = next(a for a in actors.get_all_level_actors() if a.get_actor_label() == "234 Kristallaxt")
bindings = [b for b in sequence.get_bindings() if b.get_name() == "234 VFX Schneidenschleier"]
assert len(bindings) == 7, len(bindings)
V = u.Vector
lib = u.MaterialEditingLibrary
assets = u.EditorAssetLibrary

def expose_tint(name):
    material = u.load_asset(f"{folder}/{name}")
    assert material
    if "EnergyTint" in [str(n) for n in lib.get_vector_parameter_names(material)]:
        return
    original = lib.get_material_property_input_node(material, u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert original
    tint = lib.create_material_expression(material, u.MaterialExpressionVectorParameter, -470, 140)
    tint.set_editor_property("parameter_name", "EnergyTint")
    tint.set_editor_property("default_value", u.LinearColor(1., .075, .052, 1.))
    multiply = lib.create_material_expression(material, u.MaterialExpressionMultiply, 90, 0)
    code = original.get_editor_property("code")
    if name.endswith("Energieschleier"):
        code = code.replace("float3(.72,.017,.027)", ".72").replace("float3(1.6,.095,.042)", "1.6")
    else:
        code = code.replace("float3(2.05,.08,.045)", "float3(2.05,2.05,2.05)")
    original.set_editor_property("code", code)
    assert lib.connect_material_expressions(original, "", multiply, "A")
    assert lib.connect_material_expressions(tint, "RGB", multiply, "B")
    assert lib.connect_material_property(multiply, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(material)
    assert assets.save_loaded_asset(material, False)

root = Path(__file__).resolve().parents[1]
lines = (root / "unreal/ArtSource/Weapons/CrystalGreataxe/SM_CrystalGreataxe.obj").read_text().splitlines()
vertices, edge_indices, slot = [], set(), ""
for line in lines:
    fields = line.split()
    if line.startswith("v "):
        vertices.append(V(*map(float, fields[1:])))
    elif line.startswith("usemtl "):
        slot = fields[1]
    elif slot == "Edge" and line.startswith("f "):
        edge_indices.update(int(field.split("/")[0])-1 for field in fields[1:])
seq.set_current_time(49)
seq.force_update()
at_hit = axe.get_actor_transform()
edge = [vertices[i] for i in edge_indices]
contact_side = sorted(edge, key=lambda point: at_hit.transform_location(point).z)
low = at_hit.transform_location(contact_side[0]).z
# Use the cutting arc that leads into the contact, measured over the blade's bevel.
arc = [p for p in contact_side if at_hit.transform_location(p).z < low+22.]
assert len(arc) >= 2
a = min(arc, key=lambda p: at_hit.transform_location(p).y)
b = max(arc, key=lambda p: at_hit.transform_location(p).y)
middle = (a+b)*.5
unit = u.MovieSceneTimeUnit.DISPLAY_RATE
patch = []
for binding in bindings:
    channels = binding.get_tracks()[0].get_sections()[0].get_all_channels()
    scales = channels[6].get_keys()
    frame = max(scales, key=lambda k: k.get_value()).get_time(unit).frame_number.value
    seq.set_current_time(frame-1)
    seq.force_update()
    previous = axe.get_actor_transform().transform_location(middle)
    seq.set_current_time(frame)
    seq.force_update()
    transform = axe.get_actor_transform()
    current = transform.transform_location(middle)
    tangent = current-previous
    across = transform.transform_location(b)-transform.transform_location(a)
    orientation = u.MathLibrary.make_rot_from_xy(tangent, across)
    width = max(.16, min(.38, u.MathLibrary.v_size(across)/100.))
    patch.append((channels, frame, ((previous+current)*.5).to_tuple(),
                  (orientation.roll,orientation.pitch,orientation.yaw), width))

for name in ("M_Henker_Energieschleier", "M_Henker_RoteSchneide"):
    expose_tint(name)
for channels,frame,position,rotation,width in patch:
    for channel,value in zip(channels, (*position,*rotation)):
        for key in channel.get_keys():
            key.set_value(value)
    for key in channels[7].get_keys():
        f = key.get_time(unit).frame_number.value
        if f == frame:
            key.set_value(width)
        elif f == frame+4:
            key.set_value(width*.44)
assert assets.save_loaded_asset(sequence, False)
seq.set_current_time(46)
seq.force_update()
u.log("HENKER_WIDE_TINTABLE_VEIL_READY")
