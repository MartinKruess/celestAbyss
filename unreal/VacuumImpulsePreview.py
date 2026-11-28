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
    PRESSURE_DELAY = .20
    WIND_START_RADIUS = 117.
    WIND_END_RADIUS = 44.

    def __init__(self, actors, editor, origin, skill, display_scale):
        self.editor = editor
        self.origin = origin
        self.display_scale = display_scale
        self.cast = skill["castTimeSeconds"]
        self.radius = skill["areaSettings"]["radiusMeters"] * 100.
        self.wave_radius = skill["attackArea"]["radiusMeters"] * 100.
        self.duration = skill["dur"]
        self.field_end = self.cast + self.duration
        self.pressure_beats = ((self.duration * .20, .62), (self.duration * .49, .52),
                               (self.duration * .76, .42), (self.duration - .52, .32))
        # Preintegrate the wind's angular speed so any editor time can be sampled directly.
        samples = math.ceil(self.duration * 60.)
        self.wind_sample_step = self.duration / samples
        self.wind_turns = [0.]
        last_speed = 1.06
        for index in range(1, samples + 1):
            radius = self.wind_orbit(index * self.wind_sample_step)
            speed = 1.06 * (self.WIND_START_RADIUS / radius) ** 1.45
            self.wind_turns.append(self.wind_turns[-1] + (last_speed + speed) * .5 * self.wind_sample_step)
            last_speed = speed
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
        for _ in range(16):
            actor, material = self.card(actors, "Bodennebel", self.fog)
            gray = rng.uniform(.62, .80)
            material.set_vector_parameter_value("Tint", u.LinearColor(gray, gray, gray, 1.))
            self.wisps.append((
                actor, material, rng.uniform(0., math.tau), rng.random(), rng.uniform(2.6, 3.7),
                self.radius * rng.uniform(.84, .97), rng.uniform(9., 24.),
                rng.uniform(1.65, 2.45), rng.uniform(1.15, 1.85), rng.uniform(.095, .155),
            ))
        self.core_parts = self.build_core(actors)
        self.wave_wind = [self.wind_arc(actors, "Wind an der Schockwelle", .49)
                          for _ in range(3)] if self.wind else []
        self.wave = []
        for index in range(28):
            actor, material = self.card(actors, "Nebelwelle", self.fog)
            angle = math.tau * (index + rng.uniform(-.23, .23)) / 28
            self.wave.append((actor, material, angle, rng.uniform(-.10, .10), rng.uniform(.58, 1.)))
        self.outgoing_mist = []
        for index in range(10):
            actor, material = self.card(actors, "Fortgerissener Nebel", self.fog)
            angle = math.tau * (index + rng.uniform(-.28, .28)) / 10
            self.outgoing_mist.append((actor, material, angle, rng.uniform(.59, .89), rng.uniform(.72, 1.3)))

    def build_core(self, actors):
        self.orb = [self.card(actors, "Nebel im Zentrum", self.fog) for _ in range(15)]
        self.glow = self.card(actors, "Leuchten im Zentrum", self.fog)
        self.orb_wind = [self.wind_arc(actors, "Kreisender Wind", arc)
                         for arc in (.39, .46, .35)] if self.wind else []
        return self.orb + self.orb_wind + [self.glow]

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

    def wind_arc(self, actors, name, arc):
        actor, material = self.card(actors, name, self.wind)
        material.set_scalar_parameter_value("Mode", 5.)
        material.set_scalar_parameter_value("Phase", arc)
        return actor, material

    def update(self, age):
        active = self.cast <= age < self.field_end
        if active != self.was_visible:
            for actor, *_ in self.wisps + self.core_parts:
                actor.set_is_temporarily_hidden_in_editor(not active)
            self.was_visible = active
        if active:
            self.update_ground(age)
            self.update_orb(age - self.cast)
        wave_age = age - self.field_end
        wave_active = 0. <= wave_age < self.WAVE_SECONDS
        if wave_active != self.wave_was_visible:
            for actor, *_ in self.wave + self.wave_wind + self.outgoing_mist:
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

    def pressure(self, elapsed):
        phases = [max(0., min((elapsed - start) / length, 1.)) for start, length in self.pressure_beats]
        compression = sum(phase * phase * (3. - 2. * phase) for phase in phases) / len(phases)
        impulse = max(4. * phase * (1. - phase) for phase in phases)
        return compression, impulse

    def wind_orbit(self, elapsed):
        squeezed, _ = self.pressure(elapsed)
        progress = .78 * (elapsed / self.duration) + .22 * squeezed
        return self.WIND_START_RADIUS * (self.WIND_END_RADIUS / self.WIND_START_RADIUS) ** progress

    def update_orb(self, elapsed):
        progress = elapsed / self.duration
        compression = math.log(self.ORB_START_RADIUS / self.ORB_END_RADIUS)
        squeezed, core_pulse = self.pressure(elapsed - self.PRESSURE_DELAY)
        radius = self.ORB_START_RADIUS * math.exp(-compression * (.67 * progress + .33 * squeezed))
        density = (self.ORB_START_RADIUS - radius) / (self.ORB_START_RADIUS - self.ORB_END_RADIUS)
        # The underlying speed rises with compression and stays smooth through the pressure beats.
        spin = .72 * self.duration * math.expm1(compression * progress) / compression
        glow = (max(0., progress - .26) / .74) ** 1.5
        flash = max(0., 1. - (self.duration - elapsed) / self.ORB_FLASH_SECONDS)
        flash = flash * flash * (3. - 2. * flash)
        reveal = min(elapsed / .52, 1.)
        camera, _ = self.editor.get_level_viewport_camera_info()
        center = self.origin + u.Vector(0, 0, 108) * self.display_scale
        view = camera - center
        view = view * (1. / max(1., view.length()))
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
            gray = .25 + .16 * density + .20 * glow + .15 * core_pulse
            material.set_vector_parameter_value("Tint", u.LinearColor(gray, gray, gray, 1.))
            swirl = .83 + .17 * math.sin(heading * 1.6 + elapsed * 1.8)
            alignment = abs(view.x * radial.x + view.y * radial.y + view.z * radial.z)
            shell = .18 + .82 * max(0., 1. - alignment) ** .8
            material.set_scalar_parameter_value("Fade", reveal * swirl * shell * (.22 + .11 * density + .14 * glow))

        light, material = self.glow
        normal = camera - center
        light.set_actor_location(center, False, False)
        light.set_actor_rotation(u.MathLibrary.make_rot_from_zx(normal, u.Vector(1, 0, 0)), False)
        size = (1.02 - .42 * density + .25 * flash) * self.display_scale
        light.set_actor_scale3d(u.Vector(size, size, size))
        material.set_vector_parameter_value("Tint", u.LinearColor(.36 + .54 * flash, .86 + .51 * flash,
                                                                  1.40 + .40 * flash, 1.))
        material.set_scalar_parameter_value("Fade", .08 * glow + .12 * core_pulse + .56 * flash)

        self.update_orbit(elapsed, center, reveal, glow)

    def update_orbit(self, elapsed, center, reveal, glow):
        scale = self.wind_orbit(elapsed) / 36.5 * self.display_scale
        sample = elapsed / self.wind_sample_step
        index_before = min(int(sample), len(self.wind_turns) - 2)
        before, after = self.wind_turns[index_before:index_before + 2]
        turn = before + (after - before) * (sample - index_before)
        _, wind_pulse = self.pressure(elapsed)
        for index, (actor, material) in enumerate(self.orb_wind):
            tilt = index * 2.17 + .085 * turn
            tilt_x, tilt_y = math.cos(tilt), math.sin(tilt)
            normal = u.Vector(.74 * tilt_x, .74 * tilt_y, .67)
            right = u.Vector(-tilt_y, tilt_x, 0.)
            up = u.Vector(-.67 * tilt_x, -.67 * tilt_y, .74)
            heading = index * 2.31 + turn * (1. + .09 * index)
            axis = right * math.cos(heading) + up * math.sin(heading)
            actor.set_actor_location(center, False, False)
            actor.set_actor_rotation(u.MathLibrary.make_rot_from_zx(normal, axis), False)
            actor.set_actor_scale3d(u.Vector(scale, scale, scale))
            material.set_scalar_parameter_value("Visibility", reveal * (.50 + .24 * wind_pulse ** 2 + .19 * glow))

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
            actor.set_actor_location(self.origin + u.Vector(0, 0, height + 12.) * self.display_scale, False, False)
            actor.set_actor_rotation(u.Rotator(yaw=120. * index + 30. * progress), False)
            scale = radius / 36.5 * self.display_scale
            actor.set_actor_scale3d(u.Vector(scale, scale, scale))
            material.set_scalar_parameter_value("Visibility", .84 * opacity)

        for actor, material, angle, reach, weight in self.outgoing_mist:
            mist_radius = radius * reach
            position = u.Vector(mist_radius * math.cos(angle), mist_radius * math.sin(angle),
                                height * .68 + 38. * progress * weight)
            actor.set_actor_location(self.origin + position * self.display_scale, False, False)
            actor.set_actor_rotation(u.Rotator(yaw=math.degrees(angle)), False)
            actor.set_actor_scale3d(u.Vector(.81 + 1.36 * progress, .68 + .62 * progress, 1.)
                                    * (weight * self.display_scale))
            material.set_vector_parameter_value("Tint", u.LinearColor(.68, .71, .74, 1.))
            material.set_scalar_parameter_value("Fade", .28 * opacity * weight)
