"""Ground-level electrical discharges for the Herbalist review map."""

import math
import random

import unreal as u

from RagingStormPreview import bolt_material, custom_expression, material, save_material, static_mesh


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


class TargetDischarge:
    TRAVEL = .085
    LIFETIME = .24
    GROUND_SEGMENTS = 8
    CONTACT_SEGMENTS = 3
    FORK_SEGMENTS = 2

    def __init__(self, pool, target, center, radius, scale):
        self.target = target
        self.center = center
        self.radius = radius
        self.scale = scale
        self.hit = None
        self.visible = False
        self.seed = int(target.get_actor_location().x - center.x) + 310
        cylinder = u.load_asset("/Engine/BasicShapes/Cylinder")
        surface = bolt_material()
        self.core = u.MaterialLibrary.create_dynamic_material_instance(target, surface)
        self.fork = u.MaterialLibrary.create_dynamic_material_instance(target, surface)
        self.segments = []
        count = self.GROUND_SEGMENTS + self.CONTACT_SEGMENTS + self.FORK_SEGMENTS
        for index in range(count):
            actor = static_mesh(pool, cylinder, center, "Elektrisches Feld – räumlicher Zielblitz")
            actor.static_mesh_component.set_material(0, self.core if index < count - self.FORK_SEGMENTS else self.fork)
            actor.set_is_temporarily_hidden_in_editor(True)
            self.segments.append(actor)
        self.flash = pool.spawn_actor_from_class(u.PointLight, center)
        self.flash.set_actor_label("Elektrisches Feld – Licht am Kontakt")
        light = self.flash.light_component
        light.set_mobility(u.ComponentMobility.MOVABLE)
        light.set_editor_property("cast_shadows", False)
        light.set_light_color(u.LinearColor(.20, .52, 1., 1.))
        light.set_attenuation_radius(74. * scale)
        light.set_intensity(0.)

    def prepare(self, tick):
        self.hit = tick
        base = self.target.get_actor_location()
        delta = base - self.center
        self.path = []
        distance = math.hypot(delta.x, delta.y)
        if distance > self.radius:
            return

        rng = random.Random(self.seed + tick * 37)
        angle = (math.atan2(delta.y, delta.x) + rng.uniform(-1.3, 1.3)
                 if distance > self.radius * .3 else rng.uniform(-math.pi, math.pi))
        source = self.center + u.Vector(math.cos(angle), math.sin(angle), 0) * (self.radius * .78)
        mesh = self.target.skeletal_mesh_component
        leg = "r" if source.y >= base.y else "l"
        ankle = mesh.get_socket_location(f"foot_{leg}")
        knee = mesh.get_socket_location(f"calf_{leg}")
        ankle += u.Vector(0, 0, 3. * self.scale)
        knee += u.Vector(0, 0, 6. * self.scale)
        self.flash.set_actor_location(knee, False, False)

        approach = base - source
        ground_distance = approach.length()
        cross = u.Vector(-approach.y, approach.x, 0) * (1. / max(ground_distance, 1.))
        bend = min(ground_distance * .13, 23. * self.scale)
        points = [source + u.Vector(0, 0, 4.) * self.scale]
        for index in range(1, self.GROUND_SEGMENTS):
            part = index / self.GROUND_SEGMENTS
            point = source + approach * part
            point += cross * rng.uniform(-bend, bend)
            points.append(point + u.Vector(0, 0, rng.uniform(5., 25.) * self.scale))
        points.append(ankle)
        for index in range(1, self.CONTACT_SEGMENTS):
            part = index / self.CONTACT_SEGMENTS
            points.append(ankle + (knee - ankle) * part + cross * rng.uniform(-9., 9.) * self.scale)
        points.append(knee)

        # Fractions place the rising leg contact at the end of the ground leader.
        count = self.GROUND_SEGMENTS + self.CONTACT_SEGMENTS
        for index, (first, last) in enumerate(zip(points, points[1:])):
            width = .80 if index < self.GROUND_SEGMENTS else .70
            self.path.append((first, last, width, index / count, (index + 1) / count))
        fork_start = points[3]
        fork_kink = fork_start + cross * (22. * self.scale) + u.Vector(0, 0, 12. * self.scale)
        fork_tip = fork_kink + approach * .16 + cross * (20. * self.scale)
        self.path.extend(((fork_start, fork_kink, .61, .36, .51), (fork_kink, fork_tip, .39, .51, .67)))

    def hide(self):
        if self.visible:
            for actor in self.segments:
                actor.set_is_temporarily_hidden_in_editor(True)
            self.flash.light_component.set_intensity(0.)
            self.visible = False

    def update(self, tick, since_hit):
        if since_hit >= self.LIFETIME:
            self.hide()
            return
        if tick != self.hit:
            self.prepare(tick)
        if not self.path:
            self.hide()
            return
        self.visible = True
        reveal = min(1., since_hit / self.TRAVEL)
        fade = max(0., min(1., (self.LIFETIME - since_hit) / (self.LIFETIME - self.TRAVEL)))
        self.core.set_vector_parameter_value("LightningColor",
                                            u.LinearColor(1.7 * fade, 4.0 * fade, 9.4 * fade, 1.))
        self.fork.set_vector_parameter_value("LightningColor",
                                            u.LinearColor(.75 * fade, .9 * fade, 4.3 * fade, 1.))
        for index, actor in enumerate(self.segments):
            visible = fade > .035 and reveal > self.path[index][3]
            actor.set_is_temporarily_hidden_in_editor(not visible)
            if not visible:
                continue
            first, last, width, begins, ends = self.path[index]
            fraction = min(1., (reveal - begins) / (ends - begins))
            direction = (last - first) * fraction
            actor.set_actor_location(first + direction * .5, False, False)
            actor.set_actor_rotation(u.MathLibrary.make_rot_from_z(direction), False)
            thickness = width * self.scale * (.55 + .45 * fade) / 50.
            actor.set_actor_scale3d(u.Vector(thickness, thickness, direction.length() / 100.))

        self.flash.light_component.set_intensity(12. * self.scale ** 2 * fade ** 2
                                                 if since_hit >= self.TRAVEL else 0.)


class ElectricFieldPreview:
    def __init__(self, pool, origin, skill, targets, scale=1.):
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
        self.discharges = [TargetDischarge(pool, target, origin, diameter * 50., scale) for target in targets]
        self.surface = u.MaterialLibrary.create_dynamic_material_instance(self.field, field_material())
        self.surface.set_scalar_parameter_value("Duration", self.duration)
        self.field.static_mesh_component.set_material(0, self.surface)

    def update(self, age):
        active = self.cast <= age < self.finish
        self.field.set_is_temporarily_hidden_in_editor(not active)
        if not active:
            for discharge in self.discharges:
                discharge.hide()
                discharge.hit = None
            return
        field_age = age - self.cast
        last_tick = 0.
        tick = 0
        if field_age >= self.first_tick:
            elapsed = min(field_age, self.duration) - self.first_tick
            periods = math.floor(elapsed / self.interval)
            tick = periods + 1
            last_tick = self.first_tick + self.interval * periods
        since_hit = field_age - last_tick
        self.surface.set_scalar_parameter_value("Age", field_age)
        self.surface.set_scalar_parameter_value("SinceHit", since_hit)
        for discharge in self.discharges:
            discharge.update(tick, since_hit)
