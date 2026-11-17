"""Build a reusable flowing aura material and preview it around the Henker axe."""
import unreal as u

seq = u.LevelSequenceEditorBlueprintLibrary
sequence = seq.get_current_level_sequence()
review = "/Game/Combat/Animations/CrystalGreataxe/ZornDesHenkers_TiefesAusholen"
assert sequence and sequence.get_path_name().startswith(f"{review}/LS_")
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
axe = next(a for a in actors.get_all_level_actors() if a.get_actor_label() == "234 Kristallaxt")
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.MaterialEditingLibrary
folder = "/Game/Combat/VFX/WeaponEnergy"

def asset(name, asset_class, factory):
    path = f"{folder}/{name}"
    return assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        name, folder, asset_class, factory)

master = asset("M_WeaponEnergyAura", u.Material, u.MaterialFactoryNew())
if "FlowSpeed" not in [str(n) for n in lib.get_scalar_parameter_names(master)]:
    master.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE)
    master.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    master.set_editor_property("two_sided", True)

    def node(cls, x, y):
        return lib.create_material_expression(master, cls, x, y)

    def scalar(name, value, y):
        item = node(u.MaterialExpressionScalarParameter, -680, y)
        item.set_editor_property("parameter_name", name)
        item.set_editor_property("default_value", value)
        return item

    tint = node(u.MaterialExpressionVectorParameter, -680, 0)
    tint.set_editor_property("parameter_name", "EnergyTint")
    tint.set_editor_property("default_value", u.LinearColor(1., .035, .022, 1.))
    uv = node(u.MaterialExpressionTextureCoordinate, -680, -300)
    time = node(u.MaterialExpressionTime, -680, -200)
    fresnel = node(u.MaterialExpressionFresnel, -680, -100)
    custom = node(u.MaterialExpressionCustom, -170, -160)
    custom.set_editor_property("description", "Flowing filaments and soft edge halo")
    custom.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
    sources = [
        ("UV",uv,""), ("Clock",time,""), ("Rim",fresnel,""), ("Tint",tint,"RGB"),
        ("Intensity",scalar("Intensity",2.8,145),""),
        ("Speed",scalar("FlowSpeed",.65,235),""),
        ("Warp",scalar("Turbulence",.65,325),""),
        ("Density",scalar("Density",.58,415),""),
        ("RimGlow",scalar("RimGlow",.28,505),""),
    ]
    inputs = []
    for name, _, _ in sources:
        item = u.CustomInput()
        item.set_editor_property("input_name", name)
        inputs.append(item)
    custom.set_editor_property("inputs", inputs)
    custom.set_editor_property("code", """
float t = Clock * Speed;
float wobble = Warp * (.62*sin(UV.x*19.0 + t*2.0) + .38*sin(UV.x*37.0 - t*3.7));
float path = UV.y*16.0 + UV.x*10.0 + wobble*2.6 - t*3.4;
float band = .5+.5*sin(path);
float filament = pow(band, 16.0);
float halo = pow(band, 3.4);
float breakUp = smoothstep(1.0-saturate(Density)-.19, 1.0-saturate(Density)+.19,
                            .5+.5*sin(UV.x*13.0-UV.y*9.0+t*2.1));
float edge = saturate(Rim);
float energy = (filament*.85 + halo*.12) * breakUp * (.4+.6*edge) + edge*RimGlow*.17;
return max(0.0, Intensity)*energy*Tint + max(0.0, Intensity)*filament*breakUp*.07;
""")
    for name, source, output in sources:
        assert lib.connect_material_expressions(source, output, custom, name), name
    assert lib.connect_material_property(custom, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    normal = node(u.MaterialExpressionVertexNormalWS, -430, 660)
    inflate = scalar("ShellOffsetCm", 2.8, 660)
    offset = node(u.MaterialExpressionMultiply, -150, 650)
    assert lib.connect_material_expressions(normal, "", offset, "A")
    assert lib.connect_material_expressions(inflate, "", offset, "B")
    assert lib.connect_material_property(offset, "", u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    lib.recompile_material(master)
    assert assets.save_loaded_asset(master, False)

instance = asset("MI_WeaponEnergyAura_Henker", u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
lib.set_material_instance_parent(instance, master)
assert "EnergyTint" in [str(n) for n in lib.get_vector_parameter_names(master)]
lib.update_material_instance(instance)
assert assets.save_loaded_asset(instance, False)

label = "234 Waffen-Aura"
aura = next((a for a in actors.get_all_level_actors() if a.get_actor_label() == label), None)
if aura is None:
    aura = actors.spawn_actor_from_class(u.StaticMeshActor, axe.get_actor_location())
    aura.set_actor_label(label)
    mesh = aura.static_mesh_component
    mesh.set_static_mesh(axe.static_mesh_component.get_editor_property("static_mesh"))
    mesh.set_mobility(u.ComponentMobility.MOVABLE)
    mesh.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    mesh.set_cast_shadow(False)
    mesh.set_editor_property("disallow_nanite", True)
    rule = u.AttachmentRule.SNAP_TO_TARGET
    assert aura.attach_to_component(axe.static_mesh_component, "", rule, rule, rule, False)
for index in range(aura.static_mesh_component.get_num_materials()):
    aura.static_mesh_component.set_material(index, instance)
assert u.get_editor_subsystem(u.LevelEditorSubsystem).save_current_level()
seq.set_current_time(32)
seq.force_update()
u.log("HENKER_WEAPON_AURA_MATERIAL_READY")

