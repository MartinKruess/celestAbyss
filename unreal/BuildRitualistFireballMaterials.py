"""Author the animated fire on the projectile body and its outer flame layer."""

import unreal as u


FIELD = """
struct FireField {
    float hash(float3 p) {
        p = frac(p * .3183099 + float3(.1, .2, .3));
        p *= 17.;
        return frac(p.x * p.y * p.z * (p.x + p.y + p.z));
    }
    float noise(float3 p) {
        float3 i = floor(p), f = frac(p);
        f = f*f*(3.-2.*f);
        return lerp(
            lerp(lerp(hash(i),hash(i+float3(1,0,0)),f.x),
                 lerp(hash(i+float3(0,1,0)),hash(i+float3(1,1,0)),f.x),f.y),
            lerp(lerp(hash(i+float3(0,0,1)),hash(i+float3(1,0,1)),f.x),
                 lerp(hash(i+float3(0,1,1)),hash(i+float3(1,1,1)),f.x),f.y),f.z);
    }
    float fold(float3 p) {
        return .63*noise(p)+.25*noise(p*2.03+12.)+.12*noise(p*4.07+21.);
    }
};
FireField field;
float3 p = Local / 50.;
float3 stream = p*float3(3.35, 5.7, 5.7) - float3(Clock*3.2, 0, 0);
float warp = field.noise(stream*.82+4.1);
stream.yz += float2(warp-.5, field.noise(stream*.7+11.)-.5)*2.1;
float fire = field.fold(stream);
"""

COLOR = """
float tongue = smoothstep(.40,.70,fire);
float ridge = 1.-smoothstep(.009,.051,abs(fire-.55));
float hot = max(pow(tongue, 3.8)*.67, ridge*.86);
float3 color = lerp(float3(.055,.007,.002), float3(.94,.093,.003), tongue);
color = lerp(color, float3(2.6,.67,.045), hot);
"""
GRAPH_TAG = "Celest.RitualistFireballGraph"
GRAPH_REVISION = "2"


def build_fireball_materials(assets, folder):
    edit = u.MaterialEditingLibrary
    asset_tools = u.AssetToolsHelpers.get_asset_tools()
    result = {}

    for part in ("Core", "Envelope"):
        shell = part == "Envelope"
        name = f"M_RitualistFireballReview_{part}"
        path = f"{folder}/{name}"
        material = (assets.load_asset(path) if assets.does_asset_exist(path) else
                    asset_tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew()))
        assert material, path
        result[part] = material
        if u.EditorAssetLibrary.get_metadata_tag(material, GRAPH_TAG) == GRAPH_REVISION:
            continue
        edit.delete_all_material_expressions(material)
        material.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE if shell else u.BlendMode.BLEND_OPAQUE)
        material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
        position = edit.create_material_expression(material, u.MaterialExpressionWorldPosition, -900, -310)
        local = edit.create_material_expression(material, u.MaterialExpressionTransformPosition, -650, -310)
        local.set_editor_property("transform_source_type", u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
        local.set_editor_property("transform_type", u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
        assert edit.connect_material_expressions(position, "", local, "")
        clock = edit.create_material_expression(material, u.MaterialExpressionTime, -650, -180)

        def custom(code, output_type, x, y, inputs):
            node = edit.create_material_expression(material, u.MaterialExpressionCustom, x, y)
            node.set_editor_property("code", code)
            node.set_editor_property("output_type", output_type)
            pins = []
            for key, _ in inputs:
                pin = u.CustomInput()
                pin.set_editor_property("input_name", key)
                pins.append(pin)
            node.set_editor_property("inputs", pins)
            for key, expression in inputs:
                assert edit.connect_material_expressions(expression, "", node, key), key
            return node

        if shell:
            emission = COLOR + """
            float opacity = max(ridge*.62, smoothstep(.56,.73,fire))*smoothstep(.22,.62,warp);
            return color*opacity*.9;
            """
        else:
            emission = COLOR + "return color;"
        surface = custom(FIELD + emission, u.CustomMaterialOutputType.CMOT_FLOAT3, -300, -230,
                         (("Local", local), ("Clock", clock)))
        assert edit.connect_material_property(surface, "", u.MaterialProperty.MP_EMISSIVE_COLOR)

        normal = edit.create_material_expression(material, u.MaterialExpressionVertexNormalWS, -650, 20)
        radius = edit.create_material_expression(material, u.MaterialExpressionObjectRadius, -650, 135)
        motion = (
            """float plume = saturate(p.x) * smoothstep(.46,.72,fire);
            return Radius * (Normal * (.02 + .28 * smoothstep(.43,.75,fire)) + float3(.53,0,0) * plume);""" if shell else
            "return Normal * Radius * (.07 * (fire-.5));"
        )
        displacement = custom(FIELD + motion, u.CustomMaterialOutputType.CMOT_FLOAT3, -300, 75,
                              (("Local", local), ("Clock", clock), ("Normal", normal), ("Radius", radius)))
        assert edit.connect_material_property(displacement, "", u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
        edit.recompile_material(material)
        u.EditorAssetLibrary.set_metadata_tag(material, GRAPH_TAG, GRAPH_REVISION)
        assert assets.save_loaded_asset(material, False), path

    return result
