"""Editor-only timing and color study for Ätherregen."""

import math
from random import Random

import unreal as u


MIN_RAIN_HEIGHT_CM = 350.
ABOVE_TARGET_CM = 150.
DROPS_PER_CM = 420. / 1500.
WARNING_SECONDS = .20
HEAL_VISUAL_DELAY = .12
ENEMY_OFFSETS = ((-155, 75), (0, 122), (152, 49))
ALLY_OFFSETS = ((-147, -100), (104, -109))


class EtherRainPreview:
    def __init__(self, actors, editor, origin, skill, display_scale=1.):
        self.editor = editor
        self.origin = origin
        self.display_scale = display_scale
        self.cast = skill["castTimeSeconds"]
        self.radius = skill["attackArea"]["radiusMeters"] * 100.
        damage = next(effect for effect in skill["effects"] if effect["key"] == "ether-rain-damage")
        self.interval = damage["intervalSeconds"]
        self.first_hit = self.cast + damage["firstTickAfterSeconds"]
        self.field_end = self.cast + max(damage["durationScaling"]["values"])
        ticks = math.floor((self.field_end - self.first_hit + 1e-6) / self.interval) + 1
        self.hits = [self.first_hit + index * self.interval for index in range(ticks)]
        self.finish = self.field_end + 1.4

        self.sphere = u.load_asset("/Engine/BasicShapes/Sphere")
        self.plane = u.load_asset("/Engine/BasicShapes/Plane")
        self.core = u.load_asset("/Game/Combat/Materials/M_AutoAttackCometCore")
        self.fog = u.load_asset("/Game/Combat/Healing/Drafts/M_HealingFog_Draft")
        assert self.sphere and self.plane and self.core and self.fog

        quinn = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple")
        manny = u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple") or quinn
        self.enemies = []
        for index, (x, y) in enumerate(ENEMY_OFFSETS, 1):
            position = self.position(x, y)
            figure = self.figure(actors, f"Gegner {index}", position, manny, -90.)
            center, extent, _ = u.SystemLibrary.get_component_bounds(figure.skeletal_mesh_component)
            top = u.Vector(center.x, center.y, center.z + extent.z)
            steam = [self.mesh_part(actors, "Dampfschwade", self.plane, self.fog) for _ in range(3)]
            contact = self.mesh_part(actors, "Schadenskontakt", self.sphere, self.core)
            self.enemies.append((top, steam, contact))

        aimed_at_top = self.enemies[1][0]
        target_top_cm = (aimed_at_top.z - origin.z) / display_scale
        self.rain_height = max(MIN_RAIN_HEIGHT_CM, target_top_cm + ABOVE_TARGET_CM)
        count = max(1, round(DROPS_PER_CM * self.rain_height * display_scale))
        self.rain = self.instances(actors, "Fallender Regen", count, u.LinearColor(.09, .91, .78, 1.))
        self.edge = self.instances(actors, "Feldgrenze", 64, u.LinearColor(.025, .38, .32, 1.))
        rng = Random(9)
        self.drops = [(self.radius * .985 * math.sqrt(rng.random()), rng.uniform(0., math.tau), rng.random(),
                       rng.uniform(570., 980.), rng.uniform(24., 54.), rng.uniform(.85, 1.8))
                      for _ in range(count)]
        self.set_edge()

        heal_class = u.load_class(None, "/Script/CelestFrontendApi.CelestHealingVisual")
        self.heals = []
        for index, (x, y) in enumerate(ALLY_OFFSETS):
            position = self.position(x, y)
            figure = self.figure(actors, "Anwender" if index == 0 else "Verbündeter", position, quinn, 90.)
            effect = actors.spawn_actor_from_class(heal_class, position)
            effect.set_actor_label("Ätherregen – Normale Heilung")
            effect.start(figure, 0)
            self.heals.append(effect)
        self.gather = self.mesh_part(actors, "Castlicht", self.sphere, self.core)

    def position(self, x, y, z=0.):
        return self.origin + u.Vector(x, y, z) * self.display_scale

    def mesh_part(self, actors, name, mesh, material):
        actor = actors.spawn_actor_from_class(u.StaticMeshActor, self.origin)
        actor.set_actor_label(f"Ätherregen – {name}")
        component = actor.static_mesh_component
        component.set_mobility(u.ComponentMobility.MOVABLE)
        component.set_static_mesh(mesh)
        component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        component.set_cast_shadow(False)
        tint = component.create_dynamic_material_instance(0, material)
        return actor, tint

    def instances(self, actors, name, count, tint):
        owner = actors.spawn_actor_from_class(u.Actor, self.origin)
        owner.set_actor_label(f"Ätherregen – {name}")
        subsystem = u.get_engine_subsystem(u.SubobjectDataSubsystem)
        parent = subsystem.k2_gather_subobject_data_for_instance(owner)[0]
        params = u.AddNewSubobjectParams(parent_handle=parent, new_class=u.InstancedStaticMeshComponent)
        subsystem.add_new_subobject(params)
        layer = owner.get_components_by_class(u.InstancedStaticMeshComponent)[0]
        layer.set_mobility(u.ComponentMobility.MOVABLE)
        layer.set_static_mesh(self.sphere)
        layer.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        layer.set_cast_shadow(False)
        material = u.MaterialLibrary.create_dynamic_material_instance(owner, self.core)
        material.set_vector_parameter_value("EnergyColor", tint)
        material.set_vector_parameter_value("HotColor", tint)
        layer.set_material(0, material)
        layer.add_instances([u.Transform()] * count, False, True)
        assert layer.get_instance_count() == count
        return owner, layer

    def figure(self, actors, name, position, mesh, yaw):
        actor = actors.spawn_actor_from_class(u.SkeletalMeshActor, position)
        actor.set_actor_label(f"Ätherregen – {name}")
        actor.set_actor_scale3d(u.Vector(self.display_scale, self.display_scale, self.display_scale))
        actor.set_actor_rotation(u.Rotator(yaw=yaw), False)
        actor.skeletal_mesh_component.set_skeletal_mesh_asset(mesh)
        actor.skeletal_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        return actor

    def set_edge(self):
        _, layer = self.edge
        transforms = []
        for index in range(layer.get_instance_count()):
            angle = math.tau * index / layer.get_instance_count()
            scale = u.Vector(.36, .025, .017) * self.display_scale
            position = self.position(self.radius * math.cos(angle), self.radius * math.sin(angle), 3.)
            transforms.append(u.Transform(location=position, rotation=u.Rotator(yaw=math.degrees(angle) + 90.),
                                          scale=scale))
        assert layer.batch_update_instances_transforms(0, transforms, True, True, True)

    def update_rain(self, age, active):
        owner, layer = self.rain
        owner.set_is_temporarily_hidden_in_editor(not active)
        if not active:
            return
        transforms = []
        for radius, angle, seed, speed, length, width in self.drops:
            height = (self.rain_height * seed - age * speed) % self.rain_height
            clearance = min(height, self.rain_height - height)
            fade = min(clearance / 20., 1.)
            position = self.position(radius * math.cos(angle), radius * math.sin(angle), height)
            scale = u.Vector(width * fade, width * fade, min(length, 2. * clearance)) * (self.display_scale / 100.)
            transforms.append(u.Transform(location=position, scale=scale))
        assert layer.batch_update_instances_transforms(0, transforms, True, True, True)

    def update(self, age):
        camera, _ = self.editor.get_level_viewport_camera_info()
        active = self.cast <= age < self.field_end
        self.update_rain(age - self.cast, active)
        self.edge[0].set_is_temporarily_hidden_in_editor(not active)

        gather = max(0., age / self.cast) if age < self.cast else 0.
        lamp, tint = self.gather
        lamp.set_is_temporarily_hidden_in_editor(gather <= .01)
        size = (.05 + .22 * gather) * self.display_scale
        x, y = ALLY_OFFSETS[0]
        lamp.set_actor_location(self.position(x + 20, y - 23, 111), False, False)
        lamp.set_actor_scale3d(u.Vector(size, size, size))
        tint.set_vector_parameter_value("HotColor", u.LinearColor(.15, .9, .78, 1.))
        tint.set_vector_parameter_value("EnergyColor", u.LinearColor(.04, .55, .44, 1.))

        index = min(range(len(self.hits)), key=lambda i: abs(age - self.hits[i]))
        delta = age - self.hits[index]
        for enemy, (top, steam, contact) in enumerate(self.enemies):
            selected = enemy != (index + 2) % len(self.enemies)
            for index_in_cloud, (cloud, material) in enumerate(steam):
                smoke_age = delta + WARNING_SECONDS - index_in_cloud * .035
                smoking = selected and 0. < smoke_age < WARNING_SECONDS + .24
                cloud.set_is_temporarily_hidden_in_editor(not smoking)
                if not smoking:
                    continue
                envelope = min(smoke_age / .08, 1.) * max(0., 1. - max(0., delta) / .24)
                side = index_in_cloud - 1
                at = top + u.Vector(side * (22. + 30. * smoke_age), -12. + side * 13.,
                                    -37. + index_in_cloud * 14. + 125. * smoke_age) * self.display_scale
                cloud.set_actor_location(at, False, False)
                cloud.set_actor_rotation(u.MathLibrary.make_rot_from_zx(camera - at, u.Vector(side * .18, 0, 1)),
                                         False)
                cloud.set_actor_scale3d(u.Vector(.80 + .65 * smoke_age, .50 + .7 * smoke_age, 1.)
                                        * self.display_scale)
                material.set_vector_parameter_value("Tint", u.LinearColor(.67, .25, .91, 1.))
                material.set_scalar_parameter_value("Fade", envelope * .37)
                material.set_scalar_parameter_value("Opacity", envelope * .37)

            flash, material = contact
            hit = selected and 0. <= delta < .15
            flash.set_is_temporarily_hidden_in_editor(not hit)
            if hit:
                fade = 1. - delta / .15
                size = .45 * fade * self.display_scale
                flash.set_actor_location(top - u.Vector(0, 0, 18) * self.display_scale, False, False)
                flash.set_actor_scale3d(u.Vector(size, size, size * .7))
                material.set_vector_parameter_value("EnergyColor", u.LinearColor(.55, .20, .85, 1.))
                material.set_vector_parameter_value("HotColor", u.LinearColor(.88, .45, 1.12, 1.))

        last_hit = max((hit for hit in self.hits if hit <= age), default=-10.)
        heal_age = age - last_hit - HEAL_VISUAL_DELAY
        for effect in self.heals:
            healing = 0. <= heal_age < 1.2
            effect.set_is_temporarily_hidden_in_editor(not healing)
            if healing:
                effect.preview_at(heal_age, camera)
