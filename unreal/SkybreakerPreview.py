"""Blocking preview of the two golden impacts at the Skybreaker station."""

import math

import unreal as u


class SkybreakerPreview:
    def __init__(self, actors, origin, cast_seconds, second_offset):
        self.origin = origin
        self.first_hit = cast_seconds
        self.second_hit = cast_seconds + second_offset
        self.finish = self.second_hit + .85
        self.hand = origin + u.Vector(143, -111, 105)
        self.sphere = u.load_asset("/Engine/BasicShapes/Sphere")
        self.cylinder = u.load_asset("/Engine/BasicShapes/Cylinder")
        self.core = u.load_asset("/Game/Combat/Materials/M_AutoAttackCometCore")
        self.glow = u.load_asset("/Game/Combat/Materials/M_AutoAttackCometGlow")
        assert self.sphere and self.cylinder and self.core and self.glow
        subject = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
        for name, position, yaw in (("Ziel", origin, -20.), ("Caster", origin + u.Vector(194, -66, 0), 160.)):
            figure = actors.spawn_actor_from_class(u.SkeletalMeshActor, position)
            figure.set_actor_label(f"Himmelsbrecher – {name}")
            figure.set_actor_rotation(u.Rotator(yaw=yaw), False)
            figure.skeletal_mesh_component.set_skeletal_mesh_asset(subject)
            figure.skeletal_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)

        self.gather = self.part(actors, "Licht sammeln", self.sphere, self.core)
        self.impact = self.part(actors, "Licht am Boden", self.sphere, self.glow)
        self.beam = [self.part(actors, "Säulenkern", self.cylinder, self.core),
                     self.part(actors, "Säulenlicht", self.cylinder, self.glow)]
        self.ring = [self.part(actors, "Bodenwelle", self.sphere, self.core) for _ in range(32)]
        self.sparks = [self.part(actors, "Einschlagfunken", self.sphere, self.glow) for _ in range(18)]

    def part(self, actors, name, mesh, material):
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, self.origin)
        actor.set_actor_label(f"Himmelsbrecher – {name}")
        part = actor.static_mesh_component
        part.set_mobility(u.ComponentMobility.MOVABLE)
        part.set_static_mesh(mesh)
        part.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        part.set_cast_shadow(False)
        tint = part.create_dynamic_material_instance(0, material)
        tint.set_vector_parameter_value("EnergyColor", u.LinearColor(.72, .31, .028, 1.))
        return actor, tint

    def place(self, item, position, scale, brightness, angle=0.):
        actor, tint = item
        actor.set_is_temporarily_hidden_in_editor(brightness < .01)
        if brightness < .01:
            return
        actor.set_actor_location(position, False, False)
        actor.set_actor_rotation(u.Rotator(yaw=angle), False)
        actor.set_actor_scale3d(u.Vector(*scale))
        tint.set_vector_parameter_value("HotColor",
                                        u.LinearColor(1.9 * brightness, 1.15 * brightness, .32 * brightness, 1.))

    def update(self, age):
        cast = min(1., age / max(.001, self.first_hit))
        gather = cast * cast if age < self.first_hit else 0.
        hand_size = .07 + .25 * gather
        self.place(self.gather, self.hand, (hand_size, hand_size, hand_size), .85 * gather)

        second = age >= self.second_hit
        contact = self.second_hit if second else self.first_hit
        elapsed = age - contact
        pulse = max(0., 1. - elapsed / .35) if elapsed >= 0. else 0.
        remain = max(0., 1. - elapsed / .62) if elapsed >= 0. else 0.
        height = 275. if second else 470.
        width = .45 if second else .32
        for index, part in enumerate(self.beam):
            radius = width * (.36 if index == 0 else 1.45) * (.65 + .35 * pulse)
            self.place(part, self.origin + u.Vector(0, 0, height * .5),
                       (radius, radius, height / 100.), pulse * pulse * (1.35 if index == 0 else .58))

        flash_size = .38 + .92 * remain
        self.place(self.impact, self.origin + u.Vector(0, 0, 15),
                   (flash_size, flash_size, .45 * flash_size), pulse)
        radius = 22. + (215. if second else 157.) * (1. - remain)
        for index, part in enumerate(self.ring):
            angle = math.tau * index / len(self.ring)
            position = self.origin + u.Vector(radius * math.cos(angle), radius * math.sin(angle), 4.)
            self.place(part, position, (radius * .0024, .041, .024), remain * remain * .82,
                       math.degrees(angle) + 90.)
        for index, part in enumerate(self.sparks):
            angle = index * 2.399963
            distance = 13. + (120 + 11 * (index % 7)) * max(0., elapsed)
            lift = (155. + 23. * (index % 5)) * elapsed - 285. * elapsed * elapsed
            position = self.origin + u.Vector(distance * math.cos(angle), distance * math.sin(angle),
                                              max(4., 30. + lift))
            self.place(part, position, (.036, .036, .12 + .06 * (index % 3)), remain ** 3 * .9)
