"""Import and stage the crystal greataxe in the isolated Unreal review project."""
import json
from pathlib import Path
import unreal

root = Path(__file__).resolve().parent.parent
source = root / "unreal/ArtSource/Weapons/CrystalGreataxe"
dest = "/Game/Combat/Weapons/CrystalGreataxe/Draft"
name = "SM_CrystalGreataxe"
assert Path(unreal.Paths.project_dir()).resolve() == root / "tmp/DownloadedAnimationReview"
tools = unreal.AssetToolsHelpers.get_asset_tools()
assets = unreal.EditorAssetLibrary
edit = unreal.MaterialEditingLibrary

def import_file(file, factory, options=None):
    path = dest + "/" + file.stem
    existing = unreal.load_asset(path) if assets.does_asset_exist(path) else None
    if existing:
        return existing
    task = unreal.AssetImportTask()
    task.filename = str(file)
    task.destination_path = dest
    task.automated = True
    task.save = True
    task.factory = factory
    if options is not None:
        task.options = options
    tools.import_asset_tasks([task])
    asset = unreal.load_asset(path)
    assert asset, (path, task.imported_object_paths)
    return asset

textures = {name: import_file(source / (name + ".png"), unreal.TextureFactory()) for name in ("HeadReference", "TrimAtlas")}
materials = {}
for slot, tex, rough, metal in [
    ("Head","HeadReference",.43,.62), ("Edge",None,.37,.8),
    ("Metalwork","TrimAtlas",.45,.62), ("Grip","TrimAtlas",.75,0),
    ("Crystal","HeadReference",.25,.22),
]:
    material_name = "M_CrystalGreataxe_" + slot
    path = dest + "/" + material_name
    material = unreal.load_asset(path) if assets.does_asset_exist(path) else None
    if not material:
        material = tools.create_asset(material_name,dest,unreal.Material,unreal.MaterialFactoryNew())
        if tex:
            node = edit.create_material_expression(material,unreal.MaterialExpressionTextureSample,-300,-100)
            node.set_editor_property("texture",textures[tex])
            edit.connect_material_property(node,"RGB",unreal.MaterialProperty.MP_BASE_COLOR)
        else:
            node = edit.create_material_expression(material,unreal.MaterialExpressionConstant3Vector,-300,-100)
            node.set_editor_property("constant",unreal.LinearColor(.36,.38,.42,1))
            edit.connect_material_property(node,"",unreal.MaterialProperty.MP_BASE_COLOR)
        for prop,value in ((unreal.MaterialProperty.MP_ROUGHNESS,rough),(unreal.MaterialProperty.MP_METALLIC,metal)):
            node = edit.create_material_expression(material,unreal.MaterialExpressionConstant,-300,120)
            node.set_editor_property("r",value)
            edit.connect_material_property(node,"",prop)
        edit.recompile_material(material)
        assert assets.save_loaded_asset(material,False)
    materials[slot] = material
options=unreal.FbxImportUI()
options.automated_import_should_detect_type=False
options.import_as_skeletal=False
options.import_mesh=True
options.import_animations=False
options.import_materials=False
options.import_textures=False
options.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH
options.static_mesh_import_data.combine_meshes=True
options.static_mesh_import_data.auto_generate_collision=False
mesh=import_file(source/(name+".obj"),unreal.FbxFactory(),options)
assert isinstance(mesh,unreal.StaticMesh)
slots=[]
for index, slot in enumerate(mesh.get_editor_property("static_materials")):
    label=str(slot.get_editor_property("imported_material_slot_name"))
    assert label in materials,label
    mesh.set_material(index,materials[label])
    slots.append(label)
assert set(slots)==set(materials),slots
assert assets.save_loaded_asset(mesh,False)
extent=mesh.get_bounds().box_extent
size=[round(2*x,3) for x in extent.to_tuple()]
assert abs(size[2]-165)<1 and abs(size[0]-85.77)<1 and size[1]>8,size
(source/"unreal-import.json").write_text(json.dumps(dict(asset=mesh.get_path_name(),sizeCm=size,materialSlots=slots,reviewProject="DownloadedAnimationReview"),indent=2)+"\n")
unreal.log(f"[CrystalGreataxe] Verified mesh, dimensions {size}, slots {slots}")
