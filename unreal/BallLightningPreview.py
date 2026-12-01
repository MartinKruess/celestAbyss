"""Electric orb and single-impact study for Kugelblitz (69)."""

import math
import random

import unreal as u

from RagingStormPreview import bolt_material, custom_expression, material, save_material, static_mesh
from TargetedLightningPreview import MANNEQUIN, RELEASE_POSE, THROW


ORB = """
float3 surface = (float3(SurfaceWS) - float3(CenterWS)) / OrbRadius;
float3 ray = normalize(float3(SurfaceWS) - float3(CameraWS));
float span = max(0.0, -2.0 * dot(surface, ray));
float3 light = 0.0;
const int samples = 18;
[loop] for (int i = 0; i < samples; ++i)
{
    float3 p = surface + ray * span * ((i + .5) / samples);
    float r = length(p);
    float3 q = p + .08 * sin(p.zxy * 11. + Age * float3(5., -4., 7.));
    float wave = sin(q.x * 17. + q.y * 8. + Age * 6.) * cos(q.z * 16. - q.x * 7. - Age * 4.);
    wave += .48 * sin(q.y * 23. + q.z * 9. - Age * 8.);
    float veins = exp(-17. * abs(wave));
    float hotCore = exp(-r * r * 25.);
    float shell = exp(-abs(r - .82) * 15.);
    light += float3(.015, .08, .28) * (1. - r);
    light += float3(.10, 1.15, 3.60) * veins * (1. - r * .8);
    light += float3(.64, .13, 1.58) * veins * shell * .83;
    light += float3(1.75, 4.0, 5.2) * hotCore;
}
return Gain * span * light / samples;
"""

WIRE = "LightningColor"
ORB_RADIUS = 42.
FLIGHT_SECONDS = .36


def eased_step(start, end, progress):
    amount = max(0., min(1., (progress - start) / (end - start)))
    return amount * amount * (3. - 2. * amount)


def charge_size(progress):
    medium = eased_step(.24, .43, progress)
    large = eased_step(.62, .88, progress)
    return .28 + .32 * medium + .40 * large


def orb_material():
    asset, created = material("M_BallLightningPreview", u.BlendMode.BLEND_ADDITIVE)
    if not created:
        edit = u.MaterialEditingLibrary
        shader = edit.get_material_property_input_node(asset, u.MaterialProperty.MP_EMISSIVE_COLOR)
        if shader.get_editor_property("code") != ORB:
            asset.modify()
            shader.set_editor_property("code", ORB)
            save_material(asset)
        return asset
    sources = (
        ("SurfaceWS", u.MaterialExpressionWorldPosition, {}),
        ("CenterWS", u.MaterialExpressionObjectPositionWS, {}),
        ("CameraWS", u.MaterialExpressionCameraPositionWS, {}),
        ("OrbRadius", u.MaterialExpressionScalarParameter, {"parameter_name": "OrbRadius", "default_value": ORB_RADIUS}),
        ("Age", u.MaterialExpressionScalarParameter, {"parameter_name": "Age"}),
        ("Gain", u.MaterialExpressionScalarParameter, {"parameter_name": "Gain", "default_value": 1.}),
    )
    shader = custom_expression(asset, ORB, u.CustomMaterialOutputType.CMOT_FLOAT3, sources)
    assert u.MaterialEditingLibrary.connect_material_property(shader, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    save_material(asset)
    return asset


class BallLightningPreview:
    def __init__(self, pool, origin, skill, scale=1.):
        self.scale = scale
        self.cast = skill["castTimeSeconds"]
        self.hit = self.cast + FLIGHT_SECONDS
        self.sample = self.cast + FLIGHT_SECONDS * .53
        self.finish = skill["animationDurationSeconds"]
        self.clip = u.load_asset(THROW)
        mesh = u.load_asset(MANNEQUIN)
        assert self.clip and mesh
        self.caster = self.figure(pool, mesh, origin + u.Vector(335, 15, 0) * scale, 90., "Wirker")
        target = self.figure(pool, mesh, origin + u.Vector(-335, 15, 0) * scale, -90., "Ziel")
        self.caster.set_update_animation_in_editor(True)
        self.caster.override_animation_data(self.clip, False, False, 0., 1.)
        assert self.caster.does_socket_exist("index_01_r") and target.does_socket_exist("spine_04")
        self.pose(RELEASE_POSE)
        self.start = self.palm() + u.Vector(-14. * scale, 0, 0)
        self.impact = target.get_socket_location("spine_04") + u.Vector(12. * scale, 0, 0)
        self.contact = self.impact + u.Vector(ORB_RADIUS * scale, 0, 0)

        self.orb = static_mesh(pool, u.load_asset("/Engine/BasicShapes/Sphere"), self.start, "Kugelblitz – Kugel")
        self.surface = self.orb.static_mesh_component.create_dynamic_material_instance(0, orb_material())
        self.arc_materials = []
        self.arcs = []
        cylinder = u.load_asset("/Engine/BasicShapes/Cylinder")
        wire_material = bolt_material()
        rng = random.Random(69)
        for index in range(5):
            tint = u.MaterialLibrary.create_dynamic_material_instance(self.orb, wire_material)
            hue = u.LinearColor(.29, 1.68, 5.0, 1.) if index < 2 else u.LinearColor(1.02, .31, 4.8, 1.)
            self.arc_materials.append((tint, hue))
            rotation = u.Rotator(pitch=32. + index * 36., yaw=index * 40., roll=index * 57.)
            axes = (u.MathLibrary.get_forward_vector(rotation), u.MathLibrary.get_right_vector(rotation),
                    u.MathLibrary.get_up_vector(rotation))
            nodes = [(rng.uniform(-.13, .13), rng.uniform(.91, 1.13)) for _ in range(13)]
            segments = []
            for _ in range(len(nodes) - 1):
                part = static_mesh(pool, cylinder, self.start, "Kugelblitz – Entladung")
                part.static_mesh_component.set_material(0, tint)
                segments.append(part)
            self.arcs.append((axes, nodes, segments))

        self.light = pool.spawn_actor_from_class(u.PointLight, self.start)
        self.light.set_actor_label("Kugelblitz – blaues Licht")
        component = self.light.light_component
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_editor_property("cast_shadows", False)
        component.set_light_color(u.LinearColor(.10, .43, 1., 1.))
        component.set_attenuation_radius(160. * scale)
        self.update(self.cast * .5)
        self.update(0.)

    def figure(self, pool, mesh, at, yaw, label):
        actor = pool.spawn_actor_from_class(u.SkeletalMeshActor, at, u.Rotator(yaw=yaw))
        actor.set_actor_label(f"Kugelblitz – {label}")
        actor.set_actor_scale3d(u.Vector(self.scale, self.scale, self.scale))
        component = actor.skeletal_mesh_component
        component.set_skeletal_mesh_asset(mesh)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        return component

    def pose(self, at):
        u.CelestBreathingEditorLibrary.preview_animation_pose(self.caster, self.clip, at)

    def palm(self):
        wrist = self.caster.get_socket_location("hand_r")
        fingers = self.caster.get_socket_location("index_01_r")
        return wrist + (fingers - wrist) * .85

    def update_orb(self, position, radius, gain, age):
        visible = gain > .005
        self.orb.set_is_temporarily_hidden_in_editor(not visible)
        self.light.set_actor_location(position, False, False)
        self.light.light_component.set_intensity(19. * gain * self.scale ** 2)
        if visible:
            self.orb.set_actor_location(position, False, False)
            size = radius / 50.
            self.orb.set_actor_scale3d(u.Vector(size, size, size))
            self.surface.set_scalar_parameter_value("OrbRadius", radius)
            self.surface.set_scalar_parameter_value("Age", age)
            self.surface.set_scalar_parameter_value("Gain", gain)

        for index, ((forward, right, up), nodes, segments) in enumerate(self.arcs):
            for part in segments:
                part.set_is_temporarily_hidden_in_editor(not visible)
            if not visible:
                continue
            tint, hue = self.arc_materials[index]
            glow = gain * (.38 + .29 * math.sin(age * 19. + index * 2.3) ** 2)
            tint.set_vector_parameter_value(WIRE, u.LinearColor(hue.r * glow, hue.g * glow, hue.b * glow, 1.))
            points = []
            for step, (jitter, radial) in enumerate(nodes):
                angle = step * (.21 + .019 * index) + age * (2.9 + .55 * index) + index * 1.9
                direction = forward * math.cos(angle) + right * math.sin(angle) + up * jitter
                points.append(position + direction * (radius * radial))
            for step, (part, first, last) in enumerate(zip(segments, points, points[1:])):
                direction = last - first
                part.set_actor_location((first + last) * .5, False, False)
                part.set_actor_rotation(u.MathLibrary.make_rot_from_z(direction), False)
                taper = .50 + .50 * math.sin(math.pi * (step + .5) / len(segments))
                width = radius * .014 * taper / 50.
                part.set_actor_scale3d(u.Vector(width, width, direction.length() / 100.))

    def update(self, age):
        charge = min(1., age / self.cast)
        recovery = max(0., min(1., (age - self.cast) / (self.finish - self.cast)))
        self.pose(RELEASE_POSE * charge + (self.clip.get_play_length() - RELEASE_POSE) * recovery)
        full = ORB_RADIUS * self.scale
        if age < self.cast:
            size = charge_size(charge)
            gain = eased_step(0., .09, charge) * (.44 + .56 * size)
            self.update_orb(self.palm() + u.Vector(-14. * self.scale * charge, 0, 0),
                            full * size, gain, age)
        elif age < self.hit:
            progress = (age - self.cast) / FLIGHT_SECONDS
            position = self.start + (self.contact - self.start) * progress
            position += u.Vector(0, 0, 22. * self.scale * math.sin(math.pi * progress))
            self.update_orb(position, full, 1., age)
        else:
            progress = min(1., (age - self.hit) / .16)
            center = self.contact + (self.impact - self.contact) * min(1., progress * 3.)
            self.update_orb(center, full * (1. + progress * 1.06), 1.45 * (1. - progress) ** 2, age)
