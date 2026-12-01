"""Play the descending blue aura and its lingering silhouette in the gallery."""
from math import sin

import unreal as u

from AuroraWavesPreview import ease


FOLDER = "/Game/Combat/VFX/LightmageSkills"
MATERIAL_NAME = "M_AuraSuppressionPreview"
MATERIAL_PATH = FOLDER + "/" + MATERIAL_NAME
FIGURE = "/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"
BRACE = "/Game/Combat/Animations/Prototypes/A_PhysicalBuffBrace_Draft"

LIGHT = """
float3 p = Position - Origin;
float height = p.z / 180.0;
float ripple = sin(p.x * .17 + p.z * .16 + Phase * 5.2);
float drift = .5 + .5 * sin(p.y * .21 + p.z * .12 + Phase * 3.8 + ripple);
float flicker = .92 + .08 * sin(p.y * .28 + p.z * .24 + Phase * 16.0);
float edge = smoothstep(.63, .99, Grazing);
float haze = smoothstep(.25, .72, Grazing) * (1.0 - smoothstep(.74, 1.0, Grazing));
haze *= smoothstep(.15, .95, drift);
float band = exp(-pow((height - Front) * 9.0, 2.0));
float keep = smoothstep(height - .10, height + .075, Covered);
float brightness = keep * lerp(.013 + .35 * edge * flicker, .24 * haze, Outer);
brightness += Pulse * band * lerp(.24 + .42 * edge, .15 * haze, Outer);
float contact = lerp(.30, 1.0, Depth);
return lerp(float3(.075, .49, 1.0), float3(.035, .29, .85), Outer) * brightness * Gain * contact;
"""

OFFSET = """
float3 p = Position - Origin;
float drift = sin(p.z * .17 + p.y * .15 + Phase * 3.8 + sin(p.x * .14));
return Normal * (3.0 + Outer * (2.5 + .72 * drift));
"""


def build_material(rebuild=False):
    assets = u.EditorAssetLibrary
    material = u.load_asset(MATERIAL_PATH) if assets.does_asset_exist(MATERIAL_PATH) else None
    if material and not rebuild:
        return material
    material = material or u.AssetToolsHelpers.get_asset_tools().create_asset(
        MATERIAL_NAME, FOLDER, u.Material, u.MaterialFactoryNew())
    edit = u.MaterialEditingLibrary
    edit.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("enable_responsive_aa", True)
    edit.set_material_usage(material, u.MaterialUsage.MATUSAGE_SKELETAL_MESH)

    nodes = {}
    for name, cls in (
        ("Position", u.MaterialExpressionWorldPosition), ("Origin", u.MaterialExpressionActorPositionWS),
        ("Normal", u.MaterialExpressionVertexNormalWS), ("Grazing", u.MaterialExpressionFresnel),
        ("Depth", u.MaterialExpressionDepthFade),
    ):
        nodes[name] = edit.create_material_expression(material, cls, -620, len(nodes) * 105)
    nodes["Grazing"].set_editor_property("exponent", 1.)
    nodes["Grazing"].set_editor_property("base_reflect_fraction", 0.)
    nodes["Depth"].set_editor_property("fade_distance_default", 8.)
    for name, default in (("Outer", 0.), ("Phase", 0.), ("Front", .68), ("Covered", 1.1),
                          ("Pulse", 0.), ("Gain", 1.)):
        node = edit.create_material_expression(material, u.MaterialExpressionScalarParameter, -620, len(nodes) * 105)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", default)
        nodes[name] = node

    for index, (code, names, output) in enumerate((
        (LIGHT, ("Position", "Origin", "Grazing", "Depth", "Outer", "Phase", "Front", "Covered", "Pulse", "Gain"),
         u.MaterialProperty.MP_EMISSIVE_COLOR),
        (OFFSET, ("Position", "Origin", "Normal", "Outer", "Phase"), u.MaterialProperty.MP_WORLD_POSITION_OFFSET),
    )):
        shader = edit.create_material_expression(material, u.MaterialExpressionCustom, -180, index * 480)
        shader.set_editor_property("code", code)
        shader.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
        pins = []
        for name in names:
            pin = u.CustomInput()
            pin.set_editor_property("input_name", name)
            pins.append(pin)
        shader.set_editor_property("inputs", pins)
        for name in names:
            assert edit.connect_material_expressions(nodes[name], "", shader, name)
        assert edit.connect_material_property(shader, "", output)
    edit.recompile_material(material)
    assert assets.save_loaded_asset(material, False)
    return material


class AuraSuppressionPreview:
    def __init__(self, actors, origin, skill):
        self.cast = skill["castTimeSeconds"]
        self.sample = self.cast + 1.35
        # Show a readable hold and repeat activation in the gallery.
        self.finish = self.cast + 6.
        self.clip = u.load_asset(BRACE)
        mesh = u.load_asset(FIGURE)
        assert self.clip and mesh
        rotation = u.Rotator(yaw=135)

        actor = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin, rotation)
        actor.set_actor_label("Aura Unterdrückung – Wirker")
        self.body = actor.skeletal_mesh_component
        self.body.set_skeletal_mesh_asset(mesh)
        self.body.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        self.body.set_update_animation_in_editor(True)
        self.body.override_animation_data(self.clip, False, False, 0., 1.)
        self.pose_time = None

        self.layers = []
        material = build_material()
        for outer, label in enumerate(("Blaue Kontur", "Blauer Nebelsaum")):
            layer = actors.spawn_actor_from_class(u.SkeletalMeshActor, origin, rotation)
            layer.set_actor_label(f"Aura Unterdrückung – {label}")
            shell = layer.skeletal_mesh_component
            shell.set_skeletal_mesh_asset(mesh)
            shell.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            shell.set_cast_shadow(False)
            shell.set_leader_pose_component(self.body)
            instance = shell.create_dynamic_material_instance(0, material)
            assert instance
            for slot in range(1, shell.get_num_materials()):
                shell.set_material(slot, instance)
            instance.set_scalar_parameter_value("Outer", float(outer))
            self.layers.append((layer, instance))
        self.update(0.)

    def update(self, age):
        prep = ease(age / self.cast)
        released = max(0., age - self.cast)
        pose = min(self.clip.get_play_length(), .17 * prep + released)
        if pose != self.pose_time:
            u.CelestBreathingEditorLibrary.preview_animation_pose(self.body, self.clip, pose)
            self.pose_time = pose

        descend = ease(released / .56)
        front = .73 - .80 * descend
        covered = .73 + .42 * ease(released / .30) if released else -1.
        pulse = prep * (1. - descend) * (1. + .17 * sin(released * 12.))
        gain = prep * ease((self.finish - age) / .48)
        for layer, instance in self.layers:
            layer.set_is_temporarily_hidden_in_editor(gain <= .001)
            for name, value in (("Phase", age), ("Front", front), ("Covered", covered),
                                ("Pulse", pulse), ("Gain", gain)):
                instance.set_scalar_parameter_value(name, value)
