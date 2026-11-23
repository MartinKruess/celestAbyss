"""Continuous, twisted ice geometry for the binding gallery."""

from math import ceil, cos, pi, sin, tau

import unreal as u

from OpenIceVineBindingPrototype import COIL_ENTRY, VINE_RADIUS, cross, dot, unit


SIDES = 10
RING_SPACING = 3.5
THORNS = ((19, 8, 7), (42, 10, 9), (69, 8, 8), (97, 7, 7),
          (127, 6, 6), (156, 7, 7), (187, 5, 6), (217, 6, 6), (247, 4, 5), (273, 4, 5))


def sample_rings(points):
    """Keep the authored bends and subdivide longer edges for the thorn roots."""
    rings = [(points[0], 0.0)]
    distance = 0.0
    for start, end in zip(points, points[1:]):
        delta = end - start
        length = delta.length()
        steps = ceil(length / RING_SPACING)
        for step in range(1, steps + 1):
            fraction = step / steps
            rings.append((start + delta * fraction, distance + length * fraction))
        distance += length
    return rings


def draw_gallery_vine(mesh, points, base, axis, entry_hint, coiled=True):
    vertices, colors, faces = [], [], []
    rings = sample_rings(points)
    if len(rings) < 2:
        mesh.reset()
        return
    total = rings[-1][1]
    has_coil = coiled and len(points) > COIL_ENTRY + 1
    coil_start = sum((b - a).length() for a, b in zip(points[:COIL_ENTRY], points[1:COIL_ENTRY + 1]))
    normal = entry_hint
    for index, (center, distance) in enumerate(rings[:-1]):
        tangent = unit(rings[index + 1][0] - rings[max(0, index - 1)][0])
        normal = unit(normal - tangent * dot(normal, tangent))
        binormal = cross(tangent, normal)
        remaining = total - distance
        tip_scale = min(1.0, remaining / 12.0)
        width = VINE_RADIUS * (.68 + .32 * tip_scale) * (.89 + .11 * cos(distance * .18))
        thorn = sweep = 0.0
        outward = entry_hint
        if has_coil and distance > coil_start - 8:
            radial = center - base
            radially_outward = unit(radial - axis * dot(radial, axis))
            blend = min(1.0, (distance - coil_start + 8) / 12)
            outward = entry_hint * (1 - blend) + radially_outward * blend
        for thorn_index, (position, height, root) in enumerate(THORNS):
            if abs(distance - position) < root:
                profile = .5 + .5 * cos(pi * (distance - position) / root)
                thorn = height * profile * tip_scale
                sweep = thorn * (.3 + .18 * thorn / height)
                if distance < coil_start or not has_coil:
                    outward = outward + cross(tangent, outward) * (.8 if thorn_index % 2 else -.8)
                break
        thorn_axis = unit(outward - tangent * dot(outward, tangent))
        twist = distance * .064
        for side in range(SIDES):
            angle = tau * side / SIDES + twist
            lateral, vertical = cos(angle), sin(angle)
            direction = normal * lateral + binormal * vertical
            crest = max(0.0, dot(direction, thorn_axis)) ** 4
            # The point sweeps back into the next ring, with the base formed by the stem itself.
            vertex = (center + normal * (width * lateral) + binormal * (.68 * width * vertical)
                      + thorn_axis * (thorn * crest) + tangent * (sweep * crest))
            vertices.append(vertex)
            colors.append(u.LinearColor(.56 + .18 * lateral, .34 + .25 * (side % 2), 0, 1))
    tip = len(vertices)
    vertices.append(points[-1])
    colors.append(u.LinearColor(.94, .95, 0, 1))
    for side in range(1, SIDES - 1):
        faces.append((0, side, side + 1))
    for start in range(0, tip - SIDES, SIDES):
        for side in range(SIDES):
            a = start + side
            b = start + (side + 1) % SIDES
            faces.extend(((a, a + SIDES, b), (b, a + SIDES, b + SIDES)))
    last = tip - SIDES
    faces.extend((last + side, tip, last + (side + 1) % SIDES) for side in range(SIDES))

    buffers = u.GeometryScriptSimpleMeshBuffers()
    buffers.set_editor_property("vertices", vertices)
    buffers.set_editor_property("triangles", [u.IntVector(*face) for face in faces])
    buffers.set_editor_property("uv0", [u.Vector2D((p.x + p.z * .3) / 150, (p.y + p.z * .25) / 150)
                                        for p in vertices])
    buffers.set_editor_property("vertex_colors", colors)
    mesh.reset()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh, buffers)
    u.GeometryScript_Normals.set_per_face_normals(mesh)
