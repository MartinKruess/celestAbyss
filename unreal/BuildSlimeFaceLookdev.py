"""Faces only in the comparison map; production assets and gameplay remain untouched."""
from pathlib import Path
import json,runpy,time
import unreal as u
ROOT=Path(__file__).resolve().parents[1]
DEST='/Game/Creatures/Slimes/Lookdev/Faces'
MAP='/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev'
OUT=ROOT/'output/slime-face-lookdev';OUT.mkdir(parents=True,exist_ok=True)
E=u.MaterialEditingLibrary;A=u.EditorAssetLibrary;tools=u.AssetToolsHelpers.get_asset_tools()
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert not editor.get_game_world()
assert not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
assert levels.load_level(MAP)
assert u.SystemLibrary.get_console_variable_int_value('r.Substrate')==1
code=runpy.run_path(str(ROOT/'unreal/SlimeFace.py'))['FACE_CODE']
def node(m,kind,**props):
    n=E.create_material_expression(m,getattr(u,'MaterialExpression'+kind))
    for k,v in props.items():n.set_editor_property(k,v)
    return n
def wire(a,b,pin,out=''):
    if E.connect_material_expressions(a,out,b,pin):return
    names=list(E.get_material_expression_input_names(b))
    assert len(names)==1 and E.connect_material_expressions(a,out,b,str(names[0])),(pin,[str(n) for n in names])
def output(a,pin,out=''):assert E.connect_material_property(a,out,getattr(u.MaterialProperty,'MP_'+pin))
def scalar(m,name,value):return node(m,'ScalarParameter',parameter_name=name,default_value=value)
def connection(m,pin):
    prop=getattr(u.MaterialProperty,'MP_'+pin)
    n=E.get_material_property_input_node(m,prop)
    return n,E.get_material_property_input_node_output_name(m,prop)

sources={'Blue':'/Game/Creatures/Slimes/Prototype/M_Slime_Jelly',
         'Poison':'/Game/Creatures/Slimes/Lookdev/M_Slime_Lookdev',
         'Metal':'/Game/Creatures/Slimes/Lookdev/Metal/M_MetalSlime_Review',
         'Water':'/Game/Creatures/Slimes/Lookdev/Water/M_WaterShell_Review'}
masters={};stats={}
for family,source in sources.items():
    path=DEST+'/M_Face_'+family
    material=u.load_asset(path)
    if not material:
        material=A.duplicate_asset(source,path);assert material
        base,base_out=connection(material,'BASE_COLOR')
        emission,emission_out=connection(material,'EMISSIVE_COLOR')
        opacity,opacity_out=connection(material,'OPACITY')
        metallic,metallic_out=connection(material,'METALLIC')
        face=node(material,'Custom',output_type=u.CustomMaterialOutputType.CMOT_FLOAT4,description='Surface Slime Face')
        inputs=[]
        for name in ['P','Expression','Enabled','EyeTint']:
            entry=u.CustomInput();entry.set_editor_property('input_name',name);inputs.append(entry)
        face.set_editor_property('inputs',inputs);face.set_editor_property('code',code)
        local=node(material,'LocalPosition',included_offsets=u.PositionIncludedOffsets.EXCLUDE_OFFSETS)
        wire(local,face,'P');wire(scalar(material,'FaceExpression',0.),face,'Expression')
        wire(scalar(material,'FaceVisible',0.),face,'Enabled')
        tint=node(material,'VectorParameter',parameter_name='FaceEyeTint',default_value=u.LinearColor(.035,.20,.52,1))
        wire(tint,face,'EyeTint','RGB')
        rgb=node(material,'ComponentMask',r=True,g=True,b=True,a=False);wire(face,rgb,'Input')
        alpha=node(material,'ComponentMask',r=False,g=False,b=False,a=True);wire(face,alpha,'Input')
        blend=node(material,'LinearInterpolate');wire(base,blend,'A',base_out);wire(rgb,blend,'B');wire(alpha,blend,'Alpha');output(blend,'BASE_COLOR')
        darken=node(material,'OneMinus');wire(alpha,darken,'Input')
        light=node(material,'Multiply');wire(rgb,light,'A');wire(scalar(material,'FaceLight',.10 if family=='Metal' else .28),light,'B')
        face_light=node(material,'Multiply');wire(light,face_light,'A');wire(alpha,face_light,'B')
        if emission:
            old=node(material,'Multiply');wire(emission,old,'A',emission_out);wire(darken,old,'B')
            add=node(material,'Add');wire(old,add,'A');wire(face_light,add,'B');output(add,'EMISSIVE_COLOR')
        else:output(face_light,'EMISSIVE_COLOR')
        if family=='Metal':
            metal=node(material,'Multiply');wire(metallic,metal,'A',metallic_out);wire(darken,metal,'B');output(metal,'METALLIC')
        if opacity:
            cover=node(material,'Max');wire(opacity,cover,'A',opacity_out);wire(alpha,cover,'B');output(cover,'OPACITY')
            for expression in E.get_material_expressions(material):
                if isinstance(expression,u.MaterialExpressionThinTranslucentMaterialOutput):
                    names=E.get_material_expression_input_names(expression);wire(cover,expression,str(names[1]))
    else:
        for expression in E.get_material_expressions(material):
            if isinstance(expression,u.MaterialExpressionCustom) and str(expression.get_editor_property('description'))=='Surface Slime Face':expression.set_editor_property('code',code)
    E.recompile_material(material);assert A.save_loaded_asset(material,False)
    masters[family]=material;stats[family]=str(E.get_statistics(material))

def instance(name,family,expression=0.,visible=1.,template=None,origin=None):
    path=DEST+'/MI_Face_'+name
    mi=u.load_asset(path)
    if not mi:
        mi=A.duplicate_asset(template,path) if template else tools.create_asset('MI_Face_'+name,DEST,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    E.set_material_instance_parent(mi,masters[family])
    for key,value in [('FaceExpression',expression),('FaceVisible',visible)]:E.set_material_instance_scalar_parameter_value(mi,key,value)
    if family=='Poison':E.set_material_instance_vector_parameter_value(mi,'FaceEyeTint',u.LinearColor(.28,.38,.025,1))
    if family=='Metal':
        E.set_material_instance_vector_parameter_value(mi,'FaceEyeTint',u.LinearColor(.06,.24,.32,1))
        E.set_material_instance_scalar_parameter_value(mi,'Roughness',.30 if expression==1 else .46)
        if origin:E.set_material_instance_vector_parameter_value(mi,'BodyOrigin',u.LinearColor(*origin,1))
    E.update_material_instance(mi);assert A.save_loaded_asset(mi,False)
    return mi

all_actors=actors.get_all_level_actors()
templates={'Blue':'/Game/Creatures/Slimes/Prototype/MI_Slime_Blue',
           'Poison':'/Game/Creatures/Slimes/Poison/MI_Slime_Poison',
           'Metal':'/Game/Creatures/Slimes/Lookdev/Metal/MI_Metal_Ruhe',
           'Water':'/Game/Creatures/Slimes/Lookdev/Water/MI_WaterSlime_Review'}
for a in all_actors:
    label=a.get_actor_label()
    if label.startswith('Face Review '):actors.destroy_actor(a);continue
    # Replace the old button eyes, preserving the metal body and plates.
    if label.startswith('Metal Review ') and (' Auge ' in label or ' Iris ' in label):actors.destroy_actor(a);continue
    family=None;expression=0
    if label=='Slime Lookdev Main Gift - Entwurf' or label.startswith('Slime Lookdev Stage '):family='Poison'
    elif label=='Slime Lookdev Main Metall - Ruheform':family='Metal'
    elif label in ['Metal Review Kampfform','Metal Review Kopfplatten']:family='Metal';expression=1
    elif label=='Slime Lookdev Main Beeren - Farbreferenz':family='Water'
    if family:
        template=a.static_mesh_component.get_material(0).get_path_name()
        mi=instance('Existing_'+a.get_name(),family,expression,template=template,origin=a.get_actor_location().to_tuple())
        a.static_mesh_component.set_material(0,mi)
        a.set_actor_rotation(u.Rotator(yaw=-90),False)

def spawn_body(label,xyz,material,scale=(1,1,1),mesh=None):
    a=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(*xyz),u.Rotator(yaw=-90))
    a.set_actor_label('Face Review '+label);a.set_actor_scale3d(u.Vector(*scale))
    c=a.static_mesh_component;c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_static_mesh(mesh or u.load_asset('/Game/Creatures/Slimes/Prototype/SM_Slime_Body'))
    c.set_material(0,material);c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    return a
def text(label,content,xyz):
    a=actors.spawn_actor_from_class(u.TextRenderActor,u.Vector(*xyz),u.Rotator(yaw=-90))
    a.set_actor_label('Face Review Label '+label);a.text_render.set_text(content)
    a.text_render.set_world_size(11);a.text_render.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    a.text_render.set_text_render_color(u.Color(210,225,235,255))
def air_geometry(body,family):
    if family not in ['Poison','Water']:return
    subsystem=u.get_engine_subsystem(u.SubobjectDataSubsystem)
    handles=subsystem.k2_gather_subobject_data_for_instance(body)
    layout=json.loads((ROOT/'unreal/ArtSource/Creatures/Slime/poison-inclusions.json').read_text())
    for kind in (['air','pigments'] if family=='Poison' else ['air']):
        before=set(body.get_components_by_class(u.InstancedStaticMeshComponent))
        subsystem.add_new_subobject(u.AddNewSubobjectParams(parent_handle=handles[0],new_class=u.InstancedStaticMeshComponent,blueprint_context=None))
        c=next(c for c in body.get_components_by_class(u.InstancedStaticMeshComponent) if c not in before)
        c.set_mobility(u.ComponentMobility.MOVABLE);c.set_static_mesh(u.load_asset('/Engine/BasicShapes/Sphere'))
        material='/Game/Creatures/Slimes/Poison/M_Poison_Pigments' if kind=='pigments' else '/Game/Creatures/Slimes/Poison/M_Poison_Air' if family=='Poison' else '/Game/Creatures/Slimes/Lookdev/Water/M_WaterAir_Review'
        c.set_material(0,u.load_asset(material));c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        c.set_editor_property('cast_shadow',False);c.set_editor_property('bounds_scale',1.3)
        c.set_relative_transform(u.Transform(),False,False)
        c.add_instances([u.Transform(location=u.Vector(*p[:3]),scale=u.Vector(*(r/50 for r in p[3:]))) for p in layout[kind]],False,False)
    body.static_mesh_component.set_editor_property('translucency_sort_priority',1)

specimens=[]
for row,family in enumerate(['Blue','Poison','Metal','Water']):
    for column,expression in enumerate(['Friendly','Angry','Happy','Uncomfortable']):
        xyz=(255-column*170,-340-row*500,0)
        mi=instance(family+'_'+expression,family,column,template=templates[family],origin=xyz)
        scale=(1.06,1.06,.82) if family=='Metal' else (1,1,1)
        body=spawn_body(family+' '+expression,xyz,mi,scale);air_geometry(body,family)
        if family=='Metal' and column==1:
            spawn_body('Metal Angry HeadScutes',xyz,mi,scale,u.load_asset('/Game/Creatures/Slimes/Lookdev/Metal/SM_Metal_HeadScutes'))
        text(family+' '+expression,family+' / '+expression,(xyz[0],xyz[1]-65,2))
        specimens.append({'family':family,'expression':expression,'position':xyz})
for name,x,visible,scale in [('Wild Level 50',170,0.,1.),('Pet Level 9',0,0.,.65),('Pet Level 10',-170,1.,.8)]:
    mi=instance(name.replace(' ','_'),'Blue',visible=visible,template=templates['Blue'])
    spawn_body(name,(x,-2450,0),mi,(scale,scale,scale));text(name,name,(x,-2515,2))
text('Face board','PET-GESICHTER / AB STUFE 10',(-20,-270,110))
for row in range(5):
    y=-340-row*500 if row<4 else -2450
    xyz=u.Vector(0,y-150,230)
    light=actors.spawn_actor_from_class(u.RectLight,xyz,u.MathLibrary.find_look_at_rotation(xyz,u.Vector(0,y,35)))
    light.set_actor_label('Face Review Light '+str(row))
    light.light_component.set_editor_property('intensity',64. if row==0 else 32.)
    light.light_component.set_editor_property('source_width',650.)
    light.light_component.set_editor_property('source_height',180.)
    light.light_component.set_editor_property('attenuation_radius',500.)
    light.light_component.set_editor_property('cast_shadows',False)
assert levels.save_current_level()
eye=u.Vector(0,-2950,1500)
editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,u.Vector(0,-1220,35)))
levels.editor_set_game_view(True);actors.clear_actor_selection_set()
(OUT/'build.json').write_text(json.dumps({'map':MAP,'specimens':specimens,'eligibility':['Wild Level 50: no face','Pet Level 9: no face','Pet Level 10: face'],
    'productionAssetsChanged':False,'runtimeBound':False,'materialStats':stats},indent=2),encoding='utf-8')
u.log('SLIME_FACE_LOOKDEV_SAVED')
if '-CaptureSlimeFaces' in u.SystemLibrary.get_command_line():
    state={'at':time.monotonic(),'requested':None,'busy':False}
    def tick(delta):
        if state['busy']:return
        state['busy']=True
        try:
            path=OUT/'01-expressions.png'
            if state['requested'] is None and time.monotonic()-state['at']>8:
                state['requested']=time.time();u.AutomationLibrary.take_high_res_screenshot(1800,1200,str(path))
            elif state['requested'] and path.exists() and path.stat().st_mtime>=state['requested']:
                u.unregister_slate_post_tick_callback(u._face_capture_tick);u.SystemLibrary.quit_editor()
        finally:state['busy']=False
    u._face_capture_tick=u.register_slate_post_tick_callback(tick)
