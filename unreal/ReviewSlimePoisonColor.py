"""Patch only the two lookdev poison masters, then capture identical-camera A/B views."""
from pathlib import Path
import json,runpy,time
import unreal as u
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'output/slime-poison-colour';OUT.mkdir(parents=True,exist_ok=True)
E=u.MaterialEditingLibrary;A=u.EditorAssetLibrary
code=runpy.run_path(str(ROOT/'unreal/SlimePoisonColor.py'))
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not editor.get_game_world()
assert not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
assert levels.load_level('/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev')
report={'runtimeAssetsChanged':False,'materials':[]}
for path in ['/Game/Creatures/Slimes/Lookdev/M_Slime_Lookdev','/Game/Creatures/Slimes/Lookdev/Faces/M_Face_Poison']:
    material=u.load_asset(path);assert material
    expressions=list(E.get_material_expressions(material))
    chroma=next((e for e in expressions if isinstance(e,u.MaterialExpressionScalarParameter) and str(e.get_editor_property('parameter_name'))=='TransitionChroma'),None)
    if not chroma:
        chroma=E.create_material_expression(material,u.MaterialExpressionScalarParameter)
        chroma.set_editor_property('parameter_name','TransitionChroma')
    chroma.set_editor_property('default_value',1.)
    changed=[]
    for expression in expressions:
        if not isinstance(expression,u.MaterialExpressionCustom):continue
        inputs=list(expression.get_editor_property('inputs'))
        names=[str(i.get_editor_property('input_name')) for i in inputs]
        if 'Progress' not in names:continue
        is_body='Tint' in names
        if not is_body and names not in [['Progress'],['Progress','Chroma']]:continue
        if 'Chroma' not in names:
            entry=u.CustomInput();entry.set_editor_property('input_name','Chroma')
            expression.set_editor_property('inputs',inputs+[entry])
        assert E.connect_material_expressions(chroma,'',expression,'Chroma')
        expression.set_editor_property('code',code['BODY_CODE' if is_body else 'TRANSMISSION_CODE'])
        changed.append('body' if is_body else 'transmission')
    assert sorted(changed)==['body','transmission'],changed
    E.recompile_material(material)
    stats=E.get_statistics(material)
    assert stats.num_pixel_shader_instructions>0
    assert A.save_loaded_asset(material,False)
    report['materials'].append({'asset':path,'statistics':str(stats)})
(OUT/'build.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
u.log('POISON_COLOUR_LOOKDEV_SAVED')
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
stages=[next(a for a in actors if a.get_actor_label()=='Slime Lookdev Stage %02d'%count) for count in [5,10,15,20,25]]
originals=[a.static_mesh_component.get_material(0) for a in stages]
dynamic=[a.static_mesh_component.create_dynamic_material_instance(0) for a in stages]
assert all(dynamic)
eye=u.Vector(0,-320,260)
editor.set_level_viewport_camera_info(eye,u.MathLibrary.find_look_at_rotation(eye,u.Vector(0,-80,32)))
levels.editor_set_game_view(True)
u.get_editor_subsystem(u.EditorActorSubsystem).clear_actor_selection_set()
state={'index':0,'at':time.monotonic(),'requested':None,'busy':False}
def mode():
    for material in dynamic:material.set_scalar_parameter_value('TransitionChroma',float(state['index']))
def tick(delta):
    if state['busy']:return
    state['busy']=True
    try:
        path=OUT/('before.png' if state['index']==0 else 'after.png')
        if state['requested'] is None and time.monotonic()-state['at']>5:
            state['requested']=time.time();u.AutomationLibrary.take_high_res_screenshot(1800,1100,str(path))
        elif state['requested'] and path.exists() and path.stat().st_mtime>=state['requested']:
            if state['index']==0:
                state.update(index=1,at=time.monotonic(),requested=None);mode()
            else:
                u.unregister_slate_post_tick_callback(u._poison_colour_tick)
                for actor,material in zip(stages,originals):actor.static_mesh_component.set_material(0,material)
                assert levels.load_level('/Game/Creatures/Slimes/Lookdev/L_SlimeLookdev')
                u.log('POISON_COLOUR_AB_CAPTURED');u.SystemLibrary.quit_editor()
    finally:state['busy']=False
mode();u._poison_colour_tick=u.register_slate_post_tick_callback(tick)
