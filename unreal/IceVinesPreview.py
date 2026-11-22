"""Build and preview the Healer's Ice Vines without gameplay dependencies."""

import math

import unreal as u

from BuildIceLanceV2 import ASSET_DIR as ICE_DIR, MATERIAL_NAME


ASSET_DIR = "/Game/Combat/VFX/IceVines"
HOLD = 2.5  # Representative preview within the existing 1–4 s root duration.
RISE = .48
BREAK = RISE + HOLD
FINISH = BREAK + .62


def tube(vertices, colors, faces, centers, widths, frame_hint=None):
    sides = 5
    start = len(vertices)
    normal = frame_hint
    distance = 0.0
    for i, ((x, y, z), width) in enumerate(zip(centers[:-1], widths)):
        before, after = centers[max(0, i - 1)], centers[i + 1]
        dx, dy, dz = (b - a for a, b in zip(before, after))
        horizontal = math.hypot(dx, dy)
        length = math.hypot(horizontal, dz)
        tangent = u.Vector(dx / length, dy / length, dz / length)
        if frame_hint is None:
            normal = u.Vector(-dy / horizontal, dx / horizontal, 0)
        else:
            # Transport the previous ring across the next tangent. The first
            # ring's reference direction also works for a straight vertical root.
            projection = normal.x * tangent.x + normal.y * tangent.y + normal.z * tangent.z
            normal = normal - tangent * projection
            normal = normal * (1 / normal.length())
            if i:
                distance += math.dist(before, centers[i])
        binormal = u.Vector(tangent.y * normal.z - tangent.z * normal.y,
                            tangent.z * normal.x - tangent.x * normal.z,
                            tangent.x * normal.y - tangent.y * normal.x)
        for side in range(sides):
            twist = distance * .018 if frame_hint is not None else i * .17
            angle = math.tau * side / sides + twist
            a, b = width * math.cos(angle), .72 * width * math.sin(angle)
            vertices.append((u.Vector(x, y, z) + normal * a + binormal * b).to_tuple())
            colors.append(u.LinearColor(.56 + .18 * math.cos(angle), .34 + .25 * (side % 2), 0, 1))
    tip = len(vertices)
    vertices.append(centers[-1])
    colors.append(u.LinearColor(.94, .95, 0, 1))
    for side in range(1, sides - 1):
        faces.append((start, start + side + 1, start + side))
    for i in range(len(widths) - 1):
        for side in range(sides):
            a = start + i * sides + side
            b = start + i * sides + (side + 1) % sides
            faces.extend(((a, b, a + sides), (b, b + sides, a + sides)))
    last = tip - sides
    faces.extend((last + side, last + (side + 1) % sides, tip) for side in range(sides))


def ice_asset(name, material, fragment=False):
    path = f"{ASSET_DIR}/{name}"
    if u.EditorAssetLibrary.does_asset_exist(path):
        return u.load_asset(path)

    vertices, colors, faces = [], [], []
    if fragment:
        tube(vertices, colors, faces, [(0, 0, -5), (1, 0, -1), (0, 1, 4), (2, 0, 10)], [1, 4, 2])
    else:
        centers = [(radius * math.cos(angle), radius * math.sin(angle), height)
                   for radius, angle, height in (
                       (91, 0, -5), (85, .12, 10), (73, .33, 26), (67, .59, 46),
                       (56, .87, 67), (50, 1.19, 88), (42, 1.53, 105), (26, 1.76, 113))]
        tube(vertices, colors, faces, centers, [14, 13, 12, 10, 9, 7, 4])
        for index, length in ((2, 23), (4, 26), (5, 18)):
            x, y, z = centers[index]
            tube(vertices, colors, faces,
                 [(x, y, z), (x * 1.12, y * 1.14 - 2, z + length * .46),
                  (x * 1.25 + 7, y * 1.37 - 5, z + length)], [7, 4])

    buffers = u.GeometryScriptSimpleMeshBuffers()
    buffers.set_editor_property("vertices", [u.Vector(*point) for point in vertices])
    buffers.set_editor_property("triangles", [u.IntVector(a, c, b) for a, b, c in faces])
    buffers.set_editor_property("uv0", [u.Vector2D((x + .3 * z) / 150, (y + .25 * z) / 150)
                                        for x, y, z in vertices])
    buffers.set_editor_property("vertex_colors", colors)
    mesh = u.DynamicMesh()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh, buffers)
    assert mesh.get_triangle_count() == len(faces)
    assert u.GeometryScript_MeshQueries.get_is_closed_mesh(mesh)
    u.GeometryScript_Normals.set_per_face_normals(mesh)
    options = u.GeometryScriptCreateNewStaticMeshAssetOptions()
    options.set_editor_property("enable_collision", False)
    asset, outcome = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh, path, options)
    assert asset and outcome == u.GeometryScriptOutcomePins.SUCCESS
    asset.set_material(0, material)
    assert u.EditorAssetLibrary.save_loaded_asset(asset, False)
    return asset


class IceVinesPreview:
    def __init__(self, actors, origin):
        self.origin = origin
        ice = u.load_asset(f"{ICE_DIR}/{MATERIAL_NAME}")
        assert ice
        vine = ice_asset("SM_IceVines_Thorn", ice)
        fragment = ice_asset("SM_IceVines_Splinter", ice, fragment=True)
        self.vines = []
        for i, (yaw, radius, height) in enumerate((
                (8, 1.04, .91), (84, .96, 1.05), (161, 1.02, .81),
                (229, .87, .93), (301, 1.08, .71))):
            actor = self.spawn(actors, vine, f"Eisranken – Ranke {i + 1}")
            actor.set_actor_rotation(u.Rotator(yaw=yaw), False)
            actor.set_actor_scale3d(u.Vector(radius, radius, height))
            material = actor.static_mesh_component.create_dynamic_material_instance(0)
            material.set_scalar_parameter_value("EmergenceSurfaceZ", origin.z - 2)
            self.vines.append((actor, height, i * .036))
        self.splinters = []
        for i in range(16):
            angle = i * 2.399963
            shard = self.spawn(actors, fragment, f"Eisranken – Splitter {i + 1}")
            shard.static_mesh_component.set_cast_shadow(False)
            self.splinters.append((shard, angle))

    def spawn(self, actors, mesh, label):
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, self.origin)
        actor.set_actor_label(label)
        component = actor.static_mesh_component
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_static_mesh(mesh)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        return actor

    def update(self, age):
        fall = min(1.0, max(0.0, (age - BREAK) / .38))
        for actor, height, delay in self.vines:
            rise = min(1.0, max(0.0, (age - delay) / (RISE - delay)))
            z = -125 * height * (1 - rise + fall)
            actor.set_actor_location(self.origin + u.Vector(0, 0, z), False, False)
            actor.set_is_temporarily_hidden_in_editor(rise == 0 or fall >= 1)

        breaking = age >= BREAK
        burst_age = age - BREAK if breaking else age
        for i, (shard, angle) in enumerate(self.splinters):
            t = burst_age - (i % 5) * .022
            life = .36 + (i % 4) * .052
            active = 0 <= t < life
            shard.set_is_temporarily_hidden_in_editor(not active)
            if active:
                radius = 42 + (i % 4) * 8 + t * (88 if breaking else 50)
                z = (28 + (i % 5) * 11 if breaking else 5) + t * (116 - 220 * t)
                shard.set_actor_location(self.origin + u.Vector(radius * math.cos(angle), radius * math.sin(angle), z),
                                         False, False)
                shard.set_actor_rotation(u.Rotator(pitch=i * 31 + t * 260, yaw=i * 37, roll=t * 160), False)
                shard.set_actor_scale3d(u.Vector(1, 1, 1) * (.55 + (i % 4) * .13) * (1 - .83 * t / life))
