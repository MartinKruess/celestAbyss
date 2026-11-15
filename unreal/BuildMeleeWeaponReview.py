"""Build grip-centered test weapons and an Unreal comparison level."""
import ast
import math
from pathlib import Path

import unreal as u

root = Path(__file__).resolve().parent.parent
assert Path(u.Paths.project_dir()).resolve() == root / "tmp/DownloadedAnimationReview"
ROOT = root / "tmp/MeleeWeaponReviewSources"
ROOT.mkdir(exist_ok=True)
dest = "/Game/Combat/Weapons/MeleeReview"
tree = ast.parse(Path(__file__).with_name("BuildKnightWeaponSources.py").read_text(encoding="utf-8"))
obj_class = next(node for node in tree.body if isinstance(node, ast.ClassDef) and node.name == "Obj")
exec(compile(ast.Module(body=[obj_class], type_ignores=[]), "Knight mesh primitives", "exec"))

palette = {
    "Iron": ((.075, .09, .12), .85, .34, 0),
    "Edge": ((.39, .45, .51), .85, .27, 0),
    "Bronze": ((.32, .17, .065), .78, .39, 0),
    "Leather": ((.048, .026, .017), 0., .76, 0),
    "Aether": ((.025, .43, .75), .25, .31, 2.4),
    "Ember": ((.66, .095, .29), .25, .32, 2.4),
}
(ROOT / "Knight.mtl").write_text("".join(f"newmtl {slot}\nKd {' '.join(map(str, data[0]))}\n"
                                       for slot, data in palette.items()), encoding="utf-8")

def radial(mesh, profile, material, sides=10, center=(0, 0)):
    mesh.loft([[(center[0] + r * math.cos(i * math.tau / sides),
                 center[1] + r * math.sin(i * math.tau / sides), z)
                for i in range(sides)] for z, r in profile], material)

def handle(mesh, bottom, top, radius):
    radial(mesh, [(bottom, radius * .8), (bottom + 2, radius), (top, radius * .85)], "Iron")
    radial(mesh, [(bottom + 2, radius * 1.04), (2, radius * 1.04), (7, radius * .96)], "Leather")
    for z in range(int(bottom) + 2, 8, 3):
        mesh.cylinder((0, 0, z), radius * 1.09, .48, "Bronze", 10)
    radial(mesh, [(bottom - 3, radius), (bottom - 1, radius * 1.5), (bottom + 1, radius)], "Bronze")

dagger = Obj()
handle(dagger, -8, 10, 1.45)
dagger.box((0, 0, 8), (11, 3.4, 2.2), "Bronze")
dagger.loft([[(x - w, 0, z), (x, -d, z), (x + w, 0, z), (x, d, z)]
             for z, x, w, d in [(9, 0, 3.1, 1.0), (19, .4, 3.0, .9),
                                 (32, 1.7, 2.4, .65), (41, 3.6, .85, .3), (44, 4.4, .03, .03)]], "Edge")
dagger.save("SM_Melee_Dagger")

axe = Obj()
handle(axe, -10, 39, 1.75)
radial(axe, [(29, 2.6), (33, 4.4), (41, 4.4), (45, 2.5)], "Bronze")
outline = [(2, 31), (8, 31), (16, 24), (22, 30), (23, 37), (20, 44), (14, 48), (7, 43), (2, 42)]
for side in (-1, 1):
    center = (11, side * 2.25, 37)
    for index, (x, z) in enumerate(outline):
        nx, nz = outline[(index + 1) % len(outline)]
        inset = (11 + .82 * (x - 11), side * 1.5, 37 + .82 * (z - 37))
        next_inset = (11 + .82 * (nx - 11), side * 1.5, 37 + .82 * (nz - 37))
        edge = [(x, 0, z), (nx, 0, nz), next_inset, inset]
        face = [inset, next_inset, center]
        axe.poly(edge if side < 0 else edge[::-1], "Edge")
        axe.poly(face if side < 0 else face[::-1], "Iron")
axe.box((-4, 0, 36), (8, 6, 8), "Iron")
axe.save("SM_Melee_Handaxe")

def mace(name, size, accent):
    mesh = Obj()
    head = 43 * size
    handle(mesh, -10 * size, head - 4 * size, 1.8 * size)
    radial(mesh, [(head - 12 * size, 2.8 * size), (head - 8 * size, 5.0 * size),
                  (head + 8 * size, 5.0 * size), (head + 12 * size, 2.8 * size)], "Bronze", 8)
    for i in range(6 if size > 1 else 4):
        angle = i * math.tau / (6 if size > 1 else 4)
        profile = [(head + z * size, r * size, width * size)
                   for z, r, width in [(-10, 4, .8), (-6, 8, 1.7), (5, 9, 1.8), (10, 4, .7)]]
        mesh.loft([[(r * math.cos(angle) - w * math.sin(angle),
                     r * math.sin(angle) + w * math.cos(angle), z)
                    for r, w in [(radius - 2 * size, -width), (radius, -width),
                                 (radius, width), (radius - 2 * size, width)]]
                   for z, radius, width in profile], "Iron")
        radial(mesh, [(head - 5 * size, .12), (head, 1.15 * size), (head + 5 * size, .12)],
               accent, 6, (7.35 * size * math.cos(angle), 7.35 * size * math.sin(angle)))
    radial(mesh, [(head + 9 * size, 2.3 * size), (head + 13 * size, 3.1 * size),
                  (head + 19 * size, .06)], accent, 6)
    mesh.save(name)

mace("SM_Melee_ArcaneMace", 1., "Aether")
mace("SM_Melee_ArcaneGreatmace", 1.65, "Ember")

staff = Obj()
handle(staff, -65, 78, 1.65)
radial(staff, [(68, 1.65), (74, 3.4), (79, 2.6)], "Bronze", 8)
radial(staff, [(77, .12), (88, 4.8), (96, 3.3), (105, .12)], "Aether", 6)
for side in (-1, 1):
    staff.loft([[(side * x - width, -depth, z), (side * x + width, -depth, z),
                  (side * x + width, depth, z), (side * x - width, depth, z)]
                 for z, x, width, depth in [(75, 1.7, .8, 1.7), (83, 5.7, 1.1, 1.5),
                                             (92, 7.6, .9, 1.), (99, 5.9, .15, .3)]], "Bronze")
staff.save("SM_Melee_MageStaff")

tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
materials = {}
for slot, (color, metal, roughness, glow) in palette.items():
    name = "M_Melee_" + slot
    material = u.load_asset(f"{dest}/{name}") if assets.does_asset_exist(f"{dest}/{name}") else None
    if not material:
        material = tools.create_asset(name, dest, u.Material, u.MaterialFactoryNew())
        for prop, values in [(u.MaterialProperty.MP_BASE_COLOR, color),
                             (u.MaterialProperty.MP_EMISSIVE_COLOR, tuple(value * glow for value in color))]:
            node = edit.create_material_expression(material, u.MaterialExpressionConstant3Vector, -250, 0)
            node.set_editor_property("constant", u.LinearColor(*values, 1))
            edit.connect_material_property(node, "", prop)
        for prop, value in [(u.MaterialProperty.MP_METALLIC, metal), (u.MaterialProperty.MP_ROUGHNESS, roughness)]:
            node = edit.create_material_expression(material, u.MaterialExpressionConstant, -250, 100)
            node.set_editor_property("r", value)
            edit.connect_material_property(node, "", prop)
        edit.recompile_material(material)
        assert assets.save_loaded_asset(material, False)
    materials[slot] = material

levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
level = "/Game/Combat/Weapons/MeleeReview/L_ClassWeaponReview"
assert levels.load_level(level) if assets.does_asset_exist(level) else levels.new_level(level)
for actor in actors.get_all_level_actors():
    if actor.get_actor_label().startswith("Melee Review "):
        actors.destroy_actor(actor)

options = u.FbxImportUI()
options.automated_import_should_detect_type = False
options.import_as_skeletal = options.import_materials = options.import_textures = False
options.mesh_type_to_import = u.FBXImportType.FBXIT_STATIC_MESH
options.static_mesh_import_data.combine_meshes = True
for x, name in [(-145, "Dagger"), (-90, "Dagger"), (-44, "Handaxe"), (-8, "Handaxe"),
                (47, "ArcaneMace"), (104, "ArcaneGreatmace"), (158, "MageStaff")]:
    mesh_name = "SM_Melee_" + name
    path = f"{dest}/{mesh_name}"
    if not assets.does_asset_exist(path):
        task = u.AssetImportTask()
        task.filename = str(ROOT / (mesh_name + ".obj"))
        task.destination_path = dest
        task.automated = task.save = True
        task.factory, task.options = u.FbxFactory(), options
        tools.import_asset_tasks([task])
    mesh = u.load_asset(path)
    assert isinstance(mesh, u.StaticMesh), path
    slots = mesh.get_editor_property("static_materials")
    materials_changed = False
    for index, slot in enumerate(slots):
        material = materials[str(slot.get_editor_property("imported_material_slot_name"))]
        if mesh.get_material(index) != material:
            mesh.set_material(index, material)
            materials_changed = True
    if materials_changed:
        assert assets.save_loaded_asset(mesh, False)
    actor = actors.spawn_actor_from_class(u.StaticMeshActor, u.Vector(x, 0, 60))
    actor.set_actor_label("Melee Review " + name)
    actor.static_mesh_component.set_static_mesh(mesh)
    u.log(f"MELEE_REVIEW {mesh_name} size cm {tuple(round(v * 2, 1) for v in mesh.get_bounds().box_extent.to_tuple())}")

for yaw, intensity in [(65, 5), (-110, 2)]:
    light = actors.spawn_actor_from_class(u.DirectionalLight, u.Vector(0, 0, 300), u.Rotator(pitch=-35, yaw=yaw))
    light.set_actor_label("Melee Review Light")
    light.light_component.set_editor_property("intensity", intensity)
eye, focus = u.Vector(0, -470, 143), u.Vector(0, 0, 88)
u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(
    eye, u.MathLibrary.find_look_at_rotation(eye, focus))
assert levels.save_current_level()
u.log("MELEE_WEAPON_REVIEW_SAVED")
