"""Materials for the blue ring, progress indicator and the wolf's dissolving silhouette."""

import unreal as u

from HealerIceReviewMaterials import connect, expression, material

DIRECTORY = "/Game/Combat/Previews/LocalTaming"


def build(name, code, parameters=(), skeletal=False):
    edit = u.MaterialEditingLibrary
    target, new = material(name, u.BlendMode.BLEND_TRANSLUCENT, DIRECTORY)
    if not new:
        return target
    uv = expression(target, u.MaterialExpressionTextureCoordinate, -660, 0)
    inputs = {"UV": uv}
    for index, label in enumerate(parameters, 1):
        inputs[label] = expression(target, u.MaterialExpressionScalarParameter, -660, 125 * index, parameter_name=label)
    if skeletal:
        local = expression(target, u.MaterialExpressionPreSkinnedPosition, -890, -150)
        inputs["Local"] = expression(target, u.MaterialExpressionVertexInterpolator, -660, -150)
        connect(local, inputs["Local"], "VS")
        inputs["Rim"] = expression(target, u.MaterialExpressionFresnel, -660, -285, exponent=2.3)
    shape = expression(target, u.MaterialExpressionCustom, -225, 0,
                       output_type=u.CustomMaterialOutputType.CMOT_FLOAT4, code=code)
    pins = []
    for label in inputs:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", label)
        pins.append(pin)
    shape.set_editor_property("inputs", pins)
    for name, value in inputs.items():
        connect(value, shape, name)
    color = expression(target, u.MaterialExpressionComponentMask, 110, 0, r=True, g=True, b=True, a=False)
    alpha = expression(target, u.MaterialExpressionComponentMask, 110, 100, r=False, g=False, b=False, a=True)
    connect(shape, color, "")
    connect(shape, alpha, "")
    assert edit.connect_material_property(color, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert edit.connect_material_property(alpha, "", u.MaterialProperty.MP_OPACITY)
    if skeletal:
        normal = expression(target, u.MaterialExpressionVertexNormalWS, -660, 690)
        offset = expression(target, u.MaterialExpressionMultiply, -220, 690, const_b=.16)
        connect(normal, offset, "A")
        assert edit.connect_material_property(offset, "", u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
        edit.set_base_material_usage(target, u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    target.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    target.set_editor_property("two_sided", not skeletal)
    return target


def ring_material():
    return build("M_Taming_Ring", """
float2 p = UV * 2. - 1.;
float radius = length(p);
float angle = frac(atan2(p.y, p.x + 1.e-6) / 6.2831853 + .5);
float broken = step(1.5, Outcome);
float success = step(.5, Outcome) * (1. - broken);
float sector = floor(angle * 11.);
float scatter = frac(sin(sector * 43.3 + 1.) * 1231.);
float shift = broken * ResultAge * (.19 + .31 * scatter);
float slit = abs(frac(angle * 11.) - .5);
float pieces = lerp(1., 1. - smoothstep(.43 - .25 * ResultAge, .49 - .24 * ResultAge, slit), broken);
float d = radius - shift;
float aa = max(fwidth(d), .002);
float ring = 1. - smoothstep(.007, .007 + aa, abs(d - .76));
float outside = 1. - smoothstep(.002, .005 + aa, abs(d - .795));
float wobble = .008 * sin(angle * 56.55 + 3. * Clock) + .003 * sin(angle * 119.38 - 4. * Clock);
float halo = 1. - smoothstep(.004, .046, abs(d - .757 + wobble));
float inlay = (1. - smoothstep(.003, .008 + aa, abs(d - .716))) * step(.18, frac(angle * 23.));
float rune = saturate(1. - (abs(frac(angle * 12.) - .5) / .044 + abs(d - .836) / .028));
float fill = step(angle, Progress);
float patch = .72 + .28 * sin(Clock * 4. + angle * 31.4159);
float peak = success * (1. - smoothstep(.06, .43, ResultAge));
float visibility = (1. - smoothstep(.22, .77, ResultAge)) * pieces;
float alpha = (ring * (.21 + .71 * fill) + outside * .22 + inlay * .41 + rune * .76
               + halo * (.11 + .18 * fill) * patch) * visibility;
float3 tint = lerp(float3(.04,.37,.82), float3(.20,.84,1.35), fill * .8 + .2);
tint = lerp(tint, float3(.70,1.28,1.60), peak * .8);
return float4(tint * (1. + .75 * peak), saturate(alpha));
""", ("Clock", "Progress", "Outcome", "ResultAge"))


def progress_material():
    return build("M_Taming_PawProgress", """
float2 p = UV;
float2 q = (p - float2(.13,.50)) * float2(6.4, 1.);
float medallion = length(q);
float outline = 1. - smoothstep(.014,.032,abs(medallion - .387));
float pad = 1. - smoothstep(.114,.125,length((q-float2(0,.06))*float2(.91,1.1)));
float toe = min(length(q-float2(-.135,-.059)), length(q-float2(.135,-.059)));
toe = min(toe, min(length(q-float2(-.050,-.147)), length(q-float2(.050,-.147))));
float paw = max(pad,1. - smoothstep(.039,.049,toe));
float2 box = abs(p - float2(.585,.5));
float inside = (1. - smoothstep(.388,.396,box.x)) * (1. - smoothstep(.17,.195,box.y));
float core = (1. - smoothstep(.378,.382,box.x)) * (1. - smoothstep(.11,.135,box.y));
float lead = .205 + saturate(Progress) * .76;
float fill = core * (1. - smoothstep(lead-.005, lead+.006, p.x));
float3 trough = float3(.013,.029,.060);
float3 cyan = float3(.06,.66,1.04);
float3 crest = float3(.61,1.04,1.2);
float3 ink = lerp(trough, cyan, (inside-core)*.33 + outline*.6);
ink = lerp(ink, lerp(cyan, crest, smoothstep(lead-.037, lead,p.x)), fill);
ink = lerp(ink, crest, paw);
float shape = max(inside,1. - smoothstep(.387,.41,medallion));
return float4(ink, shape * Visibility);
""", ("Progress", "Visibility"))


def wolf_material():
    return build("M_Taming_WolfLight", """
float3 p = Local * BodyScale;
float wave = sin(dot(p, float3(.17,.10,.19)) + sin(dot(p,float3(-.12,.21,.12))) - Clock * 3.9);
float ribbons = smoothstep(.68,.97,wave);
float grain = frac(sin(dot(floor(p * .38),float3(12.98,78.23,45.16))) * 43758.5);
float amount = smoothstep(0.,.60,Dissolve);
float cut = smoothstep(amount-.09, amount+.13, grain);
float3 shimmer = lerp(float3(.03,.24,.60),float3(.19,.82,1.40), Rim*.59 + ribbons*.40);
float flash = step(.5,Releasing) * (1. - smoothstep(.03,.26,Dissolve));
float alpha = saturate(.025 + Rim*.24 + ribbons*.28);
alpha = lerp(alpha,cut * (.60 + .35 * Rim),Releasing);
return float4(shimmer * (1. + 1.8*flash),alpha * Visibility);
""", ("Clock", "BodyScale", "Dissolve", "Releasing", "Visibility"), skeletal=True)


def mote_material():
    return build("M_Taming_Mote", """
float2 p = UV * 2. - 1.;
float d = length(p * float2(1., 1.4));
float alpha = (1. - smoothstep(.06, 1., d));
float3 color = lerp(float3(.09,.54,1.12),float3(.57,1.19,1.48),alpha);
return float4(color, alpha * alpha);
""")
