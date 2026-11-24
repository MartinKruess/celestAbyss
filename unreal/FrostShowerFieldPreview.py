"""Build and place the ground layer of the Frost Shower review."""

import unreal as u

from HealerIceReviewMaterials import connect, expression, material


RADIUS_CM = 500.
PLANE_CM = 1120.
ASSET_DIR = "/Game/Combat/VFX/HealerIce"
ASSET_NAME = "M_FrostShowerRime"


def ground_material():
    target, created = material(ASSET_NAME, u.BlendMode.BLEND_TRANSLUCENT, ASSET_DIR)
    if not created:
        return target

    uv = expression(target, u.MaterialExpressionTextureCoordinate, -520, 0)
    frost = expression(target, u.MaterialExpressionCustom, -205, 0,
                       output_type=u.CustomMaterialOutputType.CMOT_FLOAT4, code=f"""
struct FrostPattern
{{
    float Hash(float2 p)
    {{
        p = frac(p * float2(.1031, .11369));
        p += dot(p, p.yx + 19.19);
        return frac((p.x + p.y) * p.x);
    }}

    float Noise(float2 p)
    {{
        float2 cell = floor(p);
        float2 t = frac(p);
        t *= t * (3. - 2. * t);
        return lerp(lerp(Hash(cell), Hash(cell + float2(1, 0)), t.x),
                    lerp(Hash(cell + float2(0, 1)), Hash(cell + 1.), t.x), t.y);
    }}
}};

FrostPattern noise;
float2 p = (UV - .5) * ({PLANE_CM} / {RADIUS_CM});
float r = length(p);
float turn = atan2(p.y, p.x + 1.e-6);
float lobes = .5 + .5 * (.47 * sin(turn * 3. + .3) + .32 * sin(turn * 7. - .8)
                         + .21 * sin(turn * 13. + 1.1));
float boundary = 1. - .035 * lobes - .023 * noise.Noise(p * 14. + 3.1);
float edge = 1. - smoothstep(boundary - .088, boundary, r);

float broad = noise.Noise(p * 8. + float2(3., 7.));
float fine = noise.Noise(p * 34. + float2(13., 2.));
float2 grainUV = float2(dot(p, float2(.86, -.51)), dot(p, float2(.51, .86)));
float iceDust = noise.Noise(grainUV * 154.);
float plates = smoothstep(.24, .80, .72 * broad + .28 * fine);
float frostSpecks = smoothstep(.65, .91, iceDust) * (.38 + .62 * plates);
float heart = 1. - smoothstep(.15, .95, r);
float density = saturate(.10 + .23 * plates + .14 * frostSpecks + .04 * heart);
float3 glaze = float3(.18, .28, .33);
float3 rime = float3(.48, .64, .71);
float3 color = lerp(glaze, rime, saturate(.85 * plates + .36 * frostSpecks));
return float4(color, density * edge);
""")
    pin = u.CustomInput()
    pin.set_editor_property("input_name", "UV")
    frost.set_editor_property("inputs", [pin])
    connect(uv, frost, "UV")
    tint = expression(target, u.MaterialExpressionComponentMask, 115, 0, r=True, g=True, b=True, a=False)
    opacity = expression(target, u.MaterialExpressionComponentMask, 115, 145, r=False, g=False, b=False, a=True)
    connect(frost, tint, "")
    connect(frost, opacity, "")
    edit = u.MaterialEditingLibrary
    assert edit.connect_material_property(tint, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert edit.connect_material_property(opacity, "", u.MaterialProperty.MP_OPACITY)
    target.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    target.set_editor_property("two_sided", True)
    assert u.EditorAssetLibrary.save_loaded_asset(target)
    return target


def place_frost_field(actors, origin, display_scale=1.):
    position = origin + u.Vector(0, 0, .5)
    field = actors.spawn_actor_from_class(u.StaticMeshActor, position)
    field.set_actor_location(position, False, False)
    field.set_actor_label("Frostschauer – Bodenreif")
    scale = PLANE_CM * display_scale / 100
    field.set_actor_scale3d(u.Vector(scale, scale, 1))
    layer = field.static_mesh_component
    layer.set_static_mesh(u.load_asset("/Engine/BasicShapes/Plane"))
    layer.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    layer.set_cast_shadow(False)
    layer.set_material(0, ground_material())
