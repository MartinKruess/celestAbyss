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
    for name, color in (("IceTint", (.058, .41, .70, 1)), ("CoreTint", (.020, .13, .34, 1)),
                        ("FrostTint", (.51, .83, .98, 1))):
        node = MEL.create_material_expression(material, u.MaterialExpressionVectorParameter, -800, len(sources) * 110)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", u.LinearColor(*color))
        sources[name] = (node, "RGB")
    for name, value in (("DetailScale", .024), ("FrostAmount", .32), ("SmoothIceRoughness", .20),
                        ("FrostRoughness", .42),
                        ("EdgeLight", IDLE_LIGHT), ("MeshThicknessWeight", 0.0),
                        ("CrystalScatter", 0.0), ("RidgeGlow", 0.0)):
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
    surface_inputs = {name: source for name, source in sources.items() if name not in ("EdgeLight", "RidgeGlow")}
    for name in surface_inputs:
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
float turbulence = sin(dot(p, float3(4.7, 2.5, -2.4))
                     + 1.8 * sin(dot(p, float3(-3.1, 5.8, 3.6)) + 2.4 * warp));
float mineral = smoothstep(.15, .90, turbulence) * smoothstep(.36, .84, haze);
float granules = smoothstep(.72, .98, flecks) * mineral;
float fineIce = .5 + .5 * sin(dot(p, float3(31.7, -27.1, 42.4)) + turbulence * 4);
float frostGrain = mineral * smoothstep(.42, .86, flecks * .64 + fineIce * .36);

// MeshUV.x can carry authored thickness. Ordinary meshes and terrain use the view-edge fallback.
float viewRim = saturate((Edge - .04) / .96);
float thickness = lerp(.7, saturate(MeshUV.x), MeshThicknessWeight);
float core = smoothstep(.23, .72, thickness) * (1 - viewRim);
float thinEdge = MeshThicknessWeight * (1 - smoothstep(.02, .32, thickness));
// Thin, broken highlights on the crystal ridges. The broad blue faces stay readable.
float glint = (1 - smoothstep(.045, .16, thickness)) * MeshThicknessWeight;
glint *= lerp(.48, 1, mineral) * CrystalScatter;
float frost = saturate(max(viewRim * .87, thinEdge * .76) + cloud * FrostAmount * .58
                       + CrystalScatter * (.32 * mineral + .18 * granules + .22 * frostGrain) + glint * .25);
float desaturatedIce = CrystalScatter * mineral * .24;
float3 color = lerp(IceTint, CoreTint, core * (1 - desaturatedIce)) * lerp(.89, 1.05, haze);
float roughness = lerp(SmoothIceRoughness, FrostRoughness, frost)
                + CrystalScatter * (.13 * frostGrain + .04 * mineral);
return float4(lerp(color, FrostTint, frost), saturate(roughness));
""")
    for name, (node, output) in surface_inputs.items():
        assert MEL.connect_material_expressions(node, output, surface, name)
    for alpha in (False, True):
        channel = MEL.create_material_expression(material, u.MaterialExpressionComponentMask, 150, 150 if alpha else 0)
        for name in ("r", "g", "b", "a"):
            channel.set_editor_property(name, (name == "a") == alpha)
        assert MEL.connect_material_expressions(surface, "", channel, "")
        assert MEL.connect_material_property(channel, "", u.MaterialProperty.MP_ROUGHNESS if alpha else
                                             u.MaterialProperty.MP_BASE_COLOR)
        if not alpha:
            color_mask = channel
    glow = MEL.create_material_expression(material, u.MaterialExpressionCustom, 390, 10)
    glow.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
    glow_sources = {name: sources[name] for name in ("Edge", "MeshUV", "MeshThicknessWeight", "EdgeLight", "RidgeGlow")}
    glow_sources["IceColor"] = (color_mask, "")
    inputs = []
    for name in glow_sources:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        inputs.append(pin)
    glow.set_editor_property("inputs", inputs)
    glow.set_editor_property("code", """
float etchedRidge = 1 - smoothstep(.016, .15, saturate(MeshUV.x));
float silhouette = smoothstep(.40, .92, Edge);
float rim = max(etchedRidge, silhouette);
float flashMask = lerp(1.0, lerp(.16, .8, rim), MeshThicknessWeight);
return IceColor * EdgeLight * flashMask
     + float3(.15, .68, 1.12) * (RidgeGlow * MeshThicknessWeight * rim);
""")
    for name, (node, output) in glow_sources.items():
        assert MEL.connect_material_expressions(node, output, glow, name)
    assert MEL.connect_material_property(glow, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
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
    overrides = (("MeshThicknessWeight", 1.0), ("SmoothIceRoughness", .21),
                 ("FrostRoughness", .31), ("CrystalScatter", .78), ("RidgeGlow", .93))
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
    name = "SM_IceLanceShard"
    path = SHARD_DIR + "/" + name
    if not rebuild and u.EditorAssetLibrary.does_asset_exist(path):
        return u.load_asset(path)
    # Width, depth and centre offset in centimetres. The rooted heel is the
    # broadest section. Uneven cuts break up the two converging side ridges.
    rings = ((0, 48, 30, -10), (14, 39, 25, -7), (34, 31, 21, -5),
             (52, 22, 16, -1), (68, 17, 13, -5), (82, 9, 7, -3))
    # X/Y profiles walk counterclockwise. Depth runs across each broad face
    # from the thin side ridges to the thick spine, and is baked into UV0.x.
    profile = ((1, 0, .025), (.60, .40, .35), (.10, 1, 1.0), (-.52, .69, .59),
               (-1, 0, .02), (-.64, -.40, .29), (-.08, -1, .98), (.55, -.67, .60))
    height_offsets = (1, -2, -1, 3, 2, -3, 2, 0)
    shoulder_offsets = (-5, -1, 0, 2, 7, 2, -2, -6)
    sides = len(profile)
    vertices = []
    uvs = []
    for z, width, depth, offset in rings:
        for index, (x, y, thickness) in enumerate(profile):
            vertical_offset = (shoulder_offsets if z == 68 else height_offsets)[index]
            height = z + vertical_offset if z else 0
            point = u.Vector(offset + x * width, y * depth, height)
            vertices.append(point)
            uvs.append((thickness * (.47 + .53 * depth / 30), (height + point.y * .38 + 12) / 115))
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
    return import_ice_mesh(root, name, vertices, uvs, faces, crystal_material(material), rebuild)


def ice_foundation(root, material, rebuild):
    name = "SM_IceLanceFoundation"
    path = SHARD_DIR + "/" + name
    if not rebuild and u.EditorAssetLibrary.does_asset_exist(path):
        return u.load_asset(path)
    # High edge points alternate around an irregular, shallow footprint.
    outline = ((118, -26, 7), (98, 37, 11), (44, 65, 12), (5, 58, 8), (-70, 65, 12),
               (-130, 31, 10), (-125, -15, 7), (-77, -54, 10), (-20, -66, 14), (54, -61, 9))
    sides = len(outline)
    vertices = [u.Vector(x, y, z) for x, y, z in outline]
    vertices.extend(u.Vector(x * .95, y * .94, -2) for x, y, _ in outline)
    vertices.append(u.Vector(-12, -2, 15))
    uvs = [(.10 + .22 * (abs(y) / 70), (y + 70) / 140) for _, y, _ in outline]
    uvs.extend((.08, (y + 70) / 140) for _, y, _ in outline)
    uvs.append((.68, .48))
    faces = [tuple(range(sides * 2, sides, -1))]
    for index in range(sides):
        a, b = index + 1, (index + 1) % sides + 1
        faces.extend(((a, b, sides * 2 + 1), (b, a, a + sides), (b, a + sides, b + sides)))
    instance = u.load_asset(SHARD_DIR + "/MI_IceLance")
    return import_ice_mesh(root, name, vertices, uvs, faces, instance or material, rebuild)


def import_ice_mesh(root, name, vertices, uvs, faces, material, rebuild):
    obj = [f"o {name}", "s off"]
    obj.extend(f"v {point.x:.5f} {point.y:.5f} {point.z:.5f}" for point in vertices)
    obj.extend(f"vt {across:.5f} {along:.5f}" for across, along in uvs)
    for face in faces:
        normal = face_normal(*(vertices[index - 1] for index in face[:3]))
        obj.append(f"vn {normal.x:.6f} {normal.y:.6f} {normal.z:.6f}")
    for normal_index, face in enumerate(faces, 1):
        obj.append("f " + " ".join(f"{index}/{index}/{normal_index}" for index in face))
    source = root / "tmp/healer-effect-review" / f"{name}.obj"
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
    assert task.imported_object_paths, f"Import did not produce {name}"
    mesh = u.load_asset(SHARD_DIR + "/" + name)
    assert isinstance(mesh, u.StaticMesh)
    mesh.set_material(0, material)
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
        foundation = ice_foundation(root, material, rebuild_shard)
        self.foundation = mesh_actor(actors, foundation, self.base + u.Vector(6, 0, -1))
        self.foundation.set_actor_label("Eislanze – gebrochene Grundplatte")
        # Point sideways across the review camera, so the ground angle reads in silhouette.
        self.axis = axis_at(ANGLE_DEGREES, 180)
        self.main = mesh_actor(actors, shard, self.base)
        self.main.set_actor_label("Eislanze")
        self.main.set_actor_rotation(u.MathLibrary.make_rot_from_z(self.axis), False)
        self.flakes = []
        self.tips = []
        self.plates = []
        self.crystal_light = [self.main.static_mesh_component.create_dynamic_material_instance(0)]
        # Shards along the spear grow with the main body. Their bases stay
        # embedded in it so the upper silhouette reads as fractured ice.
        for stem, x, y, pitch, yaw, length, width in (
            (.23, 16, -18, 54, 170, 139, .64), (.36, -15, -19, 65, 200, 119, .49),
            (.49, 16, 14, 51, 165, 105, .43), (.59, -13, 9, 61, 207, 87, .37),
        ):
            piece = mesh_actor(actors, shard, self.base)
            piece.set_actor_rotation(u.MathLibrary.make_rot_from_z(axis_at(pitch, yaw)), False)
            self.flakes.append((piece, stem, u.Vector(x, y, 0), length, width))
            self.crystal_light.append(piece.static_mesh_component.create_dynamic_material_instance(0))
        # Low floor spikes follow the main blade. Taller side crystals overlap
        # the foot, so the cluster reads as a raised mass of broken ice.
        for x, y, angle, yaw, length, width in (
            (-37, 27, 60, 162, 192, .77), (29, -18, 70, 211, 164, .66),
            (58, 18, 70, 153, 116, .50), (75, -23, 55, 185, 81, .45),
            (-60, -28, 52, 203, 120, .58), (-39, 49, 68, 140, 113, .55),
            (0, -43, 49, 243, 85, .36), (106, 23, 61, 150, 73, .30),
            (-88, 25, 41, 205, 97, .44), (41, -63, 52, 190, 67, .33),
            (-66, 38, 40, 180, 68, .40), (49, 7, 30, 56, 32, .32),
            (100, -41, 37, 174, 55, .33), (-98, -34, 25, 218, 49, .39),
        ):
            offset = u.Vector(x, y, -12 * width)
            piece = mesh_actor(actors, shard, self.base + offset)
            piece.set_actor_rotation(u.MathLibrary.make_rot_from_z(axis_at(angle, yaw)), False)
            self.tips.append((piece, length, width))
            self.crystal_light.append(piece.static_mesh_component.create_dynamic_material_instance(0))
        # Flat, overlapping plates anchor the cluster to the ground between upright spikes.
        for x, y, yaw, length, width in (
            (13, -26, 195, 100, .68), (21, -35, 355, 102, .78), (35, 16, 32, 91, .65),
            (-44, -21, 188, 104, .76), (-31, 20, 150, 108, .54), (44, -31, 162, 111, .59),
            (78, -28, 205, 98, .54), (52, 26, 3, 83, .58),
        ):
            plate = mesh_actor(actors, shard, self.base + u.Vector(x, y, 3))
            plate.set_actor_rotation(u.MathLibrary.make_rot_from_z(axis_at(4, yaw)), False)
            self.plates.append((plate, length, width))
        rng = random.Random(29)
        self.fragments = []
        for index in range(52):
            eruption = index < 26
            direction = u.Vector(rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(.18, 1)).normal()
            fragment = mesh_actor(actors, shard, self.base)
            fragment.set_actor_rotation(u.MathLibrary.make_rot_from_z(direction), False)
            offset = u.Vector(rng.uniform(-42, 51), rng.uniform(-38, 38), 12)
            if eruption:
                offset += self.axis * rng.uniform(0, 32)
            else:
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
        for index in range(18):
            puff = mesh_actor(actors, plane, self.base)
            puff.static_mesh_component.set_cast_shadow(False)
            puff.static_mesh_component.set_material(0, fog)
            mid = puff.static_mesh_component.create_dynamic_material_instance(0)
            rising = index % 3 == 0
            tint = u.LinearColor(.34, .64, .85, 1) if rising else u.LinearColor(.22, .61, .92, 1)
            mid.set_vector_parameter_value("Tint", tint)
            direction = u.Vector(rng.uniform(-1, 1), rng.uniform(-1, 1), 0).normal()
            lift = rng.uniform(175, 260) if rising else rng.uniform(18, 48)
            delay = .05 if rising else index % 3 * .027
            self.mist.append((puff, mid, direction, rng.uniform(.57, 1.13), delay, lift, rising))

    def update(self, age, camera):
        fraction = min(1, age / GROW_SECONDS)
        length = LENGTH_CM * (1 - (1 - fraction) ** 2)
        intact = 0 <= age < self.break_at and length > 1
        self.main.set_is_temporarily_hidden_in_editor(not intact)
        root_growth = .22 + .78 * (length / LENGTH_CM)
        self.main.set_actor_scale3d(u.Vector(.97 * root_growth, 1.02 * root_growth, max(.01, length / 100)))
        for piece, stem, offset, size, width in self.flakes:
            grown = max(0, min(size, length - stem * LENGTH_CM))
            piece.set_is_temporarily_hidden_in_editor(not intact or grown <= 0)
            if intact and grown > 0:
                piece.set_actor_location(self.base + self.axis * (stem * LENGTH_CM) + offset, False, False)
                piece.set_actor_scale3d(u.Vector(width, width * .74, grown / 100))
        secondary = max(0, (length - SECONDARY_START_CM) / (LENGTH_CM - SECONDARY_START_CM))
        ground_growth = min(1, length / SECONDARY_START_CM)
        self.foundation.set_is_temporarily_hidden_in_editor(not intact)
        self.foundation.set_actor_scale3d(u.Vector(ground_growth, ground_growth, max(.01, ground_growth)))
        for piece, size, width in self.tips:
            piece.set_is_temporarily_hidden_in_editor(not intact or secondary <= 0)
            root_width = width * (.22 + .78 * secondary)
            piece.set_actor_scale3d(u.Vector(root_width, root_width, max(.01, size * secondary / 100)))
        for plate, size, width in self.plates:
            plate.set_is_temporarily_hidden_in_editor(not intact or secondary <= 0)
            plate.set_actor_scale3d(u.Vector(.19, width, max(.01, size * secondary / 100)))

        flash = 0.0
        if intact:
            flash = max(0, 1 - abs(age - .21) / .19) ** 2
        for mid in self.crystal_light:
            mid.set_scalar_parameter_value("EdgeLight", IDLE_LIGHT + .79 * flash)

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
        for puff, mid, direction, scale, delay, lift, rising in self.mist:
            t = age - (self.break_at if second else .045) - delay
            visible = 0 <= t < BREAK_SECONDS
            puff.set_is_temporarily_hidden_in_editor(not visible)
            if visible:
                position = self.base + (self.axis * 75 if second else u.Vector(7, 0, 16))
                drift = (self.axis * 42 if rising else u.Vector())
                position += direction * (18 + 190 * t) + u.Vector(drift.x, drift.y, lift) * t
                puff.set_actor_location(position, False, False)
                puff.set_actor_rotation(u.MathLibrary.make_rot_from_z(camera - position), False)
                width = .76 + 2.1 * t if rising else .98 + 2.5 * t
                height = .61 + 1.08 * t if rising else .30 + .9 * t
                puff.set_actor_scale3d(u.Vector(scale * width, scale * height, 1))
                strength = .38 if rising else .57
                fade = strength * min(1, t / .07) * (1 - t / BREAK_SECONDS) ** 2
                mid.set_scalar_parameter_value("Fade", fade)
