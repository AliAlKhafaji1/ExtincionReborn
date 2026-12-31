# Extinction Reborn: vervang een model door een beter model. Alleen in de editor.
# 1. Selecteer in de Content Browser een of meer nieuwe Static Meshes.
# 2. Klik in de viewport op een van de objecten die je wilt vervangen.
# 3. Tools > Execute Python Script.
# Alle objecten met hetzelfde model worden vervangen, op dezelfde plek en hoogte.
# Het script slaat niets op. Ongedaan maken: Ctrl+Z.
import math
import random

import unreal

LOS = 50.0  # cm: liggen objecten dichter op elkaar, dan zijn het losse onderdelen

actors_api = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def delen(actor):
    return [c for c in actor.get_components_by_class(unreal.StaticMeshComponent)
            if c.get_editor_property("static_mesh")]


def model_van(actor):
    onderdelen = delen(actor)
    if len(onderdelen) != 1:
        return None
    return onderdelen[0].get_editor_property("static_mesh").get_path_name()


def fout(tekst):
    unreal.log_error(f"Claude: {tekst}")


def vervang():
    nieuw = [a for a in unreal.EditorUtilityLibrary.get_selected_assets()
             if isinstance(a, unreal.StaticMesh)]
    gekozen = actors_api.get_selected_level_actors()
    if not nieuw:
        return fout("selecteer eerst een nieuw model in de Content Browser.")
    if len(gekozen) != 1 or not model_van(gekozen[0]):
        return fout("klik op precies een object dat uit een model bestaat. "
                    "Lukt dat niet, stuur dan een screenshot van de World Outliner.")
    if isinstance(delen(gekozen[0])[0], unreal.InstancedStaticMeshComponent):
        return fout("dit is geschilderde begroeiing (Foliage). Verander het model in het Foliage Type.")
    oud = model_van(gekozen[0])
    if oud.startswith("/Engine/"):
        return fout("dit is opgebouwd uit basisvormen. Stuur een screenshot van de World Outliner.")
    if oud in [n.get_path_name() for n in nieuw]:
        return fout("dit object gebruikt het nieuwe model al.")

    doelen = [a for a in actors_api.get_all_level_actors() if model_van(a) == oud]
    plekken = [a.get_actor_location() for a in doelen]
    for i, p in enumerate(plekken):
        if any(math.dist((p.x, p.y, p.z), (q.x, q.y, q.z)) < LOS for q in plekken[i + 1:]):
            return fout("dit model bestaat uit losse onderdelen. Stuur een screenshot van de World Outliner.")

    kans = random.Random(2026)
    gedaan = 0
    with unreal.ScopedEditorTransaction("Claude modellen vervangen"):
        for actor in doelen:
            onderdeel = delen(actor)[0]
            midden, maat = actor.get_actor_bounds(False)
            mesh = kans.choice(nieuw)
            doos = mesh.get_bounding_box()
            mesh_hoogte = doos.max.z - doos.min.z
            if maat.z <= 0 or mesh_hoogte <= 0:
                continue
            factor = 2 * maat.z / mesh_hoogte
            bodem = midden.z - maat.z
            actor.modify()
            onderdeel.modify()
            onderdeel.set_editor_property("override_materials", [])
            onderdeel.set_editor_property("static_mesh", mesh)
            actor.set_actor_scale3d(unreal.Vector(factor, factor, factor))
            plek = actor.get_actor_location()
            actor.set_actor_location(
                unreal.Vector(plek.x, plek.y, bodem - doos.min.z * factor), False, False)
            gedaan += 1
    unreal.log(f"Claude: {gedaan} objecten vervangen.")


vervang()
