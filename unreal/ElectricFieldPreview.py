"""Ground-level electrical discharges for the Herbalist review map."""

import math
import random

import unreal as u

from RagingStormPreview import bolt_material, custom_expression, material, save_material, static_mesh
from TargetedLightningPreview import RELEASE_POSE, THROW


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
float shock = 1.0 - smoothstep(0.025, 0.19, SinceHit);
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
    float span = 0.24 + 0.65 * arc.hash(seed + 6.8);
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
    float strength = crawl * life * (0.21 + 0.38 * crest + shock * 0.22);
    light.x += strength * (exp(-distanceToArc / width) + fork * exp(-forkDistance / width) * 0.44);
    light.y += strength * (exp(-distanceToArc * 45.0) + fork * exp(-forkDistance * 67.0) * 0.59);
}

float groundNoise = sin(p.x * 11.0 + p.y * 8.0 + Age * 0.9) * sin(p.x * 6.0 - p.y * 10.0 - Age * 0.5);
float ground = edge * (0.057 + 0.015 * shock) * (0.74 + 0.26 * groundNoise);
float3 core = float3(1.48, 2.67, 5.1) * light.x;
float3 glow = float3(0.08, 0.43, 1.3) * light.y;
float3 haze = float3(0.11, 0.29, 1.0) * (ground + fringe * (0.023 + shock * 0.027));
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
    TRAVEL = .044
    LIFETIME = .185
    GROUND_SEGMENTS = 5
    CONTACT_SEGMENTS = 4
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
            actor = static_mesh(pool, cylinder, center, "Elektrischer Zauber – räumlicher Zielblitz")
            actor.static_mesh_component.set_material(0, self.core if index < count - self.FORK_SEGMENTS else self.fork)
            actor.set_is_temporarily_hidden_in_editor(True)
            self.segments.append(actor)
        self.flash = pool.spawn_actor_from_class(u.PointLight, center)
        self.flash.set_actor_label("Elektrischer Zauber – Licht am Kontakt")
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
        angle = (math.atan2(-delta.y, -delta.x) + rng.uniform(-1.05, 1.05)
                 if distance > self.radius * .5 else rng.uniform(-math.pi, math.pi))
        source = base + u.Vector(math.cos(angle), math.sin(angle), 0) * (rng.uniform(43., 79.) * self.scale)
        mesh = self.target.skeletal_mesh_component
        leg = min(("r", "l"), key=lambda side: (mesh.get_socket_location(f"foot_{side}") - source).length())
        ankle = mesh.get_socket_location(f"foot_{leg}")
        knee = mesh.get_socket_location(f"calf_{leg}")
        surface = u.Vector(math.cos(angle), math.sin(angle), 0)
        ankle += (surface * 3. + u.Vector(0, 0, 3.)) * self.scale
        knee += (surface * 6. + u.Vector(0, 0, 2.)) * self.scale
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
            points.append(point + u.Vector(0, 0, rng.uniform(3., 13.) * self.scale))
        points.append(ankle)
        for index in range(1, self.CONTACT_SEGMENTS):
            part = index / self.CONTACT_SEGMENTS
            points.append(ankle + (knee - ankle) * part + cross * rng.uniform(-6., 6.) * self.scale)
        points.append(knee)

        # Fractions place the rising leg contact at the end of the ground leader.
        count = self.GROUND_SEGMENTS + self.CONTACT_SEGMENTS
        for index, (first, last) in enumerate(zip(points, points[1:])):
            width = .49 if index < self.GROUND_SEGMENTS else .72
            self.path.append((first, last, width, index / count, (index + 1) / count))
        fork_start = points[self.GROUND_SEGMENTS + 1]
        fork_kink = fork_start + cross * (9. * self.scale) + u.Vector(0, 0, 12. * self.scale)
        fork_tip = knee + cross * (12. * self.scale) + u.Vector(0, 0, 4. * self.scale)
        self.path.extend(((fork_start, fork_kink, .42, .69, .82), (fork_kink, fork_tip, .30, .82, .97)))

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
            first, last, width, begins, ends = self.path[index]
            local_fade = fade * max(0., 1. - max(0., since_hit - self.TRAVEL - begins * .055) / .088)
            visible = local_fade > .035 and reveal > begins
            actor.set_is_temporarily_hidden_in_editor(not visible)
            if not visible:
                continue
            fraction = min(1., (reveal - begins) / (ends - begins))
            direction = (last - first) * fraction
            actor.set_actor_location(first + direction * .5, False, False)
            actor.set_actor_rotation(u.MathLibrary.make_rot_from_z(direction), False)
            thickness = width * self.scale * (.25 + .75 * local_fade) / 50.
            actor.set_actor_scale3d(u.Vector(thickness, thickness, direction.length() / 100.))

        self.flash.light_component.set_intensity(14. * self.scale ** 2 * fade ** 3
                                                 if since_hit >= self.TRAVEL else 0.)


class ElectricCastPreview:
    def __init__(self, pool, origin, caster, cast, scale):
        self.cast = cast
        self.caster = caster.skeletal_mesh_component
        self.scale = scale
        self.clip = u.load_asset(THROW)
        self.caster.set_update_animation_in_editor(True)
        self.caster.override_animation_data(self.clip, False, False, 0., 1.)
        sphere = u.load_asset("/Engine/BasicShapes/Sphere")
        self.charge = static_mesh(pool, sphere, origin, "Elektrischer Zauber – Ladung an der Hand")
        self.charge_surface = u.MaterialLibrary.create_dynamic_material_instance(self.charge, bolt_material())
        self.charge.static_mesh_component.set_material(0, self.charge_surface)

    def update(self, age):
        windup = min(1., age / self.cast)
        recovery = max(0., min(1., (age - self.cast) / .35))
        pose = RELEASE_POSE * windup + (self.clip.get_play_length() - RELEASE_POSE) * recovery
        u.CelestBreathingEditorLibrary.preview_animation_pose(self.caster, self.clip, pose)
        strength = windup * (1. - min(1., max(0., age - self.cast) / .07))
        self.charge.set_is_temporarily_hidden_in_editor(strength < .06)
        if strength >= .06:
            palm = self.caster.get_socket_location("hand_r")
            fingers = self.caster.get_socket_location("index_01_r")
            self.charge.set_actor_location(palm + (fingers - palm) * .78, False, False)
            size = (.018 + .032 * strength) * self.scale
            self.charge.set_actor_scale3d(u.Vector(size, size, size))
            self.charge_surface.set_vector_parameter_value(
                "LightningColor", u.LinearColor(.9 * strength, 2.9 * strength, 8. * strength, 1.))


class ElectricFieldPreview:
    def __init__(self, pool, origin, skill, caster, targets, scale=1.):
        effect = next(effect for effect in skill["effects"] if effect["type"] == "periodicDamage")
        self.cast = skill["castTimeSeconds"]
        self.interval = effect["intervalSeconds"]
        self.first_tick = effect["firstTickAfterSeconds"]
        self.duration = effect["durationSeconds"]
        self.finish = self.cast + self.duration + .25
        self.sample = self.cast + self.first_tick + .067
        self.cast_preview = ElectricCastPreview(pool, origin, caster, self.cast, scale)

        plane = u.load_asset("/Engine/BasicShapes/Plane")
        self.field = static_mesh(pool, plane, origin + u.Vector(0, 0, 2.), "Elektrisches Feld – Bodenentladungen")
        diameter = 2. * skill["attackArea"]["radiusMeters"] * scale
        self.field.set_actor_scale3d(u.Vector(diameter, diameter, 1.))
        self.discharges = [TargetDischarge(pool, target, origin, diameter * 50., scale) for target in targets]
        self.surface = u.MaterialLibrary.create_dynamic_material_instance(self.field, field_material())
        self.surface.set_scalar_parameter_value("Duration", self.duration)
        self.field.static_mesh_component.set_material(0, self.surface)

    def update(self, age):
        self.cast_preview.update(age)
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
