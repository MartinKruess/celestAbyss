import gc,types,unreal
for obj in gc.get_objects():
    if isinstance(obj,types.FunctionType) and obj.__name__=='tick' and obj.__code__.co_filename.replace('\\','/').endswith('/VerifyMovementRuntime.py'):
        token=obj.__globals__.get('handle')
        if token is not None:
            try: unreal.unregister_slate_post_tick_callback(token)
            except Exception: pass
unreal.log('[CelestMovementCheck] Diagnostic callbacks stopped.')
