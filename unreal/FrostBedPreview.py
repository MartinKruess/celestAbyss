"""Dendritic rime trails and the slower ice accretion under the lance."""
import math
import random
import unreal as u

from FrostSurfaceGrowth import freeze_surface

from HealerIceReviewMaterials import EDIT, REVIEW, connect, expression, material, output, ice


def fern_material():
    target, created = material("M_LanceDendriticRime", u.BlendMode.BLEND_MASKED, REVIEW)
    if created:
        layers = expression(target, u.MaterialExpressionVertexColor, -420, 0)
        clock = expression(target, u.MaterialExpressionScalarParameter, -420, 200,
                           parameter_name="GrowthAge", default_value=0.)
        reveal = expression(target, u.MaterialExpressionSubtract, -120, 180)
        connect(clock, reveal, "A")
        connect(layers, reveal, "B", "R")
        # Masked materials threshold at 1/3 by default; the difference is in seconds.
        target.set_editor_property("opacity_mask_clip_value", .001)
        output(reveal, u.MaterialProperty.MP_OPACITY_MASK)
        pale = expression(target, u.MaterialExpressionConstant3Vector, -400, -280,
                          constant=u.LinearColor(.87, .96, 1., 1.))
        blue = expression(target, u.MaterialExpressionConstant3Vector, -400, -430,
                          constant=u.LinearColor(.14, .42, .56, 1.))
        tint = expression(target, u.MaterialExpressionLinearInterpolate, -130, -240)
        connect(blue, tint, "A")
        connect(pale, tint, "B")
        connect(layers, tint, "Alpha", "G")
        output(tint, u.MaterialProperty.MP_BASE_COLOR)
        glow = expression(target, u.MaterialExpressionMultiply, 120, -100, const_b=.50)
        connect(tint, glow, "A")
        output(glow, u.MaterialProperty.MP_EMISSIVE_COLOR)
        EDIT.recompile_material(target)
    return target


class FrostBed:
    def __init__(self, spawn, rime):
        rng = random.Random(2917)
        seeds = []
        needles = []
        needle_rng = random.Random(2931)
        self.veins = spawn("Eisblumen – verzweigter Bodenreif", u.Vector(0, 0, .42), fern_material())
        vertices, colors, triangles = [], [], []

        def branch(x, y, heading, length, width, age, speed, depth):
            # A continuous tapered ribbon. Children inherit the moment at
            # which the travelling growth front actually reaches their fork.
            steps = (4, 7, 13)[depth]
            start = len(vertices)
            forks = []
            for j in range(steps + 1):
                t = j / steps
                if depth >= 1 or j == steps:
                    seeds.append((x, y, age))
                half = width * (1. - .96*t) * rng.uniform(.87, 1.12)
                nx, ny = -math.sin(heading)*half, math.cos(heading)*half
                for sign in (-1, 1):
                    vertices.append(u.Vector(x + sign*nx, y + sign*ny, depth*.065))
                    colors.append(u.LinearColor(age, .55 + .4*t + sign*.045, 0., 1.))
                if j:
                    a = start + 2*j - 2
                    triangles.extend((u.IntVector(a, a+1, a+2), u.IntVector(a+2, a+1, a+3)))
                if depth and 0 < j < steps-1 and rng.random() < (.83 if depth == 2 else .68):
                    side = 1 if j % 2 else -1
                    forks.append((x, y, heading + side*rng.uniform(.49, 1.05),
                                  length*rng.uniform(.17, .43)*(1.-.4*t),
                                  half*rng.uniform(.37, .68), age, speed*rng.uniform(.62, 1.15), depth-1))
                # Short paired needles give the larger side branches a feathery edge.
                # Queue them separately to preserve the paths of the original veins.
                if depth == 1 and 0 < j < steps-1:
                    for side in (-1, 1):
                        if needle_rng.random() < .84:
                            reach = length * needle_rng.uniform(.20, .48) * (1. - .52*t)
                            needles.append((x, y, heading + side*needle_rng.uniform(.65, 1.1),
                                            reach, max(.23, half*.50), age,
                                            speed*needle_rng.uniform(.60, .89), 0))
                elif depth == 2 and j in (2, 5, 8, 10):
                    # An extra fan fills some of the open spaces between primary forks.
                    side = -1 if j % 2 else 1
                    for spread in (.56, .83, 1.05):
                        needles.append((x, y, heading + side*spread,
                                        length*needle_rng.uniform(.12, .25), max(.35, half*.36),
                                        age, speed*.82, 0))
                heading += rng.uniform(-.17, .17)
                x += math.cos(heading)*length/steps
                y += math.sin(heading)*length/steps
                age += length/steps/speed
            for fork in forks:
                branch(*fork)

        for i in range(14):
            angle = math.tau*(i + rng.uniform(-.42, .42))/14
            x = math.cos(angle)*rng.uniform(78, 103)
            y = math.sin(angle)*rng.uniform(52, 78)
            heading = math.atan2(rng.uniform(-15, 15)-y, rng.uniform(-18, 18)-x)
            branch(x, y, heading, math.hypot(x,y)*rng.uniform(.83, 1.08),
                   rng.uniform(.78, 2.05), rng.uniform(.0, .21), rng.uniform(119, 213), 2)
        for needle in needles:
            branch(*needle)
        buffers = u.GeometryScriptSimpleMeshBuffers()
        buffers.vertices, buffers.triangles, buffers.vertex_colors = vertices, triangles, colors
        component = self.veins.get_dynamic_mesh_component()
        mesh = component.get_dynamic_mesh()
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh, buffers)
        u.GeometryScript_Normals.set_per_face_normals(mesh)
        self.clock = component.create_dynamic_material_instance(0)

        coating = ice("M_LanceCoalescingIce", 9, 3, .38, .28) or rime
        if coating == rime:
            # A dedicated mask is also needed on review hosts without the optional textures.
            coating = fern_material()
        else:
            coating.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
            if not EDIT.get_material_property_input_node(coating, u.MaterialProperty.MP_OPACITY_MASK):
                clock = expression(coating, u.MaterialExpressionScalarParameter, -430, 850,
                                   parameter_name="GrowthAge", default_value=0.)
                layers = expression(coating, u.MaterialExpressionVertexColor, -430, 1020)
                reveal = expression(coating, u.MaterialExpressionSubtract, -150, 890)
                connect(clock, reveal, "A")
                connect(layers, reveal, "B", "R")
                coating.set_editor_property("opacity_mask_clip_value", .001)
                output(reveal, u.MaterialProperty.MP_OPACITY_MASK)
                EDIT.recompile_material(coating)
        self.base = spawn("Eislanze - zusammenwachsender Bodenfrost", u.Vector(0, 0, .18), coating)
        component = self.base.get_dynamic_mesh_component()
        mesh = component.get_dynamic_mesh()
        columns, rows, surface = freeze_surface(seeds)
        vertices = [u.Vector(x,y,height) for x,y,height,_,_ in surface]
        colors = [u.LinearColor(min(1., time/3.), .2+.75*ridge, 0., 1.)
                  for _,_,_,time,ridge in surface]
        triangles = []
        for row in range(rows-1):
            for col in range(columns-1):
                a = row*columns+col
                triangles.extend((u.IntVector(a,a+columns,a+1),
                                  u.IntVector(a+1,a+columns,a+columns+1)))
        buffers = u.GeometryScriptSimpleMeshBuffers()
        buffers.vertices, buffers.triangles, buffers.vertex_colors = vertices, triangles, colors
        buffers.uv0 = [u.Vector2D(v.x/69, v.y/69) for v in vertices]
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh, buffers)
        u.GeometryScript_Normals.set_per_vertex_normals(mesh)
        self.coating_clock = component.create_dynamic_material_instance(0)

    def update(self, age, visible):
        self.veins.set_is_temporarily_hidden_in_editor(not visible)
        self.clock.set_scalar_parameter_value("GrowthAge", age)
        self.coating_clock.set_scalar_parameter_value("GrowthAge", min(age, 2.5)/3.)
        t = min(1., max(0., (age-.70)/1.1))
        self.base.set_is_temporarily_hidden_in_editor(not visible or age < .62)
        self.base.set_actor_scale3d(u.Vector(1., 1., .015 + .985*t*t*(3.-2.*t)))
