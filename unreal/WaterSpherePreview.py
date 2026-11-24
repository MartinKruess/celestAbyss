"""Preview the Healer's crystallized projectile and its impact on the review map."""

import math

import unreal as u

from BuildIceLanceV2 import ASSET_DIR, MATERIAL_NAME


CAST_TIME = .50
FREEZE_TIME = .36
IMPACT_TIME = CAST_TIME + .42
FINISH = IMPACT_TIME + .52
RADIUS = 24.0
DROPLETS = (
    ((-49, -14, 28), 3.0, .000),
    ((-10, 16, 56), 2.4, .012),
    ((37, -12, 45), 2.7, .023),
    ((58, 14, 4), 3.3, .008),
    ((31, -14, -35), 2.2, .030),
    ((-39, 18, -37), 2.6, .017),
)


def build_sphere_mesh(mesh):
    sides = 14
    latitudes = (-1.16, -.77, -.38, 0, .40, .76, 1.16)
    vertices = [u.Vector(0, 0, -RADIUS)]
    for ring, latitude in enumerate(latitudes):
        for side in range(sides):
            azimuth = math.tau * (side + .5 * (ring % 2)) / sides
            radius = RADIUS * (1 + .048 * math.sin(side * 12.1 + ring * 7.3))
            vertices.append(u.Vector(radius * math.cos(latitude) * math.cos(azimuth),
                                     radius * math.cos(latitude) * math.sin(azimuth),
                                     radius * math.sin(latitude)))
    vertices.append(u.Vector(0, 0, RADIUS))

    triangles = []
    top_ring = 1 + (len(latitudes) - 1) * sides
    for side in range(sides):
        other = (side + 1) % sides
        triangles.append(u.IntVector(0, 1 + side, 1 + other))
        for ring in range(len(latitudes) - 1):
            a, b = 1 + ring * sides + side, 1 + ring * sides + other
            triangles.extend((u.IntVector(a, a + sides, b), u.IntVector(b, a + sides, b + sides)))
        triangles.append(u.IntVector(len(vertices) - 1, top_ring + other, top_ring + side))

    buffers = u.GeometryScriptSimpleMeshBuffers()
    buffers.set_editor_property("vertices", vertices)
    buffers.set_editor_property("triangles", triangles)
    buffers.set_editor_property("uv0", [u.Vector2D((v.x + v.y) / (2 * RADIUS), v.z / RADIUS) for v in vertices])
    buffers.set_editor_property("vertex_colors", [u.LinearColor(.65 + .23 * math.sin(i * 2.1),
                                                              .40 + .30 * math.cos(i * 1.3), 0, 1)
                                                 for i in range(len(vertices))])
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh, buffers)
    assert mesh.get_triangle_count() == len(triangles)
    assert u.GeometryScript_MeshQueries.get_is_closed_mesh(mesh)
    u.GeometryScript_Normals.set_per_face_normals(mesh)


class WaterSpherePreview:
    def __init__(self, actors, origin, water_material=None, ice_material=None, shard_material=None):
        self.start = origin + u.Vector(-135, 0, 103)
        self.impact = origin + u.Vector(108, 0, 103)
        self.sphere = actors.spawn_actor_from_class(u.DynamicMeshActor, self.start)
        self.sphere.set_actor_label("Wassersphäre – Kristallkugel")
        component = self.sphere.get_dynamic_mesh_component()
        build_sphere_mesh(component.get_dynamic_mesh())
        ice = u.load_asset(f"{ASSET_DIR}/{MATERIAL_NAME}")
        assert ice
        component.set_material(0, ice_material or ice)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)

        smooth_sphere = u.load_asset("/Engine/BasicShapes/Sphere.Sphere")
        assert smooth_sphere
        water_material = water_material or ice
        self.liquid = actors.spawn_actor_from_class(u.StaticMeshActor, self.start)
        self.liquid.set_actor_label("Wassersphäre – flüssiger Kern")
        liquid = self.liquid.static_mesh_component
        liquid.set_mobility(u.ComponentMobility.MOVABLE)
        liquid.set_static_mesh(smooth_sphere)
        liquid.set_material(0, water_material)
        liquid.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        liquid.set_cast_shadow(False)
        self.build_droplets(actors, smooth_sphere, water_material)
        splinter = u.load_asset("/Game/Combat/VFX/IceVines/SM_IceVines_Splinter")
        assert splinter
        self.fragments = []
        for index in range(12):
            angle = index * math.tau / 12
            fragment = actors.spawn_actor_from_class(u.StaticMeshActor, self.impact)
            fragment.set_actor_label("Wassersphäre – Eissplitter")
            part = fragment.static_mesh_component
            part.set_mobility(u.ComponentMobility.MOVABLE)
            part.set_static_mesh(splinter)
            part.set_material(0, shard_material or ice_material or ice)
            part.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            spread = 95 + 16 * (index % 4)
            velocity = u.Vector(58 + math.cos(angle * 3) * 84, math.cos(angle) * spread,
                                38 + math.sin(angle) * spread)
            self.fragments.append((fragment, velocity, .62 + .23 * (index % 5), angle))

    def build_droplets(self, actors, droplet_mesh, water_material):
        self.droplets = []
        for offset, radius, delay in DROPLETS:
            droplet = actors.spawn_actor_from_class(u.StaticMeshActor, self.start)
            droplet.set_actor_label("Wassersphäre – Wassertropfen")
            part = droplet.static_mesh_component
            part.set_mobility(u.ComponentMobility.MOVABLE)
            part.set_static_mesh(droplet_mesh)
            part.set_material(0, water_material)
            part.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            part.set_cast_shadow(False)
            self.droplets.append((droplet, u.Vector(*offset), radius / 50, delay))

    def update_gathering(self, age):
        for droplet, offset, size, delay in self.droplets:
            progress = (age - delay) / (FREEZE_TIME - delay)
            gathering = 0 < progress < 1
            droplet.set_is_temporarily_hidden_in_editor(not gathering)
            if gathering:
                # Accelerate toward the center and disappear into the growing sphere.
                remaining = 1 - progress ** 1.45
                scale = size * min(1., progress / .18, (1 - progress) / .28)
                droplet.set_actor_location(self.start + offset * remaining, False, False)
                droplet.set_actor_scale3d(u.Vector(scale, scale, scale * 1.13))

    def update(self, age):
        self.update_gathering(age)
        liquid = .025 < age < FREEZE_TIME
        self.liquid.set_is_temporarily_hidden_in_editor(not liquid)
        if liquid:
            scale = RADIUS / 50 * .90 * (age / FREEZE_TIME) ** .65
            self.liquid.set_actor_scale3d(u.Vector(scale, scale, scale * .95))
        frozen = FREEZE_TIME <= age < IMPACT_TIME
        self.sphere.set_is_temporarily_hidden_in_editor(not frozen)
        if frozen:
            travel = max(0., (age - CAST_TIME) / (IMPACT_TIME - CAST_TIME))
            scale = min(1., .90 + .10 * (age - FREEZE_TIME) / (CAST_TIME - FREEZE_TIME))
            self.sphere.set_actor_location(self.start + (self.impact - self.start) * travel, False, False)
            self.sphere.set_actor_scale3d(u.Vector(scale * (1 + .18 * travel), scale, scale))
            moving = max(0., age - CAST_TIME)
            self.sphere.set_actor_rotation(u.Rotator(pitch=moving * 210, yaw=moving * 105, roll=moving * 270), False)

        bursting = IMPACT_TIME <= age < FINISH
        for fragment, velocity, size, angle in self.fragments:
            fragment.set_is_temporarily_hidden_in_editor(not bursting)
            if bursting:
                elapsed = age - IMPACT_TIME
                offset = velocity * (.09 + elapsed) + u.Vector(0, 0, -240 * elapsed ** 2)
                fragment.set_actor_location(self.impact + offset, False, False)
                fragment.set_actor_rotation(u.Rotator(pitch=elapsed * 520, yaw=math.degrees(angle),
                                                      roll=elapsed * 380), False)
                scale = size * min(1., (FINISH - age) / .18)
                fragment.set_actor_scale3d(u.Vector(scale, scale, scale * 1.45))
