import unreal,re
w=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
pc=unreal.GameplayStatics.get_player_controller(w,0)
p=unreal.GameplayStatics.get_player_pawn(w,0);s=pc.get_editor_property('player_state')
text=s.get_editor_property('progress').export_text()
unreal.log('TETHER_BINDINGS '+str(re.findall(r'\(Number=\d+,Bar=\d+,Index=\d+[^)]*\)',text)))
unreal.log('TETHER_PROGRESS_FIELDS '+text[text.find('ToolbarSkills='):text.find('ToolbarSkills=')+650])
targets=unreal.GameplayStatics.get_all_actors_of_class(w,unreal.CelestCreature)
unreal.log('TETHER_TARGETS '+str(sorted([(round((a.get_actor_location()-p.get_actor_location()).length()),a.get_name()) for a in targets])[:6]))
