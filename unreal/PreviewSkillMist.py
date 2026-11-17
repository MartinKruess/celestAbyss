"""Editor-session preview using the existing UMG scripting API; no DLL changes."""
import unreal
material=unreal.load_asset('/Game/UI/Materials/M_UI_SkillMist')
previews=[]
for border in unreal.ObjectIterator(unreal.Border):
    path=border.get_path_name()
    if 'CelestSkillCanvas' not in path:
        continue
    owner=border.get_outer()
    while owner and not isinstance(owner,unreal.CelestSkillCanvas):
        owner=owner.get_outer()
    if owner is None:
        continue
    geometry=owner.slot.get_position()
    size=owner.slot.get_size()
    if size.x<=0 or size.y<=0:
        continue
    previews.append((border,geometry,size))
if not previews:
    raise RuntimeError('Open the skill window before previewing the material')
main=max(previews,key=lambda p:p[2].x*p[2].y)
unreal._celest_mist_preview=[]
for border,geometry,size in previews:
    origin=unreal.Vector2D(geometry.x-main[1].x,geometry.y-main[1].y)
    brush=border.get_editor_property('background')
    brush.set_editor_property('draw_as',unreal.SlateBrushDrawType.IMAGE)
    brush.set_editor_property('tint_color',unreal.SlateColor(specified_color=unreal.LinearColor(1,1,1,1)))
    brush.set_editor_property('resource_object',material)
    border.set_brush(brush)
    border.set_brush_color(unreal.LinearColor(1,1,1,1))
    instance=border.get_dynamic_material()
    instance.set_vector_parameter_value('Viewport',unreal.LinearColor(size.x,size.y,origin.x,origin.y))
    unreal._celest_mist_preview.append(instance)
unreal.log('[CelestSkillMist] Session-only preview applied to '+str(len(previews))+' skill viewports. Native integration still pending Windows DLL approval.')

