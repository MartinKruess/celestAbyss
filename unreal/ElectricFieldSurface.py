"""Dark stone and low ionized haze for the Electric Field review."""

import unreal as u

from RagingStormPreview import STORM_FIELD, custom_expression, expression, material, save_material, static_mesh, vector_parameter


STONE_SCALE = 3.2
FRACTURES = """
struct FractureField
{
    float2 hash(float2 p)
    {
        return frac(sin(float2(dot(p, float2(127.1, 311.7)), dot(p, float2(269.5, 183.3)))) * 43758.5453);
    }

    float2 cells(float2 p)
    {
        float2 bent = p * 5.7 + float2(sin(p.y * 22.0 + p.x * 9.0), sin(p.x * 17.0 - p.y * 8.0)) * .16;
        bent += float2(sin(p.x * 61.0 - p.y * 71.0), sin(p.y * 92.0 + p.x * 43.0)) * .033;
        float2 cell = floor(bent);
        float2 localUV = frac(bent);
        float2 closest = float2(10.0, 10.0);
        float stone = 0.0;
        [unroll] for (int y = -1; y <= 1; ++y)
        [unroll] for (int x = -1; x <= 1; ++x)
        {
            float2 offset = float2(x, y);
            float2 seed = hash(cell + offset);
            float2 delta = offset + .16 + seed * .68 - localUV;
            float d = dot(delta, delta);
            if (d < closest.x)
            {
                closest = float2(d, closest.x);
                stone = seed.x;
            }
            else
                closest.y = min(closest.y, d);
        }
        return float2(sqrt(closest.y) - sqrt(closest.x), stone);
    }
};
"""

STONE = STORM_FIELD + FRACTURES + """
StormField rock;
FractureField fracture;
float2 p = (UV - .5) * STONE_WIDTH;
float2 cells = fracture.cells(p);
float sidelight = smoothstep(.008, .076, cells.x);
float3 v = float3(p * 7.0, 1.0);
float coarse = rock.noise(v);
float chips = rock.noise(v * 3.0 + 2.0);
float grit = rock.noise(v * 10.7 + 7.0);
float mineral = rock.noise(float3(p * float2(78.0, 29.0), 5.0));
float grain = .34 + coarse * .44 + chips * .24 + grit * .29 + mineral * .20;
float seam = lerp(.27 + grit * .27, 1.0, sidelight);
float3 charcoal = lerp(float3(.025,.033,.043), float3(.073,.081,.090), cells.y * .63 + coarse * .37);
return charcoal * seam * grain;
""".replace("STONE_WIDTH", str(STONE_SCALE * 2.))

EDGE_HAZE = STORM_FIELD + """
StormField wisps;
float3 w = normalize(float3(SurfaceWS) - float3(EyeWS));
float3 p = (float3(SurfaceWS) - float3(CenterWS)) / Extents;
float3 ray = w / Extents;
float3 safeRay = (step(0.0, ray) * 2.0 - 1.0) * max(abs(ray), .00001);
float3 exitDistance = (sign(safeRay) - p) / safeRay;
float travel = min(min(exitDistance.x, min(exitDistance.y, exitDistance.z)), OpaqueDepth - FrontDepth);
if (travel <= 0.0) return 0.0;
float stride = travel / 24.0;
float opacity = 0.0;
[loop] for (int i = 0; i < 24; ++i)
{
    float3 q = p + ray * (i + .5) * stride;
    float height = q.z * .5 + .5;
    float r = length(q.xy);
    float3 noisePoint = q * float3(6.6, 6.6, 1.36) + float3(-Age * .4, .11 * Age, -Age * 1.9);
    float noise = wisps.noise(noisePoint) * .68 + .32 * wisps.noise(noisePoint * 2.4 + 8.0);
    float wisp = exp(-abs(r - .84 - (noise - .5) * .12) * 12.0);
    float density = wisp * smoothstep(.42, .78, noise) * (1.0 - smoothstep(.33, .95, height));
    opacity += (1.0 - opacity) * (1.0 - exp(-density * stride * .007));
}
return opacity * Openness;
"""


def stone_material():
    asset, created = material("M_ElectricFieldReviewStone", u.BlendMode.BLEND_OPAQUE)
    edit = u.MaterialEditingLibrary
    prop = u.MaterialProperty.MP_BASE_COLOR
    if not created:
        shader = edit.get_material_property_input_node(asset, prop)
        if shader.get_editor_property("code") != STONE:
            asset.modify()
            shader.set_editor_property("code", STONE)
            save_material(asset)
        return asset
    asset.set_editor_property("shading_model", u.MaterialShadingModel.MSM_DEFAULT_LIT)
    shader = custom_expression(asset, STONE, u.CustomMaterialOutputType.CMOT_FLOAT3,
                               (("UV", u.MaterialExpressionTextureCoordinate, {}),))
    rough = expression(asset, u.MaterialExpressionConstant, 150, 140, r=.79)
    assert edit.connect_material_property(shader, "", prop)
    assert edit.connect_material_property(rough, "", u.MaterialProperty.MP_ROUGHNESS)
    save_material(asset)
    return asset


def haze_material():
    asset, created = material("M_ElectricFieldEdgeHaze", u.BlendMode.BLEND_TRANSLUCENT)
    edit = u.MaterialEditingLibrary
    prop = u.MaterialProperty.MP_OPACITY
    if not created:
        shader = edit.get_material_property_input_node(asset, prop)
        if shader.get_editor_property("code") != EDGE_HAZE:
            asset.modify()
            shader.set_editor_property("code", EDGE_HAZE)
            save_material(asset)
        return asset
    sources = (
        ("SurfaceWS", u.MaterialExpressionWorldPosition, {}),
        ("EyeWS", u.MaterialExpressionCameraPositionWS, {}),
        ("CenterWS", u.MaterialExpressionObjectPositionWS, {}),
        ("OpaqueDepth", u.MaterialExpressionSceneDepth, {}),
        ("FrontDepth", u.MaterialExpressionPixelDepth, {}),
        ("Extents", u.MaterialExpressionVectorParameter, {"parameter_name": "Extents"}),
        ("Age", u.MaterialExpressionScalarParameter, {"parameter_name": "Age"}),
        ("Openness", u.MaterialExpressionScalarParameter, {"parameter_name": "Openness"}),
    )
    shader = custom_expression(asset, EDGE_HAZE, u.CustomMaterialOutputType.CMOT_FLOAT1, sources)
    tint = expression(asset, u.MaterialExpressionConstant3Vector, 150, 140,
                      constant=u.LinearColor(.10, .23, .48, 1.))
    assert edit.connect_material_property(shader, "", prop)
    assert edit.connect_material_property(tint, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    save_material(asset)
    return asset


class FieldSurfacePreview:
    def __init__(self, pool, origin, radius, scale, show_stone):
        if show_stone:
            plane = u.load_asset("/Engine/BasicShapes/Plane")
            stone = static_mesh(pool, plane, origin + u.Vector(0, 0, .9), "Elektrisches Feld – Steinboden")
            size = radius * 2. * STONE_SCALE / 100.
            stone.set_actor_scale3d(u.Vector(size, size, 1.))
            stone.static_mesh_component.set_material(0, stone_material())

        half = u.Vector(radius * 1.13, radius * 1.13, 61. * scale)
        cube = u.load_asset("/Engine/BasicShapes/Cube")
        self.haze = static_mesh(pool, cube, origin + u.Vector(0, 0, half.z), "Elektrisches Feld – Randschwaden")
        self.haze.set_actor_scale3d(half * .02)
        self.surface = self.haze.static_mesh_component.create_dynamic_material_instance(0, haze_material())
        self.surface.set_vector_parameter_value("Extents", vector_parameter(half))

    def update(self, elapsed, duration):
        opening = min(1., max(0., elapsed) * 3.6, max(0., duration - elapsed) * 4.2)
        self.haze.set_is_temporarily_hidden_in_editor(opening <= 0.)
        if opening > 0.:
            self.surface.set_scalar_parameter_value("Age", elapsed)
            self.surface.set_scalar_parameter_value("Openness", opening)
