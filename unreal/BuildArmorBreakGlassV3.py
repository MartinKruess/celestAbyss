"""Build separate spectral armor-break assets in the isolated Unreal review project."""
import json
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==(root/'tmp/DownloadedAnimationReview').resolve()
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
dest='/Game/Combat/VFX/ArmorBreak/GlassV3'
tools=unreal.AssetToolsHelpers.get_asset_tools();edit=unreal.MaterialEditingLibrary

def material(name,edge=False):
    if 'Cracks' in name:
        shader='return float4(lerp(Tint,float3(1,.55,.52),.6)*(2.0+Pulse*2.0),Opacity*Crack*.9);'
    elif 'Cut' in name:
        shader='return float4(lerp(Tint,float3(1,.4,.4),.35)*(0.65+Crack+Pulse),Opacity*(.18+Crack*.25));'
    elif edge:
        shader='return float4(lerp(Tint,float3(1,.5,.5),.35)*(1.5+Pulse),Opacity*.48);'
    else:
        shader="""
float2 p=float2(UV.x,1-UV.y);
float2 q=p*float2(14,20), cell=floor(q), f=frac(q);
float d1=10,d2=10;
for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++) {
 float2 g=float2(x,y);float2 h=cell+g;
 float2 n=frac(sin(float2(dot(h,float2(127.1,311.7)),dot(h,float2(269.5,183.3))))*43758.5453);
 float d=length(g+n-f);if(d<d1){d2=d1;d1=d;}else d2=min(d2,d);
}
float veins=(1-smoothstep(.006,.034,d2-d1))*(.13+Crack*.5);
float cloud=pow(.5+.5*sin(p.x*53+sin(p.y*37)*2)*sin(p.y*71+p.x*19),3);
float2 r=(p-float2(.5,.49))*float2(1.,1.43);float radius=length(r);
float rings=(1-smoothstep(.0015,.004,abs(radius-.335)))+(1-smoothstep(.001,.003,abs(radius-.365)));
float angle=atan2(r.y,r.x);float runes=(1-smoothstep(.002,.006,abs(radius-.351)))*step(.3,sin(angle*43+sin(angle*17)));
float detail=veins+cloud*.045+rings*.3+runes*.3;
return float4(Tint*(.32+cloud*.12+Pulse*.6)+float3(1,.4,.4)*detail,Opacity*(.13+cloud*.025+detail*.22));
"""
    path=dest+'/'+name
    existing=unreal.load_asset(path)
    if existing:
        nodes=[n for n in unreal.ObjectIterator(unreal.MaterialExpressionCustom) if n.get_outer()==existing]
        assert len(nodes)==1
        nodes[0].set_editor_property('code',shader);edit.recompile_material(existing)
        assert unreal.EditorAssetLibrary.save_loaded_asset(existing,False)
        return existing
    m=tools.create_asset(name,dest,unreal.Material,unreal.MaterialFactoryNew())
    m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property('two_sided',True)
    m.set_editor_property('enable_responsive_aa',True)
    pins=[('UV',edit.create_material_expression(m,unreal.MaterialExpressionTextureCoordinate,-700,0),'')]
    for key,value in [('Crack',0),('Opacity',1),('Pulse',0)]:
        n=edit.create_material_expression(m,unreal.MaterialExpressionScalarParameter,-700,len(pins)*100)
        n.set_editor_property('parameter_name',key);n.set_editor_property('default_value',value);pins.append((key,n,''))
    n=edit.create_material_expression(m,unreal.MaterialExpressionVectorParameter,-700,450)
    n.set_editor_property('parameter_name','Tint');n.set_editor_property('default_value',unreal.LinearColor(1,.035,.015,1));pins.append(('Tint',n,'RGB'))
    c=edit.create_material_expression(m,unreal.MaterialExpressionCustom,-200,0)
    c.set_editor_property('output_type',unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    inputs=[]
    for key,_,_ in pins:
        p=unreal.CustomInput();p.set_editor_property('input_name',key);inputs.append(p)
    c.set_editor_property('inputs',inputs)
    c.set_editor_property('code',shader)
    for key,n,output in pins:assert edit.connect_material_expressions(n,output,c,key)
    for alpha,prop in [(False,unreal.MaterialProperty.MP_EMISSIVE_COLOR),(True,unreal.MaterialProperty.MP_OPACITY)]:
        mask=edit.create_material_expression(m,unreal.MaterialExpressionComponentMask,150,200 if alpha else 0)
        for key in ['r','g','b']:mask.set_editor_property(key,not alpha)
        mask.set_editor_property('a',alpha)
        assert edit.connect_material_expressions(c,'',mask,'');assert edit.connect_material_property(mask,'',prop)
    edit.recompile_material(m);assert unreal.EditorAssetLibrary.save_loaded_asset(m,False)
    return m

glass=material('M_SpectralArmorGlass');rim=material('M_SpectralArmorRim',True)
cut=material('M_SpectralArmorCut');cracks=material('M_SpectralArmorCracks')
source=root/'unreal/ArtSource/VFX/ArmorBreakGlassV3'
manifest=json.loads((source/'fragments.json').read_text())
tasks=[]
for name in [r['name'] for r in manifest['fragments']]+['SM_ArmorGlass_Rim']:
    o=unreal.FbxImportUI();o.automated_import_should_detect_type=False;o.import_as_skeletal=False;o.import_mesh=True;o.import_animations=False;o.import_materials=False;o.import_textures=False;o.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH
    o.static_mesh_import_data.combine_meshes=True;o.static_mesh_import_data.auto_generate_collision=False
    t=unreal.AssetImportTask();t.filename=str(source/(name+'.obj'));t.destination_path=dest;t.destination_name=name;t.automated=True;t.save=True;t.replace_existing=True;t.options=o;t.factory=unreal.FbxFactory();tasks.append(t)
if tasks:tools.import_asset_tasks(tasks)
for name in [r['name'] for r in manifest['fragments']]+['SM_ArmorGlass_Rim']:
    mesh=unreal.load_asset(dest+'/'+name);assert isinstance(mesh,unreal.StaticMesh),name
    labels=[str(slot.get_editor_property('imported_material_slot_name')) for slot in mesh.get_editor_property('static_materials')]
    if not name.endswith('Rim'):assert all(any(key in label for label in labels) for key in ['Glass','CutEdge','Crack']),(name,labels)
    for slot_index,slot in enumerate(mesh.get_editor_property('static_materials')):
        label=str(slot.get_editor_property('imported_material_slot_name'))
        selected=cut if 'CutEdge' in label else cracks if 'Crack' in label else rim if name.endswith('Rim') else glass
        mesh.set_material(slot_index,selected)
    assert unreal.EditorAssetLibrary.save_loaded_asset(mesh,False)
    assert 2.49<=mesh.get_bounds().box_extent.x<=4.1,(name,'Unexpected import axes',mesh.get_bounds())
unreal.log('[ArmorBreakDraft] '+str(len(manifest['fragments']))+' thick jagged glass fragments, materials and perimeter saved; no gameplay binding.')
unreal.SystemLibrary.quit_editor()
