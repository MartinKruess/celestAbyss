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
IDLE_LIGHT = .23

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
    for name, color in (("IceTint", (.025, .19, .36, 1)), ("FrostTint", (.53, .79, .91, 1))):
        node = MEL.create_material_expression(material, u.MaterialExpressionVectorParameter, -800, len(sources) * 110)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", u.LinearColor(*color))
        sources[name] = (node, "RGB")
    for name, value in (("DetailScale", .032), ("FrostAmount", .58), ("SmoothIceRoughness", .19),
                        ("EdgeLight", IDLE_LIGHT)):
        node = MEL.create_material_expression(material, u.MaterialExpressionScalarParameter, -800, len(sources) * 110)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", value)
        sources[name] = (node, "")
    for name, kind in (("PositionWS", u.MaterialExpressionWorldPosition), ("Edge", u.MaterialExpressionFresnel)):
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
float fold = abs(frac(dot(p, float3(.39, .94, -.46)) * .78) - .5);
float fineFold = abs(frac(dot(p, float3(-.65, 1.43, .79))) - .5);
float warp = .22 * sin(dot(p, float3(.73, .38, -.29)));
float planeA = dot(p, float3(1.08, -.74, -.43)) + fold * .67 + warp;
float planeB = dot(p, float3(.69, .81, -.81)) - .57 * fineFold - warp;
float seamA = abs(frac(planeA) - .5);
float seamB = abs(frac(planeB) - .5);
float fractures = saturate((1 - smoothstep(.012, .045, seamA)) * .72
                         + (1 - smoothstep(.008, .035, seamB)) * (.24 + fold));
float cloud = .5 + .5 * sin(dot(p, float3(.51, -.81, .99)) + fineFold * 3.6);
float grain = .5 + .5 * sin(dot(p, float3(14.1, 11.9, -17.7)) + fold * 29);
float inclusions = smoothstep(.48, .93, cloud) * lerp(.23, .61, grain);
float packedFrost = saturate(Edge * .48 + fractures * .94 + FrostAmount * inclusions);
float3 deepIce = IceTint * lerp(.55, 1.28, cloud);
return float4(lerp(deepIce, FrostTint, packedFrost), lerp(SmoothIceRoughness, .51, packedFrost));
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


def ice_shard(root, material, rebuild):
    path = SHARD_DIR + "/SM_IceLanceShard"
    if not rebuild and u.EditorAssetLibrary.does_asset_exist(path):
        return u.load_asset(path)
    # The lower rings carry the crown. Offset shoulders give the tip a broken profile.
    rings = ((0, (31, 22, 29, 18, 32, 23), 0),
             (18, (37, 26, 24, 31, 22, 37), -4),
             (45, (24, 17, 27, 16, 21, 25), 1),
             (73, (14, 7, 12, 8, 15, 10), 2))
    obj = ["o SM_IceLanceShard", "s off"]
    vertices = []
    for z, radii, offset in rings:
        for index, radius in enumerate(radii):
            a = index * math.tau / len(radii)
            height = z if z == 0 else z + (index % 3 - 1) * 5
            vertices.append((math.cos(a) * radius + offset, math.sin(a) * radius, height))
    vertices.append((0, 0, 100))
    obj.extend(f"v {x:.5f} {y:.5f} {z:.5f}" for x, y, z in vertices)
    obj.extend(f"vt {(x + y * .37 + 44) / 88:.5f} {(z + y * .14 + 6) / 112:.5f}" for x, y, z in vertices)
    faces = [(6, 5, 4, 3, 2, 1)]
    for ring in range(0, (len(rings) - 1) * 6, 6):
        for i in range(6):
            a, b = ring + i + 1, ring + (i + 1) % 6 + 1
            faces.extend(((a, b, a + 6), (b, b + 6, a + 6)))
    last = (len(rings) - 1) * 6 + 1
    for i in range(6):
        faces.append((last + i, last + (i + 1) % 6, last + 6))
    for face in faces:
        a, b, c = (u.Vector(*vertices[index - 1]) for index in face[:3])
        ab, ac = b - a, c - a
        normal = u.Vector(ab.y * ac.z - ab.z * ac.y,
                          ab.z * ac.x - ab.x * ac.z,
                          ab.x * ac.y - ab.y * ac.x).normal()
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

    def __init__(self, root, actors, origin, rebuild=False):
        material = ice_material(rebuild)
        shard = ice_shard(root, material, rebuild)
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
            (-22, 18, 59, 160, 147, .61), (16, -14, 66, 218, 112, .57),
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
