"""Editor-only Luminus (231) flight study with a target across a five-metre corridor."""

from bisect import bisect_left
from math import sin, sqrt, tau

import unreal as u

from BuildFaithWingsPreviewAssets import MATERIAL as FAITH_WING_MATERIAL


SEARCH_RADIUS = 300.
FLIGHT_SPEED = 490.  # cm/s, slightly above the unmodified 450 cm/s walk
BANK_DEGREES = 20.
GOLD = u.LinearColor(2.9, 1.26, .24, 1.)
FILAMENT = "/Game/Combat/Projectiles/Arrow/SkillEffects/M_ArrowFilament"
V = u.Vector


def ease(alpha):
    alpha = max(0., min(1., alpha))
    return alpha * alpha * (3. - 2. * alpha)


def loft(sections):
    vertices = [point for section in sections for point in section]
    triangles = []
    for i in range(0, len(vertices) - 4, 4):
        for j in range(4):
            a, b = i + j, i + (j + 1) % 4
            triangles.extend((u.IntVector(a, b, a + 4), u.IntVector(b, b + 4, a + 4)))
    last = len(vertices) - 4
    triangles.extend((u.IntVector(0, 2, 1), u.IntVector(0, 3, 2),
                      u.IntVector(last, last + 1, last + 2), u.IntVector(last, last + 2, last + 3)))
    return vertices, triangles


def wing_sections(side, rows):
    for span, front, back, height, thickness in rows:
        middle = (front + back) / 2.
        section = [V(front, side * span, height), V(middle, side * span, height + thickness),
                   V(back, side * span, height), V(middle, side * span, height - thickness * .55)]
        yield section if side > 0 else section[::-1]


def feather_uvs(side):
    # Sample the layered flight feathers on the left half of the Faith Wings
    # atlas. Follow the feather bend along the swallow's existing swept wing.
    rows = ((395, 182, 333), (344, 149, 318), (280, 118, 304),
            (211, 105, 272), (148, 92, 227), (77, 65, 150))
    for x, front, back in rows:
        middle = (front + back) / 2.
        section = [u.Vector2D((x - 1.) / 510., y / 512.) for y in (front, middle, back, middle)]
        yield from section if side > 0 else section[::-1]


def body_sections():
    body = loft([[V(x, width, 0), V(x, 0, height), V(x, -width, 0), V(x, 0, -height)]
                 for x, width, height in ((-13, .5, .7), (-8, 2.7, 2.2), (1, 3.7, 3.4),
                                          (7, 2.6, 2.9), (11, 1.6, 1.7), (16, .14, .18))])
    tail = ((0, -7, -15, .2, .55), (3, -10, -19, .1, .6),
            (6, -14, -25, -.65, .4), (9, -28.5, -29, -1.6, .13))
    return [body, *(loft(wing_sections(side, tail)) for side in (-1, 1))]


def wing_geometry(side):
    rows = ((0, 4, -8, 0, .85), (7, 9, -9, 1.2, 1.24),
            (16, 8, -9, 2.3, 1.08), (25, 3, -8, 2.8, .69),
            (33, -6, -12, 2.4, .39), (41, -17, -17.5, 1.4, .12))
    return [loft(wing_sections(side, rows))], list(feather_uvs(side))


def fill_mesh(mesh, sections, uv=None):
    for vertices, triangles in sections:
        buffers = u.GeometryScriptSimpleMeshBuffers()
        buffers.set_editor_property("vertices", vertices)
        buffers.set_editor_property("triangles", triangles)
        if uv is not None:
            assert len(uv) == len(vertices)
        buffers.set_editor_property("uv0", uv if uv is not None else
                                    [u.Vector2D((v.x + 30.) / 46., (v.y + 10.) / 20.) for v in vertices])
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh, buffers)
    u.GeometryScript_Normals.set_per_face_normals(mesh)


def build_runtime_meshes():
    folder = "/Game/Combat/VFX/LightmageSkills"
    for name, material, sections, uv in (
        ("SM_LuminosBody", FILAMENT, body_sections(), None),
        ("SM_LuminosLeft", FAITH_WING_MATERIAL, *wing_geometry(-1)),
        ("SM_LuminosRight", FAITH_WING_MATERIAL, *wing_geometry(1)),
    ):
        path = f"{folder}/{name}"
        if u.EditorAssetLibrary.does_asset_exist(path):
            continue
        mesh = u.DynamicMesh()
        fill_mesh(mesh, sections, uv)
        options = u.GeometryScriptCreateNewStaticMeshAssetOptions()
        options.enable_collision = False
        asset, result = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh, path, options)
        assert asset and result == u.GeometryScriptOutcomePins.SUCCESS
        asset.set_material(0, u.load_asset(material))
        assert u.EditorAssetLibrary.save_loaded_asset(asset)


class LuminosFlight:
    def __init__(self, side=-1):
        self.side = side
        self.launch = V(-260, -side * 143, 123)
        self.contact = V(34, side * 147, 116)
        # Intersect the forward flight line with the target's 3D search sphere.
        lateral = self.contact - V(self.contact.x, self.launch.y, self.launch.z)
        forward = sqrt(SEARCH_RADIUS ** 2 - lateral.length_squared())
        self.detection = V(self.contact.x - forward, self.launch.y, self.launch.z)
        self.straight_seconds = (self.detection.x - self.launch.x) / FLIGHT_SPEED
        self.control_a = self.detection + V(174, 0, 0)
        self.control_b = self.contact + V(114, -side * 81, 12)
        self.curve_distances = [0.]
        previous = self.detection
        for i in range(1, 65):
            point, _ = self.curve(i / 64.)
            self.curve_distances.append(self.curve_distances[-1] + (point - previous).length())
            previous = point
        self.turn_seconds = self.curve_distances[-1] / FLIGHT_SPEED
        self.hit = self.straight_seconds + self.turn_seconds

    def curve(self, t):
        s = 1. - t
        a, b, c, d = self.detection, self.control_a, self.control_b, self.contact
        point = a * (s ** 3) + b * (3 * s * s * t) + c * (3 * s * t * t) + d * (t ** 3)
        tangent = (b - a) * (s * s) + (c - b) * (2 * s * t) + (d - c) * (t * t)
        return point, tangent

    def pose(self, elapsed):
        if elapsed < self.straight_seconds:
            point = self.launch + V(FLIGHT_SPEED * elapsed, 0, 0)
            cycle = elapsed / self.straight_seconds
            flap = 32. * sin(3. * tau * cycle) * ease((1. - cycle) / .21)
            return point, V(1, 0, 0), 0., flap

        distance = min(self.curve_distances[-1], (elapsed - self.straight_seconds) * FLIGHT_SPEED)
        i = max(1, bisect_left(self.curve_distances, distance))
        start, end = self.curve_distances[i - 1:i + 1]
        t = (i - 1 + (distance - start) / (end - start)) / 64.
        point, tangent = self.curve(t)
        bank = self.side * BANK_DEGREES * ease(t / .24) * ease((1. - t) / .27)
        return point, tangent, bank, 0.


class LuminosPreview:
    def __init__(self, actors, origin, skill):
        self.origin = origin
        self.cast = skill["castTimeSeconds"]
        self.flight = LuminosFlight()
        self.finish = self.cast + self.flight.hit + .28
        self.sample = self.cast + self.flight.straight_seconds + self.flight.turn_seconds * .44

        model = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
        target = self.flight.contact + V(-15, self.flight.side * 28, -self.flight.contact.z)
        caster = V(-274, self.flight.launch.y, 0)
        for label, offset, yaw in (("Wirker", caster, -90), ("Ziel", target, 65)):
            figure = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin + offset, u.Rotator(yaw=yaw))
            figure.set_actor_label(f"Luminus – {label}")
            figure.skeletal_mesh_component.set_skeletal_mesh_asset(model)
            figure.skeletal_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)

        light = actors.spawn_actor_from_class(u.PointLight, origin + self.flight.launch)
        light.set_actor_label("Luminus – mitfliegendes Licht")
        self.lamp = light.get_component_by_class(u.PointLightComponent)
        self.lamp.set_mobility(u.ComponentMobility.MOVABLE)
        self.lamp.set_cast_shadows(False)
        self.lamp.set_attenuation_radius(260.)
        self.lamp.set_light_color(u.LinearColor(1., .67, .3, 1.))
        self.lamp.set_intensity(0.)
        self.light_actor = light

        material = u.load_asset(FILAMENT)
        assert material and model
        self.body = self.mesh(actors, "Körper und Schwalbenschwanz", material, body_sections())
        feather_material = u.load_asset(FAITH_WING_MATERIAL)
        assert feather_material, FAITH_WING_MATERIAL
        self.wings = [self.mesh(actors, f"Flügel {label}", feather_material, *wing_geometry(side))
                      for side, label in ((-1, "links"), (1, "rechts"))]

    def mesh(self, actors, label, material, sections, uv=None):
        actor = actors.spawn_actor_from_class(u.DynamicMeshActor, self.origin)
        actor.set_actor_label(f"Luminus – {label}")
        component = actor.get_dynamic_mesh_component()
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        fill_mesh(component.get_dynamic_mesh(), sections, uv)
        tint = u.MaterialLibrary.create_dynamic_material_instance(actor, material)
        assert tint
        component.set_material(0, tint)
        actor.set_is_temporarily_hidden_in_editor(True)
        return actor, tint

    def update(self, age):
        elapsed = age - self.cast
        point, heading, bank, flap = self.flight.pose(max(0., elapsed))
        fade = ease((elapsed + .15) / .15) * (1. - ease((elapsed - self.flight.hit) / .24))
        rot = u.MathLibrary.make_rot_from_x(heading)
        at = self.origin + point
        for (actor, tint), side in zip((self.body, *self.wings), (0, -1, 1)):
            rotation = u.Rotator(pitch=rot.pitch, yaw=rot.yaw, roll=bank - side * flap)
            # Extending each wing from the body centre keeps both roots joined during a bank.
            actor.set_actor_location_and_rotation(at, rotation, False, True)
            actor.set_is_temporarily_hidden_in_editor(fade <= 0.)
            if side:
                tint.set_scalar_parameter_value("Brightness", .78 * fade)
            else:
                tint.set_vector_parameter_value("Tint", u.LinearColor(GOLD.r * fade, GOLD.g * fade, GOLD.b * fade, fade))
        self.light_actor.set_actor_location(at, False, True)
        self.lamp.set_intensity(14. * fade * fade)


if __name__ == "__main__":
    build_runtime_meshes()
