"""Soft broken red energy veil and thin ember cards for the physical draft."""
import unreal
import importlib.util
from pathlib import Path
_spec=importlib.util.spec_from_file_location("physical_material_profile",Path(__file__).with_name("PhysicalBuffEffect.py"))
_profile=importlib.util.module_from_spec(_spec);_spec.loader.exec_module(_profile)
profile_code="float z=Position.z;float limit=71;\n"
for (a,ra),(b,rb) in zip(_profile.BODY_PROFILE,_profile.BODY_PROFILE[1:]):
    profile_code+=f"if(z>={a}.0 && z<{b}.0){{float t=smoothstep({a}.0,{b}.0,z);limit=lerp({ra}.0,{rb}.0,t);}}\n"
profile_code+="if(z>=175)limit=26;\nif(z>=176)limit=26*sqrt(saturate(1-pow((z-176)/24,2)));\n"
DEST='/Game/Combat/SelfBuffs/Drafts'
edit=unreal.MaterialEditingLibrary

def build(name,veil):
    material=unreal.load_asset(DEST+'/'+name)
    if not material:
        material=unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,DEST,unreal.Material,unreal.MaterialFactoryNew())
    expressions=edit.get_material_expressions(material)
    def expression(cls,x,y,parameter=None):
        for node in expressions:
            if isinstance(node,cls) and (parameter is None or str(node.get_editor_property('parameter_name'))==parameter):return node
        return edit.create_material_expression(material,cls,x,y)
    material.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property('two_sided',True)
    material.set_editor_property('used_with_instanced_static_meshes',True)
    uv=expression(unreal.MaterialExpressionTextureCoordinate,-700,0)
    age=expression(unreal.MaterialExpressionScalarParameter,-700,150,'Age')
    age.set_editor_property('parameter_name','Age')
    opacity=expression(unreal.MaterialExpressionScalarParameter,-700,300,'Opacity')
    opacity.set_editor_property('parameter_name','Opacity');opacity.set_editor_property('default_value',.26 if veil else .65)
    tint=expression(unreal.MaterialExpressionVectorParameter,-700,450,'Tint')
    tint.set_editor_property('parameter_name','Tint');tint.set_editor_property('default_value',unreal.LinearColor(3.2,.85,.48,1))
    position=expression(unreal.MaterialExpressionWorldPosition,-700,600)
    spatial=[]
    for index,(name,default) in enumerate((('EffectOrigin',(0,0,0)),('EffectRight',(1,0,0)),('EffectForward',(0,1,0)))):
        param=expression(unreal.MaterialExpressionVectorParameter,-1000,700+index*150,name)
        param.set_editor_property('parameter_name',name)
        param.set_editor_property('default_value',unreal.LinearColor(*default,1))
        spatial.append((name,param))
    scale=expression(unreal.MaterialExpressionScalarParameter,-1000,1150,'EffectScale')
    scale.set_editor_property('parameter_name','EffectScale');scale.set_editor_property('default_value',1.)
    node=expression(unreal.MaterialExpressionCustom,-250,0)
    node.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    pins=[]
    for key in ('UV','Age','Opacity','Position','EffectOrigin','EffectRight','EffectForward','EffectScale'):
        pin=unreal.CustomInput();pin.set_editor_property('input_name',key);pins.append(pin)
    if [str(p.get_editor_property('input_name')) for p in node.get_editor_property('inputs')]!=[str(p.get_editor_property('input_name')) for p in pins]:
        node.set_editor_property('inputs',pins)
    if veil:
        code='''struct FlameNoise {
 float n(float2 q) {
  float2 c=floor(q), f=frac(q); f=f*f*(3-2*f);
  float4 h=frac(sin(float4(dot(c,float2(127.1,311.7)),
   dot(c+float2(1,0),float2(127.1,311.7)),
   dot(c+float2(0,1),float2(127.1,311.7)),
   dot(c+float2(1,1),float2(127.1,311.7))))*43758.5453);
  return lerp(lerp(h.x,h.y,f.x),lerp(h.z,h.w,f.x),f.y);
 }
 float fbm(float2 q) {
  return .57*n(q)+.28*n(q*2.07+11.3)+.15*n(q*4.19-3.7);
 }
};
FlameNoise F;
float2 p=(UV-.5)*2;
float2 radial=normalize(Position.xy+float2(.0001,.0001));
// Advect the distorted field upward and outward instead of pulsing round blobs.
float bend=pow(saturate(Position.z/200),1.65)*12;
float2 flowXY=Position.xy-radial*(Age*9+bend);
float cross=flowXY.x*.78+flowXY.y*.63;
float height=Position.z-Age*52;
float2 q=float2(cross*.24,height*.043);
float broad=F.fbm(q*float2(.42,1.15)+float2(1.7,-Age*.8));
float warp=(broad-.5)*3.5+.45*sin(height*.071+cross*.039);
warp+=.22*sin(height*.16+F.n(q*.7)*6.28-Age*3);
float2 threadsCoord=q+float2(warp,.24*F.n(q+4.7));
float ribbons=F.fbm(threadsCoord);
// Narrow ridges with a glowing flank; multiple spatial scales break repetition.
float ridge=1-abs(ribbons*2-1);
float fine=F.fbm(threadsCoord*float2(2.8,2.25)+9.2);
float filaments=pow(smoothstep(.77,.99,ridge),3)*smoothstep(.27,.65,fine);
float fineRidge=1-abs(fine*2-1);
float veins=pow(smoothstep(.81,.99,fineRidge),4)*smoothstep(.47,.69,ribbons)*.3;
float tongues=smoothstep(.53,.77,ribbons)*.16;
float mist=smoothstep(.34,.72,broad)*.035;
float sway=.18*sin(p.y*3.7+cross*.05-Age*4)+.11*sin(p.y*7.3-Age*7);
float shape=pow(saturate(1-pow(abs(p.x+sway),1.25)),1.7);
shape*=pow(saturate(1-p.y*p.y),1.8);
float envelope=smoothstep(0,.08,Age)*(1-smoothstep(.78,1.2,Age));
float radius=length(Position.xy);
BODY_PROFILE_CODE
float boundary=limit+sin(Position.z*.17+Age*5)*1.7;
float cone=1-smoothstep(boundary-8,boundary+2,radius);
cone*=smoothstep(-2,5,Position.z)*(1-smoothstep(195,201,Position.z));
return shape*(filaments*.85+veins+tongues+mist)*Opacity*envelope*cone;'''.replace('BODY_PROFILE_CODE',profile_code)
    else:
        code='''float2 p=(UV-.5)*2;
float width=.12*pow(saturate(1-abs(p.y)),.7);
float core=pow(saturate(1-abs(p.x)/max(.001,width)),1.8)*pow(saturate(1-abs(p.y)),.6);
float glow=exp(-p.x*p.x*65)*pow(saturate(1-abs(p.y)),2)*.13;
return (core+glow)*Opacity;'''
    if veil:
        code=code.replace('Position','LocalPosition')
        code='float3 offset=(Position-EffectOrigin)/max(.001,EffectScale);\nfloat3 LocalPosition=float3(dot(offset,EffectRight),dot(offset,EffectForward),offset.z);\n'+code
    node.set_editor_property('code',code)
    for key,value in [('UV',uv),('Age',age),('Opacity',opacity),('Position',position),*spatial,('EffectScale',scale)]:
        assert edit.connect_material_expressions(value,'RGB' if key in ('EffectOrigin','EffectRight','EffectForward') else '',node,key),key
    edit.connect_material_property(node,'',unreal.MaterialProperty.MP_OPACITY)
    edit.connect_material_property(tint,'RGB',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    edit.recompile_material(material)
    assert unreal.EditorAssetLibrary.save_loaded_asset(material,False)
    return material

build('M_PhysicalBuffVeil',True)
build('M_PhysicalBuffEmber',False)
unreal.log('[CelestPhysicalBuff] Draft materials saved.')
