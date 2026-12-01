"""Low-lying charged mist and its delayed discharges."""

import math
import random
from bisect import bisect_right

import unreal as u

from ElectricFieldPreview import ElectricCastPreview, TargetDischarge
from RagingStormPreview import (
    STORM_FIELD, bolt_material, custom_expression, expression, material, save_material, static_mesh, vector_parameter,
)


MIST = STORM_FIELD + """
StormField fog;
float3 entry = (float3(SurfaceWS) - float3(CenterWS)) / Extents;
float3 direction = normalize(float3(SurfaceWS) - float3(EyeWS));
float3 ray = direction / Extents;
float3 safeRay = (step(0.0, ray) * 2.0 - 1.0) * max(abs(ray), 0.00001);
float3 exitDistance = (sign(safeRay) - entry) / safeRay;
float travel = min(min(exitDistance.x, min(exitDistance.y, exitDistance.z)), OpaqueDepth - FrontDepth);
if (travel <= 0.0) return 0.0;
const int samples = 44;
float stride = travel / samples;
float alpha = 0.0;
float3 integrated = 0.0;
[loop]
for (int i = 0; i < samples; ++i)
{
    float3 p = entry + ray * (i + 0.5) * stride;
    float r = length(p.xy);
    float3 drifting = p * float3(4.4, 4.4, 2.0) + float3(-Age * 0.66, Age * 0.26, -Age * 0.25);
    float curls = fog.noise(drifting);
    float folds = fog.noise(drifting * 2.14 + float3(7.0, 3.0, -4.0));
    float threads = fog.noise(drifting * 3.9 - float3(13.0, 4.0, 7.0));
    float height = 0.04 + curls * 0.88 - r * r * 0.38;
    float edge = 1.0 - smoothstep(0.72, 1.0, r);
    float layer = (1.0 - smoothstep(height - 0.55, height + 0.12, p.z))
        * smoothstep(-1.04, -0.76, p.z);
    float density = edge * layer * smoothstep(0.25, 0.77, curls * 0.59 + folds * 0.30 + threads * 0.11);
    float contrast = smoothstep(0.22, 0.85, curls * 0.62 + folds * 0.38 + p.z * 0.15);
    float hue = fog.noise(drifting * 0.46 + 18.0);
    float3 dark = float3(0.016, 0.020, 0.047);
    float3 blue = float3(0.054, 0.16, 0.29);
    float3 violet = float3(0.14, 0.073, 0.28);
    float3 shade = lerp(dark, lerp(blue, violet, smoothstep(0.28, 0.72, hue)), contrast);

    // Inside the fog, patches of charge glimmer and disperse with the drifts.
    float pocket = smoothstep(0.64, 0.88, fog.noise(drifting * 1.42 + 32.0));
    float flicker = pow(saturate(sin(Age * (4.3 + hue * 2.0) + hue * 27.0)), 4.0);
    float3 ion = lerp(float3(0.05, 0.29, 0.77), float3(0.29, 0.08, 0.66), hue);
    shade += ion * pocket * (0.50 * flicker + 1.8 * Flash);

    float weight = (1.0 - alpha) * (1.0 - exp(-density * stride * 0.021 * Openness));
    integrated += shade * weight;
    alpha += weight;
    if (alpha > 0.97) break;
}
return float4(integrated / max(alpha, 0.001), alpha);
"""


def mist_material():
    asset, created = material("M_ChargedMistPreview", u.BlendMode.BLEND_TRANSLUCENT)
    edit = u.MaterialEditingLibrary
    if not created:
        opacity = edit.get_material_property_input_node(asset, u.MaterialProperty.MP_OPACITY)
        shader = edit.get_inputs_for_material_expression(asset, opacity)[0]
        if shader.get_editor_property("code") != MIST:
            asset.modify()
            shader.set_editor_property("code", MIST)
            save_material(asset)
        return asset
    sources = (
        ("SurfaceWS", u.MaterialExpressionWorldPosition, {}),
        ("EyeWS", u.MaterialExpressionCameraPositionWS, {}),
        ("CenterWS", u.MaterialExpressionObjectPositionWS, {}),
        ("OpaqueDepth", u.MaterialExpressionSceneDepth, {}),
        ("FrontDepth", u.MaterialExpressionPixelDepth, {}),
        ("Extents", u.MaterialExpressionVectorParameter, {
            "parameter_name": "Extents", "default_value": u.LinearColor(400., 400., 108., 0.)}),
        ("Age", u.MaterialExpressionScalarParameter, {"parameter_name": "Age"}),
        ("Openness", u.MaterialExpressionScalarParameter, {"parameter_name": "Openness", "default_value": 1.}),
        ("Flash", u.MaterialExpressionScalarParameter, {"parameter_name": "Flash"}),
    )
    shader = custom_expression(asset, MIST, u.CustomMaterialOutputType.CMOT_FLOAT4, sources)
    for alpha, prop in ((False, u.MaterialProperty.MP_EMISSIVE_COLOR), (True, u.MaterialProperty.MP_OPACITY)):
        mask = expression(asset, u.MaterialExpressionComponentMask, 150, 150 if alpha else 0,
                          r=not alpha, g=not alpha, b=not alpha, a=alpha)
        assert edit.connect_material_expressions(shader, "", mask, "")
        assert edit.connect_material_property(mask, "", prop)
    save_material(asset)
    return asset


class MistDischarge(TargetDischarge):
    TRAVEL = .06
    LIFETIME = .24
    GROUND_SEGMENTS = 7
    CONTACT_SEGMENTS = 0

    def prepare(self, tick):
        self.hit = tick
        self.path = []
        base = self.target.get_actor_location()
        offset = base - self.center
        distance = math.hypot(offset.x, offset.y)
        if distance > self.radius:
            return
        rng = random.Random(self.seed + 56 + tick * 37)
        angle = (math.atan2(-offset.y, -offset.x) + rng.uniform(-1.3, 1.3)
                 if distance > self.radius * .55 else rng.uniform(-math.pi, math.pi))
        direction = u.Vector(math.cos(angle), math.sin(angle), 0)
        side = u.Vector(-direction.y, direction.x, 0)
        source = base + (direction * rng.uniform(86., 136.) + u.Vector(0, 0, 70.)) * self.scale
        mesh = self.target.skeletal_mesh_component
        contact = mesh.get_socket_location("thigh_l") + direction * (8. * self.scale)
        self.flash.set_actor_location(contact, False, False)
        points = [source]
        for i in range(1, self.GROUND_SEGMENTS):
            part = i / self.GROUND_SEGMENTS
            bend = side * rng.uniform(-17., 17.) + u.Vector(0, 0, rng.uniform(-22., 30.))
            points.append(source + (contact - source) * part + bend * self.scale)
        points.append(contact)
        for i, (start, end) in enumerate(zip(points, points[1:])):
            self.path.append((start, end, .71 + .42 * i / self.GROUND_SEGMENTS,
                              i / self.GROUND_SEGMENTS, (i + 1) / self.GROUND_SEGMENTS))
        fork = points[3] + (side * 27. + u.Vector(0, 0, 20.)) * self.scale
        tip = fork + (side * 17. + u.Vector(0, 0, -23.)) * self.scale
        self.path.extend(((points[3], fork, .52, .43, .58), (fork, tip, .30, .58, .69)))


class MistFilament:
    LIFETIME = .46
    SEGMENT_WIDTHS = (.49, .63, .56, .34)

    def __init__(self, pool, origin, scale, sector, delay, interval):
        self.origin = origin
        self.scale = scale
        self.sector = sector
        self.delay = delay
        self.interval = interval
        self.cycle = None
        self.visible = False
        cylinder = u.load_asset("/Engine/BasicShapes/Cylinder")
        self.segments = [static_mesh(pool, cylinder, origin, "Geladener Nebel – wandernder Blitz")
                         for _ in self.SEGMENT_WIDTHS]
        self.surface = u.MaterialLibrary.create_dynamic_material_instance(self.segments[0], bolt_material())
        for segment in self.segments:
            segment.static_mesh_component.set_material(0, self.surface)
            segment.set_is_temporarily_hidden_in_editor(True)

    def prepare(self, cycle, half):
        rng = random.Random(56 + 331 * self.sector + 37 * cycle)
        angle = self.sector * math.tau / 7. + rng.uniform(-.42, .42)
        radius = rng.uniform(.10, .29) if self.sector == 0 else rng.uniform(.41, .74)
        center = self.origin + u.Vector(math.cos(angle) * radius * half.x,
                                        math.sin(angle) * radius * half.y,
                                        rng.uniform(.28, 1.17) * half.z)
        heading = rng.uniform(-math.pi, math.pi)
        toward = u.Vector(math.cos(heading), math.sin(heading), rng.uniform(-.38, .42))
        across = u.Vector(-toward.y, toward.x, 0)
        span = rng.uniform(48., 76.) * self.scale
        self.drift = toward * (.19 * span) + across * rng.uniform(-.18, .18) * span
        self.tint = rng.choice(((.75, 2.0, 5.2), (1.7, .95, 4.8), (.56, 1.85, 4.5)))
        self.points = tuple(
            center + (toward * along + across * rng.uniform(-.16, .16)
                      + u.Vector(0, 0, rng.uniform(-.10, .10))) * span
            for along in (-.49, -.28, -.02, .22, .49)
        )

    def hide(self):
        if self.visible:
            for segment in self.segments:
                segment.set_is_temporarily_hidden_in_editor(True)
            self.visible = False

    def update(self, elapsed, half, openness, since_pulse):
        cycle, offset = divmod(elapsed - self.delay, self.interval)
        if cycle < 0 or offset >= self.LIFETIME or openness <= .17:
            self.hide()
            return
        if self.cycle != cycle:
            self.cycle = cycle
            self.prepare(int(cycle), half)
        self.visible = True
        phase = offset / self.LIFETIME
        gain = math.sin(math.pi * phase) ** .68 * openness
        if since_pulse < MistDischarge.LIFETIME:
            gain *= .38
        color = u.LinearColor(*(channel * gain for channel in self.tint), 1.)
        self.surface.set_vector_parameter_value("LightningColor", color)
        count = len(self.segments)
        front = min(1., phase * 2.18) * count
        back = (max(0., phase - .24) / .76) ** 1.35 * count
        drift = self.drift * phase
        for index, (actor, width) in enumerate(zip(self.segments, self.SEGMENT_WIDTHS)):
            begins = max(0., back - index)
            ends = min(1., front - index)
            visible = ends - begins > .035 and gain > .06
            actor.set_is_temporarily_hidden_in_editor(not visible)
            if visible:
                start = self.points[index]
                span = self.points[index + 1] - start
                direction = span * (ends - begins)
                actor.set_actor_location(start + span * ((begins + ends) * .5) + drift, False, False)
                actor.set_actor_rotation(u.MathLibrary.make_rot_from_z(direction), False)
                thickness = width * self.scale / 50.
                actor.set_actor_scale3d(u.Vector(thickness, thickness, direction.length() / 100.))


class ChargedMistPreview:
    def __init__(self, pool, origin, skill, caster, targets, scale, rank):
        self.cast = skill["castTimeSeconds"]
        duration_curve = skill["durationScaling"]
        self.duration = duration_curve["base"] + (rank - 1) * duration_curve["perLevel"]
        self.pulses = tuple(phase["offsetSeconds"] for phase in skill["attackExecution"]["hitSequence"]
                            if phase["offsetSeconds"] < self.duration)
        self.finish = self.cast + self.duration
        self.sample = self.cast + self.pulses[0] + .09
        self.cast_preview = ElectricCastPreview(pool, origin, caster, self.cast, scale)
        radius = skill["attackArea"]["radiusMeters"] * 100. * scale
        self.half = u.Vector(radius, radius, 108. * scale)
        cube = u.load_asset("/Engine/BasicShapes/Cube")
        self.mist = static_mesh(pool, cube, origin + u.Vector(0, 0, self.half.z), "Geladener Nebel – Nebelvolumen")
        self.surface = self.mist.static_mesh_component.create_dynamic_material_instance(0, mist_material())
        self.discharges = [MistDischarge(pool, target, origin, radius, scale) for target in targets]
        self.filaments = [MistFilament(pool, origin, scale, sector, delay, interval)
                          for sector, (delay, interval) in enumerate((
                              (.19, .98), (.41, 1.16), (.68, .87), (.31, 1.31),
                              (.56, .84), (.77, 1.04), (.48, .93),
                          ))]

    def update(self, age):
        self.cast_preview.update(age)
        elapsed = age - self.cast
        active = 0. <= elapsed < self.duration
        self.mist.set_is_temporarily_hidden_in_editor(not active)
        if not active:
            for filament in self.filaments:
                filament.hide()
            for discharge in self.discharges:
                discharge.hide()
                discharge.hit = None
            return

        spread = min(1., elapsed / .66)
        spread = 1. - (1. - spread) ** 3
        width = .77 + .23 * spread
        half = u.Vector(self.half.x * width, self.half.y * width, self.half.z)
        self.mist.set_actor_scale3d(half * .02)
        self.surface.set_vector_parameter_value("Extents", vector_parameter(half))
        self.surface.set_scalar_parameter_value("Age", elapsed)
        openness = min(1., .48 + elapsed * 3.2, (self.duration - elapsed) / .56)
        self.surface.set_scalar_parameter_value("Openness", openness)
        pulse = bisect_right(self.pulses, elapsed) - 1
        since_pulse = elapsed - self.pulses[pulse] if pulse >= 0 else float("inf")
        self.surface.set_scalar_parameter_value("Flash", max(0., 1. - since_pulse / .24))
        for filament in self.filaments:
            filament.update(elapsed, half, openness, since_pulse)
        for discharge in self.discharges:
            discharge.update(pulse, since_pulse)
