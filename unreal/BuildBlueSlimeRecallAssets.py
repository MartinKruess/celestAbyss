"""Build blue recall assets in the rendering host; preserve the approved blue surface."""
from pathlib import Path
from datetime import datetime
import math,random,bisect,json,shutil
import unreal as u
ROOT=Path(__file__).resolve().parents[1]
assert Path(u.Paths.project_dir()).resolve()==ROOT/'unreal/FrontendApiHost'
assert u.SystemLibrary.get_console_variable_int_value('r.Substrate')==1
E=u.MaterialEditingLibrary;A=u.EditorAssetLibrary
folder='/Game/Creatures/Summoning'
backup=ROOT/'tmp/recall-assets-before'/datetime.now().strftime('%Y%m%d-%H%M%S');backup.mkdir(parents=True)
for rel in ['Creatures/Slimes/Pets/M_Pet_Blue.uasset','Creatures/Summoning/DA_BlueSlime_Recall.uasset','Creatures/Summoning/M_RecallFragment.uasset']:
 source=Path(u.Paths.project_content_dir())/rel
 if source.exists():shutil.copy2(source,backup/source.name)
m=u.load_asset('/Game/Creatures/Slimes/Pets/M_Pet_Blue');assert m

def node(mat,kind,**props):
 n=E.create_material_expression(mat,getattr(u,'MaterialExpression'+kind))
 for k,v in props.items():n.set_editor_property(k,v)
 return n

def wire(a,b,pin='',output=''):assert E.connect_material_expressions(a,output,b,pin)
gate=next((n for n in E.get_material_expressions(m) if isinstance(n,u.MaterialExpressionCustom) and str(n.get_editor_property('description'))=='Per-pet spatial recall dissolve'),None)
if not gate:
 gate=node(m,'Custom',description='Per-pet spatial recall dissolve',output_type=u.CustomMaterialOutputType.CMOT_FLOAT1)
 inputs=[]
 for name in ['Position','Progress','CellSize']:
  pin=u.CustomInput();pin.set_editor_property('input_name',name);inputs.append(pin)
 gate.set_editor_property('inputs',inputs)
 local=node(m,'TransformPosition',transform_source_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD,transform_type=u.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
 wire(node(m,'WorldPosition'),local);wire(local,gate,'Position')
 wire(node(m,'ScalarParameter',parameter_name='RecallDissolveProgress',default_value=0.),gate,'Progress')
 wire(node(m,'ScalarParameter',parameter_name='RecallCellSize',default_value=14.),gate,'CellSize')
 old=E.get_material_property_input_node(m,u.MaterialProperty.MP_OPACITY);assert old
 product=node(m,'Multiply');wire(old,product,'A');wire(gate,product,'B')
 assert E.connect_material_property(product,'',u.MaterialProperty.MP_OPACITY)
gate.set_editor_property('code','''
if (Progress <= 0.) return 1.;
if (Progress >= 1.) { clip(-1.); return 0.; }
int3 c = (int3)floor(Position/max(CellSize,1.));
uint h = ((uint)c.x*73856093u)^((uint)c.y*19349663u)^((uint)c.z*83492791u);
float threshold = (float)((h%1021u)+1u)/1022.;
float visible = step(Progress,threshold);
clip(visible-.5);
return visible;
''')
assert not E.recompile_material(m)
assert A.save_loaded_asset(m,False)
name='M_RecallFragment'
frag=u.load_asset(folder+'/'+name) or u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
E.delete_all_material_expressions(frag)
frag.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
frag.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
color=node(frag,'Constant3Vector',constant=u.LinearColor(.08,.55,1.25,1))
assert E.connect_material_property(color,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
data=node(frag,'PerInstanceCustomData',data_index=0)
interp=node(frag,'VertexInterpolator');wire(data,interp)
assert E.connect_material_property(interp,'',u.MaterialProperty.MP_OPACITY)
E.set_material_usage(frag,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
assert not E.recompile_material(frag)
assert A.save_loaded_asset(frag,False)
# The imported source is Z-up, ground pivot, 76 cm high. Sample triangles by area.
vertices=[];triangles=[];areas=[];total=0.
for line in (ROOT/'unreal/ArtSource/Creatures/Slime/SM_Slime_Body.obj').read_text().splitlines():
 fields=line.split()
 if not fields:continue
 if fields[0]=='v':vertices.append(tuple(map(float,fields[1:4])))
 elif fields[0]=='f':
  ids=[int(v.split('/')[0])-1 for v in fields[1:]]
  for j in range(1,len(ids)-1):
   a,b,c=[vertices[k] for k in (ids[0],ids[j],ids[j+1])]
   ab=[b[k]-a[k] for k in range(3)];ac=[c[k]-a[k] for k in range(3)]
   cross=[ab[1]*ac[2]-ab[2]*ac[1],ab[2]*ac[0]-ab[0]*ac[2],ab[0]*ac[1]-ab[1]*ac[0]]
   total+=math.sqrt(sum(v*v for v in cross))*.5;areas.append(total);triangles.append((a,b,c))
rng=random.Random(137);samples=[]
for i in range(40):
 a,b,c=triangles[bisect.bisect_left(areas,(i+rng.random())/40*total)]
 r=math.sqrt(rng.random());t=rng.random()
 samples.append(u.Vector(*(a[k]*(1-r)+b[k]*r*(1-t)+c[k]*r*t for k in range(3))))
name='DA_BlueSlime_Recall';profile=u.load_asset(folder+'/'+name)
if not profile:
 factory=u.DataAssetFactory();factory.set_editor_property('data_asset_class',u.CelestRecallProfile)
 profile=u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.CelestRecallProfile,factory)
profile.set_editor_property('surface_points',samples)
assert A.save_loaded_asset(profile,False)
for mat in [m,frag]:
 stats=E.get_statistics(mat);assert stats.num_pixel_shader_instructions>0
u.log('BLUE_RECALL_ASSETS_SAVED '+json.dumps(dict(profile=profile.get_path_name(),samples=len(samples),sourceTriangles=len(triangles),backup=str(backup))))
