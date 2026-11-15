"""Stage the five weapon-aura test stations in the CelestAbyss editor."""
import unreal as u

folder = "/Game/Combat/VFX/WeaponEnergy"
level = f"{folder}/L_WaffenAura_Vergleich"
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
viewport = u.get_editor_subsystem(u.UnrealEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
assert not levels.is_in_play_in_editor()
V, R = u.Vector, u.Rotator
aura = u.load_asset(f"{folder}/MI_WeaponEnergyAura_Wild_Rot")
assert aura

weapons = [
    ("01 Zweihandaxt", "Kristallaxt", "/Game/Combat/Weapons/CrystalGreataxe/Draft/SM_CrystalGreataxe", 153., 0.),
    ("02 Zweihandaxt", "Great Blade", "/Game/InfinityBladeWeapons/Weapons/Blade/Axes/Blade_GreatBlade/SK_Blade_GreatBlade", 153., 0.),
    ("03 Zweihandschwert", "Abenteurerschwert", "/Game/Combat/Weapons/Adventurer/Draft/SM_AdventurerGreatsword", 153., 0.),
    ("04 Zweihandschwert", "Blade Sword A", "/Game/InfinityBladeWeapons/Weapons/Blade/Swords/Blade_SwordA/SK_Blade_SwordA", 153., 0.),
    ("05 Schwert und Schild", "Ritterschwert", "/Game/Combat/Weapons/Knight/Prototype/SM_KnightSword", 124., 36.),
    ("05 Schwert und Schild", "Ritterschild", "/Game/Combat/Weapons/Knight/Prototype/SM_KnightShield", 80., -30.),
]
meshes = [u.load_asset(row[2]) for row in weapons]
assert all(meshes)
spacing = 157.
center = 2 * spacing
count = 5

def spawn(kind, label, location, rotation=None):
    actor = next((candidate for candidate in actors.get_all_level_actors()
                  if candidate.get_actor_label() == label), None)
    if actor is None:
        actor = actors.spawn_actor_from_class(kind, location, rotation or R())
        assert actor, label
        actor.set_actor_label(label)
    else:
        if actor.get_attach_parent_actor():
            keep = u.DetachmentRule.KEEP_WORLD
            actor.detach_from_actor(keep,keep,keep)
        actor.set_actor_location_and_rotation(location, rotation or R(), False, False)
        actor.set_actor_scale3d(V(1,1,1))
    return actor

def static(label, mesh, position, scale, material=None):
    actor = spawn(u.StaticMeshActor, label, position)
    comp = actor.static_mesh_component
    comp.set_static_mesh(mesh)
    comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    actor.set_actor_scale3d(scale)
    if material:
        comp.set_material(0, material)
    return actor

def simple_surface(name, tint, roughness, metallic=0.):
    path = f"{folder}/{name}"
    if assets.does_asset_exist(path):
        return u.load_asset(path)
    material = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    lib = u.MaterialEditingLibrary
    node = lib.create_material_expression(material, u.MaterialExpressionConstant3Vector, -240, 0)
    node.set_editor_property("constant", u.LinearColor(*tint, 1.))
    assert lib.connect_material_property(node, "", u.MaterialProperty.MP_BASE_COLOR)
    node = lib.create_material_expression(material, u.MaterialExpressionConstant, -240, 120)
    node.set_editor_property("r", roughness)
    assert lib.connect_material_property(node, "", u.MaterialProperty.MP_ROUGHNESS)
    if metallic:
        node = lib.create_material_expression(material, u.MaterialExpressionConstant, -240, 235)
        node.set_editor_property("r",metallic)
        assert lib.connect_material_property(node, "", u.MaterialProperty.MP_METALLIC)
    lib.recompile_material(material)
    assert assets.save_loaded_asset(material, False)
    return material

def weapon_component(actor, mesh):
    if isinstance(mesh, u.StaticMesh):
        comp = actor.static_mesh_component
        comp.set_static_mesh(mesh)
    else:
        comp = actor.skeletal_mesh_component
        comp.set_skeletal_mesh_asset(mesh)
    comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    return comp

def stage_weapon(row, mesh):
    station, name, _, height, shift = row
    i = int(station[:2]) - 1
    y = center - i*spacing + shift
    typ = u.StaticMeshActor if isinstance(mesh,u.StaticMesh) else u.SkeletalMeshActor
    actor = spawn(typ, f"{station[:2]} {name}", V(0,0,0))
    base = weapon_component(actor, mesh)
    if name == "Blade Sword A":
        steel = simple_surface("M_AuraLab_NeutralSteel",(.19,.22,.27),.42,.7)
        for slot in range(base.get_num_materials()):
            base.set_material(slot,steel)
    pivot, extent = actor.get_actor_bounds(False)
    spans = extent.to_tuple()
    axes = (V(1,0,0),V(0,1,0),V(0,0,1))
    order = sorted(range(3), key=spans.__getitem__)
    long = axes[order[-1]]
    if name != "Kristallaxt" and pivot.to_tuple()[order[-1]] < -1.:
        long = long * -1.
    front = axes[order[0]] * (-1 if name == "Ritterschild" else 1)
    rot = u.MathLibrary.make_rot_from_xz(front,long)
    q = rot.quaternion()
    actor.set_actor_rotation(u.Quat(-q.x,-q.y,-q.z,q.w).rotator(), False)
    _, extent = actor.get_actor_bounds(False)
    factor = height / max(1., 2*extent.z)
    actor.set_actor_scale3d(V(factor,factor,factor))
    pivot, extent = actor.get_actor_bounds(False)
    z = 11. + (23. if name == "Ritterschild" else 0.)
    actor.set_actor_location(V(-pivot.x,y-pivot.y,z-pivot.z+extent.z),False,False)
    shell = spawn(typ, f"{station[:2]} {name} | Aura rot", actor.get_actor_location(), actor.get_actor_rotation())
    comp = weapon_component(shell,mesh)
    comp.set_cast_shadow(False)
    comp.set_editor_property("disallow_nanite",True)
    for slot in range(comp.get_num_materials()):
        comp.set_material(slot,aura)
    shell.set_actor_scale3d(actor.get_actor_scale3d())
    rule = u.AttachmentRule.KEEP_WORLD
    assert shell.attach_to_actor(actor,"",rule,rule,rule,False)

if viewport.get_editor_world().get_name() != level.rsplit("/",1)[-1]:
    if assets.does_asset_exist(level):
        assert levels.load_level(level)
    else:
        assert levels.new_level(level)
floor = simple_surface("M_AuraLab_Floor",(.031,.036,.046),.88)
plinth = simple_surface("M_AuraLab_Plinth",(.067,.078,.095),.6)
static("Aura-Labor | Boden",u.load_asset("/Engine/BasicShapes/Plane"),V(0,0,-.25),V(24,26,1),floor)
cylinder=u.load_asset("/Engine/BasicShapes/Cylinder")
for i, title in enumerate(dict.fromkeys(row[0] for row in weapons)):
    y = center-i*spacing
    static(f"{i+1:02} Sockel",cylinder,V(0,y,4),V(.96,1.3,.08),plinth)
    label = spawn(u.TextRenderActor, f"{i+1:02} Beschriftung", V(63,y,9),R())
    text = label.text_render
    text.set_text(title)
    text.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    text.set_world_size(11.)
    text.set_text_render_color(u.Color(218,225,240,255))
for row,mesh in zip(weapons,meshes,strict=True):
    stage_weapon(row,mesh)
key = spawn(u.DirectionalLight,"Licht | Hauptlicht",V(190,0,330),R(pitch=-47,yaw=165))
key.light_component.set_editor_property("intensity",2.3)
for side, y in enumerate((-240.,240.),1):
    fill = spawn(u.PointLight,f"Licht | kühle Aufhellung {side}",V(130,y,195))
    fill.light_component.set_editor_property("intensity",620.)
    fill.light_component.set_editor_property("attenuation_radius",600.)
    fill.light_component.set_editor_property("light_color",u.Color(165,190,255,255))
eye, focus = V(480,0,158), V(0,0,91)
viewport.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,focus))
assert levels.save_current_level()

actors_in_map = actors.get_all_level_actors()
shells = [actor for actor in actors_in_map if actor.get_actor_label().endswith("| Aura rot")]
assert len(shells)==6
for shell in shells:
    component = (shell.static_mesh_component if isinstance(shell,u.StaticMeshActor)
                 else shell.skeletal_mesh_component)
    assert component.get_material(0)==aura and shell.get_attach_parent_actor()
eye, focus = V(480,0,158), V(0,0,91)
viewport.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,focus))
u.log("WEAPON_AURA_LAB_READY five stations six weapons one red material")
