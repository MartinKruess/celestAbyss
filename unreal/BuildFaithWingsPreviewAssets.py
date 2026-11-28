"""Import the wing artwork and build its curved light surfaces."""
from pathlib import Path

import unreal as u


FOLDER = "/Game/Combat/VFX/LightmageSkills"
TEXTURE = f"{FOLDER}/T_FaithWings"
MATERIAL = f"{FOLDER}/M_FaithWingsPreview"
MESH = f"{FOLDER}/SM_FaithWingsPreview"
DEPTH_CM = 8.


def build_mesh(material):
    assets = u.EditorAssetLibrary
    if assets.does_asset_exist(MESH):
        return u.load_asset(MESH)

    vertices, uv, triangles = [], [], []
    segments = 16
    for column in range(segments + 1):
        across = column / segments
        x = (across - .5) * 100
        depth = DEPTH_CM * (1. - (across * 2. - 1.) ** 2)
        for row in (0, 1):
            vertices.append(u.Vector(x, (row - .5) * 100, depth))
            uv.append(u.Vector2D(across, row))
        if column < segments:
            a = column * 2
            triangles.extend((u.IntVector(a, a + 2, a + 1), u.IntVector(a + 1, a + 2, a + 3)))

    buffers = u.GeometryScriptSimpleMeshBuffers()
    buffers.set_editor_property("vertices", vertices)
    buffers.set_editor_property("triangles", triangles)
    buffers.set_editor_property("uv0", uv)
    mesh = u.DynamicMesh()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh, buffers)
    options = u.GeometryScriptCreateNewStaticMeshAssetOptions()
    options.enable_collision = False
    asset, result = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh, MESH, options)
    assert asset and result == u.GeometryScriptOutcomePins.SUCCESS
    assert abs(asset.get_bounds().box_extent.z * 2 - DEPTH_CM) < .01
    asset.set_material(0, material)
    assert assets.save_loaded_asset(asset, False)
    return asset


def build_material():
    assets = u.EditorAssetLibrary
    tools = u.AssetToolsHelpers.get_asset_tools()
    if not assets.does_asset_exist(TEXTURE):
        root = Path(__file__).resolve().parent
        task = u.AssetImportTask()
        task.filename = str(root / "ArtSource/VFX/FaithWings/T_FaithWings.png")
        task.destination_path = FOLDER
        task.automated = True
        tools.import_asset_tasks([task])
        texture = u.load_asset(TEXTURE)
        assert texture
        texture.set_editor_property("lod_group", u.TextureGroup.TEXTUREGROUP_EFFECTS)
        texture.set_editor_property("address_x", u.TextureAddress.TA_CLAMP)
        texture.set_editor_property("address_y", u.TextureAddress.TA_CLAMP)
        assert assets.save_loaded_asset(texture, False)

    graph = u.MaterialEditingLibrary
    material = u.load_asset(MATERIAL) if assets.does_asset_exist(MATERIAL) else None
    if material and graph.get_material_property_input_node(material, u.MaterialProperty.MP_EMISSIVE_COLOR):
        return material
    material = material or tools.create_asset("M_FaithWingsPreview", FOLDER, u.Material, u.MaterialFactoryNew())
    assert material
    graph.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)

    uv = graph.create_material_expression(material, u.MaterialExpressionTextureCoordinate, -700, -80)
    half = graph.create_material_expression(material, u.MaterialExpressionScalarParameter, -700, 100)
    half.set_editor_property("parameter_name", "WingHalf")
    remap = graph.create_material_expression(material, u.MaterialExpressionCustom, -445, -80)
    remap.set_editor_property("code", "return float2(UV.x * (510.0 / 1024.0) + (1.0 / 1024.0) + Half * 0.5, UV.y);")
    remap.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT2)
    pins = []
    for name in ("UV", "Half"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    remap.set_editor_property("inputs", pins)
    assert graph.connect_material_expressions(uv, "", remap, "UV")
    assert graph.connect_material_expressions(half, "", remap, "Half")

    sample = graph.create_material_expression(material, u.MaterialExpressionTextureSample, -200, -80)
    sample.set_editor_property("texture", u.load_asset(TEXTURE))
    assert graph.connect_material_expressions(remap, "", sample, "UVs")
    brightness = graph.create_material_expression(material, u.MaterialExpressionScalarParameter, -200, 180)
    brightness.set_editor_property("parameter_name", "Brightness")
    brightness.set_editor_property("default_value", .8)
    emission = graph.create_material_expression(material, u.MaterialExpressionMultiply, 40, 0)
    assert graph.connect_material_expressions(sample, "RGB", emission, "A")
    assert graph.connect_material_expressions(brightness, "", emission, "B")
    assert graph.connect_material_property(emission, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    graph.recompile_material(material)
    assert assets.save_loaded_asset(material, False)
    return material


def build_assets():
    return build_mesh(build_material())


if __name__ == "__main__":
    build_assets()
