"""Dendritic rime trails and the slower ice accretion under the lance."""
import math
import random
import unreal as u

from HealerIceReviewMaterials import EDIT, REVIEW, connect, expression, material, output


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

        self.base = spawn("Eislanze – gewachsene Frostbasis", u.Vector(0, 0, .46), rime)
        component = self.base.get_dynamic_mesh_component()
        mesh = component.get_dynamic_mesh()
        vertices = [u.Vector(0, 0, 11)]
        triangles = []
        count = 76
        for row in range(1, 8):
            t = row / 7
            for j in range(count):
                a = math.tau*j/count
                contour = 1 + .12*math.sin(3*a+.7) + .08*math.cos(7*a) + .04*math.sin(13*a+.6)
                x, y = 78*t*contour*math.cos(a), 49*t*contour*math.sin(a)
                relief = math.sin(.15*x+.07*y) + .68*math.cos(.16*y-.04*x)
                vertices.append(u.Vector(x, y, .12 + (1-t**2)*(10 + 2*relief)))
                lo = 1 + (row-1)*count
                b, c = lo+j, lo+(j+1)%count
                if row == 1:
                    triangles.append(u.IntVector(0,c,b))
                else:
                    triangles.extend((u.IntVector(b-count,c,b), u.IntVector(b-count,c-count,c)))
        buffers = u.GeometryScriptSimpleMeshBuffers()
        buffers.vertices, buffers.triangles = vertices, triangles
        buffers.uv0 = [u.Vector2D(v.x/69, v.y/69) for v in vertices]
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh, buffers)
        u.GeometryScript_Normals.set_per_vertex_normals(mesh)

    def update(self, age, visible):
        self.veins.set_is_temporarily_hidden_in_editor(not visible)
        self.clock.set_scalar_parameter_value("GrowthAge", age)
        t = min(1., max(0., (age-.52)/1.30))
        self.base.set_is_temporarily_hidden_in_editor(not visible or t <= 0)
        width = max(.001, t*(2-t))
        self.base.set_actor_scale3d(u.Vector(width, width, max(.001,t*t)))
