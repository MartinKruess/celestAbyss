"""Separate MPC-driven hornbeam prototype. Run from Unreal Editor Python."""

from collections import Counter, defaultdict
from hashlib import sha256
import json
from math import floor

import unreal as u

from PreviewHornbeamSeasons import AUTUMN_TINTS, leaf_cohorts
from PreviewWeatherTestMap import SEASONAL_TREE, SEASONAL_TREE_EXTRA_CARDS


ROOT = "/Game/Review/SeasonalLeafMaterial"
MESH_NAME = "SM_Hornbeam_MaterialTrial"
COLLECTION_NAME = "MPC_Hornbeam_Trial"
PARAMETERS = ("Season", "Progress", "SnowAmount")
SUMMER, AUTUMN, WINTER, SPRING = range(4)


def new_asset(name, asset_type, factory):
    assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
    path = f"{ROOT}/{name}"
    asset = assets.load_asset(path) if assets.does_asset_exist(path) else None
    return asset or u.AssetToolsHelpers.get_asset_tools().create_asset(name, ROOT, asset_type, factory())


def trial_collection():
    mpc = new_asset(COLLECTION_NAME, u.MaterialParameterCollection, u.MaterialParameterCollectionFactoryNew)
    if not mpc.get_editor_property("scalar_parameters"):
        parameters = []
        for name in PARAMETERS:
            p = u.CollectionScalarParameter()
            p.set_editor_property("parameter_name", name)
            parameters.append(p)
        mpc.set_editor_property("scalar_parameters", parameters)
    return mpc


def leaf_material(source, bark, mpc, name="M_Hornbeam_SharedLeafTrial", texture_parameters=False):
    editor = u.MaterialEditingLibrary
    material = new_asset(name, u.Material, u.MaterialFactoryNew)
    editor.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
    material.set_editor_property("two_sided", True)
    editor.set_base_material_usage(material, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)

    def node(kind):
        x, y = divmod(len(nodes), 5)
        expression = editor.create_material_expression(material, getattr(u, f"MaterialExpression{kind}"),
                                                       -1100 + 300 * x, -500 + 200 * y)
        nodes.append(expression)
        return expression

    def connect(source, target, name, output=""):
        assert editor.connect_material_expressions(source, output, target, name), name

    def custom(code, output_type, **inputs):
        expression = node("Custom")
        expression.set_editor_property("code", code)
        expression.set_editor_property("output_type", output_type)
        sockets = []
        for name in inputs:
            socket = u.CustomInput()
            socket.set_editor_property("input_name", name)
            sockets.append(socket)
        expression.set_editor_property("inputs", sockets)
        for name, value in inputs.items():
            connect(value, expression, name)
        return expression

    nodes = []
    coords = []
    for channel in (1, 2, 3):
        uv = node("TextureCoordinate")
        uv.set_editor_property("coordinate_index", channel)
        coords.append(uv)
    group, offset_xy, offset_z = coords
    params = []
    for name in PARAMETERS:
        p = node("CollectionParameter")
        p.set_editor_property("collection", mpc)
        p.set_editor_property("parameter_name", name)
        params.append(p)
    season, progress, snow_amount = params
    samples = []
    for instance, texture_name, parameter in ((source, "Albedo", "LeafAlbedo"), (source, "Mask", "SummerMask"),
                                               (source, "Mask Winter", "WinterMask"), (bark, "Albedo", "TwigAlbedo")):
        sample = node("TextureSampleParameter2D" if texture_parameters else "TextureSample")
        texture = editor.get_material_instance_texture_parameter_value(instance, texture_name)
        assert texture, texture_name
        sample.set_editor_property("texture", texture)
        if texture_parameters:
            sample.set_editor_property("parameter_name", parameter)
        if texture_name.startswith("Mask"):
            sample.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_MASKS)
        samples.append(sample)
    albedo, summer_mask, winter_mask, wood = samples

    age = "float age = 45.0 * saturate(Progress) - Group.x;"
    growth = "float growth = smoothstep(0.0, 3.0, age);"
    opacity = custom(
        age + """
        bool autumn = Season > 0.5 && Season < 1.5;
        bool winter = Season > 1.5 && Season < 2.5;
        bool spring = Season > 2.5;
        if (Group.y < 0.5)
        {
            if (winter || spring || (autumn && age >= 3.0)) return WinterMask.r;
            return min(SummerMask.r, WinterMask.r);
        }
        float noise = frac(dot(floor(Atlas * 3072.0), float2(0.75487766, 0.56984029)));
        float fade = 1.0 - smoothstep(2.35, 3.0, age);
        if (winter || (spring && age < 0.0) || (autumn && (fade <= 0.0 || noise >= fade))) return 0.0;
        return WinterMask.r >= 0.333 ? 0.0 : SummerMask.r;
        """,
        u.CustomMaterialOutputType.CMOT_FLOAT1, Group=group, Season=season, Progress=progress,
        SummerMask=summer_mask, WinterMask=winter_mask, Atlas=node("TextureCoordinate"),
    )
    yellow, gold, brown = ("float3(" + ", ".join(map(str, tint)) + ")" for tint in AUTUMN_TINTS)
    color = custom(age + growth + f"""
        if (Group.y < 0.5)
            return lerp(Wood.rgb * float3(0.42, 0.28, 0.16), float3(0.82, 0.89, 0.94), Snow);
        float lum = dot(Leaf.rgb, float3(0.30, 0.59, 0.11));
        if (Season > 2.5)
            return lerp(lum * float3(0.50, 0.73, 0.19), Leaf.rgb, growth);
        if (Season > 0.5 && Season < 1.5)
        {{
            float3 c = lerp(Leaf.rgb, lum * {yellow}, smoothstep(0.0, 0.85, age));
            c = lerp(c, lum * {gold}, smoothstep(0.85, 1.70, age));
            return lerp(c, lum * {brown}, smoothstep(1.70, 2.45, age));
        }}
        return Leaf.rgb;
        """, u.CustomMaterialOutputType.CMOT_FLOAT3, Group=group, Season=season, Progress=progress,
        Leaf=albedo, Wood=wood, Snow=snow_amount,
    )
    local_offset = custom(age + growth + """
        if (Season < 2.5 || Group.y < 0.5) return float3(0.0, 0.0, 0.0);
        return float3(OffsetXY, OffsetZ.x) * (lerp(0.18, 1.0, growth) - 1.0);
        """, u.CustomMaterialOutputType.CMOT_FLOAT3, Group=group, Season=season, Progress=progress,
        OffsetXY=offset_xy, OffsetZ=offset_z,
    )
    world_offset = node("Transform")
    world_offset.set_editor_property("transform_source_type", u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE)
    world_offset.set_editor_property("transform_type", u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    connect(local_offset, world_offset, "")
    rough = node("Constant")
    rough.set_editor_property("r", 0.85)
    specular = node("Constant")
    specular.set_editor_property("r", 0.10)
    for expression, prop in ((color, "BASE_COLOR"), (opacity, "OPACITY_MASK"), (world_offset, "WORLD_POSITION_OFFSET"),
                             (rough, "ROUGHNESS"), (specular, "SPECULAR")):
        assert editor.connect_material_property(expression, "", getattr(u.MaterialProperty, f"MP_{prop}"))
    assert not editor.recompile_material(material), "Trial leaf material failed to compile."
    return material


def wood_material(bark, mpc, name="M_Hornbeam_TrialWood"):
    edit = u.MaterialEditingLibrary
    material = new_asset(name, u.Material, u.MaterialFactoryNew)
    edit.delete_all_material_expressions(material)
    edit.set_base_material_usage(material, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    samples = []
    for row, name in enumerate(("Albedo", "Normal")):
        sample = edit.create_material_expression(material, u.MaterialExpressionTextureSample, -650, row * 250)
        sample.set_editor_property("texture", edit.get_material_instance_texture_parameter_value(bark, name))
        samples.append(sample)
    albedo, normal = samples
    normal.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    assert edit.connect_material_property(normal, "", u.MaterialProperty.MP_NORMAL)

    direction = edit.create_material_expression(material, u.MaterialExpressionVertexNormalWS, -650, 540)
    snow = edit.create_material_expression(material, u.MaterialExpressionCollectionParameter, -650, 700)
    snow.set_editor_property("collection", mpc)
    snow.set_editor_property("parameter_name", "SnowAmount")
    color = edit.create_material_expression(material, u.MaterialExpressionCustom, -250, 0)
    color.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
    color.set_editor_property("code", "return lerp(Wood.rgb, float3(0.82, 0.89, 0.94), Snow * saturate(Up.z));")
    sockets = []
    for name in ("Wood", "Up", "Snow"):
        socket = u.CustomInput()
        socket.set_editor_property("input_name", name)
        sockets.append(socket)
    color.set_editor_property("inputs", sockets)
    for source, name in zip((albedo, direction, snow), ("Wood", "Up", "Snow")):
        assert edit.connect_material_expressions(source, "", color, name)
    assert edit.connect_material_property(color, "", u.MaterialProperty.MP_BASE_COLOR)
    assert not edit.recompile_material(material), "Trial wood failed to compile."
    return material


def bake_trial_mesh(source, extra_cards=SEASONAL_TREE_EXTRA_CARDS):
    original, source_ids, membership, cards = leaf_cohorts(source, 0, extra_cards)
    q, uv = u.GeometryScript_MeshQueries, u.GeometryScript_UVs
    vertices = {}
    triangles = {}
    card_vertices = defaultdict(set)
    union = {}

    def root(index):
        while union[index] != index:
            union[index] = union[union[index]]
            index = union[index]
        return index

    first_triangle_by_vertex = {}
    for index in range(len(source_ids)):
        ids, valid = q.get_triangle_indices(original, index)
        assert valid
        triangles[index] = (ids.x, ids.y, ids.z)
        for vertex in triangles[index]:
            if vertex not in vertices:
                vertices[vertex] = q.get_vertex_position(original, vertex)[0]
        if index in membership:
            union[index] = index
            for vertex in triangles[index]:
                union[root(index)] = root(first_triangle_by_vertex.setdefault(vertex, index))
    for index in membership:
        card_vertices[root(index)].update(triangles[index])

    def cell(pos):
        return floor(pos.x / 16), floor(pos.y / 16), floor(pos.z / 16)

    bark_cells = defaultdict(list)
    bark_ids = sorted({v for index, slot in enumerate(source_ids) if slot == 1 for v in triangles[index]})
    for vertex in bark_ids:
        p = vertices[vertex]
        bark_cells[cell(p)].append(p)

    def attachment(vertex_ids):
        points = [vertices[v] for v in sorted(vertex_ids)]
        center = sum(points[1:], points[0]) / len(points)
        x, y, z = cell(center)
        branches = [p for i in range(x - 1, x + 2) for j in range(y - 1, y + 2) for k in range(z - 1, z + 2)
                    for p in bark_cells.get((i, j, k), ())]
        # A nearby solid branch gives an approximate attachment for each card.
        if not branches:
            branches = [vertices[v] for v in bark_ids[::8]]
        branch = min(branches, key=lambda point: (point - center).length())
        return min(points, key=lambda point: (point - branch).length())

    pivots = {card: attachment(ids) for card, ids in card_vertices.items()}
    uv.set_num_uv_sets(original, 4)
    for channel in (1, 2, 3):
        uv.copy_uv_set(original, 0, channel)
    max_radius = 0.0
    for index, cohort in membership.items():
        pivot = pivots[root(index)]
        deltas = [vertices[v] - pivot for v in triangles[index]]
        max_radius = max(max_radius, *(delta.length() for delta in deltas))
        for channel, values in (
            (1, [u.Vector2D(cohort + 1, 0)] * 3),
            (2, [u.Vector2D(delta.x, delta.y) for delta in deltas]),
            (3, [u.Vector2D(delta.z, 0) for delta in deltas]),
        ):
            _, valid = uv.set_mesh_triangle_u_vs(original, channel, index, u.GeometryScriptUVTriangle(*values), True)
            assert valid

    indices = u.GeometryScript_List.convert_array_to_index_list(list(membership), u.GeometryScriptIndexType.TRIANGLE)
    _, selection = u.GeometryScript_MeshSelection.convert_index_list_to_mesh_selection(
        original, indices, u.GeometryScriptMeshSelectionType.TRIANGLES,
    )
    _, leaf_layer, _ = u.GeometryScript_MeshDecomposition.copy_mesh_selection_to_mesh(original, u.DynamicMesh(), selection)
    uv.translate_mesh_u_vs(leaf_layer, 1, u.Vector2D(0, 1), u.GeometryScriptMeshSelection())
    u.GeometryScript_MeshEdits.append_mesh(original, leaf_layer, u.Transform())
    report = {
        "cards": len(cards), "groups": dict(sorted(Counter(cohort + 1 for cohort in cards.values()).items())),
        "group_hash": sha256(json.dumps(sorted(cards.items())).encode()).hexdigest(),
        "original_triangles": len(source_ids), "material_triangles": original.get_triangle_count(),
        "max_pivot_radius_cm": max_radius,
    }
    return original, report


def build():
    source = u.load_asset(SEASONAL_TREE)
    assert source
    mpc = trial_collection()
    leaf = leaf_material(source.get_material(0), source.get_material(1), mpc)
    wood = wood_material(source.get_material(1), mpc)
    dynamic, report = bake_trial_mesh(source)
    options = u.GeometryScriptCreateNewStaticMeshAssetOptions(enable_collision=False, enable_nanite=False)
    assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
    path = f"{ROOT}/{MESH_NAME}"
    if assets.does_asset_exist(path):
        mesh = assets.load_asset(path)
        options = u.GeometryScriptCopyMeshToAssetOptions()
        options.set_editor_property("emit_transaction", False)
        _, outcome = u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dynamic, mesh, options, u.GeometryScriptMeshWriteLOD())
        assert outcome == u.GeometryScriptOutcomePins.SUCCESS, outcome
    else:
        mesh, outcome = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dynamic, path, options)
        assert outcome == u.GeometryScriptOutcomePins.SUCCESS, outcome
    assert len(mesh.get_editor_property("static_materials")) == 2, mesh.get_editor_property("static_materials")
    mesh.set_material(0, leaf)
    mesh.set_material(1, wood)
    u.log(f"SEASONAL_MATERIAL_BAKE {json.dumps(report)}")
    return mesh, mpc, report


def save_trial():
    assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
    for name in (COLLECTION_NAME, "M_Hornbeam_SharedLeafTrial", "M_Hornbeam_TrialWood", MESH_NAME):
        assert assets.save_asset(f"{ROOT}/{name}", only_if_is_dirty=False), name


def set_season(world, mpc, season, progress=0.0, snow=0.0):
    for name, value in zip(PARAMETERS, (float(season), min(1.0, max(0.0, progress)), snow)):
        u.MaterialLibrary.set_scalar_parameter_value(world, mpc, name, value)
