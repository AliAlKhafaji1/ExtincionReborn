# Extinction Reborn: landschapsmateriaal met gras, rots, zand en sneeuw. Alleen in de editor.
# 1. Tools > Execute Python Script: maakt de mappen in Content/ClaudeTerrein.
# 2. Zet in Gras en Rots (en eventueel Zand en Sneeuw) een kleur- en een normaltextuur.
# 3. Draai het script opnieuw. Het slaat niets op. Koppeling ongedaan maken: Ctrl+Z.
import unreal

BASIS = "/Game/ClaudeTerrein"
TEGEL = 400.0             # cm per herhaling dichtbij
TEGEL_VER = 6500.0        # grote herhaling tegen zichtbare tegels
ROTS_VANAF = 0.88         # normaal Z: lager is steiler
ROTS_VOL = 0.72
ZAND_TOT = 400.0          # cm boven zeeniveau (Z = 0)
SNEEUW_VANAF = 45000.0    # cm

lib = unreal.MaterialEditingLibrary
assets = unreal.EditorAssetLibrary
mat = None


def node(klasse, **eigenschappen):
    n = lib.create_material_expression(mat, klasse, 0, 0)
    for naam, waarde in eigenschappen.items():
        n.set_editor_property(naam, waarde)
    return n


def verbind(bron, doel, ingang):
    if not lib.connect_material_expressions(bron[0], bron[1], doel, ingang):
        raise RuntimeError(f"verbinding mislukt: {ingang}")


def som(klasse, a, b=None, **eigenschappen):
    n = node(klasse, **eigenschappen)
    verbind(a, n, "A")
    if b:
        verbind(b, n, "B")
    return n, ""


def enkel(klasse, bron, **eigenschappen):
    n = node(klasse, **eigenschappen)
    verbind(bron, n, "")
    return n, ""


def masker(bron, r=False, g=False, b=False):
    return enkel(unreal.MaterialExpressionComponentMask, bron, r=r, g=g, b=b, a=False)


def deel(a, getal):
    return som(unreal.MaterialExpressionDivide, a, const_b=getal)


def overgang(waarde, van, tot):  # 0 bij 'van', 1 bij 'tot'
    verschil = som(unreal.MaterialExpressionSubtract, waarde, const_b=van)
    return enkel(unreal.MaterialExpressionSaturate, deel(verschil, tot - van))


def meng(a, b, alpha):
    n = node(unreal.MaterialExpressionLinearInterpolate)
    verbind(a, n, "A")
    verbind(b, n, "B")
    if isinstance(alpha, float):
        n.set_editor_property("const_alpha", alpha)
    else:
        verbind(alpha, n, "Alpha")
    return n, ""


def staal(textuur, uv, normaal):
    if textuur is None:  # geen normaltextuur: vlakke normaal
        return node(unreal.MaterialExpressionConstant3Vector,
                    constant=unreal.LinearColor(0.0, 0.0, 1.0, 1.0)), ""
    soort = (unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if normaal
             else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    n = node(unreal.MaterialExpressionTextureSample, texture=textuur, sampler_type=soort,
             sampler_source=unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    if not lib.connect_material_expressions(uv[0], uv[1], n, "UVs"):
        verbind(uv, n, "Coordinates")
    return n, "RGB"


def zoek(laag):
    kleur = normaal = None
    for pad in assets.list_assets(f"{BASIS}/{laag}", recursive=True):
        t = assets.load_asset(pad)
        if not isinstance(t, unreal.Texture2D):
            continue
        naam = t.get_name().lower()
        if "nor" in naam:
            t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            t.set_editor_property("srgb", False)
            normaal = t
        elif any(woord in naam for woord in ("diff", "col", "albedo", "base")):
            kleur = t
    return kleur, normaal


def bouw(lagen):
    pos = node(unreal.MaterialExpressionWorldPosition), ""
    vlak = node(unreal.MaterialExpressionVertexNormalWS), ""
    boven = masker(pos, r=True, g=True)
    nx = enkel(unreal.MaterialExpressionAbs, masker(vlak, r=True))
    ny = enkel(unreal.MaterialExpressionAbs, masker(vlak, g=True))
    totaal = som(unreal.MaterialExpressionAdd,
                 som(unreal.MaterialExpressionAdd, nx, ny), const_b=0.001)
    zijde = som(unreal.MaterialExpressionDivide, nx, totaal)
    hoogte = masker(pos, b=True)
    steil = overgang(masker(vlak, b=True), ROTS_VANAF, ROTS_VOL)

    for index, uitgang in ((0, unreal.MaterialProperty.MP_BASE_COLOR),
                           (1, unreal.MaterialProperty.MP_NORMAL)):
        normaal = index == 1

        def plat(laag):
            tex = lagen[laag][index]
            dichtbij = staal(tex, deel(boven, TEGEL), normaal)
            ver = staal(tex, deel(boven, TEGEL_VER), normaal)
            return meng(dichtbij, ver, 0.4)

        resultaat = plat("Gras")
        if lagen["Zand"][0]:
            resultaat = meng(resultaat, plat("Zand"), overgang(hoogte, ZAND_TOT + 200, ZAND_TOT - 100))
        if lagen["Sneeuw"][0]:
            resultaat = meng(resultaat, plat("Sneeuw"), overgang(hoogte, SNEEUW_VANAF, SNEEUW_VANAF + 5000))
        rots = lagen["Rots"][index]  # van opzij geprojecteerd, dus geen uitgerekte wanden
        xz = staal(rots, deel(masker(pos, r=True, b=True), TEGEL * 2), normaal)
        yz = staal(rots, deel(masker(pos, g=True, b=True), TEGEL * 2), normaal)
        resultaat = meng(resultaat, meng(xz, yz, zijde), steil)
        lib.connect_material_property(resultaat[0], resultaat[1], uitgang)

    ruw = node(unreal.MaterialExpressionConstant, r=0.85)
    lib.connect_material_property(ruw, "", unreal.MaterialProperty.MP_ROUGHNESS)


def start():
    global mat
    for laag in ("Gras", "Rots", "Zand", "Sneeuw"):
        assets.make_directory(f"{BASIS}/{laag}")

    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    proxies = [a for a in actors if isinstance(a, unreal.LandscapeProxy)]
    hoofd = [a.get_actor_label() for a in proxies if isinstance(a, unreal.Landscape)]
    if len(hoofd) > 1:
        unreal.log_warning(f"Claude: {len(hoofd)} landschappen ({', '.join(hoofd)}). "
                           "Overlappen ze, dan geeft dat strepen.")

    lagen = {laag: zoek(laag) for laag in ("Gras", "Rots", "Zand", "Sneeuw")}
    if not lagen["Gras"][0] or not lagen["Rots"][0]:
        unreal.log_warning(f"Claude: zet texturen in {BASIS}/Gras en {BASIS}/Rots en draai opnieuw.")
        return

    pad = f"{BASIS}/M_Claude_Landschap"
    if assets.does_asset_exist(pad):
        mat = assets.load_asset(pad)
        lib.delete_all_material_expressions(mat)
    else:
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            "M_Claude_Landschap", BASIS, unreal.Material, unreal.MaterialFactoryNew())
    bouw(lagen)
    lib.layout_material_expressions(mat)
    lib.recompile_material(mat)

    with unreal.ScopedEditorTransaction("Claude landschapsmateriaal"):
        for proxy in proxies:
            oud = proxy.get_editor_property("landscape_material")
            unreal.log(f"Claude: {proxy.get_actor_label()} had {oud.get_path_name() if oud else 'geen materiaal'}")
            proxy.modify()
            proxy.set_editor_property("landscape_material", mat)
    unreal.log(f"Claude: materiaal gekoppeld aan {len(proxies)} landschapsdelen.")


start()
