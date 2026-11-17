import unreal,json
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
rows=[]
for a in actors:
 o,e=a.get_actor_bounds(False)
 rows.append({'label':a.get_actor_label(),'class':a.get_class().get_name(),'location':list(a.get_actor_location().to_tuple()),'origin':list(o.to_tuple()),'extent':list(e.to_tuple())})
with open('D:/Projects/celestAbyss/tmp/dev-map-actors.json','w',encoding='utf-8') as f:json.dump(rows,f,ensure_ascii=False,indent=2)
unreal.log('[CelestDevMap] Inspected '+str(len(rows))+' editor actors; no map changes')
