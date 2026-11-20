"""Add an actor-local pixel clip to the approved blue surface, preserving its look."""
from pathlib import Path
from datetime import datetime
import json, shutil
import unreal as u

ROOT=Path(__file__).resolve().parents[1]
assert Path(u.Paths.project_dir()).resolve()==ROOT/'unreal/FrontendApiHost'
E=u.MaterialEditingLibrary;A=u.EditorAssetLibrary
assert u.SystemLibrary.get_console_variable_int_value('r.Substrate')==1
path='/Game/Creatures/Slimes/Pets/M_Pet_Blue'
m=u.load_asset(path);assert m
backup=ROOT/'tmp/blue-slime-portal-assets-before'/datetime.now().strftime('%Y%m%d-%H%M%S')
backup.mkdir(parents=True)
shutil.copy2(Path(u.Paths.project_content_dir())/'Creatures/Slimes/Pets/M_Pet_Blue.uasset',backup/'M_Pet_Blue.uasset')
old_blend=str(m.get_editor_property('blend_mode'))
expressions=list(E.get_material_expressions(m))
def node(kind,**properties):
 n=E.create_material_expression(m,getattr(u,'MaterialExpression'+kind))
 for k,v in properties.items():n.set_editor_property(k,v)
 return n
def connect(a,b,pin):assert E.connect_material_expressions(a,'',b,pin)
code='''
if (Enabled < .5) return 1.;
float3 n = normalize(Normal.xyz);
float3 side = normalize(cross(float3(0,0,1),n));
float3 d = Position - Center.xyz;
float2 aperture = float2(dot(d,side),d.z) / max(Opening.xy*.5,float2(1,1));
float visible = step(0.,dot(d,n)) * step(dot(aperture,aperture),1.);
clip(visible-.5);
return visible;
'''
gate=next((n for n in expressions if isinstance(n,u.MaterialExpressionCustom) and str(n.get_editor_property('description'))=='Per-pet portal clipping'),None)
if not gate:
 gate=node('Custom',description='Per-pet portal clipping',output_type=u.CustomMaterialOutputType.CMOT_FLOAT1)
 inputs=[]
 for name in ('Position','Center','Normal','Opening','Enabled'):
  pin=u.CustomInput();pin.set_editor_property('input_name',name);inputs.append(pin)
 gate.set_editor_property('inputs',inputs)
 connect(node('WorldPosition'),gate,'Position')
 for name,param,value in [('Center','PortalPosition',u.LinearColor(0,0,0,0)),('Normal','PortalForwardVector',u.LinearColor(1,0,0,0)),('Opening','PortalOpening',u.LinearColor(100,150,0,0))]:
  connect(node('VectorParameter',parameter_name=param,default_value=value),gate,name)
 connect(node('ScalarParameter',parameter_name='PortalMaskEnabled',default_value=0.),gate,'Enabled')
 # A fragment discard preserves translucent transmission/refraction and its existing blend mode.
 output=u.MaterialProperty.MP_OPACITY
 if m.get_editor_property('blend_mode') in (u.BlendMode.BLEND_OPAQUE,u.BlendMode.BLEND_MASKED):
  m.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED);output=u.MaterialProperty.MP_OPACITY_MASK
 old=E.get_material_property_input_node(m,output) or node('Constant',r=1.)
 product=node('Multiply');connect(old,product,'A');connect(gate,product,'B')
 assert E.connect_material_property(product,'',output)
gate.set_editor_property('code',code)
# Blue uses legacy Opacity. Explicitly return the spatial coverage as well as
# discarding hidden fragments; retain the approved transparency outside entry.
opacity=E.get_material_property_input_node(m,u.MaterialProperty.MP_OPACITY)
assert opacity and gate in E.get_inputs_for_material_expression(m,opacity)
errors=E.recompile_material(m)
assert not errors, '\n'.join(str(e) for e in errors)
assert A.save_loaded_asset(m,False)
folder='/Game/Creatures/Summoning';name='DA_BlueSlime_Summon'
profile=A.load_asset(folder+'/'+name) if A.does_asset_exist(folder+'/'+name) else None
if not profile:
 factory=u.DataAssetFactory();factory.set_editor_property('data_asset_class',u.CelestSummonProfile)
 profile=u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.CelestSummonProfile,factory)
assert profile and A.save_loaded_asset(profile,False)
stats=E.get_statistics(m)
assert stats.num_pixel_shader_instructions>0 and stats.num_vertex_shader_instructions>0
report=dict(material=path,originalBlend=old_blend,blend=str(m.get_editor_property('blend_mode')),profile=profile.get_path_name(),activeClipOutput='Opacity',statistics=str(stats),backup=str(backup))
(ROOT/'tmp/blue-slime-portal-assets.json').write_text(json.dumps(report,indent=2))
u.log('BLUE_SLIME_PORTAL_ASSETS_SAVED '+json.dumps(report))
