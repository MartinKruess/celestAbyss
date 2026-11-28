"""Wind and mist study for Vakuumimpuls in the Druid effect gallery."""

import math
from random import Random

import unreal as u

from WindSlasherPreview import WIND_TEXTURE, wind_material


class VacuumImpulsePreview:
    WAVE_SECONDS = .78
    ORB_START_RADIUS = 72.
    ORB_END_RADIUS = 12.
    ORB_FLASH_SECONDS = .32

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
        texture = u.load_asset(WIND_TEXTURE) if u.EditorAssetLibrary.does_asset_exist(WIND_TEXTURE) else None
        self.wind = wind_material(texture) if texture else None
        rng = Random(118)
        self.wisps = []
        for index in range(22):
            thread = index >= 16
            wind_ribbon = thread and self.wind is not None
            actor, material = (self.wind_card(actors, "Wind im Sog") if wind_ribbon
                               else self.card(actors, "Bodennebel", self.fog))
            gray = rng.uniform(.62, .80)
            material.set_vector_parameter_value("Tint", u.LinearColor(gray, gray, gray, 1.))
            self.wisps.append((
                actor, material, rng.uniform(0., math.tau), rng.random(), rng.uniform(2.6, 3.7),
                self.radius * rng.uniform(.84, .97), rng.uniform(9., 24.),
                rng.uniform(1.5, 2.3) if thread else rng.uniform(1.65, 2.45),
                rng.uniform(.25, .39) if thread else rng.uniform(1.15, 1.85),
                rng.uniform(.033, .068) if thread else rng.uniform(.095, .155), wind_ribbon,
            ))
        self.orb = [self.card(actors, "Nebel im Zentrum", self.fog) for _ in range(15)]
        self.glow = self.card(actors, "Leuchten im Zentrum", self.fog)
        self.orb_wind = [self.wind_card(actors, "Wind um die Kugel") for _ in range(8)] if self.wind else []
        for actor, _ in self.orb_wind:
            actor.static_mesh_component.set_editor_property("translucency_sort_priority", 1)
        self.wave_wind = [self.wind_card(actors, "Wind an der Schockwelle") for _ in range(9)] if self.wind else []
        self.wave = []
        for index in range(28):
            actor, material = self.card(actors, "Nebelwelle", self.fog)
            angle = math.tau * (index + rng.uniform(-.23, .23)) / 28
            self.wave.append((actor, material, angle, rng.uniform(-.10, .10), rng.uniform(.58, 1.)))

    def card(self, actors, name, surface):
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, self.origin)
        actor.set_actor_label(f"Vakuumimpuls – {name}")
        actor.set_is_temporarily_hidden_in_editor(True)
        component = actor.static_mesh_component
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_static_mesh(self.plane)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        return actor, component.create_dynamic_material_instance(0, surface)

    def wind_card(self, actors, name):
        actor, material = self.card(actors, name, self.wind)
        material.set_scalar_parameter_value("Mode", 1.)
        return actor, material

    def update(self, age):
        active = self.cast <= age < self.field_end
        if active != self.was_visible:
            for actor, *_ in self.wisps + self.orb + self.orb_wind + [self.glow]:
                actor.set_is_temporarily_hidden_in_editor(not active)
            self.was_visible = active
        if active:
            self.update_ground(age)
            self.update_orb(age - self.cast)
        wave_age = age - self.field_end
        wave_active = 0. <= wave_age < self.WAVE_SECONDS
        if wave_active != self.wave_was_visible:
            for actor, *_ in self.wave + self.wave_wind:
                actor.set_is_temporarily_hidden_in_editor(not wave_active)
            self.wave_was_visible = wave_active
        if wave_active:
            self.update_wave(wave_age / self.WAVE_SECONDS)

    def update_ground(self, age):
        elapsed = age - self.cast
        intensity = min(elapsed / .56, (self.field_end - age) / .32, 1.)
        for actor, material, angle, offset, lifetime, start, height, length, width, opacity, wind_ribbon in self.wisps:
            progress = (elapsed / lifetime + offset) % 1.
            fade = min(progress / .23, (1. - progress) / .43, 1.)
            radius = start * (1. - .97 * progress)
            heading = angle + (.22 if wind_ribbon else .065) * math.sin(progress * math.pi)
            position = u.Vector(radius * math.cos(heading), radius * math.sin(heading),
                                height + 3. * math.sin(progress * math.tau) + (24. * progress ** 2 if wind_ribbon else 0.))
            actor.set_actor_location(self.origin + position * self.display_scale, False, False)
            actor.set_actor_rotation(u.Rotator(yaw=math.degrees(heading) + (180. if wind_ribbon else 0.)), False)
            scale = u.Vector(length * (1. + .22 * progress), width * (1. - .38 * progress)
                             * (2.2 if wind_ribbon else 1.), 1.)
            actor.set_actor_scale3d(scale * self.display_scale)
            if wind_ribbon:
                material.set_scalar_parameter_value("Phase", elapsed * .47 + offset)
                material.set_scalar_parameter_value("Visibility", .42 * fade * intensity)
            else:
                material.set_scalar_parameter_value("Fade", opacity * fade * intensity)

    def update_orb(self, elapsed):
        duration = self.field_end - self.cast
        progress = elapsed / duration
        compression = math.log(self.ORB_START_RADIUS / self.ORB_END_RADIUS)
        radius = self.ORB_START_RADIUS * math.exp(-compression * progress)
        density = (self.ORB_START_RADIUS - radius) / (self.ORB_START_RADIUS - self.ORB_END_RADIUS)
        # Integrate the angular speed as it rises in inverse proportion to the radius.
        spin = .72 * duration * math.expm1(compression * progress) / compression
        glow = (max(0., progress - .26) / .74) ** 1.5
        flash = max(0., 1. - (duration - elapsed) / self.ORB_FLASH_SECONDS)
        flash = flash * flash * (3. - 2. * flash)
        reveal = min(elapsed / .52, 1.)
        camera, _ = self.editor.get_level_viewport_camera_info()
        center = self.origin + u.Vector(0, 0, 108) * self.display_scale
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
            actor.set_actor_scale3d(u.Vector(1.38 - .83 * density, 1.08 - .64 * density, 1.)
                                    * self.display_scale)
            gray = .29 + .17 * density + .22 * glow
            material.set_vector_parameter_value("Tint", u.LinearColor(gray, gray, gray, 1.))
            swirl = .83 + .17 * math.sin(heading * 1.6 + elapsed * 1.8)
            material.set_scalar_parameter_value("Fade", reveal * swirl * (.16 + .11 * density + .10 * glow))

        light, material = self.glow
        normal = camera - center
        light.set_actor_location(center, False, False)
        light.set_actor_rotation(u.MathLibrary.make_rot_from_zx(normal, u.Vector(1, 0, 0)), False)
        size = (1.02 - .42 * density + .25 * flash) * self.display_scale
        light.set_actor_scale3d(u.Vector(size, size, size))
        material.set_vector_parameter_value("Tint", u.LinearColor(.36 + .54 * flash, .86 + .51 * flash,
                                                                  1.40 + .40 * flash, 1.))
        material.set_scalar_parameter_value("Fade", .18 * glow + .56 * flash)

        for index, (actor, material) in enumerate(self.orb_wind):
            phase = index * math.tau / len(self.orb_wind)
            heading = phase + spin * 1.25
            lift = .64 * math.sin(phase * 2. + spin * .65)
            horizontal = math.sqrt(1. - lift * lift)
            radial = u.Vector(horizontal * math.cos(heading), horizontal * math.sin(heading), lift)
            position = center + radial * (radius * (1.07 - .33 * flash) * self.display_scale)
            tangent = u.Vector(-math.sin(heading), math.cos(heading), .48 * math.cos(phase + spin * .65))
            actor.set_actor_location(position, False, False)
            actor.set_actor_rotation(u.MathLibrary.make_rot_from_zx(camera - position, tangent), False)
            span = (1.06 - .65 * density) * (1. - .22 * flash)
            actor.set_actor_scale3d(u.Vector(span, .30 - .14 * density, 1.) * self.display_scale)
            material.set_scalar_parameter_value("Phase", elapsed * .53 + spin * .11 + index * .2)
            material.set_scalar_parameter_value("Visibility", reveal * (.26 + .36 * glow + .24 * flash))

    def update_wave(self, progress):
        radius = self.ORB_END_RADIUS + (self.wave_radius - self.ORB_END_RADIUS) * (1. - (1. - progress) ** 1.7)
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
            material.set_vector_parameter_value("Tint", u.LinearColor(.72 * gray, gray, 1.34 * gray, 1.))
            material.set_scalar_parameter_value("Fade", .37 * opacity * weight)

        for index, (actor, material) in enumerate(self.wave_wind):
            angle = math.tau * index / len(self.wave_wind) + .26 * progress
            position = u.Vector(radius * math.cos(angle), radius * math.sin(angle), height + 12.)
            actor.set_actor_location(self.origin + position * self.display_scale, False, False)
            actor.set_actor_rotation(u.Rotator(yaw=math.degrees(angle) + 90., roll=28. * (1. - progress)), False)
            span = max(.76, math.tau * radius / (100. * len(self.wave_wind)) * .92)
            actor.set_actor_scale3d(u.Vector(span, .49 + .38 * progress, 1.) * self.display_scale)
            material.set_scalar_parameter_value("Phase", progress * 1.5 + index * .19)
            material.set_scalar_parameter_value("Visibility", .64 * opacity)
