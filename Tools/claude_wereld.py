# Extinction Reborn: sfeer en begroeiing voor de open kaart. Alleen in de editor.
# Gebruik: Tools > Execute Python Script. Zonder selectie kopieert het je verzamelpunten
# (ERResourceNode). Wil je andere objecten, selecteer die dan eerst.
# Het script slaat niets op. Ongedaan maken: Ctrl+Z.
import math
import random

import unreal

STRAAL = 7000.0      # cm rond de geselecteerde objecten
VRIJ = 1200.0        # cm vrij rond dieren en startpunt
TUSSEN = 250.0       # cm minimaal tussen nieuwe objecten
AANTAL_GROOT = 120   # per geselecteerd object hoger dan 4 m
AANTAL_KLEIN = 150   # per lager object
MAP = "Claude_Begroeiing"

actors_api = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor_api = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)


def zet(obj, naam, waarde):
    try:
        obj.set_editor_property(naam, waarde)
    except Exception as fout:
        unreal.log_warning(f"Claude: {naam} overgeslagen ({fout})")


def zoek_of_maak(klasse):
    for actor in actors_api.get_all_level_actors():
        if isinstance(actor, klasse):
            return actor
    unreal.log(f"Claude: {klasse.__name__} toegevoegd")
    return actors_api.spawn_actor_from_class(klasse, unreal.Vector(0, 0, 500))


def sfeer():
    zon = zoek_of_maak(unreal.DirectionalLight)
    licht = zon.get_component_by_class(unreal.DirectionalLightComponent)
    licht.set_mobility(unreal.ComponentMobility.MOVABLE)
    zet(licht, "atmosphere_sun_light", True)
    zet(licht, "use_temperature", True)
    zet(licht, "temperature", 5600.0)
    zon.set_actor_rotation(unreal.Rotator(roll=0, pitch=-38, yaw=35), False)

    zoek_of_maak(unreal.SkyAtmosphere)
    zoek_of_maak(unreal.VolumetricCloud)

    hemel = zoek_of_maak(unreal.SkyLight).get_component_by_class(unreal.SkyLightComponent)
    hemel.set_mobility(unreal.ComponentMobility.MOVABLE)
    zet(hemel, "real_time_capture", True)

    mist = zoek_of_maak(unreal.ExponentialHeightFog).get_component_by_class(
        unreal.ExponentialHeightFogComponent)
    zet(mist, "fog_density", 0.012)
    zet(mist, "fog_height_falloff", 0.2)
    zet(mist, "enable_volumetric_fog", True)


def grond(wereld, x, y, z, negeren):
    hit = unreal.SystemLibrary.line_trace_single(
        wereld, unreal.Vector(x, y, z + 5000), unreal.Vector(x, y, z - 20000),
        unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, negeren,
        unreal.DrawDebugTrace.NONE, True)
    if not hit:
        return None
    waarden = hit.to_tuple()
    return waarden[5], waarden[7]  # raakpunt, normaal


def is_bron(actor):
    comp = actor.get_component_by_class(unreal.StaticMeshComponent)
    if not comp or not comp.get_editor_property("static_mesh"):
        return False
    _, maat = actor.get_actor_bounds(False)
    return maat.x < 1500 and maat.y < 1500  # nooit een vloer kopieren


def verzamelpunten(alle):
    # Een per model, en geen standaardvormen zoals de kubus.
    per_model = {}
    for actor in alle:
        if actor.get_class().get_name() != "ERResourceNode" or not is_bron(actor):
            continue
        model = actor.get_component_by_class(
            unreal.StaticMeshComponent).get_editor_property("static_mesh").get_path_name()
        if not model.startswith("/Engine/"):
            per_model.setdefault(model, actor)
    return list(per_model.values())[:5]


def begroeiing():
    alle = actors_api.get_all_level_actors()
    bronnen = [a for a in actors_api.get_selected_level_actors() if is_bron(a)]
    if not bronnen:
        bronnen = verzamelpunten(alle)
    if not bronnen:
        unreal.log_warning("Claude: geen objecten gevonden, alleen de sfeer aangepast.")
        return
    if any(str(a.get_folder_path()) == MAP for a in alle):
        unreal.log_warning("Claude: begroeiing staat er al, niets toegevoegd.")
        return

    vrij = [a.get_actor_location() for a in alle
            if isinstance(a, (unreal.Pawn, unreal.PlayerStart))
            or a.get_component_by_class(unreal.SkeletalMeshComponent)]
    midden_x = sum(a.get_actor_location().x for a in bronnen) / len(bronnen)
    midden_y = sum(a.get_actor_location().y for a in bronnen) / len(bronnen)

    wereld = editor_api.get_editor_world()
    kans = random.Random(2026)
    negeren = list(bronnen)
    geplaatst = []

    for bron in bronnen:
        plek = bron.get_actor_location()
        onder = grond(wereld, plek.x, plek.y, plek.z, negeren)
        hoogte = plek.z - onder[0].z if onder else 0.0
        schaal = bron.get_actor_scale3d()
        draai = bron.get_actor_rotation()
        _, maat = bron.get_actor_bounds(False)
        aantal = AANTAL_GROOT if maat.z > 200 else AANTAL_KLEIN

        gedaan = 0
        for _poging in range(aantal * 5):
            if gedaan >= aantal:
                break
            hoek = kans.uniform(0, 2 * math.pi)
            afstand = STRAAL * math.sqrt(kans.random())
            x = midden_x + math.cos(hoek) * afstand
            y = midden_y + math.sin(hoek) * afstand
            if any(math.hypot(x - p.x, y - p.y) < VRIJ for p in vrij):
                continue
            if any(math.hypot(x - px, y - py) < TUSSEN for px, py in geplaatst):
                continue
            raak = grond(wereld, x, y, plek.z, negeren)
            if not raak or raak[1].z < 0.75:  # geen steile wand
                continue
            factor = kans.uniform(0.75, 1.3)
            doel = unreal.Vector(x, y, raak[0].z + hoogte * factor)
            kopie = actors_api.duplicate_actor(bron, wereld, doel - plek)
            if not kopie:
                continue
            kopie.set_actor_rotation(unreal.Rotator(
                roll=draai.roll, pitch=draai.pitch, yaw=kans.uniform(0, 360)), False)
            kopie.set_actor_scale3d(unreal.Vector(
                schaal.x * factor, schaal.y * factor, schaal.z * factor))
            kopie.set_folder_path(MAP)
            negeren.append(kopie)
            geplaatst.append((x, y))
            gedaan += 1
        unreal.log(f"Claude: {gedaan} kopieen van {bron.get_actor_label()}")


if editor_api.get_game_world():
    unreal.log_error("Claude: stop eerst met Play.")
else:
    with unreal.ScopedEditorTransaction("Claude sfeer en begroeiing"):
        sfeer()
        begroeiing()
