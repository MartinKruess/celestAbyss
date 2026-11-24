"""Build a beveled review mesh with UVs matched to the light sword atlas."""

import math

import unreal as u

from HealerIceReviewMaterials import REVIEW


ASSET = f"{REVIEW}/SM_LightSwordAtlasCollaredReview"
ATLAS_WIDTH = 1774.
ATLAS_HEIGHT = 887.


def sword_mesh():
    if u.EditorAssetLibrary.does_asset_exist(ASSET):
        return u.load_asset(ASSET)
    vertices, uv, triangles = [], [], []

    def loft(rows):
        start = len(vertices)
        span = len(rows[0])
        for row in rows:
            for x, y, z, px, py in row:
                vertices.append(u.Vector(x, y, z))
                uv.append(u.Vector2D(px / ATLAS_WIDTH, py / ATLAS_HEIGHT))
        for layer in range(len(rows) - 1):
            for side in range(span):
                a = start + layer * span + side
                b = start + layer * span + (side + 1) % span
                triangles.extend((u.IntVector(a, a + span, b), u.IntVector(b, a + span, b + span)))
        end = len(vertices) - span
        for i in range(1, span - 1):
            triangles.extend((u.IntVector(start, start + i, start + i + 1),
                              u.IntVector(end, end + i + 1, end + i)))

    blade = []
    for z, picture_y, low, high, ridge in (
        (24., 693., 411., 435., .78), (31., 646., 406., 440., 1.00),
        (38., 601., 392., 454., 1.29), (47., 539., 391., 454., 1.30),
        (78., 323., 388., 452., 1.15), (100., 175., 388., 451., 1.08),
        (109., 112., 378., 453., .92), (116., 62., 398., 441., .59),
        (121., 20., 419., 427., .16), (122., 14., 422., 424., .035),
    ):
        blade.append((
            ((low - 423.) * .157, 0., z, low, picture_y),
            (0., -ridge, z, 423., picture_y),
            ((high - 423.) * .157, 0., z, high, picture_y),
            (0., ridge, z, 423., picture_y),
        ))
    loft(blade)

    guard = []
    # Atlas contour crosses the central diamond and follows the curved arms.
    for x, top, bottom, ridge in (
        (565., 216., 219., .15), (592., 197., 228., .64),
        (620., 175., 249., 1.22), (638., 184., 239., 1.47),
        (690., 195., 226., 1.46), (737., 184., 241., 1.62),
        (769., 155., 273., 1.99), (799., 139., 302., 2.48),
        (828., 155., 274., 1.99), (859., 181., 246., 1.65),
        (908., 195., 226., 1.43), (958., 184., 238., 1.45),
        (979., 174., 249., 1.22), (1007., 195., 230., .66),
        (1032., 215., 220., .15),
    ):
        middle = (top + bottom) * .5
        width = (x - 799.) * .104
        guard.append((
            (width, 0., 17. + (bottom - 214.) * .122, x, bottom),
            (width, -ridge, 17. + (middle - 214.) * .122, x, middle),
            (width, 0., 17. + (top - 214.) * .122, x, top),
            (width, ridge, 17. + (middle - 214.) * .122, x, middle),
        ))
    loft(guard)

    # This lower fitting wraps both sides of the blade root. Its UVs follow
    # the ornament directly beneath the diamond on the same atlas island.
    collar = []
    for z, width, left, right, picture_y, edge, ridge in (
        (22.0, 3.15, 765., 828., 263., .79, 2.15),
        (25.5, 3.12, 766., 828., 294., .90, 2.46),
        (30.0, 2.72, 769., 828., 328., .93, 2.50),
        (35.0, 4.56, 731., 866., 340., .62, 2.39),
        (37.0, 4.19, 747., 851., 366., .62, 2.25),
        (40.0, 3.52, 758., 840., 407., .74, 2.07),
        (45.0, 2.36, 772., 825., 484., .89, 1.87),
        (49.0, 1.58, 782., 814., 542., 1.00, 1.62),
        (52.0, .04, 798., 801., 599., 1.34, 1.43),
    ):
        collar.append((
            (-width, -edge, z, left, picture_y),
            (0., -ridge, z, 799., picture_y),
            (width, -edge, z, right, picture_y),
            (width, edge, z, right, picture_y),
            (0., ridge, z, 799., picture_y),
            (-width, edge, z, left, picture_y),
        ))
    loft(collar)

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
