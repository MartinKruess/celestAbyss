"""Ground-level electrical discharges for the Herbalist review map."""

import math

import unreal as u

from RagingStormPreview import custom_expression, material, save_material, static_mesh


FIELD = """
float2 p = (UV - 0.5) * 2.0;
float radius = length(p);
float edge = 1.0 - smoothstep(0.91, 1.0, radius);
float live = 1.0 - smoothstep(0.0, 0.25, Age - Duration);
float shock = 1.0 - smoothstep(0.03, 0.32, SinceHit);
float angle = atan2(p.y, p.x + 0.00001);
float rim = exp(-abs(radius - 0.936) * 100.0)
    * smoothstep(0.05, 0.85, sin(13.0 * angle + 1.6 * sin(7.0 * angle) - Age * 2.6));
float2 light = 0.0;

[unroll]
for (int i = 0; i < 7; ++i)
{
    float seed = i * 19.17 + 3.7;
    float heading = i * 0.8976 + sin(seed) * 0.24 + sin(Age * 0.7 + seed) * 0.16;
    float2 dir = float2(cos(heading), sin(heading));
    float x = dot(p, dir);
    float y = dot(p, float2(-dir.y, dir.x));
    float phase = frac(Age * (0.74 + 0.11 * sin(seed)) + seed);
    float root = 0.035 + 0.29 * frac(seed * 0.77);
    float head = lerp(root + 0.04, 1.09, phase);
    head = lerp(head, max(head, SinceHit * 5.2), shock);
    float crawl = smoothstep(root, root + 0.065, x)
        * (1.0 - smoothstep(head - 0.065, head, x));
    float life = smoothstep(0.0, 0.14, phase) * (1.0 - smoothstep(0.70, 1.0, phase));
    float jagged = x * (7.5 + 2.0 * frac(seed)) + 0.19 * sin(x * 16.0 + seed) + seed;
    float path = sin(x * 9.0 + seed) * 0.068
        + (abs(frac(jagged) * 2.0 - 1.0) - 0.5) * 0.095
        + (abs(frac(x * 19.2 + seed) * 2.0 - 1.0) - 0.5) * 0.035;
    path *= smoothstep(root - 0.04, root + 0.22, x);
    float width = clamp(fwidth(y - path) * 0.65, 0.0025, 0.006);
    float distanceToArc = abs(y - path);
    float forkStart = 0.37 + 0.19 * frac(seed * 0.31);
    float forkTravel = max(0.0, x - forkStart);
    float forkPath = path + (frac(seed) < 0.5 ? -1.0 : 1.0)
        * (forkTravel * (0.54 + 0.21 * sin(seed)) + abs(sin(forkTravel * 40.0)) * 0.022);
    float fork = smoothstep(forkStart, forkStart + 0.045, x)
        * (1.0 - smoothstep(forkStart + 0.14, forkStart + 0.27, x));
    float forkDistance = abs(y - forkPath);
    light.x += crawl * (0.27 + life * 0.48 + shock * 1.75)
        * (exp(-distanceToArc / width) + fork * exp(-forkDistance / width) * 0.55);
    light.y += crawl * (0.34 + life * 0.53 + shock * 1.4)
        * (exp(-distanceToArc * 40.0) + fork * exp(-forkDistance * 58.0) * 0.55);
}

float surface = edge * (0.027 + 0.06 * shock)
    * (0.64 + 0.36 * sin(p.x * 17.0 + p.y * 13.0 + Age * 1.5));
float3 core = float3(1.0, 2.25, 4.7) * light.x;
float3 glow = float3(0.035, 0.29, 1.05) * light.y;
float3 ground = float3(0.09, 0.27, 1.0) * (surface + rim * (0.075 + shock * 0.12));
return (edge * (core + glow) + ground) * live;
"""


def field_material():
    asset, created = material("M_ElectricFieldPreview", u.BlendMode.BLEND_ADDITIVE)
    edit = u.MaterialEditingLibrary
    emissive = u.MaterialProperty.MP_EMISSIVE_COLOR
    if not created:
        shader = edit.get_material_property_input_node(asset, emissive)
        if shader.get_editor_property("code") != FIELD:
            asset.modify()
            shader.set_editor_property("code", FIELD)
            save_material(asset)
        return asset

    sources = (
        ("UV", u.MaterialExpressionTextureCoordinate, {}),
        ("Age", u.MaterialExpressionScalarParameter, {"parameter_name": "Age"}),
        ("SinceHit", u.MaterialExpressionScalarParameter, {"parameter_name": "SinceHit"}),
        ("Duration", u.MaterialExpressionScalarParameter, {"parameter_name": "Duration", "default_value": 4.}),
    )
    shader = custom_expression(asset, FIELD, u.CustomMaterialOutputType.CMOT_FLOAT3, sources)
    opacity = u.MaterialEditingLibrary.create_material_expression(asset, u.MaterialExpressionConstant, 150, 140)
    opacity.set_editor_property("r", 1.)
    assert edit.connect_material_property(shader, "", emissive)
    assert edit.connect_material_property(opacity, "", u.MaterialProperty.MP_OPACITY)
    save_material(asset)
    return asset


class ElectricFieldPreview:
    def __init__(self, pool, origin, skill, scale=1.):
        effect = next(effect for effect in skill["effects"] if effect["type"] == "periodicDamage")
        self.cast = skill["castTimeSeconds"]
        self.interval = effect["intervalSeconds"]
        self.first_tick = effect["firstTickAfterSeconds"]
        self.duration = effect["durationSeconds"]
        self.finish = self.cast + self.duration + .25
        self.sample = self.cast + self.first_tick + .10

        plane = u.load_asset("/Engine/BasicShapes/Plane")
        self.field = static_mesh(pool, plane, origin + u.Vector(0, 0, 2.), "Elektrisches Feld – Bodenentladungen")
        diameter = 2. * skill["attackArea"]["radiusMeters"] * scale
        self.field.set_actor_scale3d(u.Vector(diameter, diameter, 1.))
        self.surface = u.MaterialLibrary.create_dynamic_material_instance(self.field, field_material())
        self.surface.set_scalar_parameter_value("Duration", self.duration)
        self.field.static_mesh_component.set_material(0, self.surface)

    def update(self, age):
        active = self.cast <= age < self.finish
        self.field.set_is_temporarily_hidden_in_editor(not active)
        if not active:
            return
        field_age = age - self.cast
        last_tick = 0.
        if field_age >= self.first_tick:
            elapsed = min(field_age, self.duration) - self.first_tick
            last_tick = self.first_tick + self.interval * math.floor(elapsed / self.interval)
        self.surface.set_scalar_parameter_value("Age", field_age)
        self.surface.set_scalar_parameter_value("SinceHit", field_age - last_tick)
