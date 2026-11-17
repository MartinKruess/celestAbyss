"""Author compact animated fire cards in an isolated Unreal project. No image edits."""
import unreal
DEST='/Game/Combat/Projectiles/Arrow/Fire'
edit=unreal.MaterialEditingLibrary
tools=unreal.AssetToolsHelpers.get_asset_tools()
for part in ['Flame','Spark']:
    name='M_FireArrow'+part
    m=unreal.load_asset(DEST+'/'+name) if unreal.EditorAssetLibrary.does_asset_exist(DEST+'/'+name) else None
    if m is None:m=tools.create_asset(name,DEST,unreal.Material,unreal.MaterialFactoryNew())
    else:
        custom_nodes=[n for n in unreal.ObjectIterator(unreal.MaterialExpressionCustom) if n.get_outer()==m]
        masks=[n for n in unreal.ObjectIterator(unreal.MaterialExpressionComponentMask) if n.get_outer()==m]
        if len(custom_nodes)!=1 or len(masks)!=2:raise RuntimeError('Unexpected existing graph')
        for mask in masks:
            if not edit.connect_material_expressions(custom_nodes[0],'',mask,''):raise RuntimeError('Repair connection failed')
        edit.recompile_material(m)
        unreal.EditorAssetLibrary.save_loaded_asset(m)
        unreal.log('[CelestFireArrow] Graph verified '+name)
        continue
    m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ADDITIVE)
    m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property('two_sided',True)
    m.set_editor_property('enable_responsive_aa',True)
    uv=edit.create_material_expression(m,unreal.MaterialExpressionTextureCoordinate,-900,-200)
    time=edit.create_material_expression(m,unreal.MaterialExpressionTime,-900,-80)
    pins=[('UV',uv),('Clock',time)]
    for i,(key,default) in enumerate([('Fade',1),('Seed',0),('Heat',1)]):
        n=edit.create_material_expression(m,unreal.MaterialExpressionScalarParameter,-900,80+i*100)
        n.set_editor_property('parameter_name',key);n.set_editor_property('default_value',default)
        pins.append((key,n))
    common='''
struct FireNoise {
 float hash(float2 p) { return frac(sin(dot(p,float2(127.1,311.7)))*43758.5453); }
 float noise(float2 p) { float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);
 return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),lerp(hash(i+float2(0,1)),hash(i+1),f.x),f.y); }
 float fbm(float2 p) { return .57*noise(p)+.28*noise(p*2.03)+.15*noise(p*4.11); }
};FireNoise n;
float x=UV.x,y=UV.y-.5,t=Clock*5+Seed;
'''
    flame=common+'''
float bend=(n.fbm(float2(x*3+t*.6,t*.4+Seed))-.5)*.24*(1-x);
float width=.05+.32*pow(saturate(x),.75);
float shape=1-abs(y+bend)/width;
float noise=n.fbm(float2(x*6+t,y*8+Seed));
float detail=n.noise(float2(x*16+t*2,y*22-Seed));
float fire=saturate((shape-noise*.85-detail*.12)*3.5);
fire*=smoothstep(.02,.23,x)*(1-smoothstep(.84,1,x));
float hot=pow(saturate(shape-noise*.65),3)*smoothstep(.32,.8,x);
float3 color=lerp(float3(1,.055,.002),float3(1,.5,.025),saturate(shape*.8));
color=lerp(color,float3(1,.85,.28),hot);
return float4(color*(2.5+hot*3)*lerp(.6,1.,Heat),fire*Fade);
'''
    spark=common+'''
float r=length(float2((x-.5)*1.6,y*2));
float alpha=pow(saturate(1-r),2.5)*Fade;
return float4(lerp(float3(1,.075,.003),float3(1,.72,.15),Heat)*5,alpha);
'''
    def custom(code,out,x,y):
        e=edit.create_material_expression(m,unreal.MaterialExpressionCustom,x,y)
        e.set_editor_property('output_type',out)
        inputs=[]
        for key,n in pins:
            p=unreal.CustomInput();p.set_editor_property('input_name',key);inputs.append(p)
        e.set_editor_property('inputs',inputs);e.set_editor_property('code',code)
        for key,n in pins:edit.connect_material_expressions(n,'',e,key)
        return e
    rgba=custom(flame if part=='Flame' else spark,unreal.CustomMaterialOutputType.CMOT_FLOAT4,-350,-150)
    rgb=edit.create_material_expression(m,unreal.MaterialExpressionComponentMask,-60,-160)
    for key,value in [('r',True),('g',True),('b',True),('a',False)]:rgb.set_editor_property(key,value)
    alpha=edit.create_material_expression(m,unreal.MaterialExpressionComponentMask,-60,60)
    for key,value in [('r',False),('g',False),('b',False),('a',True)]:alpha.set_editor_property(key,value)
    if not edit.connect_material_expressions(rgba,'',rgb,''):raise RuntimeError('RGB connection failed')
    if not edit.connect_material_expressions(rgba,'',alpha,''):raise RuntimeError('Alpha connection failed')
    edit.connect_material_property(rgb,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.connect_material_property(alpha,'',unreal.MaterialProperty.MP_OPACITY)
    edit.recompile_material(m)
    if not unreal.EditorAssetLibrary.save_loaded_asset(m):raise RuntimeError('Save failed '+name)
    unreal.log('[CelestFireArrow] Authored '+DEST+'/'+name)
