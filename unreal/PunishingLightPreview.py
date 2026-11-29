"""Editor-only gold haze, descending ray and single ground flash for Strafendes Licht."""

from math import cos, degrees, sin, tau

import unreal as u


FIELD_RADIUS_CM = 150.
RAY_LENGTH_CM = 155.
RAY_START_HEIGHT_CM = 280.
RAY_DESCENT_SECONDS = .16
LIGHT_LEAD_SECONDS = .04
LIGHT_PEAK_AFTER_HIT = .04
AFTERGLOW_SECONDS = .27
FOG_MATERIAL = "/Game/Combat/Healing/Drafts/M_HealingFog_Draft"
RAY_MATERIAL = "/Game/Combat/Projectiles/Arrow/SkillEffects/M_ArrowFilament"


def ease(value):
    t = max(0., min(1., value))
    return t * t * (3. - 2. * t)


class PunishingLightPreview:
    def __init__(self, actors, editor, origin, skill):
        self.editor = editor
        self.cast = skill["castTimeSeconds"]
        self.release = self.cast + skill["animationDurationSeconds"]
        self.hit = self.release + RAY_DESCENT_SECONDS
        self.light_on = self.hit - LIGHT_LEAD_SECONDS
        self.light_peak = self.hit + LIGHT_PEAK_AFTER_HIT
        self.finish = self.hit + AFTERGLOW_SECONDS
        caster = origin + u.Vector(-173, 31, 0)
        target = origin + u.Vector(70, 25, 0)
        yaw = u.MathLibrary.find_look_at_rotation(caster, target).yaw
        mannequin = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
        for name, at, facing in (("Wirker", caster, yaw), ("Ziel", target, yaw + 180)):
            actor = actors.spawn_actor_from_class(u.SkeletalMeshActor, at, u.Rotator(yaw=facing - 90))
            actor.set_actor_label(f"Strafendes Licht – {name}")
            actor.skeletal_mesh_component.set_skeletal_mesh_asset(mannequin)
            actor.skeletal_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        self.ground = target + u.Vector(-16, 0, 2)
        self.caster_glint = caster + u.Vector(24, 0, 114)

        self.plane = u.load_asset("/Engine/BasicShapes/Plane.Plane")
        self.fog_material = u.load_asset(FOG_MATERIAL)
        core_mesh = u.load_asset("/Engine/BasicShapes/Cylinder.Cylinder")
        core_material = u.load_asset(RAY_MATERIAL)
        assert mannequin and self.plane and self.fog_material and core_mesh and core_material
        self.ray, self.ray_tint = self.mesh(actors, "Lichtstrahl", core_mesh, core_material)
        self.ray_halo, self.ray_halo_tint = self.fog_card(actors, "Strahlensaum", (2.4, .92, .18))
        self.cast_glow, self.cast_tint = self.fog_card(actors, "Castlicht", (1.65, .64, .12))
        self.field, self.field_tint = self.fog_card(actors, "Nebelfeld", (.84, .37, .083))
        self.fog = [self.fog_card(actors, "Goldnebel", (1.18, .52, .125)) for _ in range(12)]

        light = actors.spawn_actor_from_class(u.PointLight, self.ground + u.Vector(0, 0, 52))
        light.set_actor_label("Strafendes Licht – Aufpralllicht")
        self.lamp = light.get_component_by_class(u.PointLightComponent)
        self.lamp.set_mobility(u.ComponentMobility.MOVABLE)
        self.lamp.set_cast_shadows(False)
        self.lamp.set_attenuation_radius(230.)
        self.lamp.set_light_color(u.LinearColor(1., .64, .23, 1.))
        self.lamp.set_intensity(0.)
        self.lamp.set_visibility(False)

    def mesh(self, actors, name, mesh, material):
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, self.ground)
        actor.set_actor_label(f"Strafendes Licht – {name}")
        part = actor.static_mesh_component
        part.set_static_mesh(mesh)
        part.set_mobility(u.ComponentMobility.MOVABLE)
        part.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        part.set_cast_shadow(False)
        tint = part.create_dynamic_material_instance(0, material)
        assert tint
        actor.set_is_temporarily_hidden_in_editor(True)
        return actor, tint

    def fog_card(self, actors, name, color):
        actor, tint = self.mesh(actors, name, self.plane, self.fog_material)
        tint.set_vector_parameter_value("Tint", u.LinearColor(*color, 1.))
        return actor, tint

    @staticmethod
    def place_card(actor, tint, opacity, center, rotation, scale):
        visible = opacity > .001
        actor.set_is_temporarily_hidden_in_editor(not visible)
        if visible:
            tint.set_scalar_parameter_value("Fade", opacity)
            actor.set_actor_location(center, False, False)
            actor.set_actor_rotation(rotation, False)
            actor.set_actor_scale3d(scale)

    def impact_light(self, age):
        rise = ease((age - self.light_on) / (self.light_peak - self.light_on))
        fall = 1. - ease((age - self.light_peak) / (self.finish - self.light_peak))
        return rise * fall

    def update(self, age):
        buildup = ease(age / self.cast)
        afterglow = 1. - ease((age - self.hit) / AFTERGLOW_SECONDS)
        pulse = self.impact_light(age)
        camera, _ = self.editor.get_level_viewport_camera_info()
        self.lamp.set_visibility(pulse > .001)
        self.lamp.set_intensity(9. * pulse)

        cast_fade = .58 * buildup * (1. - ease((age - self.cast) / .16))
        cast_facing = u.MathLibrary.make_rot_from_z(camera - self.caster_glint)
        self.place_card(self.cast_glow, self.cast_tint, cast_fade, self.caster_glint, cast_facing,
                        u.Vector(.40, .25, 1.))

        field_scale = FIELD_RADIUS_CM / 50.
        self.place_card(self.field, self.field_tint, (.18 * buildup + .08 * pulse) * afterglow,
                        self.ground + u.Vector(0, 0, 7), u.Rotator(), u.Vector(field_scale, field_scale, 1.))
        for index, (actor, tint) in enumerate(self.fog):
            phase = index * 2.399963 + age * (.34 if index % 2 else -.25)
            radius = FIELD_RADIUS_CM * (.30 + .075 * (index % 5))
            position = self.ground + u.Vector(radius * cos(phase), radius * sin(phase), 9 + 4 * (index % 4))
            drift = .75 + .25 * sin(age * 2.2 + index * tau / 12)
            opacity = (.19 * buildup + .15 * pulse) * afterglow * drift
            rotation = u.Rotator(yaw=degrees(phase) + 90, roll=18. if index % 2 else -24.)
            self.place_card(actor, tint, opacity, position, rotation, u.Vector(1.19, .90, 1.))

        descent = ease((age - self.release) / RAY_DESCENT_SECONDS)
        bottom = RAY_START_HEIGHT_CM * (1. - descent)
        length = RAY_LENGTH_CM * (.62 + .38 * buildup)
        ray_center = self.ground + u.Vector(0, 0, bottom + length / 2)
        ray_opacity = (.27 * buildup + .71 * descent) * afterglow
        self.ray.set_is_temporarily_hidden_in_editor(ray_opacity <= .001)
        if ray_opacity > .001:
            self.ray.set_actor_location(ray_center, False, False)
            self.ray.set_actor_scale3d(u.Vector(.022, .022, length / 100))
            self.ray_tint.set_vector_parameter_value("Tint", u.LinearColor(3.8, 1.93, .52, 1.))
            self.ray_tint.set_scalar_parameter_value("Opacity", ray_opacity)
        vertical = u.Vector(0, 0, 1)
        halo_side = u.MathLibrary.cross_vector_vector(camera - ray_center, vertical)
        halo_facing = u.MathLibrary.make_rot_from_xy(vertical, halo_side)
        self.place_card(self.ray_halo, self.ray_halo_tint, ray_opacity * .66, ray_center, halo_facing,
                        u.Vector(length / 90, .22, 1.))
