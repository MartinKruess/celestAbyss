"""Build optional editor-only ice and water looks for the Healer review."""

import unreal as u


PACK = "/Game/sAh_Ice_Materials_2/Materials/Textures"
REVIEW = "/Game/Combat/Previews/LocalHealerMaterials"
EDIT = u.MaterialEditingLibrary


def material(name, mode, directory):
    path = f"{directory}/{name}"
    existing = u.find_object(None, f"{path}.{name}")
    if not existing and u.EditorAssetLibrary.does_asset_exist(path):
        existing = u.load_asset(path)
    if existing:
        return existing, False
    result = u.AssetToolsHelpers.get_asset_tools().create_asset(name, directory, u.Material, u.MaterialFactoryNew())
    assert result, name
    result.set_editor_property("blend_mode", mode)
    return result, True


def expression(target, kind, x, y, **properties):
    node = EDIT.create_material_expression(target, kind, x, y)
    assert node
    for key, value in properties.items():
        node.set_editor_property(key, value)
    return node


def connect(source, target, pin, output=""):
    assert EDIT.connect_material_expressions(source, output, target, pin), pin


def output(source, prop):
    assert EDIT.connect_material_property(source, "", prop), prop


def texture(variant, channel):
    path = f"{PACK}/t_texture_{variant}_{channel}"
    return u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else None


def ice(name, body_variant, frost_variant, amount, scatter, cut=False, opacity=None, directory=REVIEW):
    runtime = directory != REVIEW
    diffuse = u.load_asset("/Engine/EngineMaterials/DefaultDiffuse") if runtime else None
    body_texture = diffuse if runtime else texture(body_variant, "BaseColor")
    frost_texture = diffuse if runtime else texture(frost_variant, "BaseColor")
    normal_texture = (u.load_asset("/Engine/EngineMaterials/DefaultNormal") if runtime
                      else texture(frost_variant, "Normal"))
    if not (body_texture and frost_texture and normal_texture):
        return None
    mode = u.BlendMode.BLEND_MASKED if cut else u.BlendMode.BLEND_OPAQUE
    if opacity:
        mode = u.BlendMode.BLEND_TRANSLUCENT
    target, created = material(name, mode, directory)
    if not created:
        return target

    def sample(label, tex, y, **properties):
        kind = u.MaterialExpressionTextureSample
        if runtime:
            kind = u.MaterialExpressionTextureSampleParameter2D
            properties["parameter_name"] = label
        return expression(target, kind, -620, y, texture=tex, **properties)

    body = sample("IceBody", body_texture, -100)
    frost = sample("IceFrost", frost_texture, 130)
    rim = expression(target, u.MaterialExpressionFresnel, -620, 380, exponent=3.1)
    colors = expression(target, u.MaterialExpressionVertexColor, -620, 570)
    mask = expression(target, u.MaterialExpressionCustom, -325, 350,
                      output_type=u.CustomMaterialOutputType.CMOT_FLOAT1,
                      code=f"return saturate({amount} + Rim * .62 + Frost * .24);")
    inputs = []
    for pin in ("Rim", "Frost"):
        item = u.CustomInput()
        item.set_editor_property("input_name", pin)
        inputs.append(item)
    mask.set_editor_property("inputs", inputs)
    connect(rim, mask, "Rim")
    connect(colors, mask, "Frost", "G")
    mix = expression(target, u.MaterialExpressionLinearInterpolate, -60, 40)
    connect(body, mix, "A", "RGB")
    connect(frost, mix, "B", "RGB")
    connect(mask, mix, "Alpha")
    if runtime:
        fallback = expression(target, u.MaterialExpressionCustom, -230, -120,
                              output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
                              code="return lerp(float3(.088,.24,.35), float3(.50,.73,.87), Frost);")
        pin = u.CustomInput()
        pin.set_editor_property("input_name", "Frost")
        fallback.set_editor_property("inputs", [pin])
        connect(mask, fallback, "Frost")
        pack = expression(target, u.MaterialExpressionScalarParameter, -230, -225,
                          parameter_name="IcePackBlend", default_value=0.)
        selected = expression(target, u.MaterialExpressionLinearInterpolate, 20, -90)
        connect(fallback, selected, "A")
        connect(mix, selected, "B")
        connect(pack, selected, "Alpha")
        mix = selected
    output(mix, u.MaterialProperty.MP_BASE_COLOR)
    bounced_light = expression(target, u.MaterialExpressionMultiply, 150, 60, const_b=scatter)
    connect(mix, bounced_light, "A")
    output(bounced_light, u.MaterialProperty.MP_EMISSIVE_COLOR)
    normal = sample("IceNormal", normal_texture, -300, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    if opacity:
        target.set_editor_property("translucency_lighting_mode",
                                   u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
        coverage = expression(target, u.MaterialExpressionLinearInterpolate, -45, 525,
                              const_a=opacity[0], const_b=opacity[1])
        connect(mask, coverage, "Alpha")
        integrity = expression(target, u.MaterialExpressionScalarParameter, -270, 630,
                               parameter_name="IceIntegrity", default_value=1.0)
        final_coverage = expression(target, u.MaterialExpressionMultiply, 155, 525)
        connect(coverage, final_coverage, "A")
        connect(integrity, final_coverage, "B")
        output(final_coverage, u.MaterialProperty.MP_OPACITY)
        neutral = expression(target, u.MaterialExpressionConstant3Vector, -300, -510,
                             constant=u.LinearColor(0, 0, 1, 1))
        softened = expression(target, u.MaterialExpressionLinearInterpolate, -60, -295, const_alpha=.53)
        connect(neutral, softened, "A")
        connect(normal, softened, "B", "RGB")
        output(softened, u.MaterialProperty.MP_NORMAL)
    else:
        assert EDIT.connect_material_property(normal, "RGB", u.MaterialProperty.MP_NORMAL)
    roughness = expression(target, u.MaterialExpressionLinearInterpolate, -50, 320, const_a=.24, const_b=.53)
    connect(mask, roughness, "Alpha")
    output(roughness, u.MaterialProperty.MP_ROUGHNESS)

    if cut:
        height = expression(target, u.MaterialExpressionScalarParameter, -620, 790,
                            parameter_name="EmergenceSurfaceZ", default_value=-1e9)
        point = expression(target, u.MaterialExpressionWorldPosition, -620, 970)
        clip = expression(target, u.MaterialExpressionCustom, -300, 790,
                          output_type=u.CustomMaterialOutputType.CMOT_FLOAT1,
                          code="return step(SurfaceZ, Point.z);")
        pins = []
        for pin in ("SurfaceZ", "Point"):
            item = u.CustomInput()
            item.set_editor_property("input_name", pin)
            pins.append(item)
        clip.set_editor_property("inputs", pins)
        connect(height, clip, "SurfaceZ")
        connect(point, clip, "Point")
        output(clip, u.MaterialProperty.MP_OPACITY_MASK)
    EDIT.recompile_material(target)
    return target


def water(name="M_HealerIceReview_Water", directory=REVIEW):
    target, created = material(name, u.BlendMode.BLEND_TRANSLUCENT, directory)
    if not created:
        return target
    target.set_editor_property("translucency_lighting_mode", u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    color = expression(target, u.MaterialExpressionConstant3Vector, -320, -160,
                       constant=u.LinearColor(.28, .57, .70, 1))
    output(color, u.MaterialProperty.MP_BASE_COLOR)
    rim = expression(target, u.MaterialExpressionFresnel, -520, 80, exponent=3.0)
    opacity = expression(target, u.MaterialExpressionLinearInterpolate, -270, 80, const_a=.17, const_b=.79)
    connect(rim, opacity, "Alpha")
    output(opacity, u.MaterialProperty.MP_OPACITY)
    edge_light = expression(target, u.MaterialExpressionLinearInterpolate, -270, 395, const_a=.055, const_b=.68)
    connect(rim, edge_light, "Alpha")
    scatter = expression(target, u.MaterialExpressionMultiply, -30, 320)
    connect(color, scatter, "A")
    connect(edge_light, scatter, "B")
    output(scatter, u.MaterialProperty.MP_EMISSIVE_COLOR)
    roughness = expression(target, u.MaterialExpressionConstant, -320, 260, r=.09)
    output(roughness, u.MaterialProperty.MP_ROUGHNESS)
    EDIT.recompile_material(target)
    return target
