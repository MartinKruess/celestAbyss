"""Wind and mist study for Vakuumimpuls in the Druid effect gallery."""

import math
from random import Random

import unreal as u


class VacuumImpulsePreview:
    WAVE_SECONDS = .78

    def __init__(self, actors, editor, origin, skill, display_scale):
        self.editor = editor
        self.origin = origin
        self.display_scale = display_scale
        self.cast = skill["castTimeSeconds"]
        self.radius = skill["areaSettings"]["radiusMeters"] * 100.
        self.wave_radius = skill["attackArea"]["radiusMeters"] * 100.
        self.field_end = self.cast + skill["dur"]
        self.finish = self.field_end + self.WAVE_SECONDS
        self.was_visible = False
        self.wave_was_visible = False

        self.plane = u.load_asset("/Engine/BasicShapes/Plane")
        self.fog = u.load_asset("/Game/Combat/Healing/Drafts/M_HealingFog_Draft")
        assert self.plane and self.fog, "Missing preview plane or fog material for Vakuumimpuls"
        rng = Random(118)
        self.wisps = []
        for index in range(22):
            thread = index >= 16
            actor, material = self.mist_card(actors, "Feiner Wind" if thread else "Bodennebel")
            gray = rng.uniform(.62, .80)
            material.set_vector_parameter_value("Tint", u.LinearColor(gray, gray, gray, 1.))
            self.wisps.append((
                actor, material, rng.uniform(0., math.tau), rng.random(), rng.uniform(2.6, 3.7),
                self.radius * rng.uniform(.84, .97), rng.uniform(9., 24.),
                rng.uniform(1.5, 2.3) if thread else rng.uniform(1.65, 2.45),
                rng.uniform(.25, .39) if thread else rng.uniform(1.15, 1.85),
                rng.uniform(.033, .068) if thread else rng.uniform(.095, .155),
            ))
        self.orb = [self.mist_card(actors, "Nebel im Zentrum") for _ in range(15)]
        self.wave = []
        for index in range(28):
            actor, material = self.mist_card(actors, "Nebelwelle")
            angle = math.tau * (index + rng.uniform(-.23, .23)) / 28
            self.wave.append((actor, material, angle, rng.uniform(-.10, .10), rng.uniform(.58, 1.)))

    def mist_card(self, actors, name):
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, self.origin)
        actor.set_actor_label(f"Vakuumimpuls – {name}")
        actor.set_is_temporarily_hidden_in_editor(True)
        component = actor.static_mesh_component
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_static_mesh(self.plane)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        return actor, component.create_dynamic_material_instance(0, self.fog)

    def update(self, age):
        active = self.cast <= age < self.field_end
        if active != self.was_visible:
            for actor, *_ in self.wisps + self.orb:
                actor.set_is_temporarily_hidden_in_editor(not active)
            self.was_visible = active
        if active:
            self.update_ground(age)
            self.update_orb(age - self.cast)
        wave_age = age - self.field_end
        wave_active = 0. <= wave_age < self.WAVE_SECONDS
        if wave_active != self.wave_was_visible:
            for actor, *_ in self.wave:
                actor.set_is_temporarily_hidden_in_editor(not wave_active)
            self.wave_was_visible = wave_active
        if wave_active:
            self.update_wave(wave_age / self.WAVE_SECONDS)

    def update_ground(self, age):
        elapsed = age - self.cast
        intensity = min(elapsed / .56, (self.field_end - age) / .32, 1.)
        for actor, material, angle, offset, lifetime, start, height, length, width, opacity in self.wisps:
            progress = (elapsed / lifetime + offset) % 1.
            fade = min(progress / .23, (1. - progress) / .43, 1.)
            radius = start * (1. - .97 * progress)
            heading = angle + .065 * math.sin(progress * math.pi)
            position = u.Vector(radius * math.cos(heading), radius * math.sin(heading),
                                height + 3. * math.sin(progress * math.tau))
            actor.set_actor_location(self.origin + position * self.display_scale, False, False)
            actor.set_actor_rotation(u.Rotator(yaw=math.degrees(heading)), False)
            scale = u.Vector(length * (1. + .22 * progress), width * (1. - .38 * progress), 1.)
            actor.set_actor_scale3d(scale * self.display_scale)
            material.set_scalar_parameter_value("Fade", opacity * fade * intensity)

    def update_orb(self, elapsed):
        progress = elapsed / (self.field_end - self.cast)
        density = progress ** 1.45
        glow = (max(0., progress - .30) / .70) ** 2.65
        reveal = min(elapsed / .75, 1.)
        camera, _ = self.editor.get_level_viewport_camera_info()
        center = self.origin + u.Vector(0, 0, 108) * self.display_scale
        radius = 63. - 29. * density
        spin = .83 * elapsed + 1.55 * progress ** 3
        for index, (actor, material) in enumerate(self.orb):
            latitude = 1. - 2. * (index + .5) / len(self.orb)
            heading = index * 2.399963 + spin + latitude * .6
            circle = math.sqrt(1. - latitude * latitude)
            radial = u.Vector(circle * math.cos(heading), circle * math.sin(heading), latitude)
            turbulence = 1. + (.18 - .11 * density) * math.sin(elapsed * 2.2 + index * 1.4)
            position = center + radial * (radius * turbulence * self.display_scale)
            tangent = u.Vector(-math.sin(heading), math.cos(heading), .22)
            actor.set_actor_location(position, False, False)
            actor.set_actor_rotation(u.MathLibrary.make_rot_from_zx(camera - position, tangent), False)
            actor.set_actor_scale3d(u.Vector(1.29 - .25 * density, .99 - .19 * density, 1.)
                                    * self.display_scale)
            gray = .29 + .21 * density + .36 * glow
            material.set_vector_parameter_value("Tint", u.LinearColor(gray, gray, gray, 1.))
            swirl = .83 + .17 * math.sin(heading * 1.6 + elapsed * 1.8)
            material.set_scalar_parameter_value("Fade", reveal * swirl * (.16 + .12 * density + .12 * glow))

    def update_wave(self, progress):
        radius = 34. + (self.wave_radius - 34.) * (1. - (1. - progress) ** 1.7)
        height = 16. + 82. * (1. - progress) ** 5
        opacity = min(.38 + progress * 4., 1.) * (1. - progress) ** 1.18
        gray = 1.09 - .44 * progress
        for actor, material, angle, jitter, weight in self.wave:
            local_radius = radius * (1. + jitter * .42 * math.sin(progress * math.pi))
            position = u.Vector(local_radius * math.cos(angle), local_radius * math.sin(angle),
                                height + weight * (6. + 13. * progress))
            actor.set_actor_location(self.origin + position * self.display_scale, False, False)
            actor.set_actor_rotation(u.Rotator(yaw=math.degrees(angle) + 90., roll=22. * (1. - progress)), False)
            width = max(.58, math.tau * radius / (100. * len(self.wave)) * (2.4 + weight * .65))
            actor.set_actor_scale3d(u.Vector(width, .63 + .65 * progress, 1.) * self.display_scale)
            material.set_vector_parameter_value("Tint", u.LinearColor(gray, gray, gray, 1.))
            material.set_scalar_parameter_value("Fade", .32 * opacity * weight)
