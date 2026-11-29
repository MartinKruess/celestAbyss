"""Import the supplied seal plate and build the preview material for Urteil des Himmels."""

from pathlib import Path

import unreal as u

from HealerIceReviewMaterials import EDIT, connect, expression, material, output


FOLDER = "/Game/Combat/VFX/LightmageSkills"
ATLAS_NAME = "T_HeavenJudgementAtlas"
SURFACE_NAME = "M_HeavenJudgementPreview"
SURFACE = f"{FOLDER}/{SURFACE_NAME}"
CENTRAL_X_RADIUS_FRACTION = .54


def build_assets():
    atlas_path = f"{FOLDER}/{ATLAS_NAME}"
    assets = u.EditorAssetLibrary
    atlas = u.load_asset(atlas_path) if assets.does_asset_exist(atlas_path) else None
    if atlas is None:
        task = u.AssetImportTask()
        task.filename = str(Path(__file__).resolve().parent / "ArtSource/VFX/HeavenJudgement" / f"{ATLAS_NAME}.png")
        task.destination_path = FOLDER
        task.automated = True
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        atlas = next((asset for asset in task.get_objects() if isinstance(asset, u.Texture2D)), None)
        assert atlas, task.filename
        atlas.set_editor_property("address_x", u.TextureAddress.TA_CLAMP)
        atlas.set_editor_property("address_y", u.TextureAddress.TA_CLAMP)
        atlas.set_editor_property("never_stream", True)
        assert assets.save_loaded_asset(atlas, False)

    surface, _ = material(SURFACE_NAME, u.BlendMode.BLEND_ADDITIVE, FOLDER)
    EDIT.delete_all_material_expressions(surface)
    surface.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    surface.set_editor_property("two_sided", True)
    inputs = {
        "UV": expression(surface, u.MaterialExpressionTextureCoordinate, -730, -155),
        "Atlas": expression(surface, u.MaterialExpressionTextureObject, -730, -40, texture=atlas),
    }
    for index, key in enumerate(("Mode", "Strength", "Cross", "Phase")):
        inputs[key] = expression(surface, u.MaterialExpressionScalarParameter, -730, 100 + 125 * index,
                                 parameter_name=key)
    inputs["CrossRadius"] = expression(surface, u.MaterialExpressionScalarParameter, -730, 600,
                                       parameter_name="CrossRadius", default_value=CENTRAL_X_RADIUS_FRACTION)
    light = expression(surface, u.MaterialExpressionCustom, -320, 0,
                       output_type=u.CustomMaterialOutputType.CMOT_FLOAT3, code="""
float2 p = UV*2.0-1.0;
float r = length(p);
const float3 gold = float3(1.0,.43,.075);
if (Mode < .5) {
    // Gold seal in the centre panel of the supplied 1774 x 887 RGB sheet.
    float2 atlasUV = (float2(675, 2) + UV*float2(644,644))/float2(1774,887);
    float3 ink = max(0.0, Texture2DSample(Atlas, AtlasSampler, atlasUV).rgb - .012);
    float diagonal = min(abs(p.x-p.y),abs(p.x+p.y))*.7071068;
    float cut = (1.0-smoothstep(.077,.126,diagonal))*(1.0-smoothstep(.86*CrossRadius,CrossRadius,r));
    float stroke = (1.0-cut)+cut*Cross;
    return ink*stroke*Strength;
}
if (Mode < 1.5) {
    // Crescent with a narrow incandescent leading edge and a fading, wider trailing ribbon.
    float span = p.x/.94;
    float edge = .51-1.08*span*span;
    float width = .26*pow(saturate(1.0-abs(span)), .55)+.017;
    float d = p.y-edge;
    float core = exp(-abs(d)*76.0);
    float wake = smoothstep(-width-.07,-width,d)*(1.0-smoothstep(-.025,.016,d));
    float glow = .23*exp(-abs(d)*27.0);
    float taper = 1.0-smoothstep(.78,1.02,abs(span));
    float threads = .77+.23*sin(53.0*span+16.0*p.y+Phase*4.0);
    return (gold*(1.7*wake*threads+glow)+float3(4.2,2.02,.53)*core)*taper*Strength;
}
if (Mode < 2.5) {
    // A single outward pulse, filling the seal and remaining within its rim.
    float waveRadius = lerp(.10,.98,Phase);
    float wave = exp(-abs(r-waveRadius)*14.0);
    float fill = .19+(1.0-smoothstep(waveRadius-.28,waveRadius+.06,r))*.40;
    float rim = 1.0-smoothstep(.94,1.0,r);
    return gold*(wave*.60+fill)*rim*Strength;
}
if (Mode > 3.5) {
    float rim = exp(-abs(r-.945)*59.0)*(1.0-smoothstep(.96,1.0,r));
    return gold*rim*Strength;
}
float core = exp(-r*14.0);
float arms = exp(-abs(p.x)*39.0-abs(p.y)*4.8)+exp(-abs(p.y)*39.0-abs(p.x)*4.8);
return (gold*arms*.69+float3(2.3,1.25,.42)*core)*Strength;
""")
    pins = []
    for key in inputs:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", key)
        pins.append(pin)
    light.set_editor_property("inputs", pins)
    for key, node in inputs.items():
        connect(node, light, key)
    output(light, u.MaterialProperty.MP_EMISSIVE_COLOR)
    EDIT.recompile_material(surface)
    assert assets.save_loaded_asset(surface, False)
    u.log(f"HEAVEN_JUDGEMENT_ASSETS_READY {atlas.get_path_name()} {surface.get_path_name()}")


if __name__ == "__main__":
    build_assets()
