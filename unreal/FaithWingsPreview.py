"""Preview the brief light wings at Fortification of Faith activation."""
import math

import unreal as u

from BuildFaithWingsPreviewAssets import MATERIAL
from DivineNovaPreview import ease


class FaithWingsPreview:
    def __init__(self, actors, origin, skill):
        self.cast = skill["castTimeSeconds"]
        self.finish = self.cast + 1.55
        self.sample = self.cast + .64
        self.origin = origin
        self.width = 113.
        self.height = 110.
        self.wings = []
        caster = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin, u.Rotator(yaw=180))
        caster.set_actor_label("Festigung des Glaubens – Wirker")
        caster.skeletal_mesh_component.set_skeletal_mesh_asset(
            u.load_asset("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"))
        caster.skeletal_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)

        plane = u.load_asset("/Engine/BasicShapes/Plane.Plane")
        material = u.load_asset(MATERIAL)
        assert plane and material, "Run BuildFaithWingsPreviewAssets.py first."
        for index, side in enumerate((-1., 1.)):
            # The visual pivot sits 30 cm behind the character at the wing root.
            pivot = self.origin + u.Vector(side * 8., 30., 100. + self.height * .33)
            actor = actors.spawn_actor_from_class(u.StaticMeshActor, pivot)
            actor.set_actor_label("Festigung des Glaubens – Lichtflügel " + ("links" if side < 0 else "rechts"))
            component = actor.static_mesh_component
            component.set_static_mesh(plane)
            component.set_mobility(u.ComponentMobility.MOVABLE)
            component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            component.set_cast_shadow(False)
            tint = component.create_dynamic_material_instance(0, material)
            assert tint
            tint.set_scalar_parameter_value("WingHalf", float(index))
            actor.set_actor_scale3d(u.Vector(self.width / 100., self.height / 100., 1.))
            self.wings.append((side, pivot, actor, tint))

    def update(self, age):
        time = age - self.cast
        appearing = ease(time / .12)
        unfolding = ease((time - .13) / .46)
        fading = 1. - ease((time - .76) / .79)
        brightness = .82 * appearing * fading
        angle = math.radians(67. - 59. * unfolding)
        for side, pivot, actor, tint in self.wings:
            actor.set_is_temporarily_hidden_in_editor(brightness < .01)
            if brightness < .01:
                continue
            horizontal = u.Vector(math.cos(angle), side * math.sin(angle), 0)
            center = pivot + horizontal * (side * self.width * .48) + u.Vector(0, 0, self.height * .17)
            actor.set_actor_location(center, False, False)
            actor.set_actor_rotation(u.MathLibrary.make_rot_from_xy(horizontal, u.Vector(0, 0, -1)), False)
            tint.set_scalar_parameter_value("Brightness", brightness)
