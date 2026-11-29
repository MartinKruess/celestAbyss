"""Editor-only seal, simultaneous light crescents and final area pulse for Urteil des Himmels."""

from math import sin

import unreal as u

from BuildHeavenJudgementPreviewAssets import CENTRAL_X_RADIUS_FRACTION, SURFACE


RADIUS_CM = 175.
BLADE_FALL_SECONDS = .29
BLADE_HEIGHT_CM = 90.
PULSE_SECONDS = .45


def clamp(value):
    return max(0., min(1., value))


def ease(value):
    t = clamp(value)
    return t * t * (3. - 2. * t)


class HeavenJudgementPreview:
    def __init__(self, actors, editor, origin, skill):
        self.editor = editor
        self.origin = origin
        self.first_hit = skill["castTimeSeconds"]
        delay = skill["attackExecution"]["hitSequence"][1]["offsetSeconds"]
        self.second_hit = self.first_hit + delay
        self.blade_start = self.first_hit - BLADE_FALL_SECONDS
        self.finish = self.second_hit + .72

        model = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
        for label, offset, yaw in (("Ziel im Schnitt", u.Vector(-17, -19, 0), -60),
                                   ("Ziel im Feld", u.Vector(101, 12, 0), 115)):
            figure = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin + offset, u.Rotator(yaw=yaw))
            figure.set_actor_label(f"Urteil des Himmels – {label}")
            figure.skeletal_mesh_component.set_skeletal_mesh_asset(model)
            figure.skeletal_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)

        self.plane = u.load_asset("/Engine/BasicShapes/Plane.Plane")
        self.surface = u.load_asset(SURFACE)
        assert self.plane and self.surface and model, SURFACE
        self.seal = self.card(actors, "Goldenes Himmelsurteil", 0)
        self.pulse = self.card(actors, "Zweiter Flächentreffer", 2)
        self.seal_edge = self.card(actors, "Aufleuchten der Grenze", 4)
        self.cross_flash = self.card(actors, "Aufglühen am Kreuzungspunkt", 3)

        self.blades = []
        self.sparks = []
        for index, chord in enumerate((u.Vector(.7071068, .7071068, 0), u.Vector(.7071068, -.7071068, 0)), 1):
            side = u.Vector(-chord.y, chord.x, 0)
            blade_rotation = u.MathLibrary.make_rot_from_xy(chord, side * -.36 + u.Vector(0, 0, -.93))
            self.blades.append((self.card(actors, f"Lichtklinge {index}", 1), blade_rotation))
            for spark_index in range(9):
                span = (spark_index - 4) / 4.3
                distance = span * CENTRAL_X_RADIUS_FRACTION * RADIUS_CM
                offset = chord * distance + side * (3. * sin(spark_index * 4.8))
                self.sparks.append((self.card(actors, f"Schnittfunke {index}", 3), offset, spark_index + index))

    def card(self, actors, label, mode):
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, self.origin)
        actor.set_actor_label(f"Urteil des Himmels – {label}")
        part = actor.static_mesh_component
        part.set_static_mesh(self.plane)
        part.set_mobility(u.ComponentMobility.MOVABLE)
        part.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        part.set_cast_shadow(False)
        tint = part.create_dynamic_material_instance(0, self.surface)
        assert tint
        tint.set_scalar_parameter_value("Mode", mode)
        actor.set_is_temporarily_hidden_in_editor(True)
        return actor, tint

    @staticmethod
    def place(card, at, rotation, dimensions, strength, phase=0.):
        actor, tint = card
        visible = strength > .001
        actor.set_is_temporarily_hidden_in_editor(not visible)
        if visible:
            actor.set_actor_location(at, False, False)
            actor.set_actor_rotation(rotation, False)
            actor.set_actor_scale3d(u.Vector(dimensions[0] / 100., dimensions[1] / 100., 1.))
            tint.set_scalar_parameter_value("Strength", strength)
            tint.set_scalar_parameter_value("Phase", phase)

    def update(self, age):
        since_cut = age - self.first_hit
        since_pulse = age - self.second_hit
        fade = 1. - ease((since_pulse - .12) / .60)
        buildup = ease(age / self.first_hit)
        cross = ease((since_cut + .018) / .065) if since_cut >= 0. else 0.
        pulse_progress = clamp(since_pulse / PULSE_SECONDS)
        pulse = (1. - pulse_progress) ** .75 if since_pulse >= 0. else 0.
        ring_size = (2. * RADIUS_CM,) * 2
        flat = u.Rotator()
        self.seal[1].set_scalar_parameter_value("Cross", cross)
        self.place(self.seal, self.origin + u.Vector(0, 0, 2), u.Rotator(yaw=180), ring_size,
                   buildup * fade * (.50 + .32 * cross + .72 * pulse))
        self.place(self.pulse, self.origin + u.Vector(0, 0, 3), flat, ring_size, .81 * pulse, ease(pulse_progress))
        edge = (1. - ease(since_cut / .36)) if since_cut >= 0. else 0.
        self.place(self.seal_edge, self.origin + u.Vector(0, 0, 3.7), flat, ring_size, .72 * edge)

        descent = clamp((age - self.blade_start) / BLADE_FALL_SECONDS)
        blade_strength = ease(descent / .24) * (1. - ease(since_cut / .11))
        drop = 235. * (1. - descent ** 1.38) - 23. * ease(since_cut / .11)
        blade_center = self.origin + u.Vector(0, 0, 22. + drop)
        blade_size = (RADIUS_CM * 2. * CENTRAL_X_RADIUS_FRACTION, BLADE_HEIGHT_CM)
        for blade, rotation in self.blades:
            self.place(blade, blade_center, rotation, blade_size, blade_strength, age)

        flare = (1. - ease(since_cut / .26)) if since_cut >= 0. else 0.
        self.place(self.cross_flash, self.origin + u.Vector(0, 0, 5), flat, (125., 125.), 1.7 * flare)
        camera, _ = self.editor.get_level_viewport_camera_info()
        for spark, offset, phase in self.sparks:
            life = clamp(since_cut / (.34 + .021 * phase))
            strength = (1. - life) ** 1.7 if since_cut >= 0. else 0.
            point = self.origin + offset + u.Vector(0, 0, 9. + (27. + 3. * phase) * life)
            facing = u.MathLibrary.make_rot_from_z(camera - point)
            size = 8. + phase % 4 * 2.2
            self.place(spark, point, facing, (size, size), .76 * strength)
