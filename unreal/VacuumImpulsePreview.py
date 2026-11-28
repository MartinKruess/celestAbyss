"""Ground mist study for Vakuumimpuls in the Druid effect gallery."""

import math
from random import Random

import unreal as u


class VacuumImpulsePreview:
    def __init__(self, actors, origin, skill, display_scale):
        self.origin = origin
        self.display_scale = display_scale
        self.cast = skill["castTimeSeconds"]
        self.radius = skill["areaSettings"]["radiusMeters"] * 100.
        self.field_end = self.cast + skill["dur"]
        self.finish = self.field_end
        self.was_visible = False

        plane = u.load_asset("/Engine/BasicShapes/Plane")
        fog = u.load_asset("/Game/Combat/Healing/Drafts/M_HealingFog_Draft")
        assert plane and fog, "Missing preview plane or fog material for Vakuumimpuls"
        rng = Random(118)
        self.wisps = []
        for index in range(22):
            thread = index >= 16
            actor = actors.spawn_actor_from_class(u.StaticMeshActor, origin)
            actor.set_actor_label("Vakuumimpuls – Feiner Wind" if thread else "Vakuumimpuls – Bodennebel")
            actor.set_is_temporarily_hidden_in_editor(True)
            component = actor.static_mesh_component
            component.set_mobility(u.ComponentMobility.MOVABLE)
            component.set_static_mesh(plane)
            component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            component.set_cast_shadow(False)
            material = component.create_dynamic_material_instance(0, fog)
            gray = rng.uniform(.62, .80)
            material.set_vector_parameter_value("Tint", u.LinearColor(gray, gray, gray, 1.))
            self.wisps.append((
                actor, material, rng.uniform(0., math.tau), rng.random(), rng.uniform(2.6, 3.7),
                self.radius * rng.uniform(.84, .97), rng.uniform(9., 24.),
                rng.uniform(1.5, 2.3) if thread else rng.uniform(1.65, 2.45),
                rng.uniform(.25, .39) if thread else rng.uniform(1.15, 1.85),
                rng.uniform(.033, .068) if thread else rng.uniform(.095, .155),
            ))

    def update(self, age):
        active = self.cast <= age < self.field_end
        if active != self.was_visible:
            for actor, *_ in self.wisps:
                actor.set_is_temporarily_hidden_in_editor(not active)
            self.was_visible = active
        if not active:
            return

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
