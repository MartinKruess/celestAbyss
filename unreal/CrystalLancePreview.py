"""Rooted crystal growth for the editor-only Healer review, in centimetres."""
import math
import random

import unreal as u

from BuildIceLanceV2 import ASSET_DIR, MATERIAL_NAME
from HealerIceReviewMaterials import EDIT, connect, expression, ice, output
from WaterSpherePreview import build_mesh
from FrostBedPreview import FrostBed


def fraction(value):
    return max(0., min(1., value))


def ring_mesh(actor, rings, tip, uv_scale):
    # Close each loft at both ends. Ring vertices run counter-clockwise from above.
    count = len(rings[0])
    vertices = [point for ring in rings for point in ring] + [tip]
    faces = [(0, i + 1, i) for i in range(1, count - 1)]
    for row in range(len(rings) - 1):
        for i in range(count):
            a, b = row * count + i, row * count + (i + 1) % count
            faces.extend(((a, b, b + count), (a, b + count, a + count)))
    last = (len(rings) - 1) * count
    faces.extend((last + i, last + (i + 1) % count, len(vertices) - 1) for i in range(count))
    mesh = actor.get_dynamic_mesh_component().get_dynamic_mesh()
    build_mesh(mesh, vertices, faces, uv_scale)
    u.GeometryScript_Normals.set_per_face_normals(mesh)
    return vertices, faces


def crystal_surface():
    material = ice("M_LanceGrowthGlacier", 9, 3, .18, .24, opacity=(.76, .94))
    if not material:
        return None
    prop = u.MaterialProperty
    source = EDIT.get_material_property_input_node(material, prop.MP_BASE_COLOR)
    if source.get_name().startswith("MaterialExpressionCustom"):
        return material
    normal = expression(material, u.MaterialExpressionPixelNormalWS, -600, 1250)
    position = expression(material, u.MaterialExpressionWorldPosition, -600, 1400)
    tint = expression(material, u.MaterialExpressionCustom, 280, 1150,
                      output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
                      code="""
float light = saturate(dot(N, normalize(float3(.7,-.52,.62))) * .74 + .34);
float tip = smoothstep(190.,300.,P.z);
float3 blue = float3(.065,.28,.44) + Base * .65;
float3 pale = float3(.81,.94,1.00);
return lerp(blue,pale,saturate(light*light*.90 + tip*.38));
""")
    pins = []
    for name in ("Base", "N", "P"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    tint.set_editor_property("inputs", pins)
    connect(source, tint, "Base")
    connect(normal, tint, "N")
    connect(position, tint, "P")
    output(tint, prop.MP_BASE_COLOR)
    scatter = expression(material, u.MaterialExpressionMultiply, 510, 1150, const_b=.82)
    connect(tint, scatter, "A")
    output(scatter, prop.MP_EMISSIVE_COLOR)
    EDIT.recompile_material(material)
    return material

class CrystalLancePreview:
    active_seconds = 4.

    def __init__(self, actors, origin):
        self.crystals = []

        fallback = u.load_asset(f"{ASSET_DIR}/{MATERIAL_NAME}")
        crystal = crystal_surface() or fallback
        rime = ice("M_LanceGrowthRime", 3, 3, .82, .43) or fallback
        rng = random.Random(29)

        def spawn(label, offset, material):
            actor = actors.spawn_actor_from_class(u.DynamicMeshActor, origin + offset)
            actor.set_actor_label(label)
            component = actor.get_dynamic_mesh_component()
            component.set_material(0, material)
            component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            return actor

        self.bed = FrostBed(spawn, rime)
        # Preserve the reviewed crystal facets from the original seeded layout.
        for _ in range(84):
            rng.random()

        # Root XY, height, base radius, tip displacement XY, growth onset.
        specs = [(4, 3, 300, 50, -57, 5, .40), (20, 1, 180, 28, -18, 7, .72),
                 (-7, -5, 146, 31, -47, -4, .83), (24, -9, 117, 21, 9, 5, .86),
                 (-27, 9, 83, 23, -28, 3, 1.04), (2, -24, 78, 20, -13, -7, .77),
                 (36, 8, 63, 19, 24, 3, 1.08), (-43, -8, 34, 14, -13, -4, .92)]
        # Extra tip reach in cm. Keep the joined lower quarter intact.
        tip_offsets = {1: (24, 1), 2: (-16, -7), 4: (-14, 3), 5: (2, -18)}
        for i, (x, y, height, radius, dx, dy, onset) in enumerate(specs):
            tip_x, tip_y = tip_offsets.get(i, (0, 0))
            actor = spawn("Eislanze – Kristall %02d" % i, u.Vector(x, y, 1), crystal)
            angles = [math.tau * (j + rng.uniform(-.20, .20)) / 9 for j in range(9)]
            widths = [rng.uniform(.83, 1.13) for _ in angles]
            rings = []
            for level, width in ((0, .8), (.14, 1), (.43, .77), (.64, .55), (.83, .28)):
                ring = []
                for angle, w in zip(angles, widths):
                    z = level + (rng.uniform(-.04, .04) if level else 0)
                    bend = max(0., (z - .25) / .75) ** 1.4
                    ring.append(u.Vector(dx*z + tip_x*bend + radius*w*width*math.cos(angle),
                                         dy*z + tip_y*bend + radius*.77*w*width*math.sin(angle), height*z))
                rings.append(ring)
            geometry = ring_mesh(actor, rings, u.Vector(dx + tip_x, dy + tip_y, height), 105)
            if i == 0:
                self.main_geometry = geometry
            self.crystals.append((actor, onset))

    def update(self, age):
        self.bed.update(age, age <= self.active_seconds)
        for actor, onset in self.crystals:
            t = fraction((age - onset) / (2 - onset))
            height = t ** 1.95
            actor.set_is_temporarily_hidden_in_editor(t <= 0 or age > self.active_seconds)
            actor.set_actor_scale3d(u.Vector(max(.001, t**.98), max(.001, t**.91), max(.001, height)))
