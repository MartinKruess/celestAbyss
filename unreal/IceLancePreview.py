"""Build the shared ice surface and preview the Ice Lance eruption in Unreal."""
import math
import random
from pathlib import Path

import unreal as u


MATERIAL_DIR = "/Game/Materials/Surfaces/Ice"
SHARD_DIR = "/Game/Combat/VFX/Ice"
LENGTH_CM = 300.0
SECONDARY_START_CM = 250.0
ANGLE_DEGREES = 60.0
GROW_SECONDS = 0.28
HOLD_SECONDS = 1.5
BREAK_SECONDS = 0.56
MAX_PARTICLE_DELAY = .09
IDLE_LIGHT = .17

MEL = u.MaterialEditingLibrary


def ice_material(rebuild):
    path = MATERIAL_DIR + "/M_Ice"
    material = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else None
    if material and not rebuild:
        return material
    if material:
        MEL.delete_all_material_expressions(material)
    else:
        tools = u.AssetToolsHelpers.get_asset_tools()
        material = tools.create_asset("M_Ice", MATERIAL_DIR, u.Material, u.MaterialFactoryNew())
    assert material
    sources = {}
    for name, color in (("IceTint", (.058, .41, .70, 1)), ("CoreTint", (.013, .09, .29, 1)),
                        ("FrostTint", (.51, .83, .98, 1))):
        node = MEL.create_material_expression(material, u.MaterialExpressionVectorParameter, -800, len(sources) * 110)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", u.LinearColor(*color))
        sources[name] = (node, "RGB")
    for name, value in (("DetailScale", .024), ("FrostAmount", .32), ("SmoothIceRoughness", .20),
                        ("FrostRoughness", .42),
                        ("EdgeLight", IDLE_LIGHT), ("MeshThicknessWeight", 0.0)):
        node = MEL.create_material_expression(material, u.MaterialExpressionScalarParameter, -800, len(sources) * 110)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", value)
        sources[name] = (node, "")
    for name, kind in (("PositionWS", u.MaterialExpressionWorldPosition), ("Edge", u.MaterialExpressionFresnel),
                       ("MeshUV", u.MaterialExpressionTextureCoordinate)):
        sources[name] = (MEL.create_material_expression(material, kind, -800, len(sources) * 110), "")
    surface = MEL.create_material_expression(material, u.MaterialExpressionCustom, -270, 15)
    surface.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT4)
    inputs = []
    for name in sources:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        inputs.append(pin)
    surface.set_editor_property("inputs", inputs)
    surface.set_editor_property("code", """
float3 p = PositionWS * DetailScale;
float warp = sin(dot(p, float3(.53, -.88, .71)));
float haze = .5 + .5 * sin(dot(p, float3(1.91, .77, -1.14)) + 1.4 * warp);
float flecks = .5 + .5 * sin(dot(p, float3(12.6, -14.7, 9.3)) + haze * 4);
float cloud = smoothstep(.53, .92, haze) * lerp(.42, 1, flecks);

// MeshUV.x can carry authored thickness. Ordinary meshes and terrain use the view-edge fallback.
float viewRim = saturate((Edge - .04) / .96);
float thickness = lerp(.7, saturate(MeshUV.x), MeshThicknessWeight);
float core = smoothstep(.26, .96, thickness) * (1 - viewRim);
float thinEdge = MeshThicknessWeight * (1 - smoothstep(.02, .43, thickness));
float frost = saturate(max(viewRim * .87, thinEdge * .76) + cloud * FrostAmount * .58);
float3 color = lerp(IceTint, CoreTint, core) * lerp(.89, 1.05, haze);
return float4(lerp(color, FrostTint, frost), lerp(SmoothIceRoughness, FrostRoughness, frost));
""")
    for name, (node, output) in sources.items():
        assert MEL.connect_material_expressions(node, output, surface, name)
    for alpha in (False, True):
        channel = MEL.create_material_expression(material, u.MaterialExpressionComponentMask, 150, 150 if alpha else 0)
        for name in ("r", "g", "b", "a"):
            channel.set_editor_property(name, (name == "a") == alpha)
        assert MEL.connect_material_expressions(surface, "", channel, "")
        assert MEL.connect_material_property(channel, "", u.MaterialProperty.MP_ROUGHNESS if alpha else
                                             u.MaterialProperty.MP_BASE_COLOR)
        if not alpha:
            # A little light through the frozen body, while keeping a solid world surface.
            add_light = MEL.create_material_expression(material, u.MaterialExpressionMultiply, 360, 10)
            assert MEL.connect_material_expressions(channel, "", add_light, "A")
            assert MEL.connect_material_expressions(sources["EdgeLight"][0], "", add_light, "B")
            assert MEL.connect_material_property(add_light, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(material)
    assert u.EditorAssetLibrary.save_loaded_asset(material, False)
    return material


def crystal_material(parent):
    name = "MI_IceLance"
    path = SHARD_DIR + "/" + name
    if u.EditorAssetLibrary.does_asset_exist(path):
        instance = u.load_asset(path)
    else:
        tools = u.AssetToolsHelpers.get_asset_tools()
        instance = tools.create_asset(name, SHARD_DIR, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    assert instance
    if instance.get_editor_property("parent") != parent:
        MEL.set_material_instance_parent(instance, parent)
    MEL.update_material_instance(instance)
    overrides = (("MeshThicknessWeight", 1.0), ("SmoothIceRoughness", .13), ("FrostRoughness", .24))
    for parameter, value in overrides:
        MEL.set_material_instance_scalar_parameter_value(instance, parameter, value)
    MEL.update_material_instance(instance)
    for parameter, value in overrides:
        assert math.isclose(MEL.get_material_instance_scalar_parameter_value(instance, parameter), value, abs_tol=1e-5)
    assert u.EditorAssetLibrary.save_loaded_asset(instance, False)
    return instance


def face_normal(a, b, c):
    ab, ac = b - a, c - a
    return u.Vector(ab.y * ac.z - ab.z * ac.y,
                    ab.z * ac.x - ab.x * ac.z,
                    ab.x * ac.y - ab.y * ac.x).normal()


def fracture_face(vertices, uvs, face, offsets):
    # Keep the original perimeter watertight. The tilted fracture and its
    # steep bevels share positions but receive distinct normals on export.
    points = [vertices[index - 1] for index in face]
    normals_offset = face_normal(*points)
    center = (points[0] + points[1] + points[2]) / 3
    uv_center = tuple(sum(uvs[index - 1][channel] for index in face) / 3 for channel in (0, 1))
    inset = []
    for index, point, (retained, depth) in zip(face, points, offsets):
        inset.append(len(vertices) + 1)
        vertices.append(center + (point - center) * retained + normals_offset * depth)
        uvs.append(tuple(core + (uvs[index - 1][channel] - core) * retained
                         for channel, core in enumerate(uv_center)))
    bevels = []
    for corner, outer in enumerate(face):
        next_corner = (corner + 1) % 3
        bevels.extend(((outer, face[next_corner], inset[next_corner]),
                       (outer, inset[next_corner], inset[corner])))
    return [*bevels, tuple(inset)]


def ice_shard(root, material, rebuild):
    path = SHARD_DIR + "/SM_IceLanceShard"
    if not rebuild and u.EditorAssetLibrary.does_asset_exist(path):
        return u.load_asset(path)
    # Width, depth and centre offset in centimetres. A narrow neck and an
    # asymmetric upper shoulder give the blade a chipped spear silhouette.
    rings = ((0, 33, 22, -2), (18, 39, 28, -6), (38, 29, 25, 1),
             (56, 20, 16, 4), (69, 33, 24, -8), (78, 24, 15, -4))
    # X/Y profiles walk counterclockwise. Depth runs across each broad face
    # from the thin side ridges to the thick spine, and is baked into UV0.x.
    profile = ((1, 0, .05), (.62, .57, .43), (.04, 1, 1.0), (-.65, .55, .46),
               (-1, 0, .04), (-.66, -.50, .43), (-.06, -1, .98), (.65, -.51, .47))
    height_offsets = (1, -2, -1, 3, 2, -3, 2, 0)
    shoulder_offsets = (-3, -1, 0, 3, 5, 2, -2, -5)
    sides = len(profile)
    obj = ["o SM_IceLanceShard", "s off"]
    vertices = []
    uvs = []
    for z, width, depth, offset in rings:
        for index, (x, y, thickness) in enumerate(profile):
            vertical_offset = (shoulder_offsets if z == 69 else height_offsets)[index]
            height = z + vertical_offset if z else 0
            point = u.Vector(offset + x * width, y * depth, height)
            vertices.append(point)
            uvs.append((thickness * depth / 28, (height + point.y * .38 + 12) / 115))
    vertices.append(u.Vector(0, 0, 100))
    uvs.append((.004, 112 / 115))
    # A few uneven cuts around the base, mid-body and shoulder. Positive
    # offsets make raised cleavage planes, negative offsets chip into the ice.
    cuts = {
        (0, 1, 0): ((.83, 1.8), (.76, 3.2), (.71, -1.0)),
        (0, 6, 1): ((.63, 2.5), (.84, 1.8), (.69, -1.7)),
        (1, 5, 1): ((.81, -1.5), (.75, -3.4), (.70, .7)),
        (2, 2, 0): ((.77, .8), (.81, 2.3), (.72, -1.8)),
        (2, 6, 0): ((.84, -1.6), (.67, -3.4), (.72, -.3)),
        (3, 0, 1): ((.76, 1.9), (.66, -.5), (.86, 3.0)),
        (4, 1, 1): ((.82, -.7), (.77, -2.8), (.63, .4)),
        (4, 6, 0): ((.72, 1.2), (.86, 3.0), (.70, -1.5)),
    }
    faces = [tuple(range(sides, 0, -1))]
    for band in range(len(rings) - 1):
        for i in range(sides):
            a, b = band * sides + i + 1, band * sides + (i + 1) % sides + 1
            for triangle, face in enumerate(((a, b, a + sides), (b, b + sides, a + sides))):
                cut = cuts.get((band, i, triangle))
                faces.extend(fracture_face(vertices, uvs, face, cut) if cut else [face])
    last = (len(rings) - 1) * sides + 1
    for i in range(sides):
        faces.append((last + i, last + (i + 1) % sides, last + sides))
    obj.extend(f"v {point.x:.5f} {point.y:.5f} {point.z:.5f}" for point in vertices)
    obj.extend(f"vt {across:.5f} {along:.5f}" for across, along in uvs)
    for face in faces:
        normal = face_normal(*(vertices[index - 1] for index in face[:3]))
        obj.append(f"vn {normal.x:.6f} {normal.y:.6f} {normal.z:.6f}")
    for normal_index, face in enumerate(faces, 1):
        obj.append("f " + " ".join(f"{index}/{index}/{normal_index}" for index in face))
    source = root / "tmp/healer-effect-review/SM_IceLanceShard.obj"
    source.parent.mkdir(parents=True, exist_ok=True)
    source.write_text("\n".join(obj) + "\n", encoding="ascii")
    options = u.FbxImportUI()
    options.automated_import_should_detect_type = False
    options.import_as_skeletal = False
    options.import_mesh = True
    options.import_materials = False
    options.import_textures = False
    options.mesh_type_to_import = u.FBXImportType.FBXIT_STATIC_MESH
    options.static_mesh_import_data.combine_meshes = True
    options.static_mesh_import_data.auto_generate_collision = False
    task = u.AssetImportTask()
    task.filename = str(source)
    task.destination_path = SHARD_DIR
    task.automated = True
    task.replace_existing = rebuild
    task.replace_existing_settings = rebuild
    task.options = options
    task.factory = u.FbxFactory()
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    assert task.imported_object_paths, "Ice shard import did not produce an asset"
    mesh = u.load_asset(path)
    assert isinstance(mesh, u.StaticMesh)
    mesh.set_material(0, crystal_material(material))
    assert u.EditorAssetLibrary.save_loaded_asset(mesh, False)
    return mesh


def axis_at(angle, yaw=0):
    angle = math.radians(angle)
    yaw = math.radians(yaw)
    return u.Vector(math.cos(angle) * math.cos(yaw), math.cos(angle) * math.sin(yaw), math.sin(angle))


def mesh_actor(actors, mesh, position):
    actor = actors.spawn_actor_from_class(u.StaticMeshActor, position)
    component = actor.static_mesh_component
    component.set_mobility(u.ComponentMobility.MOVABLE)
    component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    component.set_static_mesh(mesh)
    return actor


class IceLancePreview:
    break_at = GROW_SECONDS + HOLD_SECONDS
    active_seconds = break_at + BREAK_SECONDS + MAX_PARTICLE_DELAY

    def __init__(self, root, actors, origin, rebuild_material=False, rebuild_shard=False):
        material = ice_material(rebuild_material)
        shard = ice_shard(root, material, rebuild_shard)
        box = shard.get_bounds()
        assert abs(box.origin.z - box.box_extent.z) < 1 and abs(2 * box.box_extent.z - 100) < 1, box
        self.base = origin + u.Vector(-68, 0, -8)
        # Point sideways across the review camera, so the ground angle reads in silhouette.
        self.axis = axis_at(ANGLE_DEGREES, 180)
        self.main = mesh_actor(actors, shard, self.base)
        self.main.set_actor_label("Eislanze")
        self.main.set_actor_rotation(u.MathLibrary.make_rot_from_z(self.axis), False)
        self.tips = []
        self.crystal_light = [self.main.static_mesh_component.create_dynamic_material_instance(0)]
        # Keep taller flank crystals close to the main blade and low shards at the edge.
        for x, y, angle, yaw, length, width in (
            (-28, 23, 61, 163, 170, .61), (16, -14, 66, 218, 120, .57),
            (35, 14, 58, 155, 86, .53), (58, -23, 44, 185, 64, .41),
            (-53, -20, 48, 206, 82, .47), (-25, 45, 74, 125, 79, .47),
            (4, -44, 43, 267, 49, .33), (53, 27, 63, 70, 57, .35),
            (-41, -34, 37, 203, 31, .26), (22, -40, 34, 315, 34, .38),
            (-56, 23, 36, 133, 43, .33), (49, 7, 31, 56, 27, .33),
        ):
            offset = u.Vector(x, y, -12 * width)
            piece = mesh_actor(actors, shard, self.base + offset)
            piece.set_actor_rotation(u.MathLibrary.make_rot_from_z(axis_at(angle, yaw)), False)
            self.tips.append((piece, length, width))
            self.crystal_light.append(piece.static_mesh_component.create_dynamic_material_instance(0))
        rng = random.Random(29)
        self.fragments = []
        for index in range(40):
            eruption = index < 16
            direction = u.Vector(rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(.18, 1)).normal()
            fragment = mesh_actor(actors, shard, self.base)
            fragment.set_actor_rotation(u.MathLibrary.make_rot_from_z(direction), False)
            offset = u.Vector(rng.uniform(-42, 51), rng.uniform(-38, 38), 12)
            if not eruption:
                offset += self.axis * rng.uniform(10, 283)
            speed = rng.uniform(125, 370)
            size = rng.uniform(.018, .12 if eruption else .24)
            fragment.static_mesh_component.set_cast_shadow(False)
            delay = rng.uniform(0, MAX_PARTICLE_DELAY)
            self.fragments.append((fragment, offset, direction * speed, size, eruption, delay))
        fog = u.load_asset("/Game/Combat/Healing/Drafts/M_HealingFog_Draft")
        plane = u.load_asset("/Engine/BasicShapes/Plane.Plane")
        assert fog and plane
        self.mist = []
        for index in range(12):
            puff = mesh_actor(actors, plane, self.base)
            puff.static_mesh_component.set_cast_shadow(False)
            puff.static_mesh_component.set_material(0, fog)
            mid = puff.static_mesh_component.create_dynamic_material_instance(0)
            mid.set_vector_parameter_value("Tint", u.LinearColor(.25, .64, .94, 1))
            direction = u.Vector(rng.uniform(-1, 1), rng.uniform(-1, 1), 0).normal()
            self.mist.append((puff, mid, direction, rng.uniform(.65, 1.2), index % 3 * .035))

    def update(self, age, camera):
        fraction = min(1, age / GROW_SECONDS)
        length = LENGTH_CM * (1 - (1 - fraction) ** 2)
        intact = 0 <= age < self.break_at and length > 1
        self.main.set_is_temporarily_hidden_in_editor(not intact)
        self.main.set_actor_scale3d(u.Vector(.97, 1.02, max(.01, length / 100)))
        secondary = max(0, (length - SECONDARY_START_CM) / (LENGTH_CM - SECONDARY_START_CM))
        for piece, size, width in self.tips:
            piece.set_is_temporarily_hidden_in_editor(not intact or secondary <= 0)
            piece.set_actor_scale3d(u.Vector(width, width, max(.01, size * secondary / 100)))

        flash = 0.0
        if intact:
            flash = max(0, 1 - abs(age - .15) / .15) ** 2
        for mid in self.crystal_light:
            mid.set_scalar_parameter_value("EdgeLight", IDLE_LIGHT + .95 * flash)

        for fragment, offset, velocity, size, eruption, delay in self.fragments:
            t = age - (.045 if eruption else self.break_at) - delay
            active = 0 <= t < BREAK_SECONDS
            fragment.set_is_temporarily_hidden_in_editor(not active)
            if active:
                position = self.base + offset + velocity * t + u.Vector(0, 0, -360 * t * t)
                if position.z < 0:
                    fragment.set_is_temporarily_hidden_in_editor(True)
                    continue
                fragment.set_actor_location(position, False, False)
                scale = size * max(.03, 1 - (t / BREAK_SECONDS) ** 3)
                fragment.set_actor_scale3d(u.Vector(scale, scale, scale * 1.8))
        second = age >= self.break_at
        for puff, mid, direction, scale, delay in self.mist:
            t = age - (self.break_at if second else .045) - delay
            visible = 0 <= t < BREAK_SECONDS
            puff.set_is_temporarily_hidden_in_editor(not visible)
            if visible:
                position = self.base + (self.axis * 75 if second else u.Vector(7, 0, 16))
                position += direction * (16 + 175 * t) + u.Vector(0, 0, 35 * t)
                puff.set_actor_location(position, False, False)
                puff.set_actor_rotation(u.MathLibrary.make_rot_from_z(camera - position), False)
                puff.set_actor_scale3d(u.Vector(scale * (.56 + 2.1 * t), scale * (.32 + .8 * t), 1))
                fade = .68 * min(1, t / .06) * (1 - t / BREAK_SECONDS) ** 2
                mid.set_scalar_parameter_value("Fade", fade)
