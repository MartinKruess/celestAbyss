"""Create the 15 cm auto-attack contact cut and stage it on the sword for review."""
import unreal as u

library = u.MaterialEditingLibrary
assets = u.EditorAssetLibrary
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
assert editor.get_editor_world().get_name() == "L_WaffenAura_Vergleich"
assert not levels.is_in_play_in_editor()

folder = "/Game/Combat/VFX/WeaponEnergy"
name = "M_AutoAttackContactCut"
material = u.load_asset(f"{folder}/{name}") if assets.does_asset_exist(f"{folder}/{name}") else None
if material is None:
    material = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    material.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    uv = library.create_material_expression(material, u.MaterialExpressionTextureCoordinate, -500, 0)
    fade = library.create_material_expression(material, u.MaterialExpressionScalarParameter, -500, 100)
    fade.set_editor_property("parameter_name", "ContactFade")
    fade.set_editor_property("default_value", 1.0)
    shape = library.create_material_expression(material, u.MaterialExpressionCustom, -240, 0)
    shape.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
    pins = []
    for label in ("UV", "Fade"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", label)
        pins.append(pin)
    shape.set_editor_property("inputs", pins)
    assert library.connect_material_expressions(uv, "", shape, "UV")
    assert library.connect_material_expressions(fade, "", shape, "Fade")
    assert library.connect_material_property(shape, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
else:
    shape = library.get_material_property_input_node(material, u.MaterialProperty.MP_EMISSIVE_COLOR)
shape.set_editor_property("code", """
float x = abs(UV.x * 2.0 - 1.0);
float y = abs(UV.y * 2.0 - 1.0 - 0.11 * sin(UV.x * 5.1));
float taper = 1.0 - smoothstep(0.0, 1.0, x);
float edge = 1.0 - smoothstep(0.82, 1.0, x);
float silver = exp2(-6.0 * y / max(taper, 0.12));
float halo = 0.20 * exp2(-4.0 * y);
float red = exp2(-17.0 * y) * (1.0 - smoothstep(0.08, 0.62, x));
return (float3(0.39, 0.41, 0.44) * (silver + halo) * (1.0 - 0.7 * red) +
        float3(1.35, 0.08, 0.065) * red) * edge * saturate(Fade);
""")
library.recompile_material(material)
assert assets.save_loaded_asset(material, False)

by_label = {actor.get_actor_label(): actor for actor in actors.get_all_level_actors()}
sword = by_label["03 Abenteurerschwert"]
transform = sword.get_actor_transform()
center = transform.transform_location(u.Vector(-8, 3, 104))
along = transform.transform_direction(u.Vector(-0.62, 0, 1))
across = transform.transform_direction(u.Vector(1, 0, 0))
rotation = u.MathLibrary.make_rot_from_xy(along, across)
label = "03 Abenteurerschwert | Auto-Attack-Schnitt 15 cm"
cut = by_label.get(label)
if not cut:
    cut = actors.spawn_actor_from_class(u.StaticMeshActor, center, rotation)
    cut.set_actor_label(label)
    rule = u.AttachmentRule.KEEP_WORLD
    assert cut.attach_to_actor(sword, "", rule, rule, rule, False)
cut.set_actor_location(center, False, False)
cut.set_actor_rotation(rotation, False)
component = cut.static_mesh_component
component.set_static_mesh(u.load_asset("/Engine/BasicShapes/Plane"))
component.set_material(0, material)
component.set_cast_shadow(False)
component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
cut.set_actor_scale3d(u.Vector(.15, .023, 1))
assert component.get_material(0) == material
assert levels.save_current_level()

focus = transform.transform_location(u.Vector(0, 0, 77))
eye = focus + transform.transform_direction(u.Vector(-.10, 1, .10)) * 160
editor.set_level_viewport_camera_info(eye, u.MathLibrary.find_look_at_rotation(eye, focus))
u.log("AUTO_ATTACK_CONTACT_CUT_PREVIEW_SAVED")
