"""Author and review Ice Lance V2 inside the isolated Unreal Editor project."""

from collections import Counter
import json
import math
from pathlib import Path
import sys
import time

import unreal as u


ROOT = Path(__file__).resolve().parents[1]
HOST = ROOT / "unreal/FrontendApiHost"
REPORT = ROOT / "tmp/ice-lance-v2"
ASSET_DIR = "/Game/Combat/VFX/IceLanceV2"
MESH_NAME = "SM_IceLanceV2_Formation"
SHELF_NAME = "SM_IceLanceV2_Shelf"
MATERIAL_NAME = "M_IceLanceV2_GlacialIce"
RISE_TIME = .32
HOLD_TIME = 1.5
COLLAPSE_TIME = .44
TRAVEL_CM = 300.0
ICE_SURFACE_CM = 5.0
UNCUT_Z = -1e9

# Shared ground vertices, row by row. Missing outer cells produce the inlets
# and the projecting lips in the outline of the connected foundation.
GROUND = (
    ((-166, -116), (-112, -124), (23, -132), (106, -110), (155, -88)),
    ((-192, -65), (-119, -66), (36, -70), (127, -57), (189, -44)),
    ((-213, 12), (-108, 64), (45, 57), (146, 23), (211, 17)),
    ((-174, 94), (-103, 114), (59, 108), (151, 81), (184, 54)),
    ((-119, 138), (-67, 139), (53, 145), (115, 120), (147, 92)),
)
OMIT = {(0, 0), (0, 3), (3, 0), (3, 3)}

# For each raised polygon: (relative height, X/Y scale, X/Y drift, twist, uneven corner heights).
# Each cell has individual directions, spacing and facets.
CLEAVAGES = {
    (1, 1): ((33, .96, .94, 4, -2, -3, (3, -8, 4, 1)),
             (89, .84, .73, 18, 1, 7, (-5, 8, -3, 13)),
             (151, .70, .57, 50, 11, -5, (9, -5, 13, -11)),
             (211, .49, .42, 86, 14, 12, (-11, 12, 17, -5)),
             (257, .29, .32, 112, 17, 3, (1, 12, -7, -4))),
    (1, 0): ((37, .78, .78, 2, 2, -8, (4, -3, 6, -4)),
             (74, .56, .55, 12, 5, 9, (-5, 6, -2, 2))),
    (1, 2): ((25, .92, .89, 6, -5, 10, (-3, 4, 0, 2)),
             (67, .56, .61, 29, -15, -6, (5, -6, 8, -4))),
    (0, 1): ((21, .76, .84, -8, -6, 6, (5, 1, -3, 0)),
             (44, .55, .5, 6, -15, -10, (-3, 2, -5, 3))),
    (2, 1): ((27, .82, .74, -2, 6, 8, (-6, 5, 3, 0)),
             (49, .50, .49, 14, 17, -7, (1, -3, 4, -5))),
    (2, 2): ((29, .90, .82, 7, 4, -7, (2, -3, 7, 0)),
             (63, .56, .62, 21, 10, 12, (-4, 8, -3, 3)),
             (94, .33, .39, 43, 14, -5, (3, -3, 5, -2))),
    (0, 2): ((22, .75, .81, 7, -4, -7, (1, -1, 2, 0)),
             (30, .47, .53, 16, -6, 8, (1, -2, -1, 2))),
    (2, 3): ((24, .85, .72, 6, -4, 11, (0, -2, 2, -1)),
             (36, .52, .48, 14, -5, -9, (-3, 1, 2, -2))),
    (3, 1): ((23, .77, .78, -5, 6, -6, (0, -2, 3, 2)),),
}
TIPS = {
    (1, 1): (302, 152, 25), (1, 0): (101, 30, 3), (1, 2): (96, 48, -18),
    (0, 1): (67, 17, -17), (2, 1): (72, 24, 24), (2, 2): (119, 67, 21),
    (0, 2): (39, 24, -8), (2, 3): (49, 21, -6), (3, 1): (35, 3, 20),
}


def ice_geometry(shelf_only=False):
    points, colors, faces = [], [], []

    def vertex(x, y, z, density, frost):
        points.append((x, y, z))
        colors.append((density, frost))
        return len(points) - 1

    def band(lower, higher, parity=0):
        for index in range(4):
            other = (index + 1) % 4
            a, b, c, d = lower[index], lower[other], higher[other], higher[index]
            if (index + parity) % 2:
                faces.extend(((a, b, d), (b, c, d)))
            else:
                faces.extend(((a, b, c), (a, c, d)))

    def cap(ring, parity):
        a, b, c, d = ring[parity:] + ring[:parity]
        faces.extend(((a, b, c), (a, c, d)))

    cells = [
        ((row, col), ((row, col), (row, col + 1), (row + 1, col + 1), (row + 1, col)))
        for row in range(4) for col in range(4) if (row, col) not in OMIT
    ]
    grid, bottom = {}, {}
    for row, col in sorted({key for _, keys in cells for key in keys}):
        x, y = GROUND[row][col]
        grid[row, col] = vertex(x, y, 7 + (row * 13 + col * 7) % 10, .70, .37)
        bottom[row, col] = vertex(x * .96, y * .95, -7, .86, .18)
    outline = Counter((a, b) for _, ring in cells for a, b in zip(ring, ring[1:] + ring[:1]))
    for (a, b) in outline:
        if (b, a) not in outline:
            faces.extend(((grid[b], grid[a], bottom[a]), (grid[b], bottom[a], bottom[b])))
    for cell, keys in cells:
        parity = sum(cell) % 2
        cap(tuple(bottom[key] for key in reversed(keys)), parity)
        root = tuple(grid[key] for key in keys)
        if shelf_only or cell not in CLEAVAGES:
            cap(root, parity)
            continue
        xy = [GROUND[row][col] for row, col in keys]
        cx, cy = (sum(p[axis] for p in xy) / 4 for axis in (0, 1))
        inset = tuple(vertex(cx + (x - cx) * .88, cy + (y - cy) * .84,
                             16 + (i + parity) % 3, .81 - i * .11, .21 + i * .07)
                      for i, (x, y) in enumerate(xy))
        band(root, inset, parity)
        previous = inset
        for level, (height, sx, sy, dx, dy, twist, cuts) in enumerate(CLEAVAGES[cell]):
            angle = math.radians(twist)
            cosine, sine = math.cos(angle), math.sin(angle)
            lifted = []
            for i, (x, y) in enumerate(xy):
                px, py = (x - cx) * sx * .85, (y - cy) * sy * .81
                density = (.74, .47, .90, .42)[(i + parity) % 4] * (1 - level * .12)
                frost = (.10, .56, .22, .34)[(i + level) % 4]
                lifted.append(vertex(cx + dx + px * cosine - py * sine, cy + dy + px * sine + py * cosine,
                                      height + cuts[i], density, frost))
            band(previous, lifted, parity + level)
            previous = lifted
        height, dx, dy = TIPS[cell]
        tip = vertex(cx + dx, cy + dy, height, .10, .62)
        faces.extend((a, b, tip) for a, b in zip(previous, previous[1:] + previous[:1]))
    edges = Counter((a, b) for triangle in faces for a, b in zip(triangle, triangle[1:] + triangle[:1]))
    assert all(count == 1 and edges[b, a] == 1 for (a, b), count in edges.items())
    assert max(z for _, _, z in points) == (16 if shelf_only else 302)
    return points, colors, faces


def glacial_material(rebuild=False):
    path = f"{ASSET_DIR}/{MATERIAL_NAME}"
    edit = u.MaterialEditingLibrary
    material = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else None
    if material and not rebuild:
        return material
    if material:
        edit.delete_all_material_expressions(material)
    else:
        material = u.AssetToolsHelpers.get_asset_tools().create_asset(
            MATERIAL_NAME, ASSET_DIR, u.Material, u.MaterialFactoryNew())
    material.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
    custom = edit.create_material_expression(material, u.MaterialExpressionCustom, -250, 0)
    custom.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT4)
    reflected = (
        ("Point", u.MaterialExpressionWorldPosition, ""),
        ("Rim", u.MaterialExpressionFresnel, ""),
        ("Layers", u.MaterialExpressionVertexColor, ""),
    )
    pins = []
    for name, _, _ in reflected:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    custom.set_editor_property("inputs", pins)
    custom.set_editor_property("code", """
struct FrostNoise {
    float Hash(float3 p) {
        p = frac(p * .1031);
        p += dot(p, p.yzx + 33.33);
        return frac((p.x + p.y) * p.z);
    }
    float Sample(float3 p) {
        float3 i = floor(p), f = frac(p);
        f = f * f * (3 - 2 * f);
        float2 low = float2(lerp(Hash(i), Hash(i + float3(1,0,0)), f.x),
                           lerp(Hash(i + float3(0,1,0)), Hash(i + float3(1,1,0)), f.x));
        i.z += 1;
        float2 high = float2(lerp(Hash(i), Hash(i + float3(1,0,0)), f.x),
                            lerp(Hash(i + float3(0,1,0)), Hash(i + float3(1,1,0)), f.x));
        return lerp(lerp(low.x, low.y, f.y), lerp(high.x, high.y, f.y), f.z);
    }
};
FrostNoise noise;
float3 p = Point * float3(.043, .043, .029);
float mist = noise.Sample(p);
float bubbles = noise.Sample(p * 4.7 + mist);
float air = smoothstep(.45, .83, mist * .58 + bubbles * .27 + Layers.g * .35);
float3 body = lerp(float3(.014, .11, .20), float3(.09, .37, .53), 1 - Layers.r);
float rim = smoothstep(.38, .96, Rim);
float3 reflectedIce = lerp(body, float3(.61, .82, .91), saturate(air * .55 + rim * .55));
return float4(reflectedIce, saturate(.16 + air * .47 + Layers.g * .11));
""")
    for index, (name, kind, output) in enumerate(reflected):
        node = edit.create_material_expression(material, kind, -650, index * 145)
        assert edit.connect_material_expressions(node, output, custom, name), name
        if name == "Point":
            position = node
    for alpha, prop in ((False, u.MaterialProperty.MP_BASE_COLOR), (True, u.MaterialProperty.MP_ROUGHNESS)):
        mask = edit.create_material_expression(material, u.MaterialExpressionComponentMask, 40, alpha * 150)
        for channel in ("r", "g", "b", "a"):
            mask.set_editor_property(channel, (channel == "a") == alpha)
        assert edit.connect_material_expressions(custom, "", mask, "")
        assert edit.connect_material_property(mask, "", prop)
        if not alpha:
            scatter = edit.create_material_expression(material, u.MaterialExpressionMultiply, 120, -160)
            scatter.set_editor_property("const_b", .12)
            assert edit.connect_material_expressions(mask, "", scatter, "A")
            assert edit.connect_material_property(scatter, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    plane = edit.create_material_expression(material, u.MaterialExpressionScalarParameter, -650, 500)
    plane.set_editor_property("parameter_name", "EmergenceSurfaceZ")
    plane.set_editor_property("default_value", UNCUT_Z)
    cut = edit.create_material_expression(material, u.MaterialExpressionCustom, -250, 505)
    cut.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT1)
    pins = []
    for name in ("Point", "SurfaceZ"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    cut.set_editor_property("inputs", pins)
    cut.set_editor_property("code", "return step(SurfaceZ, Point.z);")
    assert edit.connect_material_expressions(position, "", cut, "Point")
    assert edit.connect_material_expressions(plane, "", cut, "SurfaceZ")
    assert edit.connect_material_property(cut, "", u.MaterialProperty.MP_OPACITY_MASK)
    edit.recompile_material(material)
    assert u.EditorAssetLibrary.save_loaded_asset(material, False)
    return material


def ice_asset(material, name, rebuild=False):
    path = f"{ASSET_DIR}/{name}"
    shelf_only = name == SHELF_NAME
    vertices, colors, triangles = ice_geometry(shelf_only)
    buffers = u.GeometryScriptSimpleMeshBuffers()
    buffers.set_editor_property("vertices", [u.Vector(*p) for p in vertices])
    # The authoring checks use mathematical winding. Unreal's render mesh
    # uses the reverse winding for front faces in its left-handed space.
    buffers.set_editor_property("triangles", [u.IntVector(a, c, b) for a, b, c in triangles])
    buffers.set_editor_property("uv0", [u.Vector2D((x + z * .21) / 440 + .5,
                                                   (y + z * .16) / 340 + .5) for x, y, z in vertices])
    buffers.set_editor_property("vertex_colors", [u.LinearColor(d, f, 0.0, 1.0) for d, f in colors])
    mesh = u.DynamicMesh()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh, buffers)
    assert mesh.get_triangle_count() == len(triangles)
    assert u.GeometryScript_MeshQueries.get_is_closed_mesh(mesh)
    u.GeometryScript_Normals.set_per_face_normals(mesh)
    options = u.GeometryScriptCreateNewStaticMeshAssetOptions()
    options.set_editor_property("enable_collision", False)
    options.set_editor_property("enable_recompute_tangents", True)
    if u.EditorAssetLibrary.does_asset_exist(path):
        asset = u.load_asset(path)
        if rebuild:
            copy_options = u.GeometryScriptCopyMeshToAssetOptions()
            copy_options.set_editor_property("enable_recompute_tangents", True)
            _, outcome = u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(
                mesh, asset, copy_options, u.GeometryScriptMeshWriteLOD())
            assert outcome == u.GeometryScriptOutcomePins.SUCCESS
    else:
        asset, outcome = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh, path, options)
        assert asset and outcome == u.GeometryScriptOutcomePins.SUCCESS
    if asset.get_material(0) != material:
        asset.set_material(0, material)
    assert u.EditorAssetLibrary.save_loaded_asset(asset, True)
    REPORT.mkdir(parents=True, exist_ok=True)
    (REPORT / ("shelf-geometry.json" if shelf_only else "geometry.json")).write_text(json.dumps({
        "vertices": len(vertices), "triangles": len(triangles), "closed": True,
        "peakHeightsCm": [] if shelf_only else [height for height, _, _ in TIPS.values()],
    }), encoding="utf-8")
    return asset


class IceLanceV2Preview:
    active_seconds = RISE_TIME + HOLD_TIME + COLLAPSE_TIME

    def __init__(self, actors, origin, asset=None, shelf=None, review_material=None):
        self.origin = origin
        self.formation = self.spawn(actors, asset or u.load_asset(f"{ASSET_DIR}/{MESH_NAME}"),
                                    "Eislanze V2 – Polygonextrusion")
        self.shelf = self.spawn(actors, shelf or u.load_asset(f"{ASSET_DIR}/{SHELF_NAME}"),
                                "Eislanze V2 – ruhende Eisfläche")
        if review_material:
            self.formation.static_mesh_component.set_material(0, review_material)
            self.shelf.static_mesh_component.set_material(0, review_material)
        self.clipped_ice = self.formation.static_mesh_component.create_dynamic_material_instance(0)

    def spawn(self, actors, mesh, label):
        assert mesh, label
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, self.origin)
        actor.set_actor_label(label)
        component = actor.static_mesh_component
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_static_mesh(mesh)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        return actor

    def update(self, age):
        growth = min(1.0, age / RISE_TIME)
        collapse = max(0.0, min(1.0, (age - RISE_TIME - HOLD_TIME) / COLLAPSE_TIME))
        crossing_surface = age < RISE_TIME or collapse > 0
        offset = -TRAVEL_CM * (1 - growth + collapse)
        self.formation.set_actor_location(self.origin + u.Vector(0, 0, offset), False, False)
        self.clipped_ice.set_scalar_parameter_value(
            "EmergenceSurfaceZ", self.origin.z + ICE_SURFACE_CM if crossing_surface else UNCUT_Z)
        self.shelf.set_is_temporarily_hidden_in_editor(not crossing_surface or age >= self.active_seconds)
        self.formation.set_is_temporarily_hidden_in_editor(age >= self.active_seconds)


def open_review(asset, shelf):
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    assert not editor.get_game_world()
    world = u.EditorLoadingAndSavingUtils.new_blank_map(False)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    floor = actors.spawn_actor_from_class(u.StaticMeshActor, u.Vector(0, 0, -7))
    floor.static_mesh_component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Plane"))
    floor.set_actor_scale3d(u.Vector(45, 45, 1))
    key = actors.spawn_actor_from_class(u.DirectionalLight, u.Vector(0, 0, 500))
    key.set_actor_rotation(u.Rotator(pitch=-42, yaw=37), False)
    key.light_component.set_editor_property("intensity", 3.0)
    key.light_component.set_editor_property("forward_shading_priority", 1)
    fill = actors.spawn_actor_from_class(u.DirectionalLight, u.Vector(0, 0, 425))
    fill.set_actor_rotation(u.Rotator(pitch=-32, yaw=-111), False)
    fill.light_component.set_editor_property("intensity", 1.2)
    fill.light_component.set_editor_property("cast_shadows", False)
    lance = IceLanceV2Preview(actors, u.Vector(), asset, shelf)
    camera = u.Vector(55, -685, 253)
    editor.set_level_viewport_camera_info(
        camera, u.MathLibrary.find_look_at_rotation(camera, u.Vector(9, 0, 134)))
    viewport = levels.get_active_viewport_config_key()
    levels.editor_set_game_view(True, viewport)
    levels.set_level_viewport_fov(54.0, viewport)
    for command in ("r.MotionBlurQuality 0", "r.EyeAdaptationQuality 0", "ShowFlag.Grid 0"):
        u.SystemLibrary.execute_console_command(world, command)
    actors.clear_actor_selection_set()
    start = time.monotonic()
    snapshots = [("surface", .017), ("eruption", .16), ("formation", .85),
                 ("collapse", RISE_TIME + HOLD_TIME + .16)]

    def preview_tick(_delta):
        if editor.get_editor_world() != world:
            u.unregister_slate_post_tick_callback(handle)
            return
        elapsed = time.monotonic() - start
        age = elapsed % (lance.active_seconds + 1.0)
        lance.update(age)
        if snapshots and elapsed >= 6 and snapshots[0][1] <= age < snapshots[0][1] + .09:
            name, _ = snapshots.pop(0)
            u.AutomationLibrary.take_high_res_screenshot(1440, 900, str(REPORT / f"{name}.png"))

    handle = u.register_slate_post_tick_callback(preview_tick)
    u.log("Ice Lance V2 isolated review ready")


if __name__ == "__main__":
    assert Path(u.Paths.project_dir()).resolve() == HOST.resolve(), "Author V2 assets only in FrontendApiHost"
    REPORT.mkdir(parents=True, exist_ok=True)
    material = glacial_material("--rebuild-material" in sys.argv)
    rebuild_mesh = "--rebuild-mesh" in sys.argv
    asset = ice_asset(material, MESH_NAME, rebuild_mesh)
    shelf = ice_asset(material, SHELF_NAME, rebuild_mesh)
    if "--preview" in sys.argv:
        open_review(asset, shelf)
