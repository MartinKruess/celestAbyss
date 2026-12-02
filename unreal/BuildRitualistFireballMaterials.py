"""Build the Fireball's layered flame volume for the Ritualist gallery."""

import unreal as u

GRAPH_REVISION = "5"
VOLUME_EXTENTS = (2.27, 1.30, 1.30)
VOLUME_SHIFT = .95
GRAPH_TAG = "Celest.RitualistFireballGraph"

VOLUME_SHADER = """
struct FlameField {
    float hash(float3 p) {
        p = frac(p*.3183099+float3(.1,.2,.3))*17.;
        return frac(p.x*p.y*p.z*(p.x+p.y+p.z));
    }
    float noise(float3 p) {
        float3 i=floor(p), f=frac(p);
        f=f*f*(3.-2.*f);
        return lerp(
            lerp(lerp(hash(i),hash(i+float3(1,0,0)),f.x),
                 lerp(hash(i+float3(0,1,0)),hash(i+float3(1,1,0)),f.x),f.y),
            lerp(lerp(hash(i+float3(0,0,1)),hash(i+float3(1,0,1)),f.x),
                 lerp(hash(i+float3(0,1,1)),hash(i+float3(1,1,1)),f.x),f.y),f.z);
    }
};
FlameField field;
const float3 bounds = float3(2.27,1.30,1.30);
const float3 shift = float3(.95,0,0);
float3 entry = clamp(Surface * bounds/50.,-bounds,bounds);
float3 ray = normalize((Surface-Eye)*bounds);
float3 denom = sign(ray+1e-7)*max(abs(ray),1e-5);
float3 exits = max((bounds-entry)/denom,(-bounds-entry)/denom);
float travel = max(0.,min(exits.x,min(exits.y,exits.z)));
float stride = travel/48.;
float transmittance = 1.;
float3 light = 0.;

[loop] for (int i=0; i<48; ++i) {
    float3 p = entry+shift+ray*((i+.5)*stride);
    float r = length(p);
    if (r < .88) {
        light += transmittance*float3(.014,.003,.001);
        transmittance = 0.;
        break;
    }

    // One flow field extends from the wrapped surface into the trailing plume.
    float downstream = smoothstep(.38,2.72,p.x);
    float3 q = float3(p.x*lerp(4.6,2.6,downstream),p.yz*6.4)-float3(Clock*4.2,0,0);
    float bend = field.noise(q*.60+float3(5,9,2));
    q.yz += float2(bend-.5,field.noise(q*.61+17.)-.5)*1.95;
    float fold = field.noise(q)*.72+field.noise(q*2.08+6.)*.28;
    float sheet = abs(fold-.51);
    float body = 1.-smoothstep(.065,.19,sheet);
    float edge = exp(-abs(sheet-.105)*44.);
    float curl = smoothstep(.24,.62,bend);
    float reach = .96+.23*curl;
    float wrap = smoothstep(.88,.96,r)*(1.-smoothstep(reach-.09,reach,r));
    float taper = 1.-smoothstep(.52,2.46+.43*bend,p.x);
    float split = smoothstep(.83,2.29,p.x);
    float2 drift = float2(.29,-.16)*downstream*(bend-.39);
    float2 fork = float2(.11,.23+.08*sin(p.x*7.2-Clock*6.1))*split;
    float tailRadius = (.77+.23*curl)*taper*(1.-.43*split) + .038;
    float crossSection = min(length(p.yz+drift-fork),length(p.yz+drift+fork*.71)+.03);
    float tail = smoothstep(.32,.85,p.x)*(1.-smoothstep(.86*tailRadius,tailRadius,crossSection));
    tail *= smoothstep(.03,.38,taper)*smoothstep(.20,.58,fold+.20*bend);
    float substance = max(wrap*.55,tail*1.38);
    float density = substance*(.30+.95*curl)*(body*1.34+edge*1.5);
    float a = 1.-exp(-density*stride*2.45);
    float3 inner = lerp(float3(.19,.014,.002), float3(.54,.043,.004), downstream);
    float3 rim = lerp(float3(3.8,1.28,.13), float3(1.84,.17,.011), smoothstep(.71,2.22,p.x));
    float3 color = lerp(inner,rim,pow(edge,1.9)*(.60+.40*curl));
    light += transmittance*a*color;
    transmittance *= 1.-a;
    if (transmittance < .013) break;
}
float opacity = 1.-transmittance;
return float4(light/max(opacity,.001),opacity);
"""


def build_fireball_material(assets, folder):
    name = "M_RitualistFireballReview_Volume"
    path = f"{folder}/{name}"
    tools = u.AssetToolsHelpers.get_asset_tools()
    edit = u.MaterialEditingLibrary
    material = (assets.load_asset(path) if assets.does_asset_exist(path) else
                tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew()))
    assert material, path
    if u.EditorAssetLibrary.get_metadata_tag(material, GRAPH_TAG) == GRAPH_REVISION:
        return material

    edit.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)

    def local_position(source_class, y):
        source = edit.create_material_expression(material, source_class, -910, y)
        transform = edit.create_material_expression(material, u.MaterialExpressionTransformPosition, -650, y)
        transform.set_editor_property("transform_source_type", u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD)
        transform.set_editor_property("transform_type", u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
        assert edit.connect_material_expressions(source, "", transform, "")
        return transform

    surface = local_position(u.MaterialExpressionWorldPosition, -270)
    eye = local_position(u.MaterialExpressionCameraPositionWS, -100)
    clock = edit.create_material_expression(material, u.MaterialExpressionTime, -650, 50)
    shader = edit.create_material_expression(material, u.MaterialExpressionCustom, -330, -180)
    shader.set_editor_property("code", VOLUME_SHADER)
    shader.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT4)
    inputs = (("Surface", surface), ("Eye", eye), ("Clock", clock))
    pins = []
    for key, _ in inputs:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", key)
        pins.append(pin)
    shader.set_editor_property("inputs", pins)
    for key, expression in inputs:
        assert edit.connect_material_expressions(expression, "", shader, key), key

    for alpha, prop in ((False, u.MaterialProperty.MP_EMISSIVE_COLOR), (True, u.MaterialProperty.MP_OPACITY)):
        mask = edit.create_material_expression(material, u.MaterialExpressionComponentMask, -70, 50 if alpha else -180)
        for channel in ("r", "g", "b"):
            mask.set_editor_property(channel, not alpha)
        mask.set_editor_property("a", alpha)
        assert edit.connect_material_expressions(shader, "", mask, "")
        assert edit.connect_material_property(mask, "", prop)
    edit.recompile_material(material)
    u.EditorAssetLibrary.set_metadata_tag(material, GRAPH_TAG, GRAPH_REVISION)
    assert assets.save_loaded_asset(material, False), path
    return material
