"""Build the Fireball's layered flame volume for the Ritualist gallery."""

import unreal as u

GRAPH_REVISION = "7"
VOLUME_EXTENTS = (2.43, 1.65, 1.65)
VOLUME_SHIFT = .70
GRAPH_TAG = "Celest.RitualistFireballGraph"

VOLUME_SHADER = """
// Staggered layers share the same five shapes. Their placement and phase vary.
const int flameCount = 20;
const float3 roots[flameCount] = {
    float3(-.84,-.43,.30), float3(-.31,-.85,.44), float3(.29,-.90,-.35),
    float3(.66,-.08,.75), float3(.26,.40,-.88), float3(-.65,.68,-.34),
    float3(-.19,.80,.57), float3(.58,.65,.49), float3(.86,-.40,-.31),
    float3(-.12,-.32,-.94), float3(-.67,-.69,-.39), float3(-.46,-.39,.79),
    float3(.51,-.47,.72), float3(.40,-.85,.29), float3(.77,.30,-.55),
    float3(-.90,.38,.29), float3(-.53,.39,.79), float3(.12,.97,-.21),
    float3(.11,-.48,-.87), float3(.94,.33,.13)
};
// Base width, free length and curve amplitude, in core radii.
const float3 shapes[5] = {
    float3(.68,.53,.26), // wide folded sheet
    float3(.34,.74,.19), // narrow tongue
    float3(.49,.65,.36), // hooked tip
    float3(.59,.62,.22), // forked tip
    float3(.56,.45,.32)  // low side roll
};
float3 bases[flameCount], directions[flameCount], crossAxes[flameCount], depthAxes[flameCount];
float lengths[flameCount], phases[flameCount];
[unroll] for (int j=0; j<flameCount; ++j) {
    float3 normal = normalize(roots[j]);
    float phase = Clock*(2.45+.23*j)+j*2.39;
    float push = Flight*smoothstep(-.89,.38,normal.x);
    float3 lean = cross(normal,normalize(float3(.64,.27,.68)));
    float3 turned = normal + lean*(.55+.21*sin(phase*.94)) +
                    float3(1.42*push,.13*sin(phase),.12*cos(phase*1.1));
    float3 direction = normalize(turned);
    float3 crossAxis = normalize(cross(direction, abs(direction.z)>.91 ? float3(0,1,0) : float3(0,0,1)));
    float3 depthAxis = cross(direction,crossAxis);
    float spin = j*1.91+.22*sin(phase*.72);
    bases[j] = normal*.81;
    directions[j] = direction;
    crossAxes[j] = crossAxis*cos(spin)+depthAxis*sin(spin);
    depthAxes[j] = cross(direction,crossAxes[j]);
    lengths[j] = shapes[j%5].y*(.95+.13*sin(phase*1.3)) + push*(.87+.28*cos(j*2.71));
    phases[j] = phase;
}
float3 entry = clamp(Surface * bounds/50.,-bounds,bounds);
float3 ray = normalize((Surface-Eye)*bounds);
float3 denom = sign(ray+1e-7)*max(abs(ray),1e-5);
float3 exits = max((bounds-entry)/denom,(-bounds-entry)/denom);
float travel = max(0.,min(exits.x,min(exits.y,exits.z)));
const int sampleCount = 56;
float stride = travel/sampleCount;
float transmittance = 1.;
float3 light = 0.;

[loop] for (int i=0; i<sampleCount; ++i) {
    float3 p = entry+shift+ray*((i+.5)*stride);
    float r = length(p);
    if (r < .88) {
        light += transmittance*float3(.012,.003,.001);
        transmittance = 0.;
        break;
    }

    float density = 0.;
    float3 emission = 0.;
    [loop] for (int j=0; j<flameCount; ++j) {
        int type = j%5;
        float3 relative = p-bases[j];
        float f = dot(relative,directions[j])/lengths[j];
        if (f < 0. || f >= 1.) continue;
        float side = dot(relative,crossAxes[j]);
        float depth = dot(relative,depthAxes[j]);
        float phase = phases[j]-f*5.2;
        float bend = shapes[type].z*f*(.76*sin(phase)+.24*sin(phase*2.13+j));
        if (type==2) bend += .30*f*f;
        if (type==4) bend -= .22*sin(f*3.14);
        float taper = pow(1.-f, type==0 ? .48 : .76);
        float width = shapes[type].x*taper*(.92+.19*sin(phase+f*7.));
        float wobble = .22*sin(phase*.82+side*7.3)*f + .13*sin(side*11.+phase);
        float rootFade = smoothstep(0.,.11,f);
        float thickness = .19*taper+.023;
        float skew = abs(side-bend);
        if (type==3) {
            float fork = .23*smoothstep(.43,.88,f);
            skew = min(abs(side-bend-fork),abs(side-bend+fork*.73)+.028);
        }
        float lateral = skew/max(width,.02);
        float layer = abs(depth-wobble)/thickness;
        float crossSection = length(float2(lateral,layer));
        float inside = 1.-smoothstep(.75,1.08,crossSection);
        float lip = exp(-abs(crossSection-.81)*9.)*inside;
        float tip = 1.-smoothstep(.86,1.,f);
        float attachment = rootFade*tip*(.58+.42*sin(phase*1.37)*sin(phase*1.37));
        float weight = attachment*(inside*.92+lip*2.7);
        float red = Flight*smoothstep(.79,2.52,p.x);
        float3 ember = lerp(float3(.29,.027,.003),float3(.48,.025,.002),red);
        float3 flameEdge = lerp(float3(3.2,.92,.09),float3(1.88,.17,.018),red);
        float3 tint = lerp(ember,flameEdge,pow(saturate(lip*1.43),1.6));
        emission += tint*weight;
        density += weight;
    }

    if (density < .005) continue;
    float a = 1.-exp(-density*stride*2.8);
    light += transmittance*a*emission/density;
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
    extents = ",".join(str(extent) for extent in VOLUME_EXTENTS)
    shader.set_editor_property("code", f"const float3 bounds = float3({extents});\n"
                               f"const float3 shift = float3({VOLUME_SHIFT},0,0);\n" + VOLUME_SHADER)
    shader.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT4)
    flight = edit.create_material_expression(material, u.MaterialExpressionScalarParameter, -650, 170)
    flight.set_editor_property("parameter_name", "Flight")
    flight.set_editor_property("default_value", 1.)
    inputs = (("Surface", surface), ("Eye", eye), ("Clock", clock), ("Flight", flight))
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
