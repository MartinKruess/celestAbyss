"""Build a beveled review mesh with UVs matched to the light sword atlas."""

import math

import unreal as u

from HealerIceReviewMaterials import REVIEW


ASSET = f"{REVIEW}/SM_LightSwordAtlasContinuousReview"
ATLAS_WIDTH = 1774.
ATLAS_HEIGHT = 887.


def triangulate(outline):
    def area(a, b, c):
        ax, az = outline[a]
        bx, bz = outline[b]
        cx, cz = outline[c]
        return (bx - ax) * (cz - az) - (bz - az) * (cx - ax)

    remaining = list(range(len(outline)))
    triangles = []
    while len(remaining) > 3:
        for i, b in enumerate(remaining):
            a = remaining[i - 1]
            c = remaining[(i + 1) % len(remaining)]
            if area(a, b, c) <= 1.e-5:
                continue
            if any(min(area(a, b, j), area(b, c, j), area(c, a, j)) > -1.e-6
                   for j in remaining if j not in (a, b, c)):
                continue
            triangles.append((a, b, c))
            remaining.pop(i)
            break
        else:
            raise ValueError("The light sword outline must be a simple counter-clockwise polygon")
    return triangles + [tuple(remaining)]


def inset_outline(outline):
    result = []
    for i, (x, z) in enumerate(outline):
        ax, az = outline[i - 1]
        bx, bz = outline[(i + 1) % len(outline)]
        incoming = math.hypot(x - ax, z - az)
        outgoing = math.hypot(bx - x, bz - z)
        nx, nz = -(z - az) / incoming, (x - ax) / incoming
        mx, mz = -(bz - z) / outgoing, (bx - x) / outgoing
        offset = min(.33, .24 * incoming, .24 * outgoing) / max(.40, 1. + nx * mx + nz * mz)
        result.append((x + (nx + mx) * offset, z + (nz + mz) * offset))
    return result


def add_blade_and_guard(vertices, uv, colors, triangles):
    # One perimeter from the guard's shoulder, along the narrow throat and its
    # outward point, then down the blade. Mirror the contour about the center.
    shoulder_pixels = (
        (774., 149.), (758., 175.), (730., 185.), (690., 195.),
        (652., 192.), (629., 164.), (608., 181.), (584., 199.), (565., 217.),
        (593., 216.), (615., 228.), (630., 248.), (647., 230.), (670., 221.),
        (700., 226.), (724., 241.), (738., 258.), (744., 275.),
        (747., 294.), (747., 308.), (743., 320.), (735., 331.), (725., 342.),
        (734., 352.), (741., 365.), (746., 381.), (749., 399.), (751., 426.),
    )
    shoulder = [((px - 799.) * .104, 17. + (py - 214.) * .122) for px, py in shoulder_pixels]
    edge = shoulder + [(-4.99, 80.), (-4.90, 104.), (-4.36, 111.),
                       (-2.50, 117.), (-.53, 121.2)]
    outline = [(0., 17. + (139. - 214.) * .122), *[(-x, z) for x, z in edge], (0., 122.), *reversed(edge)]
    face = inset_outline(outline)
    cap = triangulate(face)
    span = len(outline)
    start = len(vertices)
    for contour, depth in ((face, -1.44), (outline, -.61), (outline, .61), (face, 1.44)):
        for x, z in contour:
            vertices.append(u.Vector(x, depth, z))
            uv.append(u.Vector2D((799. + x / .104) / ATLAS_WIDTH, (214. + (z - 17.) / .122) / ATLAS_HEIGHT))
            colors.append(u.LinearColor(1, 0, 0, 1))
    for layer in range(3):
        for i in range(span):
            a = start + layer * span + i
            b = start + layer * span + (i + 1) % span
            triangles.extend((u.IntVector(a, b, a + span), u.IntVector(b, b + span, a + span)))
    end = start + span * 3
    triangles.extend(u.IntVector(start + a, start + c, start + b) for a, b, c in cap)
    triangles.extend(u.IntVector(end + a, end + b, end + c) for a, b, c in cap)


def sword_mesh():
    if u.EditorAssetLibrary.does_asset_exist(ASSET):
        return u.load_asset(ASSET)
    vertices, uv, colors, triangles = [], [], [], []

    def loft(rows):
        start = len(vertices)
        span = len(rows[0])
        for row in rows:
            for x, y, z, px, py in row:
                vertices.append(u.Vector(x, y, z))
                uv.append(u.Vector2D(px / ATLAS_WIDTH, py / ATLAS_HEIGHT))
                colors.append(u.LinearColor(0, 0, 0, 1))
        for layer in range(len(rows) - 1):
            for side in range(span):
                a = start + layer * span + side
                b = start + layer * span + (side + 1) % span
                triangles.extend((u.IntVector(a, a + span, b), u.IntVector(b, a + span, b + span)))
        end = len(vertices) - span
        for i in range(1, span - 1):
            triangles.extend((u.IntVector(start, start + i, start + i + 1),
                              u.IntVector(end, end + i + 1, end + i)))

    add_blade_and_guard(vertices, uv, colors, triangles)

    def grip_row(z, radius, picture_y):
        return [
            (radius * math.cos(i * math.tau / 12), radius * math.sin(i * math.tau / 12),
             z, 587. + 87. * i / 11, picture_y) for i in range(12)
        ]

    loft([grip_row(z, r, py) for z, r, py in (
        (-16., 1.46, 613.), (-13., 1.70, 595.), (-11., 1.77, 572.),
        (4., 1.83, 417.), (8., 1.94, 382.), (11., 1.63, 368.),
    )])

    pommel = []
    for z, radius, py, dx, ridge in (
        (-26., .07, 392., .6, .07), (-23., 2.10, 420., 21., 1.00),
        (-19.6, 3.95, 460., 49., 1.62), (-16., 2.45, 498., 25., .98),
        (-13.5, .85, 519., 9., .44),
    ):
        pommel.append(((-radius, 0., z, 1010. - dx, py), (0., -ridge, z, 1010., py),
                       (radius, 0., z, 1010. + dx, py), (0., ridge, z, 1010., py)))
    loft(pommel)

    buffers = u.GeometryScriptSimpleMeshBuffers()
    buffers.set_editor_property("vertices", vertices)
    buffers.set_editor_property("triangles", triangles)
    buffers.set_editor_property("uv0", uv)
    buffers.set_editor_property("vertex_colors", colors)
    mesh = u.DynamicMesh()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh, buffers)
    assert mesh.get_triangle_count() == len(triangles)
    assert u.GeometryScript_MeshQueries.get_is_closed_mesh(mesh)
    u.GeometryScript_Normals.set_per_face_normals(mesh)
    options = u.GeometryScriptCreateNewStaticMeshAssetOptions()
    options.set_editor_property("enable_collision", False)
    options.set_editor_property("enable_recompute_tangents", True)
    asset, outcome = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh, ASSET, options)
    assert asset and outcome == u.GeometryScriptOutcomePins.SUCCESS
    assert u.EditorAssetLibrary.save_loaded_asset(asset)
    u.log(f"Light sword atlas mesh built: {len(vertices)} vertices, {len(triangles)} triangles")
    return asset
