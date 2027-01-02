import time
import unreal as u
start_time70 = time.monotonic()
observed70 = 0
def observe_vents70(dt):
    global observed70
    if time.monotonic() - start_time70 < (3, 10, 25)[observed70]:
        return
    actors = [a.get_actor_label() for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors() if a.get_class().get_name() == 'ERVolcanicVent']
    packages = u.EditorLoadingAndSavingUtils.get_dirty_content_packages() + u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
    effects = [c for c in u.ObjectIterator(u.InstancedStaticMeshComponent) if c.get_path_name().startswith('/Engine/Transient.') and c.get_instance_count()]
    u.log('MAIN70 sample=%d actors=%s dirty=%d buffers=%d'%(observed70,actors,len(packages),len(effects)))
    observed70 += 1
    if observed70 >= 3:
        u.unregister_slate_post_tick_callback(handle70)
handle70 = u.register_slate_post_tick_callback(observe_vents70)
