"""Single-target, hand-cast lightning study for Gezielter Blitz (57)."""

import random

import unreal as u

from RagingStormPreview import bolt_material, static_mesh


MANNEQUIN = "/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"
THROW = "/Game/Combat/Animations/A_UnarmedMagicThrowLeft"
RELEASE_POSE = .50
TRAVEL = .065


class TargetedLightningPreview:
    def __init__(self, pool, origin, skill, scale=1.):
        self.scale = scale
        self.cast = skill["castTimeSeconds"]
        self.hit = self.cast + TRAVEL
        self.finish = skill["animationDurationSeconds"]
        self.sample = self.hit + .026
        self.clip = u.load_asset(THROW)
        mesh = u.load_asset(MANNEQUIN)
        assert self.clip and mesh
        self.caster = self.figure(pool, mesh, origin + u.Vector(335, 15, 0) * scale, 90., "Wirker")
        target = self.figure(pool, mesh, origin + u.Vector(-335, 15, 0) * scale, -90., "Ziel")
        self.caster.set_update_animation_in_editor(True)
        self.caster.override_animation_data(self.clip, False, False, 0., 1.)
        assert self.caster.does_socket_exist("hand_r") and target.does_socket_exist("spine_04")
        self.pose(RELEASE_POSE)
        toward_target = u.Vector(-1, 0, 0)
        start = self.hand_location() + toward_target * (3. * scale)
        self.contact = target.get_socket_location("spine_04") - toward_target * (10. * scale)
        assert (start - self.contact).length() > 200. * scale

        cylinder = u.load_asset("/Engine/BasicShapes/Cylinder")
        sphere = u.load_asset("/Engine/BasicShapes/Sphere")
        surface = bolt_material()
        self.cast_color = u.MaterialLibrary.create_dynamic_material_instance(self.caster, surface)
        self.bolt_color = u.MaterialLibrary.create_dynamic_material_instance(self.caster, surface)
        self.impact_color = u.MaterialLibrary.create_dynamic_material_instance(self.caster, surface)
        self.filament_color = u.MaterialLibrary.create_dynamic_material_instance(self.caster, surface)
        self.segments = []
        self.sparks = []
        self.charge = static_mesh(pool, sphere, start, "Gezielter Blitz – Ladung")
        self.charge.static_mesh_component.set_material(0, self.cast_color)
        self.cast_light = self.light(pool, start, "Ladung", 110.)
        self.hit_light = self.light(pool, self.contact, "Treffer", 185.)

        rng = random.Random(57)
        path = [start]
        for index in range(1, 14):
            alpha = index / 14.
            path.append(start + (self.contact - start) * alpha
                        + u.Vector(0, rng.uniform(-25., 25.), rng.uniform(-32., 32.)) * scale)
        path.append(self.contact)
        for index, (first, last) in enumerate(zip(path, path[1:])):
            self.segment(pool, cylinder, first, last, 2.4 - .07 * index, index / 14., (index + 1) / 14.,
                         self.bolt_color, "Blitzkern")
        for index, rise in ((2, 29.), (6, -45.), (10, 38.)):
            first = path[index]
            fork = (
                first,
                first + u.Vector(-52., 11., rise) * scale,
                first + u.Vector(-80., -7., rise * .57) * scale,
                first + u.Vector(-123., 19., rise * 1.61) * scale,
            )
            for step, (a, b) in enumerate(zip(fork, fork[1:])):
                low = (index + step) / 14.
                self.segment(pool, cylinder, a, b, .88 - step * .19, low, low + 1. / 14.,
                             self.filament_color, "Nebenast")
        for _ in range(12):
            spark = static_mesh(pool, cylinder, self.contact, "Gezielter Blitz – Trefferfunke")
            spark.static_mesh_component.set_material(0, self.impact_color)
            velocity = u.Vector(rng.uniform(40., 265.), rng.uniform(-285., 285.), rng.uniform(-155., 285.)) * scale
            self.sparks.append((spark, velocity))
        self.update(0.)

    def figure(self, pool, mesh, at, yaw, label):
        actor = pool.spawn_actor_from_class(u.SkeletalMeshActor, at, u.Rotator(yaw=yaw))
        actor.set_actor_label(f"Gezielter Blitz – {label}")
        actor.set_actor_scale3d(u.Vector(self.scale, self.scale, self.scale))
        component = actor.skeletal_mesh_component
        component.set_skeletal_mesh_asset(mesh)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        return component

    def pose(self, at):
        u.CelestBreathingEditorLibrary.preview_animation_pose(self.caster, self.clip, at)

    def hand_location(self):
        wrist = self.caster.get_socket_location("hand_r")
        fingers = self.caster.get_socket_location("index_01_r")
        return wrist + (fingers - wrist) * .83

    def light(self, pool, at, label, reach):
        actor = pool.spawn_actor_from_class(u.PointLight, at)
        actor.set_actor_label(f"Gezielter Blitz – Licht {label}")
        light = actor.light_component
        light.set_mobility(u.ComponentMobility.MOVABLE)
        light.set_editor_property("cast_shadows", False)
        light.set_light_color(u.LinearColor(.19, .45, 1., 1.))
        light.set_attenuation_radius(reach * self.scale)
        return actor

    def segment(self, pool, mesh, first, last, width, begins, ends, surface, label):
        actor = static_mesh(pool, mesh, first, f"Gezielter Blitz – {label}")
        actor.static_mesh_component.set_material(0, surface)
        self.segments.append((actor, first, last, width, begins, ends))

    def stroke(self, actor, first, last, width):
        direction = last - first
        actor.set_actor_location((first + last) * .5, False, False)
        actor.set_actor_rotation(u.MathLibrary.make_rot_from_z(direction), False)
        radius = width * self.scale / 50.
        actor.set_actor_scale3d(u.Vector(radius, radius, direction.length() / 100.))

    @staticmethod
    def color(surface, gain):
        surface.set_vector_parameter_value("LightningColor", u.LinearColor(2.2 * gain, 5.3 * gain, 12. * gain, 1.))

    def update(self, age):
        prep = min(1., age / self.cast)
        recovery = max(0., min(1., (age - self.cast) / (self.finish - self.cast)))
        self.pose(RELEASE_POSE * prep + (self.clip.get_play_length() - RELEASE_POSE) * recovery)
        palm = self.hand_location()
        charge = prep * prep if age < self.cast else 0.
        self.charge.set_is_temporarily_hidden_in_editor(charge <= .005)
        if charge > .005:
            self.charge.set_actor_location(palm, False, False)
            size = (.055 + .065 * charge) * self.scale
            self.charge.set_actor_scale3d(u.Vector(size, size, size))
            self.color(self.cast_color, .42 + charge * .54)
        self.cast_light.set_actor_location(palm, False, False)
        self.cast_light.light_component.set_intensity(charge * 25. * self.scale ** 2)

        reveal = max(0., min(1., (age - self.cast) / TRAVEL))
        after = age - self.hit
        flash = max(0., 1. - max(0., after) / .16)
        for actor, first, last, width, begins, ends in self.segments:
            section = max(0., min(1., (reveal - begins) / (ends - begins)))
            visible = section > .005 and flash > .04
            actor.set_is_temporarily_hidden_in_editor(not visible)
            if visible:
                self.stroke(actor, first, first + (last - first) * section, width)
        self.color(self.bolt_color, flash * (.76 if after < 0. else 1.35))
        self.color(self.filament_color, flash * .57)

        impact = max(0., 1. - after / .23) if after >= 0. else 0.
        self.hit_light.light_component.set_intensity(impact * impact * 155. * self.scale ** 2)
        self.color(self.impact_color, impact * .71)
        for spark, velocity in self.sparks:
            visible = impact > .006
            spark.set_is_temporarily_hidden_in_editor(not visible)
            if visible:
                head = self.contact + velocity * (after + .025)
                tail = head - velocity * (.017 + .028 * impact)
                self.stroke(spark, tail, head, .55 + .52 * impact)
