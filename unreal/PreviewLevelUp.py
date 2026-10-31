"""Separate, reversible Unreal editor draft based on the user's level-up image.
No gameplay level changes, character animation edits or server restarts.
"""
import math,json
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==(root/'unreal/FrontendApiHost').resolve()
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert not editor.get_game_world()
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
all_actors=actors.get_all_level_actors()
recipient=next(a for a in all_actors if a.get_actor_label()=='Unchanged recipient - healing VFX draft')
for key in ['_celest_healing_loop','_celest_healing_mist_loop','_celest_recovery_halo_loop','_celest_levelup_loop']:
    old=getattr(unreal,key,None)
    if old:unreal.unregister_slate_post_tick_callback(old)
for a in all_actors:
    if a.get_actor_label() in ['Healing draft','Divine healing draft','Aurora Kiss draft','Recovery draft'] or isinstance(a,unreal.TextRenderActor):a.set_is_temporarily_hidden_in_editor(True)
dest='/Game/Combat/LevelUp/Drafts'
edit=unreal.MaterialEditingLibrary
def graphic(name):
    path=dest+'/T_LevelUp'+name
    tex=unreal.load_asset(path)
    if True: # Reimport only these two owned draft graphics after refinements.
        task=unreal.AssetImportTask();task.filename=str(root/'tmp/level-up-draft'/(name+'.png'))
        task.destination_path=dest;task.destination_name='T_LevelUp'+name;task.automated=True;task.save=True;task.replace_existing=True
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]);tex=unreal.load_asset(path)
    assert tex
    mat=unreal.load_asset(dest+'/M_LevelUp'+name)
    if mat:return mat
    mat=unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_LevelUp'+name,dest,unreal.Material,unreal.MaterialFactoryNew())
    mat.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ADDITIVE)
    mat.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property('two_sided',True);mat.set_editor_property('used_with_instanced_static_meshes',True)
    sample=edit.create_material_expression(mat,unreal.MaterialExpressionTextureSample,-500,0);sample.set_editor_property('texture',tex)
    tint=edit.create_material_expression(mat,unreal.MaterialExpressionVectorParameter,-500,180);tint.set_editor_property('parameter_name','Tint');tint.set_editor_property('default_value',unreal.LinearColor(2,1.95,1.85,1))
    fade=edit.create_material_expression(mat,unreal.MaterialExpressionScalarParameter,-500,320);fade.set_editor_property('parameter_name','Fade');fade.set_editor_property('default_value',1.)
    mul=edit.create_material_expression(mat,unreal.MaterialExpressionMultiply,-200,0)
    edit.connect_material_expressions(sample,'A',mul,'A');edit.connect_material_expressions(fade,'',mul,'B')
    edit.connect_material_property(mul,'',unreal.MaterialProperty.MP_OPACITY);edit.connect_material_property(tint,'RGB',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.recompile_material(mat);unreal.EditorAssetLibrary.save_loaded_asset(mat);return mat
circle=graphic('ReferenceCircle');heading=graphic('Heading25')
circle_halo=graphic('ReferenceCircleHalo');heading_halo=graphic('Heading25Halo')
circle_design=json.loads((root/'tmp/level-up-draft/reference-circle.json').read_text())
launch_radius=circle_design['launchRadiusCm']
plane=unreal.load_asset('/Engine/BasicShapes/Plane');cylinder=unreal.load_asset('/Engine/BasicShapes/Cylinder')
beam=unreal.load_asset('/Game/Combat/SelfBuffs/Drafts/M_SelfBuffBeam')
# Continuous camera-facing ribbons avoid cylinder end-cap seams at each segment.
ribbon=unreal.load_asset(dest+'/M_LevelUpRibbon')
if not ribbon:
    ribbon=unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_LevelUpRibbon',dest,unreal.Material,unreal.MaterialFactoryNew())
    ribbon.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ADDITIVE)
    ribbon.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    ribbon.set_editor_property('two_sided',True);ribbon.set_editor_property('used_with_instanced_static_meshes',True)
    color=edit.create_material_expression(ribbon,unreal.MaterialExpressionVectorParameter,-300,0);color.set_editor_property('parameter_name','Tint')
    fade=edit.create_material_expression(ribbon,unreal.MaterialExpressionScalarParameter,-300,200);fade.set_editor_property('parameter_name','Fade')
    edit.connect_material_property(color,'RGB',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.connect_material_property(fade,'',unreal.MaterialProperty.MP_OPACITY)
    edit.recompile_material(ribbon);unreal.EditorAssetLibrary.save_loaded_asset(ribbon)
star=unreal.load_asset('/Game/Combat/Healing/Drafts/M_HealingSpark')
fog=unreal.load_asset('/Game/Combat/Healing/Drafts/M_HealingFog_Draft')
cls=unreal.load_class(None,'/Script/CelestFrontendApi.CelestHealingVisual')
def actor(label):
    found=next((a for a in all_actors if a.get_actor_label()==label),None)
    if not found:found=actors.spawn_actor_from_class(cls,unreal.Vector());found.set_actor_label(label)
    found.set_is_temporarily_hidden_in_editor(False);return found
fx=actor('Level Up draft');veil=actor('Level Up ribbon mist draft')
halo_actor=actor('Level Up separate outer glow draft')
empty=unreal.Transform(location=unreal.Vector(0,0,-1000),scale=unreal.Vector(0,0,0))
comps={c.get_name():c for c in fx.get_components_by_class(unreal.InstancedStaticMeshComponent)}
mistcomps={c.get_name():c for c in veil.get_components_by_class(unreal.InstancedStaticMeshComponent)}
halocomps={c.get_name():c for c in halo_actor.get_components_by_class(unreal.InstancedStaticMeshComponent)}
halomids={}
for name,c in halocomps.items():
    c.clear_instances();c.set_static_mesh(plane)
    if name in ('Veil','Glow'):
        c.set_material(0,circle_halo if name=='Veil' else heading_halo)
        halomids[name]=c.create_dynamic_material_instance(0)
    c.add_instances([empty],False,False,False)
groundmist=mistcomps['Veil'];groundmist.clear_instances();groundmist.add_instances([empty]*18,False,False,False)
groundmid=groundmist.create_dynamic_material_instance(0)
caps={'Veil':1,'Glow':1,'Spark':300,'Symbol':1100};mids={}
for name,c in comps.items():
    c.clear_instances();c.set_static_mesh(plane)
    c.set_material(0,{'Veil':circle,'Glow':heading,'Spark':star,'Symbol':ribbon}[name])
    mids[name]=c.create_dynamic_material_instance(0);c.add_instances([empty]*caps[name],False,False,False)
for name,c in mistcomps.items():
    c.clear_instances();c.set_static_mesh(plane);c.set_material(0,fog);c.add_instances([empty]*(120 if name=='Spark' else 1),False,False,False)
mistmid=mistcomps['Spark'].create_dynamic_material_instance(0)
def smooth(a,b,t):
    v=max(0,min(1,(t-a)/(b-a)));return v*v*(3-2*v)
def sample(t):
    origin=recipient.get_actor_location();camera,_=editor.get_level_viewport_camera_info()
    env=smooth(0,.16,t)*(1-smooth(1.95,2.35,t))
    headenv=smooth(1.05,1.36,t)*(1-smooth(3.35,3.75,t))
    lights=1-smooth(1.72,2.22,t)
    batches={n:[] for n in comps};mists=[]
    for n,m in mids.items():
        intensity=1.5 if n=='Veil' else 1.8 if n=='Glow' else 5.
        m.set_vector_parameter_value('Tint',unreal.LinearColor(intensity,intensity*.9625,intensity*.8875,1))
        value=headenv if n=='Glow' else env*(.9 if n=='Veil' else .85*lights)
        m.set_scalar_parameter_value('Fade',value);m.set_scalar_parameter_value('Opacity',value)
    for name,m in halomids.items():
        m.set_vector_parameter_value('Tint',unreal.LinearColor(2.,1.95,1.8,1) if name=='Glow' else unreal.LinearColor(3.,2.55,1.75,1))
        value=headenv*.35 if name=='Glow' else env*.55
        m.set_scalar_parameter_value('Fade',value);m.set_scalar_parameter_value('Opacity',value)
    groundmid.set_vector_parameter_value('Tint',unreal.LinearColor(2.,1.95,1.8,1))
    groundmid.set_scalar_parameter_value('Fade',env*.10);groundmid.set_scalar_parameter_value('Opacity',env*.10)
    mistmid.set_vector_parameter_value('Tint',unreal.LinearColor(3.5,3.4,3.1,1));mistmid.set_scalar_parameter_value('Fade',env*lights*.17);mistmid.set_scalar_parameter_value('Opacity',env*lights*.17)
    def card(out,p,w,h=None):
        pos=origin+p;n=camera-pos
        out.append(unreal.Transform(location=pos,rotation=unreal.MathLibrary.make_rot_from_zx(n,unreal.Vector(n.y,-n.x,0)),scale=unreal.Vector(w/100,(h if h is not None else w)/100,1)))
    def line(p,q,width):
        v=q-p
        if v.length()<.001:return
        mid=origin+(p+q)*.5
        batches['Symbol'].append(unreal.Transform(location=mid,rotation=unreal.MathLibrary.make_rot_from_zx(camera-mid,v),scale=unreal.Vector(v.length()/100*1.005,width/100,1)))
    batches['Veil'].append(unreal.Transform(location=origin+unreal.Vector(0,0,1.5),scale=unreal.Vector(2.45,2.45,1)))
    # Two bright leading lights, each with several fine trailing filaments.
    for i in range(2):
        progress=max(0,min(1,(t-.12-i*.20)/1.65))
        def path(u,offset=0):
            spread=smooth(0,.10,u)*min(1,max(0,(progress-u)/.3))
            a=u*math.tau*1.18+circle_design['launchAngles'][i]+offset*spread
            r=launch_radius+(69-launch_radius)*smooth(0,.35,u)+7*math.sin(u*math.pi)
            return unreal.Vector(math.cos(a)*r,math.sin(a)*r,1.5+u*193.5)
        for strand in range(4):
            start=max(0,progress-.66);last=path(start,(strand-1.5)*.035)
            for j in range(1,121):
                u=start+(progress-start)*j/120;p=path(u,(strand-1.5)*.035)
                line(last,p,.65 if strand else 1.1);last=p
        if .12+i*.20<t<2.22:
            pos=path(progress);card(batches['Spark'],pos,15)
            card(mists,pos,22)
            # Fine orbit around the luminous core, echoing the reference orb.
            axis=(camera-origin).normal();right=unreal.Vector(axis.y,-axis.x,0).normal();up=axis.cross(right).normal()
            for j in range(16):
                a=j*math.tau/16;b=(j+1)*math.tau/16
                line(pos+right*(math.cos(a)*4)+up*(math.sin(a)*4),pos+right*(math.cos(b)*4)+up*(math.sin(b)*4),.18)
        for j in range(17):
            u=max(0,progress-.66)+min(progress,.66)*j/16
            p=path(u)
            size=8*(math.sin(math.pi*(j+1)/19)**.5)
            card(mists,p,size,size*1.7)
    # Fine vertical rising glints; staggered, sparse, no surrounding cylinder.
    growth=smooth(.35,1.55,t)
    for j in range(48):
        a=j*2.399963;r=38+(j%9)*7;bottom=unreal.Vector(math.cos(a)*r,math.sin(a)*r,3)
        top=bottom+unreal.Vector(0,0,(24+(j%11)*12)*growth)
        line(bottom,top,.35)
        for k in range(3):
            u=((j*.173+k*.31+t*.28)%1)*growth
            p=bottom+unreal.Vector(0,0,(24+(j%11)*12)*u)
            brightness=max(0,math.sin(t*8+j*2.1+k))
            card(batches['Spark'],p,(1.2+brightness*2.8)*growth)
    # Small glints rise from the outer and middle rings, independently of runes.
    for j in range(48):
        a=j*2.399963;r=110 if j%3==0 else 63 if j%3==1 else 24+(j%7)*10
        u=(j*.137+t*.55)%1
        visibility=math.sin(math.pi*u)**2
        size=(.7+(j%4)*.35)*visibility*growth
        card(batches['Spark'],unreal.Vector(math.cos(a)*r,math.sin(a)*r,2+u*(9+j%5*3)),size)
    view=(camera-origin).normal()
    card(batches['Glow'],unreal.Vector(0,0,239)+view*8,245,122.5)
    for name in ('Veil','Glow'):
        halocomps[name].batch_update_instances_transforms(0,batches[name],True,True,True)
    # Low, translucent light mist floats above the sharp floor graphic.
    ground=[]
    for j in range(18):
        a=j*2.399963+t*.10;r=30+(j%5)*17
        p=origin+unreal.Vector(math.cos(a)*r,math.sin(a)*r,3+(j%3)*1.4)
        ground.append(unreal.Transform(location=p,scale=unreal.Vector(.70,.45,1)))
    groundmist.batch_update_instances_transforms(0,ground,True,True,True)
    for name,c in comps.items():
        values=batches[name];assert len(values)<=caps[name]
        values.extend([empty]*(caps[name]-len(values)));c.batch_update_instances_transforms(0,values,True,True,True)
    mists.extend([empty]*(120-len(mists)));mistcomps['Spark'].batch_update_instances_transforms(0,mists,True,True,True)
state={'age':0.,'freeze':None,'speed':1.}
def tick(delta):
    state['age']+=min(delta,.1)*state['speed']
    sample(state['freeze'] if state['freeze'] is not None else state['age']%5.3)
unreal._celest_levelup={'state':state,'sample':sample}
unreal._celest_levelup_loop=unreal.register_slate_post_tick_callback(tick)
origin=recipient.get_actor_location();cam,_=editor.get_level_viewport_camera_info()
direction=unreal.Vector(cam.x-origin.x,cam.y-origin.y,0).normal()
cam=origin+direction*430+unreal.Vector(0,0,230)
editor.set_level_viewport_camera_info(cam,unreal.MathLibrary.find_look_at_rotation(cam,origin+unreal.Vector(0,0,135)))
actors.clear_actor_selection_set()
unreal.log('[CelestLevelUp] Separate editor draft: circle, twin rising ribbon lights, glints, Cinzel LEVEL UP / 25. Not gameplay-connected.')
