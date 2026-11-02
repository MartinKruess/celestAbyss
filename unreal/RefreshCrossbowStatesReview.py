import runpy,unreal
for key in ['_crossbow_rifle_tick','_crossbow_states_tick']:
    if hasattr(unreal,key):unreal.unregister_slate_post_tick_callback(getattr(unreal,key));delattr(unreal,key)
runpy.run_path('D:/Projects/celestAbyss/unreal/BuildCrossbowStatesReview.py')
runpy.run_path('D:/Projects/celestAbyss/unreal/PreviewCrossbowStatesReview.py')
