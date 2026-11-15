"""Replace the Schmetterschlag preview's flat strips with rocky trench sections."""
from pathlib import Path
import random
import unreal as u

root = Path(__file__).resolve().parent.parent
assert Path(u.Paths.project_dir()).resolve() == root / "tmp/DownloadedAnimationReview"
folder = "/Game/Combat/Animations/CrystalGreataxe/Schmetterschlag/"
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.MaterialEditingLibrary
seq_editor = u.LevelSequenceEditorBlueprintLibrary
def load_fissure_mesh(name, tapered=False):
    path = folder + name
    if assets.does_asset_exist(path):
        return u.load_asset(path)
    rng = random.Random(96)
    # Sequencer scales each piece to the length and width of the original line.
    # Raised shoulders frame a dark bed just above the flat preview floor.
    profile = [(-143, 2), (-87, 100), (-58, 460), (-34, 290), (-28, 14),
               (23, 12), (35, 230), (64, 380), (91, 85), (129, 2)]
    slots = ["Erde", "Stein", "Bruch", "Tiefe"]
    bands = [0, 1, 1, 2, 3, 2, 1, 1, 0]
    vertices, uvs, faces = [], [], []
    steps = 13
    for i in range(steps):
        left_bank, right_bank = rng.uniform(.18, 1.35), rng.uniform(.15, 1.45)
        center = rng.uniform(-16, 16) if i not in (0, steps - 1) else 0.
        for j, (y, z) in enumerate(profile):
            x = -50 + i * 100 / (steps - 1)
            if i not in (0, steps - 1):
                x += rng.uniform(-3, 3)
                y = y * rng.uniform(.73, 1.22) + center
            taper = min(1., max(0., (x - 30.) / 20.)) if tapered else 0.
            y *= 1. - .98 * taper
            bank = left_bank if j < len(profile) // 2 else right_bank
            z = z * bank * (1. - taper) - 180. * taper
            vertices.append(f"v {x:.4f} {y:.4f} {z:.4f}")
            uvs.append(f"vt {i / (steps - 1):.5f} {j / (len(profile) - 1):.5f}")
    for i in range(steps - 1):
        for j, slot in enumerate(bands):
            a = i * len(profile) + j + 1
            b = a + len(profile)
            if slot == 1 and rng.random() < .38:
                slot = rng.choice((0, 2))
            faces.append("usemtl " + slots[slot])
            for tri in ((a, b, b + 1), (a, b + 1, a + 1)):
                faces.append("f " + " ".join(f"{v}/{v}" for v in tri))
    obj = root / "tmp" / (name + ".obj")
    mtl = obj.with_suffix(".mtl")
    mtl.write_text("\n".join(f"newmtl {slot}\nKd 0.4 0.3 0.2" for slot in slots))
    obj.write_text("\n".join([f"mtllib {mtl.name}", "o " + name, *vertices, *uvs, "s off", *faces]) + "\n")
    options = u.FbxImportUI()
    options.automated_import_should_detect_type = False
    options.import_mesh = True
    options.import_as_skeletal = False
    options.import_materials = False
    options.import_textures = False
    options.static_mesh_import_data.auto_generate_collision = False
    task = u.AssetImportTask()
    task.filename = str(obj)
    task.destination_path = folder.rstrip("/")
    task.automated = True
    task.factory = u.FbxFactory()
    task.options = options
    tools.import_asset_tasks([task])
    return u.load_asset(path)


mesh = load_fissure_mesh("SM_Schmetterschlag_Bruchkante")
tip = load_fissure_mesh("SM_Schmetterschlag_Bruchkante_Auslauf", tapered=True)
assert mesh and tip

palette = {
    "Erde": (.064, .044, .028),
    "Stein": (.109, .097, .078),
    "Bruch": (.044, .032, .021),
    "Tiefe": (.009, .006, .004),
}
materials = {}
for slot, rgb in palette.items():
    material_name = "M_Bruchkante_" + slot
    material_path = folder + material_name
    material = u.load_asset(material_path) if assets.does_asset_exist(material_path) else None
    if not material:
        material = tools.create_asset(material_name, folder, u.Material, u.MaterialFactoryNew())
        material.set_editor_property("two_sided", True)
        color = lib.create_material_expression(material, u.MaterialExpressionConstant3Vector, -440, -140)
        color.set_editor_property("constant", u.LinearColor(*rgb, 1.))
        uv = lib.create_material_expression(material, u.MaterialExpressionTextureCoordinate, -440, 40)
        grain = lib.create_material_expression(material, u.MaterialExpressionCustom, -220, 0)
        grain.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
        inputs = []
        for input_name in ("UV", "Tint"):
            entry = u.CustomInput()
            entry.set_editor_property("input_name", input_name)
            inputs.append(entry)
        grain.set_editor_property("inputs", inputs)
        grain.set_editor_property("code", """
float2 p = UV * float2(83, 36);
float grit = frac(sin(dot(floor(p), float2(127.1,311.7))) * 43758.5453);
float strata = sin(70*UV.y + 2*sin(19*UV.x) + 1.5*sin(51*UV.x)) * .14;
float mottling = sin(29*UV.x + 14*UV.y + sin(41*UV.y)) * .16;
return Tint * (.68 + .64*grit + strata + mottling);
""")
        lib.connect_material_expressions(uv, "", grain, "UV")
        lib.connect_material_expressions(color, "", grain, "Tint")
        lib.connect_material_property(grain, "", u.MaterialProperty.MP_BASE_COLOR)
        rough = lib.create_material_expression(material, u.MaterialExpressionConstant, -220, 200)
        rough.set_editor_property("r", .93)
        lib.connect_material_property(rough, "", u.MaterialProperty.MP_ROUGHNESS)
        lib.recompile_material(material)
        assert assets.save_loaded_asset(material, False)
    materials[slot] = material

for section_mesh in (mesh, tip):
    used = set()
    for i, entry in enumerate(section_mesh.get_editor_property("static_materials")):
        slot = str(entry.get_editor_property("imported_material_slot_name"))
        assert slot in materials, slot
        section_mesh.set_material(i, materials[slot])
        used.add(slot)
    assert used == set(palette), used
    assert assets.save_loaded_asset(section_mesh, False)

assert level.load_level(folder + "L_Schmetterschlag")
fissures = [a for a in actors.get_all_level_actors() if a.get_actor_label().startswith("96 Erdspalte ")]
assert len(fissures) == 24, len(fissures)
ends = [actor for actor in fissures if actor.get_actor_label().endswith(".8")]
assert len(ends) == 3, len(ends)
for actor in fissures:
    component = actor.static_mesh_component
    component.set_material(0, None)
    section_mesh = tip if actor in ends else mesh
    component.set_static_mesh(section_mesh)
    for i, entry in enumerate(section_mesh.get_editor_property("static_materials")):
        component.set_material(i, materials[str(entry.get_editor_property("imported_material_slot_name"))])
assert level.save_current_level()

eye, focus = u.Vector(355, 385, 260), u.Vector(-10, 155, 35)
u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(
    eye, u.MathLibrary.find_look_at_rotation(eye, focus))
sequence = u.load_asset(folder + "LS_Schmetterschlag")
assert seq_editor.open_level_sequence(sequence)
seq_editor.set_current_time(66)
seq_editor.force_update()
u.log("SCHMETTERSCHLAG_TAPERED_FISSURES_OPEN")
