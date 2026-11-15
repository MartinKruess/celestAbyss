"""Build a fog-inspired weapon aura and show its palette in the existing Henker review."""
import math
import unreal as u

assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.MaterialEditingLibrary
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
viewport = u.get_editor_subsystem(u.UnrealEditorSubsystem)
folder = "/Game/Combat/VFX/WeaponEnergy"
review = "/Game/Combat/Animations/CrystalGreataxe/ZornDesHenkers_TiefesAusholen"
assert not levels.is_in_play_in_editor(), "End Play In Editor before opening the aura review"
original = f"{folder}/M_WeaponEnergyAura"
master_path = f"{folder}/M_WeaponEnergyAura_Wild"
master = assets.load_asset(master_path) if assets.does_asset_exist(master_path) else assets.duplicate_asset(original, master_path)
assert master
custom = lib.get_material_property_input_node(master, u.MaterialProperty.MP_EMISSIVE_COLOR)
assert isinstance(custom, u.MaterialExpressionCustom)
pin = u.CustomInput()
pin.set_editor_property("input_name", "LocalPoint")
if not any(str(item.get_editor_property("input_name")) == "LocalPoint" for item in custom.get_editor_property("inputs")):
    custom.set_editor_property("inputs", [*custom.get_editor_property("inputs"), pin])
description = "Weapon-local drifting energy clouds"
if custom.get_editor_property("description") != description:
    local = lib.create_material_expression(master, u.MaterialExpressionPreSkinnedPosition, -780, -400)
    interpolator = lib.create_material_expression(master, u.MaterialExpressionVertexInterpolator, -520, -400)
    assert lib.connect_material_expressions(local, "", interpolator, "")
    assert lib.connect_material_expressions(interpolator, "", custom, "LocalPoint")
custom.set_editor_property("description", description)
custom.set_editor_property("code", """
struct AuraNoise {
    float hash(float3 p) {
        p = frac(p*.1031);
        p += dot(p,p.yzx+33.33);
        return frac((p.x+p.y)*p.z);
    }
    float noise(float3 p) {
        float3 i=floor(p), f=frac(p);
        f=f*f*(3-2*f);
        float a=lerp(hash(i),hash(i+float3(1,0,0)),f.x);
        float b=lerp(hash(i+float3(0,1,0)),hash(i+float3(1,1,0)),f.x);
        float c=lerp(hash(i+float3(0,0,1)),hash(i+float3(1,0,1)),f.x);
        float d=lerp(hash(i+float3(0,1,1)),hash(i+1),f.x);
        return lerp(lerp(a,b,f.y),lerp(c,d,f.y),f.z);
    }
};
AuraNoise n;
float t=Clock*Speed;
float3 p=LocalPoint*float3(.072,.09,.054);
float3 drift=float3(.26,-.34,.61)*t;
float3 q=p+drift;
float3 eddy=float3(n.noise(q*.64+6.3),n.noise(q*.68+12.8),n.noise(q*.57+21.7))-.5;
float3 warped=q+eddy*(.6+3.0*Warp);
float fog=.69*n.noise(warped)+.31*n.noise(warped*2.17-drift*.7+9.4);
float threshold=lerp(.59,.31,saturate(Density));
float veil=smoothstep(threshold,threshold+.32,fog);
float bright=pow(smoothstep(.52,.85,fog),1.7);
float breakup=.28+.72*n.noise(q*.83-drift*1.15+2.9);
float rim=saturate(Rim);
float intensity=max(0,Intensity);
float energy=(veil*.43+bright*.77)*breakup*(.38+.62*rim);
return intensity*(Tint*(energy+rim*veil*RimGlow*.19)+bright*.038*breakup);
""")
lib.recompile_material(master)
assert assets.save_loaded_asset(master, False)

palette = {
    "Rot": (1.,.032,.024),
    "Blau": (.065,.17,1.),
    "Violett": (.49,.06,1.),
    "Gruen": (.08,1.,.23),
    "Gold": (1.,.45,.045),
    "Cyan": (.025,.66,1.),
}
instances = {}
for name, rgb in palette.items():
    asset_name = f"MI_WeaponEnergyAura_Wild_{name}"
    path = f"{folder}/{asset_name}"
    instance = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        asset_name, folder, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    lib.set_material_instance_parent(instance, master)
    lib.set_material_instance_vector_parameter_value(instance, "EnergyTint", u.LinearColor(*rgb,1.))
    lib.set_material_instance_scalar_parameter_value(instance, "ShellOffsetCm", 4.6)
    lib.update_material_instance(instance)
    result = lib.get_material_instance_vector_parameter_value(instance,"EnergyTint")
    assert all(math.isclose(a,b,abs_tol=1e-5) for a,b in zip((result.r,result.g,result.b),rgb)), name
    assert math.isclose(lib.get_material_instance_scalar_parameter_value(instance,"ShellOffsetCm"),4.6,abs_tol=1e-4)
    assert assets.save_loaded_asset(instance,False)
    instances[name]=instance

seq = u.LevelSequenceEditorBlueprintLibrary
level = f"{review}/L_ZornDesHenkers_TiefesAusholen"
if viewport.get_editor_world().get_name() != level.rsplit("/",1)[-1]:
    assert levels.load_level(level)
sequence = u.load_asset(f"{review}/LS_ZornDesHenkers_TiefesAusholen")
assert sequence and seq.open_level_sequence(sequence)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
aura = next(a for a in actors.get_all_level_actors() if a.get_actor_label()=="234 Waffen-Aura")
component = aura.static_mesh_component
for i in range(component.get_num_materials()):
    component.set_material(i, instances["Rot"])
# Keep this preview override unsaved so the approved Henker map stays available.
seq.set_current_time(45)
seq.force_update()
eye, focus = u.Vector(330,238,173),u.Vector(-15,64,116)
viewport.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,focus))
u.log("WEAPON_AURA_WILD_PALETTE_READY Rot Blau Violett Gruen Gold Cyan")


