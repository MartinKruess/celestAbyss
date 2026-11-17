"""Preview a short, blade-only wake on the Henker strike in the existing map."""
from pathlib import Path
import math
import unreal as u

V = u.Vector
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
viewport = u.get_editor_subsystem(u.UnrealEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
seq = u.LevelSequenceEditorBlueprintLibrary
assets = u.EditorAssetLibrary
lib = u.MaterialEditingLibrary
assert not levels.is_in_play_in_editor()
folder = "/Game/Combat/Animations/CrystalGreataxe/ZornDesHenkers_TiefesAusholen"
world_name = "L_ZornDesHenkers_TiefesAusholen"
if viewport.get_editor_world().get_name() != world_name:
    assert levels.load_level(f"{folder}/{world_name}")
sequence = u.load_asset(f"{folder}/LS_ZornDesHenkers_TiefesAusholen")
assert sequence and seq.open_level_sequence(sequence)
all_actors = u.GameplayStatics.get_all_actors_of_class(viewport.get_editor_world(),u.StaticMeshActor)
axe = next(a for a in all_actors if a.get_actor_label()=="234 Kristallaxt")
if hasattr(u,"_blade_wake_tick"):
    u.unregister_slate_post_tick_callback(u._blade_wake_tick)
    del u._blade_wake_tick
for actor in all_actors:
    if actor.get_actor_label().startswith("Klingenenergie Probe | "):
        actor.set_is_temporarily_hidden_in_editor(True)
        assert actors.destroy_actor(actor), actor.get_actor_label()
    elif actor.get_actor_label() in ("234 Waffen-Aura","234 VFX Schneidenschleier"):
        actor.set_is_temporarily_hidden_in_editor(True)

# Identify the contact-side edge and sample its central 80 percent.
obj = Path(__file__).resolve().parent / "ArtSource/Weapons/CrystalGreataxe/SM_CrystalGreataxe.obj"
vertices, edge_ids, slot = [], set(), ""
for line in obj.read_text().splitlines():
    fields=line.split()
    if line.startswith("v "):
        vertices.append(V(*map(float,fields[1:])))
    elif line.startswith("usemtl "):
        slot=fields[1]
    elif line.startswith("f ") and slot=="Edge":
        edge_ids.update(int(item.split("/")[0])-1 for item in fields[1:])
seq.set_current_time(49)
seq.force_update()
contact=axe.get_actor_transform()
tip=min((vertices[i] for i in edge_ids), key=lambda v:contact.transform_location(v).z)
sign=math.copysign(1.,tip.x)
same_side=[vertices[i] for i in edge_ids if sign*vertices[i].x>10.]
assert len(same_side)>10
samples=[]
lo=min(v.z for v in same_side)
hi=max(v.z for v in same_side)
for fraction in (.10,.90):
    z=lo+(hi-lo)*fraction
    strip=[v for v in same_side if abs(v.z-z)<(hi-lo)*.09]
    samples.append(max(strip,key=lambda v:sign*v.x))

poses={}
for frame in range(37,50):
    seq.set_current_time(frame)
    seq.force_update()
    t=axe.get_actor_transform()
    poses[frame]=[t.transform_location(point) for point in samples]

mat_folder="/Game/Combat/VFX/WeaponEnergy"
name="M_WeaponBladeWake"
path=f"{mat_folder}/{name}"
material=u.load_asset(path) if assets.does_asset_exist(path) else None
if material is None:
    material=u.AssetToolsHelpers.get_asset_tools().create_asset(name,mat_folder,u.Material,u.MaterialFactoryNew())
    material.set_editor_property("blend_mode",u.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided",True)
    def expression(cls,x,y):
        return lib.create_material_expression(material,cls,x,y)
    uv=expression(u.MaterialExpressionTextureCoordinate,-570,-220)
    tint=expression(u.MaterialExpressionVectorParameter,-570,20)
    tint.set_editor_property("parameter_name","EnergyTint")
    tint.set_editor_property("default_value",u.LinearColor(1.,.045,.026,1.))
    fade=expression(u.MaterialExpressionScalarParameter,-570,130)
    fade.set_editor_property("parameter_name","AgeFade")
    fade.set_editor_property("default_value",1.)
    time=expression(u.MaterialExpressionTime,-570,-120)
    offset=expression(u.MaterialExpressionScalarParameter,-570,240)
    offset.set_editor_property("parameter_name","Variation")
    shape=expression(u.MaterialExpressionCustom,-240,-110)
    shape.set_editor_property("output_type",u.CustomMaterialOutputType.CMOT_FLOAT3)
    pins=[]
    for label in ("UV","Clock","Tint","Fade","Seed"):
        pin=u.CustomInput()
        pin.set_editor_property("input_name",label)
        pins.append(pin)
    shape.set_editor_property("inputs",pins)
    for node,label,output in ((uv,"UV",""),(time,"Clock",""),(tint,"Tint","RGB"),(fade,"Fade",""),(offset,"Seed","")):
        assert lib.connect_material_expressions(node,output,shape,label)
    assert lib.connect_material_property(shape,"",u.MaterialProperty.MP_EMISSIVE_COLOR)
else:
    shape=lib.get_material_property_input_node(material,u.MaterialProperty.MP_EMISSIVE_COLOR)
assert isinstance(shape,u.MaterialExpressionCustom)
shape.set_editor_property("code","""
float t=Clock*1.38 + Seed;
float x=UV.x;
float y=UV.y-.5;
float curl=.104*sin(x*6.4+t)+.052*sin(x*14.7-t*1.7)+.031*sin(x*23.1+t*.67);
float width=.17+.18*x + .039*sin(t+x*9.3);
float reach=pow(saturate(sin(x*3.14159)),1.2);
float edge=1-smoothstep(.28,.49,abs(y));
float cloud=exp(-2.25*pow((y-curl)/width,2.0));
float noise=.5+.25*sin(10*x+14*y+t)+.16*sin(24*x-17*y-t*1.42)+.09*sin(33*x+31*y+t*.71);
float patch=smoothstep(.24,.75,noise);
float wisps=.17*exp(-3.1*pow((y+curl*.65)/(.29+.12*x),2.0));
return Tint * reach * edge * (cloud*patch+wisps) * Fade * saturate(GetPrimitiveData(Parameters).NonUniformScale.z) * 1.75;
""")
lib.recompile_material(material)
assert assets.save_loaded_asset(material,False)

plane=u.load_asset("/Engine/BasicShapes/Plane")
cards=[]
for frame in range(39,49):
    previous,current=poses[frame-1],poses[frame]
    a=(previous[0]+previous[-1])*.5
    b=(current[0]+current[-1])*.5
    span=current[-1]-current[0]
    velocity=b-a
    length=u.MathLibrary.v_size(velocity)
    if length<.1:
        continue
    width=u.MathLibrary.v_size(span)
    rot=u.MathLibrary.make_rot_from_xy(velocity,span)
    actor=actors.spawn_actor_from_class(u.StaticMeshActor,(a+b)*.5,rot,True)
    actor.set_actor_label(f"Klingenenergie Probe | {frame}")
    component=actor.static_mesh_component
    component.set_static_mesh(plane)
    component.set_mobility(u.ComponentMobility.MOVABLE)
    component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    component.set_cast_shadow(False)
    actor.set_actor_scale3d(V(length*.019,width*.01,1))
    dynamic=component.create_dynamic_material_instance(0,material)
    dynamic.set_scalar_parameter_value("Variation",frame*1.39)
    cards.append((actor,dynamic,frame))

assert cards

def update(_delta=0):
    if viewport.get_editor_world().get_name()!=world_name:
        u.unregister_slate_post_tick_callback(u._blade_wake_tick)
        del u._blade_wake_tick
        return
    if seq.get_current_level_sequence()!=sequence:
        return
    time=seq.get_current_time()
    for actor,dynamic,frame in cards:
        age=time-frame
        visible=0<=age<6
        actor.set_is_temporarily_hidden_in_editor(not visible)
        if visible:
            intensity=min(1.,(frame-38)/4.) * (1.-age/6.)**2.0
            dynamic.set_scalar_parameter_value("AgeFade",intensity)

u._blade_wake_tick=u.register_slate_post_tick_callback(update)
seq.set_current_time(45)
seq.force_update()
update()
eye,focus=V(290,195,158),V(-10,64,121)
viewport.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,focus))
u.log(f"AXE_BLADE_WAKE_PREVIEW_READY {len(cards)} editor-only samples")
