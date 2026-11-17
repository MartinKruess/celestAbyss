"""Build separate spectral armor-break assets in the isolated Unreal review project."""
import json
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==(root/'tmp/DownloadedAnimationReview').resolve()
assert not unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
dest='/Game/Combat/VFX/ArmorBreak/GlassV5'
tools=unreal.AssetToolsHelpers.get_asset_tools();edit=unreal.MaterialEditingLibrary

def material(name,edge=False):
    common="""
float2 p=float2(UV.x,1-UV.y);
float n0=frac(sin(dot(floor(p*float2(91,137)),float2(12.9898,78.233)))*43758.5453);
float a=sin(p.x*31+p.y*49+sin(p.y*23)*1.8);
float b=sin(p.x*77-p.y*43+sin(p.x*19)*2.1);
float2 nc=floor(p*float2(19,27)), nf=frac(p*float2(19,27));nf=nf*nf*(3-2*nf);
float4 nh=frac(sin(float4(dot(nc,float2(127.1,311.7)),dot(nc+float2(1,0),float2(127.1,311.7)),dot(nc+float2(0,1),float2(127.1,311.7)),dot(nc+1,float2(127.1,311.7))))*43758.5453);
float cloud=lerp(lerp(nh.x,nh.y,nf.x),lerp(nh.z,nh.w,nf.x),nf.y);
float filaments=pow(saturate(.5+.5*sin(p.x*62+p.y*87+sin(p.y*24)*4)),18);
float glint=pow(saturate(dot(normalize(Normal),normalize(View))),10);
float3 white=lerp(Tint,float3(1,1,1),.8);
"""
    if 'Cracks' in name:
        shader=common+"""
float energy=.5+.5*sin(p.x*67+p.y*91+sin(p.y*41)*3);
float bright=1.3+pow(energy,7)*3.5+Pulse*3;
return float4(lerp(Tint,white,.25+energy*.65)*bright,Opacity*Crack*.95);
"""
    elif 'Cut' in name:
        shader=common+"""
float value=.22+cloud*.65+filaments*.65+Pulse;
return float4(lerp(Tint,white,filaments*.6)*value,Opacity*Crack*(.18+glint*.4));
"""
    elif edge:
        shader=common+"""
float facet=.14+glint*.65+cloud*.45;
float highlights=pow(cloud,6);
return float4(Tint*facet+white*(highlights*3.2+filaments*.12+Pulse),Opacity*(.38+glint*.4));
"""
    else:
        shader=common+"""
float2 warped=p+float2(sin(p.y*37+p.x*11),sin(p.x*29-p.y*17))*.012;
float2 q=warped*float2(12,17),cell=floor(q),f=frac(q);
float d1=10,d2=10;
for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++){
 float2 g=float2(x,y),h=cell+g;
 float2 n=frac(sin(float2(dot(h,float2(127.1,311.7)),dot(h,float2(269.5,183.3))))*43758.5453);
 float d=length(g+n-f);if(d<d1){d2=d1;d1=d;}else d2=min(d2,d);
}
float veins=(1-smoothstep(.001,.012,d2-d1))*Crack*.28;
float2 r=(p-float2(.5,.49))*float2(1,1.43);float radius=length(r),angle=atan2(r.y,r.x);
float rings=(1-smoothstep(.0008,.0025,abs(radius-.335)))+(1-smoothstep(.0008,.0025,abs(radius-.365)));
// Twelve outward-facing Elder Futhark glyphs: four repetitions of three runes.
float slot=(angle+3.14159265)/6.2831853*12;
float index=floor(slot);
float2 glyph=float2((frac(slot)-.5)*6.2831853/12*radius, radius-.292)/.060;
struct RuneStroke {
 float segmentDistance(float2 p,float2 a,float2 b){float2 v=b-a;return length(p-a-v*saturate(dot(p-a,v)/dot(v,v)));}
};
RuneStroke stroke;
float ink=10;
int symbol=((int)index)%3;
if(symbol==2){ // Algiz: stem and raised branches.
 ink=min(ink,stroke.segmentDistance(glyph,float2(0,-.55),float2(0,.55)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(0,.02),float2(-.37,.48)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(0,.02),float2(.37,.48)));
}else if(RuneSet<.5 && symbol==0){ // Uruz.
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.32,-.55),float2(-.32,.55)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.32,.55),float2(.32,.22)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(.32,.22),float2(.32,-.55)));
}else if(RuneSet<.5){ // Berkano: two angular lobes on one stem.
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.32,-.55),float2(-.32,.55)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.32,.55),float2(.32,.27)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(.32,.27),float2(-.32,0)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.32,0),float2(.32,-.27)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(.32,-.27),float2(-.32,-.55)));
}else if(symbol==0){ // Ansuz: stem and two descending branches.
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.28,-.55),float2(-.28,.55)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.28,.55),float2(.34,.20)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.28,.06),float2(.34,-.29)));
}else{ // Kenaz: open angular torch.
 ink=min(ink,stroke.segmentDistance(glyph,float2(.3,.52),float2(-.3,0)));
 ink=min(ink,stroke.segmentDistance(glyph,float2(-.3,0),float2(.3,-.52)));
}
float rune=1-smoothstep(.025,.065,ink);
float star=pow(saturate(1-min(abs(r.x),abs(r.y))/.002),3)*saturate(1-radius/.20);
float details=rings*.28+rune*1.35+star*.35+veins;
float sparkle=pow(n0,70)*pow(cloud,8)*2;
return float4(Tint*(.28+cloud*.18+Pulse*.4)+white*(details+filaments*.075+sparkle),Opacity*(.17+cloud*.035+details*.22));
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
    pins=[('UV',edit.create_material_expression(m,unreal.MaterialExpressionTextureCoordinate,-700,0),''),('Normal',edit.create_material_expression(m,unreal.MaterialExpressionVertexNormalWS,-900,0),''),('View',edit.create_material_expression(m,unreal.MaterialExpressionCameraVectorWS,-900,100),'')]
    for key,value in [('Crack',0),('Opacity',1),('Pulse',0),('RuneSet',0)]:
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
source=root/'unreal/ArtSource/VFX/ArmorBreakGlassV4'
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
        selected=cut if 'CutEdge' in label else cracks if 'Crack' in label else rim if 'Rim' in label or name.endswith('Rim') else glass
        mesh.set_material(slot_index,selected)
    assert unreal.EditorAssetLibrary.save_loaded_asset(mesh,False)
    assert 2.49<=mesh.get_bounds().box_extent.x<=5.2,(name,'Unexpected import axes',mesh.get_bounds())
for variant,tint,rune_set in [('Red',unreal.LinearColor(1,.035,.015,1),0.),('Blue',unreal.LinearColor(.015,.24,1,1),1.)]:
    for parent in [glass,rim,cut,cracks]:
        name='MI_'+variant+'_'+parent.get_name()[2:]
        instance=unreal.load_asset(dest+'/'+name) or tools.create_asset(name,dest,unreal.MaterialInstanceConstant,unreal.MaterialInstanceConstantFactoryNew())
        edit.set_material_instance_parent(instance,parent)
        edit.set_material_instance_vector_parameter_value(instance,'Tint',tint)
        edit.set_material_instance_scalar_parameter_value(instance,'RuneSet',rune_set)
        assert unreal.EditorAssetLibrary.save_loaded_asset(instance,False)
unreal.log('[ArmorBreakDraft] '+str(len(manifest['fragments']))+' thick jagged glass fragments, materials and perimeter saved; no gameplay binding.')
unreal.SystemLibrary.quit_editor()
