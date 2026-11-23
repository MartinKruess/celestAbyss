"""Import the baked ice masks and author the gallery material in Unreal Editor."""

import unreal as u


ASSET_DIR = "/Game/Combat/VFX/IceVines"
MATERIAL_NAME = "M_IceVines_FrostedCrystal"
MATERIAL_PATH = f"{ASSET_DIR}/{MATERIAL_NAME}"
MASK_NAME = "T_IceVines_SurfaceMasks"


def build_surface(source):
    asset_tools = u.AssetToolsHelpers.get_asset_tools()
    edit = u.MaterialEditingLibrary
    task = u.AssetImportTask()
    task.filename = str(source)
    task.destination_path = ASSET_DIR
    task.destination_name = MASK_NAME
    task.automated = True
    task.replace_existing = True
    asset_tools.import_asset_tasks([task])
    masks = u.load_asset(f"{ASSET_DIR}/{MASK_NAME}")
    assert masks and masks.blueprint_get_size_x() == masks.blueprint_get_size_y() == 512
    masks.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_MASKS)
    masks.set_editor_property("srgb", False)
    assert u.EditorAssetLibrary.save_loaded_asset(masks, False)

    if u.EditorAssetLibrary.does_asset_exist(MATERIAL_PATH):
        material = u.load_asset(MATERIAL_PATH)
        edit.delete_all_material_expressions(material)
    else:
        material = asset_tools.create_asset(MATERIAL_NAME, ASSET_DIR, u.Material, u.MaterialFactoryNew())
    surface = edit.create_material_expression(material, u.MaterialExpressionCustom, -240, 0)
    surface.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT4)
    inputs = (
        ("Ring", u.MaterialExpressionTextureCoordinate, ""),
        ("Vine", u.MaterialExpressionTextureCoordinate, ""),
        ("Grazing", u.MaterialExpressionFresnel, ""),
        ("Masks", u.MaterialExpressionTextureObject, ""),
    )
    pins = []
    for name, _, _ in inputs:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    surface.set_editor_property("inputs", pins)
    surface.set_editor_property("code", """
float2 radial = Ring * 2.0 - 1.0;
float2 uv = float2(Vine.x, atan2(radial.y, radial.x + 1e-5) * 0.15915494);
float2 dx = ddx(uv);
float2 dy = ddy(uv);
dx.y -= round(dx.y);
dy.y -= round(dy.y);
float3 detail = Texture2DSampleGrad(Masks, MasksSampler, uv, dx, dy).rgb;

float haze = smoothstep(0.12, 0.88, detail.b);
float frost = saturate(detail.r * 0.66 + detail.g * 0.53 + Vine.y * 0.22 + Grazing * 0.42);
float3 ice = lerp(float3(0.13, 0.25, 0.43), float3(0.38, 0.55, 0.76), haze);
ice = lerp(ice, float3(0.76, 0.87, 0.98), frost);
return float4(ice, lerp(0.19, 0.47, saturate(haze * 0.47 + frost * 0.74)));
""")
    for index, (name, kind, output) in enumerate(inputs):
        node = edit.create_material_expression(material, kind, -640, index * 135)
        if name == "Vine":
            node.set_editor_property("coordinate_index", 1)
        if name == "Masks":
            node.set_editor_property("texture", masks)
            node.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_MASKS)
        assert edit.connect_material_expressions(node, output, surface, name), name

    for use_alpha, prop in ((False, u.MaterialProperty.MP_BASE_COLOR), (True, u.MaterialProperty.MP_ROUGHNESS)):
        mask = edit.create_material_expression(material, u.MaterialExpressionComponentMask, 35, 145 * use_alpha)
        for channel in "rgba":
            mask.set_editor_property(channel, (channel == "a") == use_alpha)
        assert edit.connect_material_expressions(surface, "", mask, "")
        assert edit.connect_material_property(mask, "", prop)
        if not use_alpha:
            scatter = edit.create_material_expression(material, u.MaterialExpressionMultiply, 190, 0)
            scatter.set_editor_property("const_b", .19)
            assert edit.connect_material_expressions(mask, "", scatter, "A")
            assert edit.connect_material_property(scatter, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.recompile_material(material)
    assert u.EditorAssetLibrary.save_loaded_asset(material, False)
    return material
