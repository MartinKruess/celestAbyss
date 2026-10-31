"""Alternate recipient VFX draft: soft mist, filled crosses and fine sparkles.

Run inside the existing isolated healing preview. Does not change native
gameplay, any character animation, or the earlier veil/diamond draft.
"""
import math,time
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==(root/'unreal/FrontendApiHost').resolve()
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert not editor.get_game_world(),'Stop PIE before reviewing effects.'
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
all_actors=actors.get_all_level_actors()
recipient=next(a for a in all_actors if a.get_actor_label()=='Unchanged recipient - healing VFX draft')
effects=[next(a for a in all_actors if a.get_actor_label()==label) for label in ['Healing draft','Divine healing draft','Aurora Kiss draft','Recovery draft']]
title=next(a for a in all_actors if isinstance(a,unreal.TextRenderActor))
old=getattr(unreal,'_celest_healing_loop',None)
if old:unreal.unregister_slate_post_tick_callback(old)
old=getattr(unreal,'_celest_healing_mist_loop',None)
if old:unreal.unregister_slate_post_tick_callback(old)
edit=unreal.MaterialEditingLibrary

def material(name,code):
    dest='/Game/Combat/Healing/Drafts'
    m=unreal.load_asset(dest+'/'+name)
    if m:return m
    m=unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,dest,unreal.Material,unreal.MaterialFactoryNew())
    m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ADDITIVE)
    m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property('two_sided',True);m.set_editor_property('used_with_instanced_static_meshes',True)
    uv=edit.create_material_expression(m,unreal.MaterialExpressionTextureCoordinate,-600,0)
    tint=edit.create_material_expression(m,unreal.MaterialExpressionVectorParameter,-600,150)
    tint.set_editor_property('parameter_name','Tint');tint.set_editor_property('default_value',unreal.LinearColor(.3,1.5,.2,1))
    fade=edit.create_material_expression(m,unreal.MaterialExpressionScalarParameter,-600,300)
    fade.set_editor_property('parameter_name','Fade');fade.set_editor_property('default_value',.2)
    mask=edit.create_material_expression(m,unreal.MaterialExpressionCustom,-250,0)
    mask.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    pins=[]
    for key in ['UV','Fade']:
        p=unreal.CustomInput();p.set_editor_property('input_name',key);pins.append(p)
    mask.set_editor_property('inputs',pins);mask.set_editor_property('code',code)
    assert edit.connect_material_expressions(uv,'',mask,'UV')
    assert edit.connect_material_expressions(fade,'',mask,'Fade')
    assert edit.connect_material_property(tint,'RGB',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    assert edit.connect_material_property(mask,'',unreal.MaterialProperty.MP_OPACITY)
    edit.recompile_material(m);assert unreal.EditorAssetLibrary.save_loaded_asset(m)
    return m

fog=material('M_HealingFog_Draft', '''float2 p=UV*2-1;
float d=dot(p,p);
float soft=exp(-d*4)*pow(saturate(1-d*.55),2);
return soft*Fade;''')
cross=material('M_HealingCross_Draft', '''float2 p=abs(UV*2-1);
float vertical=saturate((.25-p.x)*40)*saturate((.82-p.y)*30);
float horizontal=saturate((.25-p.y)*40)*saturate((.82-p.x)*30);
float core=max(vertical,horizontal);
float halo=exp(-dot(max(p-float2(.18,.18),0),max(p-float2(.18,.18),0))*12)*.12;
return saturate(core+halo)*Fade;''')
spark=unreal.load_asset('/Game/Combat/Healing/Drafts/M_HealingSpark')
plane=unreal.load_asset('/Engine/BasicShapes/Plane')
capacities={'Veil':64,'Glow':4,'Spark':128,'Symbol':12}
groups=[]
for fx in effects:
    components={c.get_name():c for c in fx.get_components_by_class(unreal.InstancedStaticMeshComponent)}
    mids={}
    for name,comp in components.items():
        comp.set_static_mesh(plane);comp.set_material(0,fog if name in ('Veil','Glow') else cross if name=='Symbol' else spark)
        mids[name]=comp.create_dynamic_material_instance(0)
        comp.clear_instances()
        empty=unreal.Transform(location=unreal.Vector(0,0,-1000),scale=unreal.Vector(0,0,0))
        comp.add_instances([empty]*capacities[name],False,False,False)
    groups.append((components,mids))

def smooth(a,b,t):
    x=max(0,min(1,(t-a)/(b-a)));return x*x*(3-2*x)
def strength(age,recovery):
    if not recovery:return smooth(0,.10,age)*(1-smooth(.55,.80,age))
    pulse=max(smooth(-.9,-.1,age-at)*(1-smooth(.2,1.1,age-at)) for at in [3,6,9,12,15])
    return (.055+.945*pulse)*smooth(0,.3,age)
def render(style,age):
    cam,_=editor.get_level_viewport_camera_info()
    origin=recipient.get_actor_location();level=strength(age,style==3)
    if style==2:level=smooth(0,.10,age)*(1-smooth(.75,1.00,age))
    tint=[(.28,1,.18),(.28,1,.18),(.70,1,.52),(.28,1,.18)][style]
    for i,fx in enumerate(effects):fx.set_is_temporarily_hidden_in_editor(i!=style)
    comps,mids=groups[style]
    for name,m in mids.items():
        color=tint
        if style==1 and name=='Symbol':color=(.70,1,.60)
        if style==1 and name=='Spark':color=(.78,1,.70)
        if style==2 and name=='Symbol':color=(1.,.87,.57)
        if style==2 and name in ('Veil','Glow'):color=(.84,1.,.83)
        if style==2 and name=='Spark':color=(.96,1.,.92)
        m.set_vector_parameter_value('Tint',unreal.LinearColor(*(v*1.8 for v in color),1))
        # Healing resolves with the first visible mist; crosses are only the
        # following cosmetic phase, never a delay to the health restoration.
        envelope=level
        if style!=3 and name=='Symbol':envelope=smooth(.32,.48,age)*(1-smooth(.85,1.20,age))
        if style!=3 and name=='Spark':envelope=smooth(0,.10,age)*(1-smooth(.60,.90,age))
        if style==2 and name=='Symbol':envelope=smooth(.32,.48,age)*(1-smooth(1.05,1.40,age))
        if style==2 and name=='Spark':envelope=smooth(0,.10,age)*(1-smooth(.80,1.10,age))
        alpha=envelope*{'Veil':.055,'Glow':.09,'Spark':.8,'Symbol':.85}[name]
        m.set_scalar_parameter_value('Fade',alpha);m.set_scalar_parameter_value('Opacity',alpha)
    batches={name:[] for name in comps}
    def card(name,x,y,z,w,h):
        p=origin+unreal.Vector(x,y,z);n=cam-p
        rot=unreal.MathLibrary.make_rot_from_zx(n,unreal.Vector(-n.y,n.x,0))
        batches[name].append(unreal.Transform(location=p,rotation=rot,scale=unreal.Vector(w/100,h/100,1)))
    # Many small drifting puffs, never tall flame cards or revolving ribbons.
    for i in range(64):
        a=i*2.399963+math.sin(age*.25+i)*.10;r=23+(i%7)*4
        u=(i*.171+age*.12)%1
        z=12+u*188
        fade=math.sin(math.pi*u)**.5
        size=(14+(i%5)*3)*fade
        card('Veil',math.cos(a)*r,math.sin(a)*r,z,size,size*(.85+(i%3)*.15))
    front=unreal.Vector(cam.x-origin.x,cam.y-origin.y,0).normal()*16
    for i in range(3):card('Glow',front.x,front.y,88+i*20,47-i*6,47-i*6)
    for i in range(120 if style==2 else 96):
        a=i*2.399963+math.sin(age*.6+i)*.08;r=26+(i%6)*5
        u=(i*.119+age*.19)%1;size=(.7+(i%4)*.24)*math.sin(math.pi*u)**.5
        card('Spark',math.cos(a)*r,math.sin(a)*r,8+u*208,size,size)
    # Filled plus silhouettes, staggered in height and gently drifting upwards.
    for i in range(7):
        a=i*2.399963;u=(i/7+age*.24)%1;r=38+(i%3)*5
        size=(11+(i%3)*3)*math.sin(math.pi*u)**.35
        card('Symbol',math.cos(a)*r,math.sin(a)*r,16+u*204,size,size)
    empty=unreal.Transform(location=unreal.Vector(0,0,-1000),scale=unreal.Vector(0,0,0))
    for name,values in batches.items():
        values.extend([empty]*(capacities[name]-len(values)))
        comps[name].batch_update_instances_transforms(0,values,True,True,True)
    title.text_render.set_text(['HEILUNG - NEBEL / KREUZE','GOETTLICHE HEILUNG - SANFTER GLIMMER','KUSS DER AURORA - ENTWURF','WIEDERHERSTELLUNG - ENTWURF'][style])
    title.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(title.get_actor_location(),cam),False)

state={'age':0.,'style':2,'freeze':None}
def tick(delta):
    state['age']+=min(delta,.05)
    t=state['age']%(2 if state['style'] in (0,1,2) else 11)
    style=state['style'] if state['style'] is not None else 0 if t<2 else 3
    age=state['freeze'] if state['freeze'] is not None else t if t<2 else t-2
    render(style,age)
unreal._celest_healing_mist={'state':state,'render':render}
unreal._celest_healing_mist_loop=unreal.register_slate_post_tick_callback(tick)
actors.clear_actor_selection_set()
unreal.SystemLibrary.execute_console_command(editor.get_editor_world(),'DisableAllScreenMessages')
unreal.log('[CelestHealing] Alternate filled crosses / fine mist draft active; previous source preserved.')
