"""Ground-level electrical discharges for the Herbalist review map."""

import math
import random

import unreal as u

from ElectricFieldSurface import FRACTURES, FieldSurfacePreview
from RagingStormPreview import bolt_material, custom_expression, material, save_material, static_mesh
from TargetedLightningPreview import RELEASE_POSE, THROW


FIELD = FRACTURES + """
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

    float grain(float2 p, float seed)
    {
        float2 cell = floor(p);
        float2 t = frac(p);
        t = t * t * (3.0 - 2.0 * t);
        float k = dot(cell, float2(1.0, 53.0)) + seed;
        return lerp(lerp(hash(k), hash(k + 1.0), t.x), lerp(hash(k + 53.0), hash(k + 54.0), t.x), t.y);
    }
};
Discharge arc;
float2 p = (UV - 0.5) * 2.0;
float radius = length(p);
float edge = 1.0 - smoothstep(0.92, 1.0, radius);
float live = 1.0 - smoothstep(0.0, 0.25, Age - Duration);
float shock = 1.0 - smoothstep(0.025, 0.19, SinceHit);
float formation = 1.0 - smoothstep(0.28 + Age * 2.9, 0.45 + Age * 2.9, radius);
float groundNoise = arc.grain(p * 4.1 + float2(Age * .2, -Age * .13), 32.0);
float detail = arc.grain(p * 12.0, 51.0);
float3 light = 0.0;

[unroll]
for (int i = 0; i < 7; ++i)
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
    float span = 0.31 + 0.62 * arc.hash(seed + 6.8);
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
    float branchTravel = max(0.0, along - 0.33);
    float branchPath = path - sign * (branchTravel * 0.46 + arc.jagged(branchTravel, 19.0, seed + 3.6)
        * smoothstep(0.0, 0.10, branchTravel) * 0.047);
    float branch = smoothstep(0.0, 0.045, branchTravel)
        * (1.0 - smoothstep(0.13, 0.31, branchTravel)) * arc.hash(seed + 22.3);
    float branchDistance = abs(y - branchPath);
    float width = clamp(fwidth(y - path) * 0.65, 0.0016, 0.0044);
    float strength = crawl * life * (0.27 + 0.81 * crest + shock * 0.20);
    light.x += strength * exp(-distanceToArc / width);
    light.y += strength * (fork * exp(-forkDistance / width) * 0.58
        + branch * exp(-branchDistance / width) * 0.31);
    light.z += strength * (exp(-distanceToArc * 52.0) + fork * exp(-forkDistance * 72.0) * 0.37);
}

float ground = 0.012 + (0.075 + 0.022 * shock) * smoothstep(0.25, 0.78, groundNoise * 0.79 + detail * 0.21);
float3 core = float3(1.12, 2.48, 4.1) * light.x;
float3 branches = float3(0.37, 0.79, 2.4) * light.y;
float3 glow = float3(0.035, 0.24, 0.78) * light.z;
float angle = atan2(p.y, p.x + 0.00001);
float contour = 0.962 + 0.006 * sin(angle * 11.0 + 1.8 * sin(angle * 5.0))
                      + 0.004 * sin(angle * 26.0 + Age * 2.7);
float sweep = smoothstep(0.59, 0.92, groundNoise + 0.19 * sin(angle * 9.0 - Age * 4.7));
float rimDistance = abs(radius - contour);
float rimWidth = clamp(fwidth(radius - contour) * 0.66, 0.0014, 0.005);
float rim = exp(-rimDistance / rimWidth) * (0.13 + 0.62 * sweep + 0.15 * shock);
float rimGlow = exp(-rimDistance * 37.0) * (0.027 + 0.17 * sweep);
float3 border = float3(0.27, 0.66, 1.65) * rim + float3(0.08, 0.32, 0.96) * rimGlow;
FractureField fracture;
float seam = fracture.cells(p).x;
float needling = smoothstep(.49, .85, groundNoise * .78 + detail * .22 + .12 * shock);
float energizedSeam = (1.0 - smoothstep(.007, .023 + fwidth(seam) * .3, seam)) * needling;
float fissureGlow = exp(-seam * 18.0) * needling;
float3 cracks = float3(.04, .35, 1.15) * energizedSeam + float3(.02, .10, .45) * fissureGlow;
return ((core + branches + glow + cracks + float3(0.082, 0.27, 0.8) * ground) * edge + border) * formation * live;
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


def place_stroke(actor, start, direction, radius):
    actor.set_actor_location(start + direction * .5, False, False)
    actor.set_actor_rotation(u.MathLibrary.make_rot_from_z(direction), False)
    thickness = radius / 50.
    actor.set_actor_scale3d(u.Vector(thickness, thickness, direction.length() / 100.))


class TargetDischarge:
    TRAVEL = .044
    LIFETIME = .185
    GROUND_SEGMENTS = 5
    CONTACT_SEGMENTS = 4
    FORK_SEGMENTS = 2
    IMPACT_LIGHT = 14.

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
            place_stroke(actor, first, direction, width * self.scale * (.25 + .75 * local_fade))

        self.flash.light_component.set_intensity(self.IMPACT_LIGHT * self.scale ** 2 * fade ** 3
                                                 if since_hit >= self.TRAVEL else 0.)


class FieldTargetDischarge(TargetDischarge):
    TRAVEL = .076
    LIFETIME = .23
    GROUND_SEGMENTS = 8
    IMPACT_LIGHT = 8.5

    def __init__(self, pool, target, center, radius, scale):
        super().__init__(pool, target, center, radius, scale)
        cylinder = u.load_asset("/Engine/BasicShapes/Cylinder")
        self.spark_material = u.MaterialLibrary.create_dynamic_material_instance(target, bolt_material())
        self.sparks = [static_mesh(pool, cylinder, center, "Elektrisches Feld – Kontaktfunke") for _ in range(6)]
        self.sparks_visible = False
        for spark in self.sparks:
            spark.static_mesh_component.set_material(0, self.spark_material)
            spark.set_is_temporarily_hidden_in_editor(True)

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
        source = base + u.Vector(math.cos(angle), math.sin(angle), 0) * (rng.uniform(76., 116.) * self.scale)
        mesh = self.target.skeletal_mesh_component
        leg = min(("r", "l"), key=lambda side: (mesh.get_socket_location(f"foot_{side}") - source).length())
        ankle = mesh.get_socket_location(f"foot_{leg}")
        knee = mesh.get_socket_location(f"calf_{leg}")
        surface = u.Vector(math.cos(angle), math.sin(angle), 0)
        ankle += (surface * 3. + u.Vector(0, 0, 3.)) * self.scale
        knee += (surface * 6. + u.Vector(0, 0, 2.)) * self.scale
        self.spark_origin = ankle + (knee - ankle) * .22
        self.flash.set_actor_location(self.spark_origin, False, False)

        approach = base - source
        ground_distance = approach.length()
        cross = u.Vector(-approach.y, approach.x, 0) * (1. / max(ground_distance, 1.))
        bend = min(ground_distance * .13, 23. * self.scale)
        points = [source + u.Vector(0, 0, 2.) * self.scale]
        for index in range(1, self.GROUND_SEGMENTS):
            part = index / self.GROUND_SEGMENTS
            point = source + approach * part
            point += cross * rng.uniform(-bend, bend)
            points.append(point + u.Vector(0, 0, rng.uniform(1.5, 6.) * self.scale))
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
        self.spark_velocities = [
            u.Vector(rng.uniform(-180., 180.), rng.uniform(-180., 180.), rng.uniform(68., 228.)) * self.scale
            for _ in self.sparks
        ]

    def hide_sparks(self):
        if self.sparks_visible:
            for spark in self.sparks:
                spark.set_is_temporarily_hidden_in_editor(True)
            self.sparks_visible = False

    def hide(self):
        super().hide()
        self.hide_sparks()

    def update(self, tick, since_hit):
        super().update(tick, since_hit)
        elapsed = since_hit - self.TRAVEL
        if not self.visible or not 0. <= elapsed < .126:
            self.hide_sparks()
            return
        self.sparks_visible = True
        gain = (1. - elapsed / .126) ** 1.65
        self.spark_material.set_vector_parameter_value(
            "LightningColor", u.LinearColor(3.2 * gain, 3.8 * gain, 6.7 * gain, 1.))
        for spark, velocity in zip(self.sparks, self.spark_velocities):
            head = self.spark_origin + velocity * (elapsed + .017)
            head -= u.Vector(0, 0, 410. * elapsed ** 2 * self.scale)
            start = head - velocity * (.014 + .016 * gain)
            place_stroke(spark, start, head - start, .40 * self.scale * gain)
            spark.set_is_temporarily_hidden_in_editor(False)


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


class GroundArcPreview:
    SEGMENTS = 19
    TRAVEL = .064
    LIFE = .25

    def __init__(self, pool, origin, radius, scale, angle, delay, interval):
        self.origin = origin
        self.radius = radius
        self.scale = scale
        self.angle = angle
        self.delay = delay
        self.interval = interval
        self.cycle = None
        self.visible = False
        mesh = u.load_asset("/Engine/BasicShapes/Cylinder")
        orb = u.load_asset("/Engine/BasicShapes/Sphere")
        surface = bolt_material()
        self.lines = [static_mesh(pool, mesh, origin, "Elektrisches Feld – Lichtbogen")
                      for _ in range(self.SEGMENTS + 2)]
        self.ends = [static_mesh(pool, orb, origin, "Elektrisches Feld – Kontakt am Boden") for _ in range(2)]
        self.contact_light = pool.spawn_actor_from_class(u.PointLight, origin)
        self.contact_light.set_actor_label("Elektrisches Feld – Licht am Bodeneinschlag")
        light = self.contact_light.light_component
        light.set_mobility(u.ComponentMobility.MOVABLE)
        light.set_editor_property("cast_shadows", False)
        light.set_light_color(u.LinearColor(.29, .55, 1., 1.))
        light.set_attenuation_radius(37. * scale)
        light.set_intensity(0.)
        self.core = u.MaterialLibrary.create_dynamic_material_instance(self.lines[0], surface)
        self.fork = u.MaterialLibrary.create_dynamic_material_instance(self.lines[0], surface)
        self.start_glow, self.end_glow = [
            u.MaterialLibrary.create_dynamic_material_instance(end, surface) for end in self.ends
        ]
        for line, color in zip(self.lines, [self.core] * self.SEGMENTS + [self.fork] * 2):
            line.static_mesh_component.set_material(0, color)
        for actor, glow in zip(self.ends, (self.start_glow, self.end_glow)):
            actor.static_mesh_component.set_material(0, glow)
        for actor in (*self.lines, *self.ends):
            actor.set_is_temporarily_hidden_in_editor(True)

    def prepare(self, cycle):
        rng = random.Random(31 + round(self.angle * 77) + 61 * cycle)
        angle = self.angle + rng.uniform(-.31, .31)
        across = u.Vector(math.cos(angle), math.sin(angle), 0)
        tangent = u.Vector(-across.y, across.x, 0)
        center = self.origin + across * (self.radius * rng.uniform(.47, .65)) + u.Vector(0, 0, 3.2 * self.scale)
        span = self.radius * rng.uniform(.54, .79)
        rise = span * rng.uniform(.34, .48)
        points = []
        for index in range(self.SEGMENTS + 1):
            t = index / self.SEGMENTS
            envelope = math.sin(math.pi * t)
            height = envelope * (rise + self.scale * rng.uniform(-4.2, 5.2))
            offset = envelope * (rng.uniform(-7., 7.) * self.scale + span * .12)
            points.append(center + tangent * ((t - .5) * span) + across * offset + u.Vector(0, 0, height))
        self.path = [(start, end, .45 + .22 * math.sin(math.pi * index / self.SEGMENTS),
                      index / self.SEGMENTS, (index + 1) / self.SEGMENTS)
                     for index, (start, end) in enumerate(zip(points, points[1:]))]
        branch_start = points[13]
        branch_kink = branch_start + (tangent * 18. + across * 17. + u.Vector(0, 0, -11.)) * self.scale
        branch_tip = branch_kink + (tangent * 15. + across * 16. + u.Vector(0, 0, -20.)) * self.scale
        self.path.extend(((branch_start, branch_kink, .42, .65, .78), (branch_kink, branch_tip, .29, .78, .93)))
        for actor, point in zip(self.ends, (points[0], points[-1])):
            actor.set_actor_location(point, False, False)
        self.contact_light.set_actor_location(points[-1] + u.Vector(0, 0, 5.) * self.scale, False, False)

    def hide(self):
        if self.visible:
            for actor in (*self.lines, *self.ends):
                actor.set_is_temporarily_hidden_in_editor(True)
            self.contact_light.light_component.set_intensity(0.)
            self.visible = False

    def update(self, elapsed, since_hit, duration):
        cycle, age = divmod(elapsed - self.delay, self.interval)
        if cycle < 0 or age >= self.LIFE or elapsed >= duration:
            self.hide()
            return
        if self.cycle != cycle:
            self.cycle = cycle
            self.prepare(int(cycle))
        self.visible = True
        reveal = min(1., age / self.TRAVEL)
        gain = min(1., age / .028) * (1. - max(0., age - self.TRAVEL) / (self.LIFE - self.TRAVEL)) ** 1.25
        gain *= .47 if since_hit < .20 else 1.
        self.core.set_vector_parameter_value("LightningColor", u.LinearColor(1.8 * gain, 4. * gain, 9.7 * gain, 1.))
        self.fork.set_vector_parameter_value("LightningColor", u.LinearColor(.7 * gain, 1.4 * gain, 5.7 * gain, 1.))
        for line, (start, end, radius, begins, finish) in zip(self.lines, self.path):
            fraction = min(1., (reveal - begins) / (finish - begins))
            visible = fraction > .015 and gain > .035
            line.set_is_temporarily_hidden_in_editor(not visible)
            if visible:
                place_stroke(line, start, (end - start) * fraction, radius * self.scale * (.53 + .47 * gain))
        for actor, glow, contact in zip(self.ends, (self.start_glow, self.end_glow), (0., self.TRAVEL)):
            flare = gain * max(0., 1. - max(0., age - contact - .019) / .145)
            visible = age >= contact and flare > .045
            actor.set_is_temporarily_hidden_in_editor(not visible)
            if visible:
                size = self.scale * (.011 + .016 * flare)
                actor.set_actor_scale3d(u.Vector(size * 1.35, size * 1.35, size))
                glow.set_vector_parameter_value("LightningColor",
                                                u.LinearColor(5.5 * flare, 8. * flare, 15. * flare, 1.))
        contact = max(0., 1. - (age - self.TRAVEL) / .11) if age >= self.TRAVEL else 0.
        self.contact_light.light_component.set_intensity(2.2 * contact * gain * self.scale ** 2)


class ElectricFieldPreview:
    def __init__(self, pool, origin, skill, caster, targets, scale=1., show_stone=False):
        effect = next(effect for effect in skill["effects"] if effect["type"] == "periodicDamage")
        self.cast = skill["castTimeSeconds"]
        self.interval = effect["intervalSeconds"]
        self.first_tick = effect["firstTickAfterSeconds"]
        self.duration = effect["durationSeconds"]
        self.finish = self.cast + self.duration + .25
        self.sample = self.cast + self.first_tick + .106
        self.cast_preview = ElectricCastPreview(pool, origin, caster, self.cast, scale)

        plane = u.load_asset("/Engine/BasicShapes/Plane")
        self.field = static_mesh(pool, plane, origin + u.Vector(0, 0, 2.), "Elektrisches Feld – Bodenentladungen")
        diameter = 2. * skill["attackArea"]["radiusMeters"] * scale
        self.field.set_actor_scale3d(u.Vector(diameter, diameter, 1.))
        radius = diameter * 50.
        self.ground = FieldSurfacePreview(pool, origin, radius, scale, show_stone)
        self.discharges = [FieldTargetDischarge(pool, target, origin, radius, scale) for target in targets]
        self.arcs = (
            GroundArcPreview(pool, origin, radius, scale, -1.02, .43, .75),
            GroundArcPreview(pool, origin, radius, scale, 2.25, .29, .89),
        )
        self.surface = u.MaterialLibrary.create_dynamic_material_instance(self.field, field_material())
        self.surface.set_scalar_parameter_value("Duration", self.duration)
        self.field.static_mesh_component.set_material(0, self.surface)

    def update(self, age):
        self.cast_preview.update(age)
        self.ground.update(age - self.cast, self.duration)
        active = self.cast <= age < self.finish
        self.field.set_is_temporarily_hidden_in_editor(not active)
        if not active:
            for arc in self.arcs:
                arc.hide()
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
        for arc in self.arcs:
            arc.update(field_age, since_hit, self.duration)
        for discharge in self.discharges:
            discharge.update(tick, since_hit)
