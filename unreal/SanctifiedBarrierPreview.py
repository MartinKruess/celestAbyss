"""Preview the gold shield for Geheiligte Barriere (228)."""
from math import atan2, sqrt

import unreal as u

from AuroraWavesPreview import ease


HEIGHT = 455.
FOLDER = "/Game/Combat/VFX/LightmageSkills"
MATERIAL_NAME = "M_SanctifiedBarrierPreview"
MATERIAL_PATH = FOLDER + "/" + MATERIAL_NAME
MESH_PATH = FOLDER + "/SM_SanctifiedBarrierPreview"
MESH_RADIUS = 400.

LIGHT = """
float height = UV.y;
clip(height);
float edge = smoothstep(.83, 1.0, UV.x);
float seam = smoothstep(.955, .992, UV.x);
float foot = 1.0 - smoothstep(.003, .024, height);
float current = .5 + .5 * sin(height * 17.0 - Phase * 2.4);
float reveal = 1.0 - smoothstep(Front - .055, Front + .01, height);
float sweep = 1.0 - smoothstep(.006, .043, abs(height - Front + .035));
float3 gold = float3(1., .42, .065);
float3 brightGold = float3(1., .67, .22);
float3 pane = gold * (.055 + .025 * current + .075 * edge);
float3 lattice = brightGold * seam * (.54 + .23 * current);
float3 rim = brightGold * (foot * .95 + sweep * .28);
float facing = lerp(.19, 1., saturate(Facing));
return (pane + lattice + rim) * reveal * Gain * facing;
"""


def build_material():
    assets = u.EditorAssetLibrary
    if assets.does_asset_exist(MATERIAL_PATH):
        return u.load_asset(MATERIAL_PATH)
    material = u.AssetToolsHelpers.get_asset_tools().create_asset(
        MATERIAL_NAME, FOLDER, u.Material, u.MaterialFactoryNew())
    edit = u.MaterialEditingLibrary
    material.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)

    shader = edit.create_material_expression(material, u.MaterialExpressionCustom, -120, 0)
    shader.set_editor_property("code", LIGHT)
    shader.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
    inputs = []
    for name in ("UV", "Facing", "Phase", "Gain", "Front"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        inputs.append(pin)
    shader.set_editor_property("inputs", inputs)
    for index, (name, expression, default) in enumerate((
        ("UV", u.MaterialExpressionTextureCoordinate, None),
        ("Facing", u.MaterialExpressionTwoSidedSign, None),
        ("Phase", u.MaterialExpressionScalarParameter, 0.),
        ("Gain", u.MaterialExpressionScalarParameter, 1.),
        ("Front", u.MaterialExpressionScalarParameter, 1.08),
    )):
        node = edit.create_material_expression(material, expression, -450, index * 110)
        if default is not None:
            node.set_editor_property("parameter_name", name)
            node.set_editor_property("default_value", default)
        assert edit.connect_material_expressions(node, "", shader, name)
    assert edit.connect_material_property(shader, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.recompile_material(material)
    assert assets.save_loaded_asset(material, False)
    return material


def unit(point):
    return point / sqrt(point.dot(point))


def dome_cells():
    # The dual of a subdivided icosahedron has five-sided cells at the
    # original vertices and six-sided cells at all the inserted vertices.
    phi = (1. + sqrt(5.)) / 2.
    sites = [unit(u.Vector(*xyz)) for xyz in (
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
        midpoints = {}

        def midpoint(a, b):
            edge = (min(a, b), max(a, b))
            if edge not in midpoints:
                midpoints[edge] = len(sites)
                sites.append(unit(sites[a] + sites[b]))
            return midpoints[edge]

        split = []
        for a, b, c in faces:
            ab, bc, ca = midpoint(a, b), midpoint(b, c), midpoint(c, a)
            split.extend(((a, ab, ca), (b, bc, ab), (c, ca, bc), (ab, bc, ca)))
        faces = split

    borders = [[] for _ in sites]
    for a, b, c in faces:
        corner = unit(sites[a] + sites[b] + sites[c])
        for site in (a, b, c):
            borders[site].append(corner)
    for site, corners in zip(sites, borders):
        if all(corner.z <= 0. for corner in corners):
            continue
        axis = u.Vector(0, 0, 1) if abs(site.z) < .9 else u.Vector(1, 0, 0)
        right = unit(axis.cross(site))
        up = site.cross(right)
        corners.sort(key=lambda corner: atan2(corner.dot(up), corner.dot(right)))
        yield site, corners


def build_dome(mesh):
    vertices, uv, triangles = [], [], []
    for site, corners in dome_cells():
        # A radial UV gradient puts the luminous seam at the perimeter
        # of each cell, including across the two triangles on every edge.
        center = len(vertices)
        ring = list(zip(corners, corners[1:] + corners[:1]))
        points = [site]
        for a, b in ring:
            points.extend((a, unit(a + b)))
        perimeter = len(points) - 1
        points.extend(unit(site + p) for p in points[1:])
        for index, point in enumerate(points):
            profile = 1. - .10 * max(0., point.z)
            vertices.append(u.Vector(MESH_RADIUS * point.x * profile, MESH_RADIUS * point.y * profile, HEIGHT * point.z))
            distance = 0. if index == 0 else 1. if index <= perimeter else .5
            uv.append(u.Vector2D(distance, point.z))
        for index in range(perimeter):
            a = center + 1 + index
            b = center + 1 + (index + 1) % perimeter
            inner_a, inner_b = a + perimeter, b + perimeter
            triangles.extend((u.IntVector(center, inner_b, inner_a), u.IntVector(inner_a, inner_b, a),
                              u.IntVector(a, inner_b, b)))
    buffers = u.GeometryScriptSimpleMeshBuffers()
    buffers.set_editor_property("vertices", vertices)
    buffers.set_editor_property("triangles", triangles)
    buffers.set_editor_property("uv0", uv)
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh, buffers)


def build_mesh(material):
    assets = u.EditorAssetLibrary
    if assets.does_asset_exist(MESH_PATH):
        return u.load_asset(MESH_PATH)
    mesh = u.DynamicMesh()
    build_dome(mesh)
    options = u.GeometryScriptCreateNewStaticMeshAssetOptions()
    options.enable_collision = False
    asset, result = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh, MESH_PATH, options)
    assert asset and result == u.GeometryScriptOutcomePins.SUCCESS
    bounds = asset.get_bounds().box_extent
    assert abs(bounds.x - MESH_RADIUS) < 8 and abs(bounds.y - MESH_RADIUS) < 8, bounds
    asset.set_material(0, material)
    assert assets.save_loaded_asset(asset, False)
    return asset


class SanctifiedBarrierPreview:
    def __init__(self, actors, origin, skill, scale=1.):
        self.cast = skill["castTimeSeconds"]
        effect = next(effect for effect in skill["effects"] if effect["key"] == "sanctified-magic-protection")
        self.finish = self.cast + effect["durationSeconds"]
        self.sample = self.cast + 1.

        figure = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin, u.Rotator(yaw=90))
        figure.set_actor_label("Geheiligte Barriere – Wirker")
        figure.skeletal_mesh_component.set_skeletal_mesh_asset(
            u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"))
        figure.skeletal_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)

        self.dome = actors.spawn_actor_from_class(u.StaticMeshActor, origin + u.Vector(0, 0, 3.))
        self.dome.set_actor_label("Geheiligte Barriere – Goldkuppel")
        component = self.dome.static_mesh_component
        material = build_material()
        component.set_static_mesh(build_mesh(material))
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        self.scale = scale
        self.radius_scale = scale * skill["areaSettings"]["radiusMeters"] * 100. / MESH_RADIUS
        self.material = component.create_dynamic_material_instance(0, material)
        assert self.material
        self.update(0.)

    def update(self, age):
        growth = ease(age / self.cast)
        gain = growth * ease((self.finish - age) / .40)
        self.dome.set_is_temporarily_hidden_in_editor(gain <= .001)
        size = self.radius_scale * (.19 + .81 * growth)
        self.dome.set_actor_scale3d(u.Vector(size, size, self.scale))
        self.material.set_scalar_parameter_value("Gain", gain)
        self.material.set_scalar_parameter_value("Phase", age)
        self.material.set_scalar_parameter_value("Front", .024 + 1.056 * growth)
