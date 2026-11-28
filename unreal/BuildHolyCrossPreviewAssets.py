"""Import the supplied Holy Cross artwork and build its additive preview material."""
from pathlib import Path

import unreal as u


FOLDER = "/Game/Combat/VFX/LightmageSkills"
ATLAS = f"{FOLDER}/T_HolyCrossAtlas"
MATERIAL = f"{FOLDER}/M_HolyCrossPreview"


def build_assets():
    assets = u.EditorAssetLibrary
    tools = u.AssetToolsHelpers.get_asset_tools()
    atlas = u.load_asset(ATLAS) if assets.does_asset_exist(ATLAS) else None
    if atlas is None:
        root = Path(__file__).resolve().parents[1]
        source = root / "unreal/ArtSource/VFX/HolyCross/T_HolyCrossAtlas.png"
        task = u.AssetImportTask()
        task.filename = str(source)
        task.destination_path = FOLDER
        task.automated = True
        tools.import_asset_tasks([task])
        atlas = u.load_asset(ATLAS)
        assert atlas, ATLAS
        atlas.set_editor_property("lod_group", u.TextureGroup.TEXTUREGROUP_EFFECTS)
        atlas.set_editor_property("address_x", u.TextureAddress.TA_CLAMP)
        atlas.set_editor_property("address_y", u.TextureAddress.TA_CLAMP)
        assert assets.save_loaded_asset(atlas, False)

    graph = u.MaterialEditingLibrary
    mat = u.load_asset(MATERIAL) if assets.does_asset_exist(MATERIAL) else None
    if mat and graph.get_material_property_input_node(mat, u.MaterialProperty.MP_EMISSIVE_COLOR):
        return mat
    mat = mat or tools.create_asset("M_HolyCrossPreview", FOLDER, u.Material, u.MaterialFactoryNew())
    assert mat, MATERIAL
    graph.delete_all_material_expressions(mat)
    mat.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE)
    mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)

    uv = graph.create_material_expression(mat, u.MaterialExpressionTextureCoordinate, -690, 0)
    tile = graph.create_material_expression(mat, u.MaterialExpressionVectorParameter, -690, 200)
    tile.set_editor_property("parameter_name", "AtlasTile")
    tile.set_editor_property("default_value", u.LinearColor(640 / 1024, 720 / 1024, 8 / 1024, 8 / 1024))
    remap = graph.create_material_expression(mat, u.MaterialExpressionCustom, -460, 0)
    remap.set_editor_property("code", "return UV * Tile.xy + Tile.zw;")
    remap.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT2)
    pins = []
    for name in ("UV", "Tile"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    remap.set_editor_property("inputs", pins)
    assert graph.connect_material_expressions(uv, "", remap, "UV")
    assert graph.connect_material_expressions(tile, "RGBA", remap, "Tile")
    sample = graph.create_material_expression(mat, u.MaterialExpressionTextureSample, -220, 0)
    sample.set_editor_property("texture", atlas)
    assert graph.connect_material_expressions(remap, "", sample, "UVs")

    brightness = graph.create_material_expression(mat, u.MaterialExpressionScalarParameter, -220, 220)
    brightness.set_editor_property("parameter_name", "Brightness")
    brightness.set_editor_property("default_value", 1.)
    emission = graph.create_material_expression(mat, u.MaterialExpressionMultiply, 65, 0)
    assert graph.connect_material_expressions(sample, "RGB", emission, "A")
    assert graph.connect_material_expressions(brightness, "", emission, "B")
    assert graph.connect_material_property(emission, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    graph.recompile_material(mat)
    assert assets.save_loaded_asset(mat, False)
    return mat


if __name__ == "__main__":
    build_assets()
