"""Import the supplied Holy Cross artwork and build its additive preview material."""
from pathlib import Path

import unreal as u


FOLDER = "/Game/Combat/VFX/LightmageSkills"
ATLAS = f"{FOLDER}/T_HolyCrossAtlas"
MATERIAL = f"{FOLDER}/M_HolyCrossPreview"
BODY = f"{FOLDER}/SM_HolyCrossLightBody"
BODY_MATERIAL = f"{FOLDER}/M_HolyCrossLightBody"
DEPTH_CM = 12.


def build_light_body():
    assets = u.EditorAssetLibrary
    if assets.does_asset_exist(BODY):
        return u.load_asset(BODY)

    # Right-hand outline of the luminous core in the artwork's face coordinates.
    half = [
        (.5, .014), (.521, .093), (.592, .147), (.548, .175), (.553, .204),
        (.594, .227), (.552, .252), (.535, .337), (.546, .384), (.692, .392),
        (.748, .350), (.775, .388), (.827, .382), (.850, .342), (.881, .385),
        (.980, .424), (.883, .447), (.850, .496), (.824, .460), (.771, .452),
        (.748, .491), (.699, .455), (.556, .458), (.534, .51), (.533, .703),
        (.551, .744), (.588, .784), (.547, .806), (.523, .887), (.5, .983),
    ]
    outline = half + [(1 - x, y) for x, y in reversed(half[1:-1])]
    polygon = [u.Vector2D((x - .5) * 100, (y - .5) * 112.5) for x, y in outline]
    mesh = u.DynamicMesh()
    u.GeometryScript_Primitives.append_simple_extrude_polygon(
        mesh, u.GeometryScriptPrimitiveOptions(), u.Transform(), polygon, DEPTH_CM, 0, True,
        u.GeometryScriptPrimitiveOriginMode.CENTER)
    assert u.GeometryScript_MeshQueries.get_is_closed_mesh(mesh)
    u.GeometryScript_Normals.set_per_face_normals(mesh)
    options = u.GeometryScriptCreateNewStaticMeshAssetOptions()
    options.enable_collision = False
    material = build_light_body_material()
    body, result = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh, BODY, options)
    assert body and result == u.GeometryScriptOutcomePins.SUCCESS
    assert abs(body.get_bounds().box_extent.z * 2 - DEPTH_CM) < .01
    body.set_material(0, material)
    assert assets.save_loaded_asset(body, False)
    return body


def build_light_body_material():
    assets = u.EditorAssetLibrary
    graph = u.MaterialEditingLibrary
    material = u.load_asset(BODY_MATERIAL) if assets.does_asset_exist(BODY_MATERIAL) else None
    if material and graph.get_material_property_input_node(material, u.MaterialProperty.MP_EMISSIVE_COLOR):
        return material
    tools = u.AssetToolsHelpers.get_asset_tools()
    material = material or tools.create_asset("M_HolyCrossLightBody", FOLDER, u.Material, u.MaterialFactoryNew())
    assert material
    graph.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    brightness = graph.create_material_expression(material, u.MaterialExpressionScalarParameter, -360, 240)
    brightness.set_editor_property("parameter_name", "Brightness")
    brightness.set_editor_property("default_value", 1.)
    normal = graph.create_material_expression(material, u.MaterialExpressionPixelNormalWS, -360, -120)
    axis = graph.create_material_expression(material, u.MaterialExpressionObjectOrientation, -360, 0)
    rim = graph.create_material_expression(material, u.MaterialExpressionFresnel, -360, 120)
    position = graph.create_material_expression(material, u.MaterialExpressionWorldPosition, -720, -240)
    local = graph.create_material_expression(material, u.MaterialExpressionTransformPosition, -540, -240)
    local.set_editor_property("transform_source_type", u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
    local.set_editor_property("transform_type", u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    assert graph.connect_material_expressions(position, "", local, "")
    glow = graph.create_material_expression(material, u.MaterialExpressionCustom, -80, 0)
    glow.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
    glow.set_editor_property("code", f"""
float side = 1.0 - abs(dot(Normal, Axis));
float depth = abs(Local.z) / {DEPTH_CM * .5};
float envelope = lerp(.16, 1.0, 1.0 - smoothstep(.1, 1.0, depth));
float streaks = .78 + .16 * sin(Local.y * .30 + Local.z * .81)
                    + .06 * sin(Local.x * .61 - Local.z * 1.29);
float3 caps = float3(.051, .016, .003);
float3 sides = lerp(float3(.37, .12, .018), float3(.62, .34, .079), Rim) * envelope * streaks;
return lerp(caps, sides, side) * Brightness;
""")
    pins = []
    inputs = (("Normal", normal), ("Axis", axis), ("Rim", rim), ("Brightness", brightness), ("Local", local))
    for name, _ in inputs:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    glow.set_editor_property("inputs", pins)
    for name, expression in inputs:
        assert graph.connect_material_expressions(expression, "", glow, name)
    assert graph.connect_material_property(glow, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    graph.recompile_material(material)
    assert assets.save_loaded_asset(material, False)
    return material


def build_assets():
    build_light_body()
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
