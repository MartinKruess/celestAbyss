"""One elemental flow that spirals up the body and divides at the shoulders."""

import math

import unreal as u

from HealerIceReviewMaterials import EDIT, connect, expression, output
from WaterPowerPreview import water_buffers, water_material
from WindSlasherPreview import WIND_TEXTURE, wind_material


SIDES = ("l", "r")
FIRE_ASSETS = "/Game/Combat/Projectiles/Arrow/Fire"


def unit(vector):
    return vector * (1. / vector.length())


def element_surface():
    material = u.new_object(u.Material)
    material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("two_sided", True)
    nodes = {"UV": expression(material, u.MaterialExpressionTextureCoordinate, -600, 0)}
    for index, name in enumerate(("Age", "Visibility"), 1):
        nodes[name] = expression(material, u.MaterialExpressionScalarParameter, -600, index * 100,
                                 parameter_name=name)
    shape = expression(material, u.MaterialExpressionCustom, -260, 0,
                       output_type=u.CustomMaterialOutputType.CMOT_FLOAT4, code="""
    float along = UV.x;
    float behind = Age - along;
    float sweep = smoothstep(-.024,.045,behind) * (1.-smoothstep(.16,.32,behind));
    float ends = smoothstep(0.,.035,along) * (1.-smoothstep(.95,1.,along));
    float around = UV.y * 6.2831853;
    float ripple = .54+.46*sin(2.*around + 23.*along - 9.*Age);
    float highlights = pow(saturate(.5+.5*cos(3.*around - 43.*along + 11.*Age)), 5.);
    float3 color = lerp(float3(.32,.39,.43), float3(.35,.26,.17), smoothstep(.18,.31,along));
    color = lerp(color, float3(.15,.29,.40), smoothstep(.43,.56,along));
    color = lerp(color, float3(.28,.23,.35), smoothstep(.68,.82,along));
    color = lerp(color, float3(.46,.24,.17), smoothstep(.85,.99,along));
    return float4(color*(.66+.38*highlights), sweep*ends*Visibility*(.45+.37*ripple));
""")
    pins = []
    for name in nodes:
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    shape.set_editor_property("inputs", pins)
    for name, node in nodes.items():
        connect(node, shape, name)
    color = expression(material, u.MaterialExpressionComponentMask, 45, 0, r=True, g=True, b=True, a=False)
    opacity = expression(material, u.MaterialExpressionComponentMask, 45, 130, r=False, g=False, b=False, a=True)
    connect(shape, color, "")
    connect(shape, opacity, "")
    output(color, u.MaterialProperty.MP_EMISSIVE_COLOR)
    output(opacity, u.MaterialProperty.MP_OPACITY)
    EDIT.recompile_material(material)
    return material


def stone_surface():
    material = u.new_object(u.Material)
    color = expression(material, u.MaterialExpressionConstant3Vector, -300, 0,
                       constant=u.LinearColor(.24, .15, .085, 1.))
    roughness = expression(material, u.MaterialExpressionConstant, -300, 100, r=.88)
    output(color, u.MaterialProperty.MP_BASE_COLOR)
    output(roughness, u.MaterialProperty.MP_ROUGHNESS)
    EDIT.recompile_material(material)
    return material


class LordOfElementsPreview:
    FLOW_SECONDS = 1.65
    ARM_START = .65

    def __init__(self, actors, editor, origin, skill):
        self.editor = editor
        self.origin = origin
        self.cast = skill["castTimeSeconds"]
        self.finish = self.cast + self.FLOW_SECONDS + 1.25
        self.surface = element_surface()
        stone = stone_surface()
        plane = u.load_asset("/Engine/BasicShapes/Plane")
        mannequin = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
        shards = [u.load_asset(f"/Game/Combat/VFX/HealerIce/SM_WaterSphere_Shard{index}") for index in range(4)]
        assert plane and mannequin and all(shards)

        figure = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin)
        figure.set_actor_label("Herr der Elemente – Druide")
        figure.set_actor_rotation(u.Rotator(yaw=146.), False)
        self.body = figure.skeletal_mesh_component
        self.body.set_skeletal_mesh_asset(mannequin)
        self.body.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        body_frames = self.body_frames()
        branch = body_frames[-1][0] + self.origin
        self.spirals = [self.make_spiral(actors, "Spirale vom Boden zum Kopf", body_frames, self.surface)]
        self.spirals.extend(self.make_spiral(actors, f"Spirale um Arm {side}", self.arm_frames(side, branch),
                                             self.surface) for side in SIDES)
        water = water_material()
        self.water = self.make_spiral(actors, "Wasser am Kopf", self.head_water_frames(), water)
        air = wind_material(u.load_asset(WIND_TEXTURE))
        self.wind = [self.card(actors, plane, "Wind an den Füßen", air) for _ in range(6)]
        for _, tint in self.wind:
            tint.set_scalar_parameter_value("Mode", 1.)
        flame, spark = (u.load_asset(f"{FIRE_ASSETS}/M_FireArrow{name}") for name in ("Flame", "Spark"))
        assert flame and spark
        self.fire = {}
        for side in SIDES:
            particles = [self.card(actors, plane, "Flammenpartikel von Unterarm bis Finger", flame)
                         for _ in range(12)]
            particles.extend(self.card(actors, plane, "Glut vom Unterarm", spark) for _ in range(4))
            for index, (_, tint) in enumerate(particles):
                tint.set_scalar_parameter_value("Seed", index * 1.71 + (side == "r") * .8)
                tint.set_scalar_parameter_value("Heat", .55 + .12 * (index % 4))
            self.fire[side] = particles
        self.stones = []
        for index in range(5):
            actor = self.mesh(actors, shards[index % len(shards)], "Erdstein am Torso")
            component = actor.static_mesh_component
            component.set_material(0, stone)
            _, extent, _ = u.SystemLibrary.get_component_bounds(component)
            scale = (3.2 + (index % 3) * .85) / max(extent.x, extent.y, extent.z)
            self.stones.append((actor, scale))

    def mesh(self, actors, mesh, name):
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, self.origin)
        actor.set_actor_label(f"Herr der Elemente – {name}")
        actor.set_is_temporarily_hidden_in_editor(True)
        component = actor.static_mesh_component
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_static_mesh(mesh)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        return actor

    def card(self, actors, mesh, name, surface):
        actor = self.mesh(actors, mesh, name)
        material = actor.static_mesh_component.create_dynamic_material_instance(0, surface)
        return actor, material

    def head_water_frames(self):
        frames = []
        for index in range(97):
            t = index / 96.
            angle = math.tau * (1.65 * t + .2)
            radial = u.Vector(math.cos(angle), math.sin(angle), 0.)
            position = radial * (17. + 3. * math.sin(math.pi * t))
            position += u.Vector(0., 0., 3. + 19. * t + 3.5 * math.sin(angle))
            width = 2. + 2.5 * math.sin(math.pi * t)
            frames.append((position, radial, width, width * .66, t))
        return frames

    def body_frames(self):
        shoulder_axis = (self.body.get_socket_location("upperarm_l") - self.body.get_socket_location("upperarm_r"))
        shoulder_axis *= 1. / shoulder_axis.length()
        front = shoulder_axis.cross(u.Vector(0, 0, 1.))
        head = self.body.get_socket_location("head") - self.origin + u.Vector(0, 0, 12.)
        # The larger lower turns wrap both legs, then the radius narrows at the neck and head.
        profiles = ((6., 45., 26.), (48., 45., 32.), (88., 37., 28.),
                    (126., 43., 30.), (head.z - 18., 24., 20.), (head.z, 21., 22.))
        frames = []
        for index in range(121):
            progress = index / 120.
            segment = min(int(progress * 5.), 4)
            t = progress * 5. - segment
            blend = t * t * (3. - 2. * t)
            lower, upper = profiles[segment:segment + 2]
            z = lower[0] + (upper[0] - lower[0]) * t
            radius_side = lower[1] + (upper[1] - lower[1]) * blend
            radius_front = lower[2] + (upper[2] - lower[2]) * blend
            angle = math.tau * (2.45 * progress + .55 * progress**5)
            radial = shoulder_axis * math.sin(angle) + front * math.cos(angle)
            position = (shoulder_axis * (radius_side * math.sin(angle))
                        + front * (radius_front * math.cos(angle)) + u.Vector(head.x * progress**3,
                                                                            head.y * progress**3, z))
            width = 4.25 + .55 * math.sin(progress * 24.)
            frames.append((position, radial, width, width * .58, progress * self.ARM_START))
        return frames

    def arm_frames(self, side, branch):
        shoulder = self.body.get_socket_location(f"upperarm_{side}")
        elbow = self.body.get_socket_location(f"lowerarm_{side}")
        wrist = self.body.get_socket_location(f"hand_{side}")
        palm = self.body.get_socket_location(f"index_01_{side}")
        opposite = self.body.get_socket_location("upperarm_r" if side == "l" else "upperarm_l")
        lateral = shoulder - opposite
        lateral *= 1. / lateral.length()
        guide = lateral.cross(u.Vector(0, 0, 1.))
        points = (
            branch,
            shoulder + u.Vector(0, 0, 8.),
            elbow,
            wrist,
            palm,
        )
        frames = []
        for index in range(81):
            progress = index / 80.
            segment = min(int(progress * 4.), 3)
            t = progress * 4. - segment
            before, start, end, after = (points[max(0, segment - 1)], points[segment],
                                         points[segment + 1], points[min(4, segment + 2)])
            start_tangent, end_tangent = (end - before) * .5, (after - start) * .5
            weight = t * t * (3. - 2. * t)
            position = (start * (1. - weight) + end * weight + start_tangent * (t * (1. - t) ** 2)
                        - end_tangent * (t * t * (1. - t)))
            tangent = ((end - start) * (6. * t * (1. - t))
                       + start_tangent * (1. - 4. * t + 3. * t * t)
                       + end_tangent * (3. * t * t - 2. * t))
            axis = tangent.cross(guide)
            axis *= 1. / axis.length()
            radial_guide = axis.cross(tangent)
            radial_guide *= 1. / radial_guide.length()
            angle = math.tau * 1.95 * progress
            winding_radius = min(progress * 8., 1.) * (13. - 7. * progress)
            radial = radial_guide * math.cos(angle) + axis * math.sin(angle)
            position += radial * winding_radius
            width = (3.6 - 1.12 * progress) * (.9 + .1 * math.sin(progress * 28.))
            time = self.ARM_START + (1. - self.ARM_START) * progress
            frames.append((position - self.origin, radial, width, width * .66, time))
        return frames

    def make_spiral(self, actors, name, frames, surface):
        actor = actors.spawn_actor_from_class(u.DynamicMeshActor, self.origin)
        actor.set_actor_label(f"Herr der Elemente – {name}")
        actor.set_is_temporarily_hidden_in_editor(True)
        component = actor.get_dynamic_mesh_component()
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(component.get_dynamic_mesh(), water_buffers(frames))
        component.set_material(0, surface)
        tint = component.create_dynamic_material_instance(0)
        return actor, tint

    def update_card(self, card, at, rotation, scale, intensity, opacity_parameter):
        actor, material = card
        actor.set_is_temporarily_hidden_in_editor(intensity <= 0.)
        if intensity <= 0.:
            return
        actor.set_actor_location(at, False, False)
        actor.set_actor_rotation(rotation, False)
        actor.set_actor_scale3d(scale)
        material.set_scalar_parameter_value(opacity_parameter, intensity)

    def update_wind(self, elapsed, tail):
        feet = [self.body.get_socket_location(f"foot_{side}") for side in SIDES]
        for index, card in enumerate(self.wind):
            cycle = (elapsed * 1.7 + (index // 2) / 3.) % 1.
            angle = math.tau * (cycle + .19 * (index % 2))
            outward = u.Vector(math.cos(angle), math.sin(angle), 0.)
            forward = u.Vector(-outward.y, outward.x, .30)
            center = feet[index % 2] + outward * (13. + 8. * cycle) + u.Vector(0., 0., 3. + 21. * cycle)
            strength = tail * min(1., max(0., elapsed / .10)) * min(1., (1. - cycle) * 5., cycle * 6.)
            rotation = u.MathLibrary.make_rot_from_xz(forward, u.Vector(0., 0., 1.))
            card[1].set_scalar_parameter_value("Phase", cycle)
            self.update_card(card, center, rotation, u.Vector(.44, .23, 1.), strength * .8, "Visibility")

    def update_water(self, flow, age):
        actor, tint = self.water
        progress = (flow - .49) * 4.9
        fade = min(1., max(0., (self.finish - age) / .44))
        actor.set_is_temporarily_hidden_in_editor(progress <= 0. or fade <= 0.)
        if progress > 0. and fade > 0.:
            tint.set_scalar_parameter_value("Age", min(.91, progress) + (1. - fade) * .54)
            actor.set_actor_location(self.body.get_socket_location("head"), False, False)
            actor.set_actor_rotation(u.Rotator(yaw=max(0., progress - .91) * 44.), False)

    def update_fire(self, flow, tail, camera):
        for side, particles in self.fire.items():
            elbow = self.body.get_socket_location(f"lowerarm_{side}")
            wrist = self.body.get_socket_location(f"hand_{side}")
            fingertip = self.body.get_socket_location(f"index_03_{side}")
            forward = unit(wrist - elbow)
            radial = unit(forward.cross(u.Vector(0., 0., 1.)))
            perpendicular = forward.cross(radial)
            for index, card in enumerate(particles):
                along = ((index * 7) % len(particles)) / (len(particles) - 1.)
                from_elbow = min(1., along / .76)
                from_wrist = max(0., (along - .76) / .24)
                center = elbow + (wrist - elbow) * from_elbow + (fingertip - wrist) * from_wrist
                age = (flow - .83 - .17 * along) * self.FLOW_SECONDS - .08 * ((index % 5) / 4.)
                cycle = (age * (2.2 + .13 * (index % 4))) % 1.
                angle = math.tau * (along * 1.27 + index * .38197 + .39 * cycle)
                outward = radial * math.cos(angle) + perpendicular * math.sin(angle)
                tangent = forward.cross(outward)
                is_spark = index >= 12
                distance = cycle * (25. if is_spark else 15.)
                at = center + outward * distance + (forward * 6. + tangent * 7.) * cycle
                tip = outward * .65 + tangent + forward * .52
                rotation = u.MathLibrary.make_rot_from_zx(camera - at, -tip)
                life = min(1., cycle * 5., (1. - cycle) * 3.)
                strength = tail * min(1., max(0., age / .11)) * life
                size = .035 if is_spark else .15 + .019 * (index % 3)
                self.update_card(card, at, rotation, u.Vector(size, size * .67, 1.), strength * .55, "Fade")

    def update(self, age):
        elapsed = age - self.cast
        flow = elapsed / self.FLOW_SECONDS
        tail = min(1., max(0., (self.finish - age) / .47))
        for stream, tint in self.spirals:
            stream.set_is_temporarily_hidden_in_editor(not 0. < flow < 1.32)
            if 0. < flow < 1.32:
                tint.set_scalar_parameter_value("Age", flow)
                tint.set_scalar_parameter_value("Visibility", tail * .25)

        self.update_wind(elapsed, tail)
        self.update_water(flow, age)

        torso = self.body.get_socket_location("spine_03")
        rise = min(1., max(0., (flow - .27) / .40))
        earth = tail * min(1., max(0., (flow - .27) / .13)) * min(1., max(0., (1.07 - flow) / .34))
        for index, (actor, scale) in enumerate(self.stones):
            actor.set_is_temporarily_hidden_in_editor(earth <= 0.)
            if earth <= 0.:
                continue
            angle = math.tau * index / len(self.stones) + elapsed * 2.3
            radius = 24. + 15. * earth
            at = torso + u.Vector(radius * math.cos(angle), radius * math.sin(angle),
                                  6. - 42. * (1. - rise) + 12. * math.sin(angle + .8))
            actor.set_actor_location(at, False, False)
            actor.set_actor_rotation(u.Rotator(pitch=31. * angle, yaw=52. * angle, roll=23. * index), False)
            actor.set_actor_scale3d(u.Vector(scale, scale * .84, scale * .77) * earth)

        camera, _ = self.editor.get_level_viewport_camera_info()
        self.update_fire(flow, tail, camera)
