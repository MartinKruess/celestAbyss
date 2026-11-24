"""Preview a single light sword descending through a fixed reveal plane."""

import math

import unreal as u

from HealerIceReviewMaterials import REVIEW, connect, expression, material, output
from IceVineBindingZones import QUINN_MESH


REVEAL = .18
HIT = .70
PLANTED = .84
FADE = 4.8
FINISH = 5.25
TILT_DEGREES = 20.
HIT_HEIGHT = 114.
PLANTED_HEIGHT = -14.
SWORD_MESH = "/Game/Combat/Weapons/Adventurer/Draft/SM_AdventurerGreatsword"


def sword_material():
    target, created = material("M_LightSwordReview", u.BlendMode.BLEND_MASKED, REVIEW)
    if not created:
        return target
    position = expression(target, u.MaterialExpressionWorldPosition, -550, 0)
    rim = expression(target, u.MaterialExpressionFresnel, -550, 135, exponent=2.5)
    cutoff = expression(target, u.MaterialExpressionScalarParameter, -550, 270,
                        parameter_name="RevealHeight", default_value=690.)
    strength = expression(target, u.MaterialExpressionScalarParameter, -550, 405,
                          parameter_name="Strength", default_value=1.)
    look = expression(target, u.MaterialExpressionCustom, -200, 0,
                      output_type=u.CustomMaterialOutputType.CMOT_FLOAT4, code="""
float depth = RevealHeight - Point.z;
float revealEdge = 1. - smoothstep(0., 20., depth);
float3 gold = float3(1.35, .57, .095);
float3 ivory = float3(2.4, 1.82, .78);
float3 tint = lerp(gold, ivory, saturate(.52 + .48 * Rim));
return float4(tint * (1. + .55 * revealEdge) * Strength, step(0., depth));
""")
    inputs = []
    for name in ("Point", "Rim", "RevealHeight", "Strength"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", name)
        inputs.append(pin)
    look.set_editor_property("inputs", inputs)
    for node, name in zip((position, rim, cutoff, strength), ("Point", "Rim", "RevealHeight", "Strength")):
        connect(node, look, name)
    for alpha, prop in ((False, u.MaterialProperty.MP_EMISSIVE_COLOR), (True, u.MaterialProperty.MP_OPACITY_MASK)):
        mask = expression(target, u.MaterialExpressionComponentMask, 120, 160 * int(alpha),
                          r=not alpha, g=not alpha, b=not alpha, a=alpha)
        connect(look, mask, "")
        output(mask, prop)
    target.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    return target


class LightSwordPreview:
    def __init__(self, actors, origin):
        target = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin, u.Rotator(yaw=-90))
        target.set_actor_label("Schwert des Lichts – Markiertes Ziel")
        mannequin = target.skeletal_mesh_component
        mannequin.set_skeletal_mesh_asset(u.load_asset(QUINN_MESH))
        mannequin.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        idle = u.load_asset("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle")
        assert idle
        mannequin.override_animation_data(idle, False, False, 0, 1)
        mannequin.set_update_animation_in_editor(True)
        u.CelestBreathingEditorLibrary.preview_animation_pose(mannequin, idle, .35)
        center, extent = target.get_actor_bounds(False)
        target.set_actor_location(origin + u.Vector(0, 0, origin.z - (center.z - extent.z)), False, False)

        self.impact_point = origin + u.Vector(0, 0, HIT_HEIGHT)
        angle = math.radians(TILT_DEGREES)
        self.down = u.Vector(math.sin(angle), 0, -math.cos(angle))
        self.reveal_height = 670.
        length_scale = 2.5
        asset = u.load_asset(SWORD_MESH)
        assert asset
        bounds = asset.get_bounds()
        self.tip_offset = self.down * ((bounds.origin.z + bounds.box_extent.z) * length_scale)
        self.sword = actors.spawn_actor_from_class(u.StaticMeshActor, origin)
        self.sword.set_actor_label("Schwert des Lichts – Fallende Klinge")
        self.sword.set_actor_rotation(u.MathLibrary.make_rot_from_zy(self.down, u.Vector(0, 1, 0)), False)
        self.sword.set_actor_scale3d(u.Vector(3.1, 2.5, length_scale))
        mesh = self.sword.static_mesh_component
        mesh.set_mobility(u.ComponentMobility.MOVABLE)
        mesh.set_static_mesh(asset)
        mesh.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        mesh.set_cast_shadow(False)
        self.look = u.MaterialLibrary.create_dynamic_material_instance(self.sword, sword_material())
        assert self.look
        self.look.set_scalar_parameter_value("RevealHeight", origin.z + self.reveal_height)
        for slot in range(mesh.get_num_materials()):
            mesh.set_material(slot, self.look)

        plane = u.load_asset("/Engine/BasicShapes/Plane")
        self.marker = actors.spawn_actor_from_class(u.StaticMeshActor, origin + u.Vector(0, 0, 1.8))
        self.marker.set_actor_label("Schwert des Lichts – Zielmarkierung")
        ring = self.marker.static_mesh_component
        ring.set_mobility(u.ComponentMobility.MOVABLE)
        ring.set_static_mesh(plane)
        ring.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        ring.set_cast_shadow(False)
        self.mark_look = ring.create_dynamic_material_instance(0, target_material())
        assert self.mark_look

    def update(self, age):
        visible = REVEAL <= age < FINISH
        self.sword.set_is_temporarily_hidden_in_editor(not visible)
        marked = age < PLANTED + .20
        self.marker.set_is_temporarily_hidden_in_editor(not marked)
        if marked:
            flash = max(0., 1. - (age - HIT) / .34) if age >= HIT else 0.
            size = 1.08 + .62 * (1 - flash) if age >= HIT else 1.08
            self.marker.set_actor_scale3d(u.Vector(size, size, 1))
            self.mark_look.set_scalar_parameter_value("Brightness", 2.85 * flash if age >= HIT else .55)
        if visible:
            if age < HIT:
                progress = (age - REVEAL) / (HIT - REVEAL)
                start_height = self.reveal_height + 2.
                height = start_height + (HIT_HEIGHT - start_height) * progress ** 1.36
            else:
                plunge = min(1., (age - HIT) / (PLANTED - HIT))
                height = PLANTED_HEIGHT + (HIT_HEIGHT - PLANTED_HEIGHT) * (1. - plunge) ** 2
            travel_from_hit = (height - HIT_HEIGHT) / self.down.z
            tip = self.impact_point + self.down * travel_from_hit
            self.sword.set_actor_location(tip - self.tip_offset, False, False)
            strength = 1. - max(0., (age - FADE) / (FINISH - FADE))
            self.look.set_scalar_parameter_value("Strength", strength)


def target_material():
    target, created = material("M_LightSwordReviewTarget", u.BlendMode.BLEND_MASKED, REVIEW)
    if not created:
        return target
    uv = expression(target, u.MaterialExpressionTextureCoordinate, -500, 0)
    strength = expression(target, u.MaterialExpressionScalarParameter, -500, 145,
                          parameter_name="Brightness", default_value=1.)
    ring = expression(target, u.MaterialExpressionCustom, -200, 0,
                      output_type=u.CustomMaterialOutputType.CMOT_FLOAT1,
                      code="return step(abs(length(UV - .5) - .40), .012);")
    pin = u.CustomInput()
    pin.set_editor_property("input_name", "UV")
    ring.set_editor_property("inputs", [pin])
    connect(uv, ring, "UV")
    tint = expression(target, u.MaterialExpressionConstant3Vector, -500, 290,
                      constant=u.LinearColor(1.55, .83, .25, 1))
    emissive = expression(target, u.MaterialExpressionMultiply, -180, 155)
    connect(tint, emissive, "A")
    connect(strength, emissive, "B")
    output(emissive, u.MaterialProperty.MP_EMISSIVE_COLOR)
    output(ring, u.MaterialProperty.MP_OPACITY_MASK)
    target.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    return target
