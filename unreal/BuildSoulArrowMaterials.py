"""Weapon variants of the shape-independent spectral surface; no weapon defaults changed."""
import unreal
DEST='/Game/Combat/VFX/Souls'
edit=unreal.MaterialEditingLibrary
parent=unreal.load_asset(DEST+'/M_SpectralSurface')
if not parent:raise RuntimeError('Build the approved spectral surface first')
for name,brightness in [('MI_SoulArrow_Turquoise',3.2),('MI_SoulString_Turquoise',4.5)]:
    path=DEST+'/'+name
    instance=unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if instance is None:
        instance=unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,DEST,unreal.MaterialInstanceConstant,unreal.MaterialInstanceConstantFactoryNew())
        edit.set_material_instance_parent(instance,parent)
        edit.set_material_instance_scalar_parameter_value(instance,'Brightness',brightness)
        edit.set_material_instance_scalar_parameter_value(instance,'Opacity',1.)
        edit.update_material_instance(instance)
        if not unreal.EditorAssetLibrary.save_loaded_asset(instance):raise RuntimeError('Save failed: '+path)
unreal.log('SOUL_ARROW_MATERIALS_READY')
