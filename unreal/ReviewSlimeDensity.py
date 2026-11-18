"""Bright-light gray/green ground A/B using unchanged saved feeding colours."""
from pathlib import Path
import json,runpy,time
import unreal as u
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'output/slime-density';OUT.mkdir(parents=True,exist_ok=True)
E=u.MaterialEditingLibrary;A=u.EditorAssetLibrary
levels=u.get_editor_subsystem(u.LevelEditorSubsystem);actors=u.get_editor_subsystem(u.EditorActorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not editor.get_game_world()
assert u.SystemLibrary.get_console_variable_int_value('r.Substrate')==1
settings=runpy.run_path(str(ROOT/'unreal/SlimeDensity.py'))
report={'hueCurveUnchanged':True,'faceCodeUnchanged':True,'materials':[]}
for path in ['/Game/Creatures/Slimes/Pets/M_Pet_Poison','/Game/Creatures/Slimes/Lookdev/M_Slime_Lookdev','/Game/Creatures/Slimes/Lookdev/Faces/M_Face_Poison']:
    m=u.load_asset(path);assert m
    def protected():return [str(n.get_editor_property('code')) for n in E.get_material_expressions(m) if isinstance(n,u.MaterialExpressionCustom) and ('Chroma' in [str(i.get_editor_property('input_name')) for i in n.get_editor_property('inputs')] or str(n.get_editor_property('description'))=='Surface Slime Face')]
    before=protected();settings['apply'](m);assert protected()==before
    assert A.save_loaded_asset(m,False)
    stats=E.get_statistics(m);assert stats.num_pixel_shader_instructions>0
    report['materials'].append({'asset':path,'statistics':str(stats)})
# Keep the established exposure and lights, replace only the transient comparison specimens.
assert levels.load_level('/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev')
for actor in list(actors.get_all_level_actors()):
    if isinstance(actor,(u.StaticMeshActor,u.TextRenderActor,u.RectLight)):actors.destroy_actor(actor)
def spawn(cls,xyz,rot=None):return actors.spawn_actor_from_class(cls,u.Vector(*xyz),rot or u.Rotator())
def floor_material(name,color):
    path='/Game/Creatures/Slimes/DensityReview/'+name
    m=u.load_asset(path) or u.AssetToolsHelpers.get_asset_tools().create_asset(name,'/Game/Creatures/Slimes/DensityReview',u.Material,u.MaterialFactoryNew())
    if E.get_num_material_expressions(m)==0:
        c=E.create_material_expression(m,u.MaterialExpressionConstant3Vector);c.set_editor_property('constant',u.LinearColor(*color,1))
        assert E.connect_material_property(c,'',u.MaterialProperty.MP_BASE_COLOR)
        E.recompile_material(m)
    return m
gray=floor_material('M_Gray',(.35,.35,.35));green=floor_material('M_Green',(.12,.65,.06))
for x,m in [(-170,gray),(170,green)]:
    floor=spawn(u.StaticMeshActor,(x,0,-3));floor.set_actor_scale3d(u.Vector(3.4,6.8,1))
    floor.static_mesh_component.set_static_mesh(u.load_asset('/Engine/BasicShapes/Plane'));floor.static_mesh_component.set_material(0,m)
sun=next(a for a in actors.get_all_level_actors() if isinstance(a,u.DirectionalLight));sun.light_component.set_editor_property('intensity',3.)
light=spawn(u.RectLight,(0,-250,350),u.MathLibrary.find_look_at_rotation(u.Vector(0,-250,350),u.Vector(0,0,20)))
light.light_component.set_editor_property('intensity',80.)
light.light_component.set_editor_property('source_width',600.);light.light_component.set_editor_property('source_height',300.)
layout=json.loads((ROOT/'unreal/ArtSource/Creatures/Slime/poison-inclusions.json').read_text())
materials=[]
for row,feeds in enumerate([13,20,25]):
    p=.15+.85*(feeds-5)/20
    for x in [-170,170]:
        y=160-row*160
        body=spawn(u.StaticMeshActor,(x,y,0),u.Rotator(yaw=-90));body.set_actor_scale3d(u.Vector(.9,.9,.9))
        c=body.static_mesh_component;c.set_static_mesh(u.load_asset('/Game/Creatures/Slimes/Prototype/SM_Slime_Body'))
        c.set_editor_property('translucency_sort_priority',1)
        mi=c.create_dynamic_material_instance(0,u.load_asset('/Game/Creatures/Slimes/Pets/MI_Pet_Poison'))
        for k,v in [('FaceVisible',1.),('PoisonProgress',p),('PoisonTransmission',p),('FinalForm',float(feeds==25)),('CenterOpacity',.5),('RimOpacity',.86),('InnerLight',.25+.25*p)]:mi.set_scalar_parameter_value(k,v)
        materials.append(mi)
        subsystem=u.get_engine_subsystem(u.SubobjectDataSubsystem);handles=subsystem.k2_gather_subobject_data_for_instance(body)
        for kind,count,mat in [('air',round(5+25*p),'M_Poison_Air'),('pigments',max(1,round(8*p)),'M_Poison_Pigments')]:
            before=set(body.get_components_by_class(u.InstancedStaticMeshComponent))
            subsystem.add_new_subobject(u.AddNewSubobjectParams(parent_handle=handles[0],new_class=u.InstancedStaticMeshComponent,blueprint_context=None))
            inner=next(c for c in body.get_components_by_class(u.InstancedStaticMeshComponent) if c not in before)
            inner.set_static_mesh(u.load_asset('/Engine/BasicShapes/Sphere'));inner.set_material(0,u.load_asset('/Game/Creatures/Slimes/Poison/'+mat))
            inner.set_relative_transform(u.Transform(),False,False);inner.set_editor_property('cast_shadow',False)
            inner.add_instances([u.Transform(location=u.Vector(*v[:3]),scale=u.Vector(*(r/50 for r in v[3:]))) for v in layout[kind][:count]],False,False)
        label=spawn(u.TextRenderActor,(x,y-65,2),u.Rotator(yaw=-90));label.text_render.set_text(str(feeds)+' Pilze')
        label.text_render.set_world_size(13)
eye=u.Vector(0,-440,390);editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,u.Vector(0,0,20)))
levels.editor_set_game_view(True);actors.clear_actor_selection_set()
state={'index':0,'at':time.monotonic(),'requested':None,'busy':False}
def mode():
    for mi in materials:
        mi.set_scalar_parameter_value('BodyDensity',settings['DENSITY'] if state['index'] else 1.)
        mi.set_scalar_parameter_value('ColourCoverageBoost',settings['COVERAGE_BOOST'] if state['index'] else 0.)
def tick(delta):
    if state['busy']:return
    state['busy']=True
    try:
        path=OUT/('after.png' if state['index'] else 'before.png')
        if state['requested'] is None and time.monotonic()-state['at']>6:
            state['requested']=time.time();u.AutomationLibrary.take_high_res_screenshot(1500,1200,str(path))
        elif state['requested'] and path.exists() and path.stat().st_mtime>=state['requested']:
            if not state['index']:state.update(index=1,at=time.monotonic(),requested=None);mode()
            else:
                u.unregister_slate_post_tick_callback(u._density_tick)
                report.update(bodyDensity=settings['DENSITY'],coverageBoost=settings['COVERAGE_BOOST'],feeds=[13,20,25],grounds=['gray','green'])
                (OUT/'review.json').write_text(json.dumps(report,indent=2));u.SystemLibrary.quit_editor()
    finally:state['busy']=False
mode();u._density_tick=u.register_slate_post_tick_callback(tick)
