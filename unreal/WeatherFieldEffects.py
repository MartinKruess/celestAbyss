"""Materials and instanced geometry for the local weather field in Unreal."""

from random import Random

import unreal as u

from PreviewSeasonalLeafMaterial import ROOT, new_asset


VOLUME_HEIGHT = 780.0
SNOW_TEXTURES = (
    "/Game/Assets/Environment/GroundMaterials/_Dependencies/SelectedGround/"
    "PN_interactiveSpruceForest/Textures/MasterTextures/CoverTextures"
)


def custom(material, code, output_type, x, y, **inputs):
    edit = u.MaterialEditingLibrary
    expression = edit.create_material_expression(material, u.MaterialExpressionCustom, x, y)
    expression.set_editor_property("code", code)
    expression.set_editor_property("output_type", output_type)
    sockets = []
    for name in inputs:
        socket = u.CustomInput()
        socket.set_editor_property("input_name", name)
        sockets.append(socket)
    expression.set_editor_property("inputs", sockets)
    for name, value in inputs.items():
        assert edit.connect_material_expressions(value, "", expression, name), name
    return expression


def precipitation_material(snow):
    edit = u.MaterialEditingLibrary
    name = "M_FieldSnowfall" if snow else "M_FieldRainfall"
    material = new_asset(name, u.Material, u.MaterialFactoryNew)
    edit.delete_all_material_expressions(material)
    edit.set_base_material_usage(material, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    material.set_editor_property("two_sided", True)
    material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("max_world_position_offset_displacement", VOLUME_HEIGHT + 45)
    uv = edit.create_material_expression(material, u.MaterialExpressionTextureCoordinate, -700, 0)
    time = edit.create_material_expression(material, u.MaterialExpressionTime, -710, 240)
    seed = edit.create_material_expression(material, u.MaterialExpressionPerInstanceRandom, -710, 420)
    color = edit.create_material_expression(material, u.MaterialExpressionConstant3Vector, -320, -150)
    tint = (0.86, 0.90, 0.96) if snow else (0.36, 0.47, 0.56)
    color.set_editor_property("constant", u.LinearColor(*tint, 1))
    mask = """
        float2 p = (UV - 0.5) * 2.0;
        float edge = 0.73 + 0.09 * cos(atan2(p.y, p.x) * 5.0 + Seed * 6.28);
        float core = 1.0 - smoothstep(edge * 0.35, edge, length(p));
        return lerp(0.40, 0.88, Seed) * core;
        """ if snow else """
        float width = lerp(0.15, 0.52, smoothstep(0.08, 0.90, UV.y));
        float core = 1.0 - smoothstep(width * 0.2, width, abs(UV.x * 2.0 - 1.0));
        float profile = smoothstep(0.0, 0.78, UV.y) * (1.0 - smoothstep(0.82, 1.0, UV.y));
        return core * profile * lerp(0.32, 0.68, Seed);
        """
    opacity = custom(material, mask, u.CustomMaterialOutputType.CMOT_FLOAT1, -320, 80, UV=uv, Seed=seed)
    fall = """
        float speed = lerp(68.0, 144.0, frac(Seed * 5.71));
        float phase = frac(Seed - TimeSeconds * speed / HEIGHT);
        float sway = sin(TimeSeconds * lerp(0.8, 2.1, Seed) + Seed * 31.0);
        return float3((1.0 - phase) * lerp(16.0, 68.0, Seed), 22.0 * sway, 24.0 + HEIGHT * phase);
        """ if snow else """
        float speed = lerp(790.0, 1180.0, frac(Seed * 5.71));
        float phase = frac(Seed - TimeSeconds * speed / HEIGHT);
        return float3((1.0 - phase) * 52.0, 0.0, 24.0 + HEIGHT * phase);
        """
    motion = custom(material, fall.replace("HEIGHT", str(VOLUME_HEIGHT)), u.CustomMaterialOutputType.CMOT_FLOAT3,
                    -320, 420, TimeSeconds=time, Seed=seed)
    for expression, prop in ((color, "EMISSIVE_COLOR"), (opacity, "OPACITY"), (motion, "WORLD_POSITION_OFFSET")):
        assert edit.connect_material_property(expression, "", getattr(u.MaterialProperty, f"MP_{prop}"))
    assert not edit.recompile_material(material), name
    return material


def precipitation_mesh():
    assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
    path = f"{ROOT}/SM_FieldPrecipitationCross"
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    plane = u.load_asset("/Engine/BasicShapes/Plane.Plane")
    lod = u.GeometryScriptMeshReadLOD()
    lod.set_editor_property("lod_type", u.GeometryScriptLODType.SOURCE_MODEL)
    quad, outcome = u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(
        plane, u.DynamicMesh(), u.GeometryScriptCopyMeshFromAssetOptions(), lod,
    )
    assert outcome == u.GeometryScriptOutcomePins.SUCCESS, outcome
    cross = u.DynamicMesh()
    for yaw in (0, 90):
        u.GeometryScript_MeshEdits.append_mesh(cross, quad, u.Transform(rotation=u.Rotator(yaw=yaw, roll=90)))
    options = u.GeometryScriptCreateNewStaticMeshAssetOptions(enable_collision=False, enable_nanite=False)
    mesh, outcome = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(cross, path, options)
    assert outcome == u.GeometryScriptOutcomePins.SUCCESS, outcome
    return mesh


def precipitation_transforms(snow):
    rng = Random(4861 if snow else 1861)
    transforms = []
    for _ in range(520 if snow else 230):
        position = u.Vector(rng.uniform(-1430, 1430), rng.uniform(-1140, 1140), 0)
        if snow:
            size = rng.uniform(0.045, 0.115)
            scale = u.Vector(size, size, size)
            tilt = u.Rotator(pitch=rng.uniform(-20, 20), yaw=rng.uniform(-180, 180))
        else:
            width = rng.uniform(0.028, 0.048)
            scale = u.Vector(width, width, rng.uniform(0.34, 0.74))
            tilt = u.Rotator(pitch=4.0, yaw=rng.uniform(-14, 14))
        transforms.append(u.Transform(position, tilt, scale))
    return transforms


def snow_surface_material():
    edit = u.MaterialEditingLibrary
    material = new_asset("M_FieldSnowSurface", u.Material, u.MaterialFactoryNew)
    edit.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
    uv = edit.create_material_expression(material, u.MaterialExpressionTextureCoordinate, -1000, -180)
    tile = edit.create_material_expression(material, u.MaterialExpressionTextureCoordinate, -1000, 30)
    tile.set_editor_property("u_tiling", 11.0)
    tile.set_editor_property("v_tiling", 9.0)
    amount = edit.create_material_expression(material, u.MaterialExpressionScalarParameter, -1000, 260)
    amount.set_editor_property("parameter_name", "SnowCoverage")
    amount.set_editor_property("default_value", 1.0)
    textures = []
    for row, name in enumerate(("Snow_A", "Snow_N")):
        texture = u.load_asset(f"{SNOW_TEXTURES}/{name}")
        assert texture, name
        sample = edit.create_material_expression(material, u.MaterialExpressionTextureSample, -740, row * 250)
        sample.set_editor_property("texture", texture)
        if name == "Snow_N":
            sample.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        assert edit.connect_material_expressions(tile, "", sample, "UVs")
        textures.append(sample)
    albedo, normal = textures
    surface = custom(material, """
        struct Noise
        {
            float hash(float2 p) { return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453); }
            float value(float2 p)
            {
                float2 i = floor(p);
                float2 f = frac(p);
                f = f * f * (3.0 - 2.0 * f);
                return lerp(lerp(hash(i), hash(i + float2(1,0)), f.x),
                            lerp(hash(i + float2(0,1)), hash(i + 1), f.x), f.y);
            }
        };
        Noise noise;
        float large = noise.value(UV * float2(12, 10));
        float small = noise.value(UV * float2(45, 37));
        float distribution = 0.75 * large + 0.25 * small;
        float edge = min(min(UV.x, 1.0 - UV.x), min(UV.y, 1.0 - UV.y));
        float edgeWeight = smoothstep(0.002, 0.034, edge);
        float cover = smoothstep(1.0 - Coverage - 0.09, 1.0 - Coverage + 0.07, distribution);
        float3 tint = lerp(float3(0.73, 0.80, 0.87), float3(1.0, 1.0, 1.0), large);
        return float4(Albedo.rgb * tint, cover * lerp(edgeWeight, 1.0, Coverage * Coverage));
        """, u.CustomMaterialOutputType.CMOT_FLOAT4, -390, -10, UV=uv, Albedo=albedo, Coverage=amount)
    mask = edit.create_material_expression(material, u.MaterialExpressionComponentMask, -115, 270)
    for channel in ("r", "g", "b"):
        mask.set_editor_property(channel, False)
    mask.set_editor_property("a", True)
    assert edit.connect_material_expressions(surface, "", mask, "")
    rough = edit.create_material_expression(material, u.MaterialExpressionConstant, -115, 460)
    rough.set_editor_property("r", 0.89)
    for expression, prop in ((surface, "BASE_COLOR"), (mask, "OPACITY_MASK"), (normal, "NORMAL"), (rough, "ROUGHNESS")):
        assert edit.connect_material_property(expression, "", getattr(u.MaterialProperty, f"MP_{prop}"))
    assert not edit.recompile_material(material), "Snow cover material failed to compile."
    return material
