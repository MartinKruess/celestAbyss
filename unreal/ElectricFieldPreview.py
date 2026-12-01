"""Ground-level electrical discharges for the Herbalist review map."""

import math

import unreal as u

from RagingStormPreview import custom_expression, material, save_material, static_mesh


FIELD = """
struct Discharge
{
    float hash(float seed)
    {
        return frac(sin(seed * 71.53 + 9.17) * 4375.87);
    }

    float jagged(float x, float frequency, float seed)
    {
        float cell = floor(x * frequency);
        return lerp(hash(cell + seed), hash(cell + seed + 1.0), frac(x * frequency)) - 0.5;
    }
};
Discharge arc;
float2 p = (UV - 0.5) * 2.0;
float radius = length(p);
float edge = 1.0 - smoothstep(0.94, 1.0, radius);
float live = 1.0 - smoothstep(0.0, 0.25, Age - Duration);
float shock = 1.0 - smoothstep(0.035, 0.32, SinceHit);
float angle = atan2(p.y, p.x + 0.00001);
float fringeRadius = 0.897 + sin(angle * 3.0 - Age * 0.9) * 0.033
    + sin(angle * 7.0 + 1.3) * 0.016;
float fringe = exp(-abs(radius - fringeRadius) * 42.0)
    * smoothstep(0.14, 0.87, sin(angle * 3.0 + 0.8 * sin(angle * 5.0) + Age * 0.8));
float2 light = 0.0;

[unroll]
for (int i = 0; i < 6; ++i)
{
    // Each discharge starts away from the others and takes its own route.
    float strand = i * 31.7 + 4.5;
    float clock = Age * (0.79 + 0.6 * arc.hash(strand)) + arc.hash(strand + 7.5);
    float phase = frac(clock);
    float seed = strand + floor(clock) * 10.37;
    float heading = arc.hash(seed + 2.8) * 6.2832;
    float2 dir = float2(cos(heading), sin(heading));
    float2 side = float2(-dir.y, dir.x);
    float offset = (arc.hash(seed + 5.6) - 0.5) * 1.18;
    float start = -0.91 + arc.hash(seed + 1.3) * 1.12;
    float span = i < 2 ? 0.94 + 0.49 * arc.hash(seed + 6.8) : 0.32 + 0.59 * arc.hash(seed + 6.8);
    float along = (dot(p, dir) - start) / span;
    float y = dot(p, side) - offset;
    float head = smoothstep(0.0, 0.69, phase);
    float tail = smoothstep(0.28, 1.0, phase) * 0.96;
    float crawl = smoothstep(tail, tail + 0.075, along)
        * (1.0 - smoothstep(head - 0.055, head, along));
    float life = smoothstep(0.0, 0.11, phase) * (1.0 - smoothstep(0.80, 1.0, phase));
    float crest = exp(-abs(along - (head - 0.105)) * 11.0);

    float bow = (arc.hash(seed + 3.1) - 0.5) * 0.73;
    float path = bow * sin(along * 2.95)
        + (arc.hash(seed + 7.9) - 0.5) * along * 0.37
        + arc.jagged(along, 5.0, seed) * (0.19 + span * 0.045)
        + arc.jagged(along, 16.0, seed * 1.7) * 0.043;

    float forkStart = 0.23 + arc.hash(seed + 11.1) * 0.34;
    float forkTravel = max(0.0, along - forkStart);
    float sign = arc.hash(seed + 9.1) < 0.5 ? -1.0 : 1.0;
    float forkPath = path + sign * forkTravel * (0.52 + arc.hash(seed + 8.3) * 0.54)
        + arc.jagged(forkTravel, 14.0, seed + 13.7) * smoothstep(0.0, 0.13, forkTravel) * 0.074;
    float fork = smoothstep(0.002, 0.07, forkTravel)
        * (1.0 - smoothstep(0.14, 0.22 + 0.22 * arc.hash(seed + 14.2), forkTravel));

    float distanceToArc = abs(y - path);
    float forkDistance = abs(y - forkPath);
    float width = clamp(fwidth(y - path) * 0.62, 0.002, 0.005);
    float strength = crawl * life * (0.35 + 0.50 * crest + shock * (0.82 + 0.53 * crest));
    light.x += strength * (exp(-distanceToArc / width) + fork * exp(-forkDistance / width) * 0.44);
    light.y += strength * (exp(-distanceToArc * 45.0) + fork * exp(-forkDistance * 67.0) * 0.59);
}

float ground = edge * (0.032 + 0.039 * shock) * (0.72 + 0.28 * sin(p.x * 11.0 + p.y * 8.0));
float3 core = float3(1.48, 2.67, 5.1) * light.x;
float3 glow = float3(0.08, 0.43, 1.3) * light.y;
float3 haze = float3(0.11, 0.29, 1.0) * (ground + fringe * (0.036 + shock * 0.11));
return (edge * (core + glow) + haze) * live;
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
