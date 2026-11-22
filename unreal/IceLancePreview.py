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

MEL = u.MaterialEditingLibrary


def ice_material():
    path = MATERIAL_DIR + "/M_Ice"
    material = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else None
    if material:
        return material
    tools = u.AssetToolsHelpers.get_asset_tools()
    material = tools.create_asset("M_Ice", MATERIAL_DIR, u.Material, u.MaterialFactoryNew())
    assert material
    sources = {}
    for name, color in (("IceTint", (.038, .24, .42, 1)), ("FrostTint", (.55, .83, .95, 1))):
        node = MEL.create_material_expression(material, u.MaterialExpressionVectorParameter, -800, len(sources) * 110)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", u.LinearColor(*color))
        sources[name] = (node, "RGB")
    for name, value in (("DetailScale", .027), ("FrostAmount", .55), ("SmoothIceRoughness", .17)):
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
float warp = sin(dot(p, float3(1.6, 2.1, 0.5))) * .24
           + sin(dot(p, float3(-2.7, 1.1, 1.2))) * .12;
float seam1 = abs(frac(dot(p, float3(.45, -.73, .37)) + warp) - .5);
float seam2 = abs(frac(dot(p, float3(.9, .38, .13)) - warp * .7) - .5);
float seams = (1 - smoothstep(.012, .072, seam1)) * .7
            + (1 - smoothstep(.008, .048, seam2)) * .4;
float cloud = .5 + .5 * sin(dot(p, float3(.62, -.88, 1.51)) + warp * 6);
float packedFrost = saturate(Edge * .62 + FrostAmount * (.12 + cloud * .3 + seams * .8));
float3 color = lerp(IceTint * (.46 + .54 * cloud), FrostTint, packedFrost);
return float4(color, lerp(SmoothIceRoughness, .48, packedFrost));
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
            add_light.set_editor_property("const_b", .36)
            assert MEL.connect_material_expressions(channel, "", add_light, "A")
            assert MEL.connect_material_property(add_light, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(material)
    assert u.EditorAssetLibrary.save_loaded_asset(material, False)
    return material


def ice_shard(root, material):
    path = SHARD_DIR + "/SM_IceLanceShard"
    if u.EditorAssetLibrary.does_asset_exist(path):
        return u.load_asset(path)
    # Three asymmetric rings and a sharp tip. The base is the growth pivot.
    rings = ((0, (20, 14, 19, 13, 18, 15), 0),
             (34, (23, 18, 14, 19, 15, 21), 2),
             (70, (12, 9, 12, 7, 11, 8), -2))
    obj = ["o SM_IceLanceShard", "s off"]
    for z, radii, offset in rings:
        for index, radius in enumerate(radii):
            a = index * math.tau / len(radii)
            height = z if z == 0 else z + (index % 3 - 1) * 5
            obj.append(f"v {math.cos(a) * radius + offset:.5f} {math.sin(a) * radius:.5f} {height}")
    obj.append("v 0 0 100")
    obj.append("f 6 5 4 3 2 1")
    for ring in (0, 6):
        for i in range(6):
            a, b = ring + i + 1, ring + (i + 1) % 6 + 1
            obj.extend((f"f {a} {b} {a + 6}", f"f {b} {b + 6} {a + 6}"))
    for i in range(6):
        obj.append(f"f {13 + i} {13 + (i + 1) % 6} 19")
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
    task.options = options
    task.factory = u.FbxFactory()
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = u.load_asset(path)
    assert isinstance(mesh, u.StaticMesh)
    mesh.set_material(0, material)
    assert u.EditorAssetLibrary.save_loaded_asset(mesh, False)
    return mesh


def axis_at(angle, sign=1):
    angle = math.radians(angle)
    return u.Vector(math.cos(angle) * sign, 0, math.sin(angle))


def mesh_actor(actors, mesh, position):
    actor = actors.spawn_actor_from_class(u.StaticMeshActor, position)
    component = actor.static_mesh_component
    component.set_mobility(u.ComponentMobility.MOVABLE)
    component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    component.set_static_mesh(mesh)
    return actor


class IceLancePreview:
    active_seconds = GROW_SECONDS + HOLD_SECONDS + BREAK_SECONDS

    def __init__(self, root, actors, origin):
        material = ice_material()
        shard = ice_shard(root, material)
        box = shard.get_bounds()
        assert abs(box.origin.z - box.box_extent.z) < 1 and abs(2 * box.box_extent.z - 100) < 1, box
        self.base = origin + u.Vector(-68, 0, -4)
        self.axis = axis_at(ANGLE_DEGREES)
        self.main = mesh_actor(actors, shard, self.base)
        self.main.set_actor_label("Eislanze")
        self.main.set_actor_rotation(u.MathLibrary.make_rot_from_z(self.axis), False)
        self.tips = []
        for offset, angle, sign, length in ((u.Vector(66, -13, 0), 47, 1, 80),
                                             (u.Vector(104, 19, 0), 66, -1, 58),
                                             (u.Vector(48, 36, 0), 64, 1, 45)):
            piece = mesh_actor(actors, shard, self.base + offset)
            piece.set_actor_rotation(u.MathLibrary.make_rot_from_z(axis_at(angle, sign)), False)
            self.tips.append((piece, length))
        rng = random.Random(29)
        self.fragments = []
        for index in range(24):
            direction = u.Vector(rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(.18, 1)).normal()
            fragment = mesh_actor(actors, shard, self.base)
            fragment.set_actor_rotation(u.MathLibrary.make_rot_from_z(direction), False)
            offset = self.axis * rng.uniform(22, 285) if index >= 8 else u.Vector(35, 0, 4)
            speed = rng.uniform(95, 270)
            size = rng.uniform(.04, .22)
            self.fragments.append((fragment, offset, direction * speed, size))
        fog = u.load_asset("/Game/Combat/Healing/Drafts/M_HealingFog_Draft")
        plane = u.load_asset("/Engine/BasicShapes/Plane.Plane")
        assert fog and plane
        self.mist = []
        for _ in range(7):
            puff = mesh_actor(actors, plane, self.base)
            puff.static_mesh_component.set_material(0, fog)
            mid = puff.static_mesh_component.create_dynamic_material_instance(0)
            mid.set_vector_parameter_value("Tint", u.LinearColor(.18, .52, .74, 1))
            direction = u.Vector(rng.uniform(-1, 1), rng.uniform(-1, 1), 0).normal()
            self.mist.append((puff, mid, direction, rng.uniform(.7, 1.25)))

    def update(self, age, camera):
        fraction = min(1, age / GROW_SECONDS)
        length = LENGTH_CM * (1 - (1 - fraction) ** 2)
        break_at = GROW_SECONDS + HOLD_SECONDS
        intact = 0 <= age < break_at and length > 1
        self.main.set_is_temporarily_hidden_in_editor(not intact)
        self.main.set_actor_scale3d(u.Vector(.84, .92, max(.01, length / 100)))
        secondary = max(0, (length - SECONDARY_START_CM) / (LENGTH_CM - SECONDARY_START_CM))
        for piece, size in self.tips:
            piece.set_is_temporarily_hidden_in_editor(not intact or secondary <= 0)
            piece.set_actor_scale3d(u.Vector(.46, .48, max(.01, size * secondary / 100)))

        for index, (fragment, offset, velocity, size) in enumerate(self.fragments):
            t = age if index < 8 else age - break_at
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
        second = age >= break_at
        t = age - break_at if second else age
        visible = 0 <= t < BREAK_SECONDS
        for puff, mid, direction, scale in self.mist:
            puff.set_is_temporarily_hidden_in_editor(not visible)
            if visible:
                position = self.base + (self.axis * 80 if second else u.Vector(40, 0, 12))
                position += direction * (12 + 145 * t) + u.Vector(0, 0, 35 * t)
                puff.set_actor_location(position, False, False)
                puff.set_actor_rotation(u.MathLibrary.make_rot_from_z(camera - position), False)
                puff.set_actor_scale3d(u.Vector(scale * (.46 + 1.7 * t), scale * (.32 + .7 * t), 1))
                fade = .32 * min(1, t / .07) * (1 - t / BREAK_SECONDS) ** 2
                mid.set_scalar_parameter_value("Fade", fade)
                mid.set_scalar_parameter_value("Opacity", fade)
