"""Preview the Healer's crystallized projectile and its impact on the review map."""

import math
import random

import unreal as u

from BuildIceLanceV2 import ASSET_DIR, MATERIAL_NAME


CAST_TIME = .50
FREEZE_TIME = .36
IMPACT_TIME = CAST_TIME + .42
FINISH = IMPACT_TIME + .52
RADIUS = 24.0
FLIGHT_STRETCH = .18
BREAK_TIME = .075
DROPLETS = (
    ((-49, -14, 28), 3.0, .000),
    ((-10, 16, 56), 2.4, .012),
    ((37, -12, 45), 2.7, .023),
    ((58, 14, 4), 3.3, .008),
    ((31, -14, -35), 2.2, .030),
    ((-39, 18, -37), 2.6, .017),
)


def build_mesh(mesh, vertices, faces, uv_scale):
    buffers = u.GeometryScriptSimpleMeshBuffers()
    buffers.set_editor_property("vertices", vertices)
    buffers.set_editor_property("triangles", [u.IntVector(a, c, b) for a, b, c in faces])
    buffers.set_editor_property("uv0", [u.Vector2D((v.x + .35 * v.y) / uv_scale,
                                                   (v.z + .48 * v.y) / uv_scale) for v in vertices])
    buffers.set_editor_property("vertex_colors", [u.LinearColor(.65 + .23 * math.sin(i * 2.1),
                                                              .40 + .30 * math.cos(i * 1.3), 0, 1)
                                                 for i in range(len(vertices))])
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh, buffers)
    assert mesh.get_triangle_count() == len(faces)
    assert u.GeometryScript_MeshQueries.get_is_closed_mesh(mesh)


def unit(vector):
    return vector * (1 / vector.length())


def build_sphere_mesh(mesh):
    # Subdivide an icosahedron so the surface has no repeating latitude bands.
    phi = (1 + math.sqrt(5)) / 2
    directions = [unit(u.Vector(*point)) for point in (
        (-1, phi, 0), (1, phi, 0), (-1, -phi, 0), (1, -phi, 0),
        (0, -1, phi), (0, 1, phi), (0, -1, -phi), (0, 1, -phi),
        (phi, 0, -1), (phi, 0, 1), (-phi, 0, -1), (-phi, 0, 1),
    )]
    faces = [
        (0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11),
        (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6), (7, 1, 8),
        (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9),
        (4, 9, 5), (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1),
    ]
    for _ in range(2):
        edges = {}

        def midpoint(first, second):
            edge = tuple(sorted((first, second)))
            if edge not in edges:
                edges[edge] = len(directions)
                directions.append(unit(directions[first] + directions[second]))
            return edges[edge]

        subdivided = []
        for a, b, c in faces:
            ab, bc, ca = midpoint(a, b), midpoint(b, c), midpoint(c, a)
            subdivided.extend(((a, ab, ca), (b, bc, ab), (c, ca, bc), (ab, bc, ca)))
        faces = subdivided

    rng = random.Random(68)
    vertices = []
    for direction in directions:
        jitter = u.Vector(*(rng.uniform(-.043, .043) for _ in range(3)))
        normal = unit(direction + jitter)
        swell = .055 * math.sin(normal.x * 3 + normal.z * 4) + .037 * math.cos(normal.y * 6 - normal.x * 2)
        radius = RADIUS * (1 + swell + rng.uniform(-.021, .021))
        vertices.append(u.Vector(normal.x * radius, normal.y * radius * .95, normal.z * radius * 1.04))
    build_mesh(mesh, vertices, faces, 2 * RADIUS)
    u.GeometryScript_Normals.set_per_vertex_normals(mesh)
    return max(vertex.x for vertex in vertices)


def build_fragment_mesh(mesh, rng, length):
    width = length * rng.uniform(.32, .79)
    thickness = length * rng.uniform(.12, .32)
    outline = ((-.54, -.19), (.03, -.52), (.53, rng.uniform(-.17, .13)), (-.14, .56))
    vertices = [u.Vector(x * length, y * width, thickness * rng.uniform(.30, .70)) for x, y in outline]
    vertices.extend(u.Vector(x * length * .72, y * width * .85, -thickness * rng.uniform(.35, .7))
                    for x, y in outline)
    faces = [(0, 1, 2), (0, 2, 3), (4, 6, 5), (4, 7, 6)]
    for top in range(4):
        other = (top + 1) % 4
        faces.extend(((top, top + 4, other), (other, top + 4, other + 4)))
    build_mesh(mesh, vertices, faces, RADIUS)
    u.GeometryScript_Normals.set_per_face_normals(mesh)


class WaterSpherePreview:
    def __init__(self, actors, origin, water_material=None, ice_material=None, shard_material=None):
        self.start = origin + u.Vector(-135, 0, 103)
        self.impact = origin + u.Vector(108, 0, 103)
        self.sphere = actors.spawn_actor_from_class(u.DynamicMeshActor, self.start)
        self.sphere.set_actor_label("Wassersphäre – Kristallkugel")
        component = self.sphere.get_dynamic_mesh_component()
        self.front = build_sphere_mesh(component.get_dynamic_mesh())
        self.forward = unit(self.impact - self.start)
        self.contact = self.impact + self.forward * (self.front * (1 + FLIGHT_STRETCH))
        ice = u.load_asset(f"{ASSET_DIR}/{MATERIAL_NAME}")
        assert ice
        component.set_material(0, ice_material or ice)
        self.crystal_material = component.create_dynamic_material_instance(0)
        assert self.crystal_material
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
        self.build_fragments(actors, shard_material or ice_material or ice)

    def build_fragments(self, actors, material):
        rng = random.Random(168)
        self.fragments = []
        lengths = (
            19., 16., 14., 11., 9., 8., 7., 6., 5., 5., 4., 4., 3., 3., 2., 2.,
            7., 6., 6., 5., 5., 4.5, 4.5, 4., 4., 3.5, 3.5, 3., 3., 2.5, 2.5, 2.,
        )
        for index, length in enumerate(lengths):
            angle = index * 2.399963 + rng.uniform(-.24, .24)
            lateral = u.Vector(0, math.cos(angle), math.sin(angle))
            fragment = actors.spawn_actor_from_class(u.DynamicMeshActor, self.contact)
            fragment.set_actor_label("Wassersphäre – Eissplitter")
            part = fragment.get_dynamic_mesh_component()
            build_fragment_mesh(part.get_dynamic_mesh(), rng, length)
            part.set_material(0, material)
            part.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            # The front face breaks outward. Larger chips mostly recoil from the contact plane.
            downrange = rng.uniform(-205, -45) if index < 5 else rng.uniform(-230, 46)
            velocity = u.Vector(downrange, 0, 10) + lateral * rng.uniform(96, 192)
            offset = u.Vector(-rng.uniform(0, 8), 0, 0) + lateral * rng.uniform(1, 7)
            direction = u.MathLibrary.make_rot_from_x(velocity)
            spin = u.Rotator(pitch=rng.uniform(-370, 370), yaw=rng.uniform(-290, 290),
                             roll=rng.uniform(-540, 540))
            self.fragments.append((fragment, offset, velocity, direction, spin, rng.uniform(.28, .51)))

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
        elapsed = age - IMPACT_TIME
        frozen = FREEZE_TIME <= age < IMPACT_TIME + BREAK_TIME
        self.sphere.set_is_temporarily_hidden_in_editor(not frozen)
        if frozen:
            travel = min(1., max(0., (age - CAST_TIME) / (IMPACT_TIME - CAST_TIME)))
            scale = min(1., .90 + .10 * (age - FREEZE_TIME) / (CAST_TIME - FREEZE_TIME))
            compression = max(0., elapsed / BREAK_TIME)
            stretch = scale * (1 + FLIGHT_STRETCH * travel) * (1 - .81 * compression)
            width = scale * (1 - .55 * compression)
            location = self.start + (self.impact - self.start) * travel
            if elapsed >= 0:
                location = self.contact - self.forward * (self.front * stretch)
            self.sphere.set_actor_location(location, False, False)
            self.sphere.set_actor_scale3d(u.Vector(stretch, width, width))
            self.crystal_material.set_scalar_parameter_value("IceIntegrity", 1 - compression ** 1.3)
            moving = min(IMPACT_TIME - CAST_TIME, max(0., age - CAST_TIME))
            self.sphere.set_actor_rotation(u.Rotator(roll=moving * 325), False)

        for fragment, offset, velocity, direction, spin, lifespan in self.fragments:
            bursting = 0 <= elapsed < lifespan
            fragment.set_is_temporarily_hidden_in_editor(not bursting)
            if bursting:
                location = self.contact + offset + velocity * elapsed + u.Vector(0, 0, -240 * elapsed ** 2)
                fragment.set_actor_location(location, False, False)
                fragment.set_actor_rotation(u.Rotator(pitch=direction.pitch + spin.pitch * elapsed,
                                                      yaw=direction.yaw + spin.yaw * elapsed,
                                                      roll=direction.roll + spin.roll * (.12 + elapsed)), False)
                scale = min(1., (lifespan - elapsed) / .14)
                fragment.set_actor_scale3d(u.Vector(scale, scale, scale))
