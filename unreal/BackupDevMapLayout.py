import unreal,json
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
rows=[]
for a in actors:
 r=a.get_actor_rotation()
 row={'label':a.get_actor_label(),'class':a.get_class().get_path_name(),'path':a.get_path_name(),'location':list(a.get_actor_location().to_tuple()),'rotation':[r.pitch,r.yaw,r.roll],'scale':list(a.get_actor_scale3d().to_tuple())}
 c=a.get_component_by_class(unreal.StaticMeshComponent)
 if c:
  m=c.get_editor_property('static_mesh');row['mesh']=m.get_path_name() if m else None
  row['materials']=[c.get_material(i).get_path_name() if c.get_material(i) else None for i in range(c.get_num_materials())]
 rows.append(row)
with open('D:/Projects/celestAbyss/tmp/dev-map-unsaved-layout-backup.json','w',encoding='utf-8') as f:json.dump(rows,f,ensure_ascii=False,indent=2)
task=unreal.AssetExportTask()
task.set_editor_property('object',unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world())
task.set_editor_property('filename','D:/Projects/celestAbyss/tmp/dev-map-unsaved-layout-backup.t3d')
task.set_editor_property('automated',True);task.set_editor_property('prompt',False);task.set_editor_property('replace_identical',True)
task.set_editor_property('exporter',unreal.LevelExporterT3D())
result=unreal.Exporter.run_asset_export_task(task)
unreal.log('[CelestDevMap] Backup '+str(len(rows))+' actor transforms and meshes; T3D='+str(result))
