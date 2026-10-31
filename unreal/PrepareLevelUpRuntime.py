"""Create separate ornament-only assets. Never overwrite the accepted preview."""
from pathlib import Path
import unreal
root=Path('D:/Projects/celestAbyss')
assert Path(unreal.Paths.project_dir()).resolve()==(root/'unreal/FrontendApiHost').resolve()
dest='/Game/Combat/LevelUp/Runtime'
edit=unreal.MaterialEditingLibrary
for name in ['Ornaments','OrnamentsHalo']:
    task=unreal.AssetImportTask()
    task.filename=str(root/'tmp/level-up-runtime'/(name+'.png'))
    task.destination_path=dest;task.destination_name='T_LevelUp'+name
    task.automated=True;task.save=True;task.replace_existing=True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex=unreal.load_asset(dest+'/T_LevelUp'+name)
    assert tex
    mat=unreal.load_asset(dest+'/M_LevelUp'+name)
    if not mat:
        mat=unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_LevelUp'+name,dest,unreal.Material,unreal.MaterialFactoryNew())
        mat.set_editor_property('blend_mode',unreal.BlendMode.BLEND_ADDITIVE)
        mat.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
        mat.set_editor_property('two_sided',True)
        mat.set_editor_property('used_with_instanced_static_meshes',True)
        sample=edit.create_material_expression(mat,unreal.MaterialExpressionTextureSample,-500,0)
        sample.set_editor_property('texture',tex)
        tint=edit.create_material_expression(mat,unreal.MaterialExpressionVectorParameter,-500,180)
        tint.set_editor_property('parameter_name','Tint')
        tint.set_editor_property('default_value',unreal.LinearColor(1.8,1.73,1.60,1))
        fade=edit.create_material_expression(mat,unreal.MaterialExpressionScalarParameter,-500,320)
        fade.set_editor_property('parameter_name','Fade');fade.set_editor_property('default_value',1.)
        mul=edit.create_material_expression(mat,unreal.MaterialExpressionMultiply,-200,0)
        edit.connect_material_expressions(sample,'A',mul,'A');edit.connect_material_expressions(fade,'',mul,'B')
        edit.connect_material_property(mul,'',unreal.MaterialProperty.MP_OPACITY)
        edit.connect_material_property(tint,'RGB',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        edit.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
unreal.log('[CelestLevelUp] Runtime ornaments prepared; dynamic text supplied by Slate.')
if not unreal.load_asset('/Game/UI/Fonts/CinzelSemibold'):
    factory=unreal.FontFileImportFactory()
    factory.set_editor_property('batch_create_font_asset',unreal.BatchCreateFontAsset.CREATE_IF_NO_FONT_EXISTS)
    task=unreal.AssetImportTask();task.filename=str(root/'unreal/UI/Fonts/Cinzel/Cinzel-SemiBold.ttf')
    task.destination_path='/Game/UI/Fonts';task.destination_name='CinzelSemibold'
    task.factory=factory;task.automated=True;task.save=True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    assert unreal.load_asset('/Game/UI/Fonts/CinzelSemibold')
unreal.SystemLibrary.quit_editor()
