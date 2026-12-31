# ExtinctionReborn | Projectcontext

## Actuele wijzigingen en hervatten

Diermodellen ronde A vervangt de drie blokfiguren in de K-proef door originele Skeletal Meshes met negen clips. Zie Saved/FaunaA/FirstLook.png en DEVELOPMENT_PROGRESS.md. De hoofdkaart bevat eigen wijzigingen van de gebruiker. Neem daarom nooit de kaart of World Partition-bestanden uit de oudere ontwikkelkopie over.

De masterlijst is opgeslagen in COMPLETE_DEVELOPMENT_MASTER_LIST.md. Ronde 1 omvat 102 soorten plus Bird, een optionele groep via K, verzorging via F en G, XP via P en een lokale spelerssave via F6 en F9. Lees DEVELOPMENT_PROGRESS.md voor het verschil tussen broncode en geladen editor. De volgende prioriteit is functionele breedte in de kleine wereld.

Lees eerst AGENTS.md en DEVELOPMENT_PROGRESS.md. Historische inventarisaties hieronder beschrijven eerdere versies. De actuele tests en hervatstap staan in DEVELOPMENT_PROGRESS.md. De doelen staan in GAME_DESIGN.md en DEVELOPMENT_ROADMAP.md. Controleer KNOWN_BUGS.md, ASSET_LICENSES.md en CHANGELOG.md.

Op 12 december 2026 is de eerdere directe clipwissel voor de uitgeruste wolf vervangen door UERWolfAnimInstance met een native animatieproxy. De proxy mengt drie poses, meet terrein op de game-thread en corrigeert de vier poten met AnimationCore. UERCrowdManager ruimt bij wereldafsluiting op zonder een vervangende NavMesh te zoeken. Andere creatures behouden de oorspronkelijke afspeelroute.

H1 telt nu zeven recepten. ERGathering.cpp breidt UERInventoryComponent uit met gereedschapskeuze, opbrengst, duurzaamheid, reparaties en uitrusting. R repareert, B schakelt Woven Pack en J schakelt Trail Boots bij gesloten inventaris. Zie GAME_DESIGN.md voor de kosten. Nieuwe tests staan in Tests/ERGatheringTests.cpp.

Bijgewerkt op 12 december 2026 · Unreal Engine 5.8 · Windows · Projectroot naast `ExtinctionReborn.uproject`

## Werkwijze voor volgende sessies

1. Lees dit bestand vóór projectwerk. Controleer de actuele broncode, configuratie en relevante editorstatus. Deze inventarisatie is een momentopname.
2. Behoud bestaande gamefuncties, bediening, item-ID's, content en instellingen. Programmeer gameplay in C++, zonder Blueprint-logica of betaalde assets. Maak vooraf een back-up en compileer en test per fase. De ontwikkelplanning geeft geen toestemming om wijzigingen uit te voeren.
3. Werk bij elke volgende projectwijziging de betrokken secties, datum en het wijzigingslog hieronder bij. Noteer gewijzigde bestanden of assets, testresultaten, open punten en de eerstvolgende stap. Respecteer opdrachten die alleen lezen toestaan.
4. Houd implementatie, waarneming in de editor en succesvolle speeltests apart. Markeer iets pas als functioneel getest met testdatum, scenario en resultaat. Controleer bij wijzigingen ook het bestaande gedrag.

## Stand van het project

Survivalgame met een World Partition-wereld, verzamelen, crafting, inventarisbeheer en wezens. De gameplay en interface zijn hoofdzakelijk in C++ gebouwd. Bronnen voor deze nulmeting zijn `Source/`, `Config/DefaultEngine.ini`, de projectdescriptor, `Content/` en een uitlezing van de actieve Unreal Editor via unreal-mcp. Zie het wijzigingslog voor de latere builds, PIE en simulaties.

| Systeem | Aangetroffen | Nog te bevestigen of uit te werken |
| --- | --- | --- |
| Opstarten en speler | GameMode, pawn, HUD, beweging en twee camera's zijn ingesteld | Spawnen, camerawissel en invoer in PIE |
| Survival | Waarden, verbruik, herstel en stilzetten bij overlijden in code | Balans, dood en terugkeer in de wereld |
| Verzamelen | Zes typen in code, drie nodes in geladen wereld | Uitputting, respawn, volle rugzak en overige typen in de wereld |
| Inventaris en HUD | Stacks, slepen, snelkoppelingen, consumptie, meldingen en itemdetails in code | Synchronisatie bij wisselen, verplaatsen en verbruiken |
| Crafting | Vijf recepten, controles en herstel bij mislukking | Volle inventaris, ontbrekende ingrediënten en gebruik van eindproducten |
| Uitrusting en preview | Zes visuele slots en preview met terugvalweergave | Werkelijke uitrustingseffecten en gekoppelde liveweergave niet bevestigd |
| Wezens | 16 profielen, geplaatste wolf met Dire Wolf Lite, AI en drie animatielussen | Bochten, voetcontact en smalle passages blijven aandachtspunten |
| Wereld | Hoofdlevel, terrein, lucht, licht, navigatie en externe vegetatiecontent | Inrichting van ongeladen gebieden, spreiding van bronnen en prestaties |
| Voortgang | Geen eigen SaveGame-/laadsysteem gevonden | Bewaren en herstellen van speler en wereld |
| Bouwen en multiplayer | Geen eigen plaatsingssysteem of expliciete gameplayreplicatie gevonden | Eerst bepalen of die functies tot de beoogde scope behoren |

Geen onderdeel is op basis van deze inspectie als releaseklaar aangemerkt. Een recept voor een kampvuur bewijst bijvoorbeeld nog geen plaatsbaar kampvuur.

## C++-architectuur

### Project, build en opstartpad

- `ExtinctionReborn.uproject` registreert één runtime-module `ExtinctionReborn` in laadfase Default. Ingeschakelde plugins zijn ModelingToolsEditorMode (editor), ModelContextProtocol en AllToolsets.
- `Source/ExtinctionReborn.Target.cs` en `Source/ExtinctionRebornEditor.Target.cs` zijn de game- en editortargets. De overige bronbestanden staan in `Source/ExtinctionReborn/`.
- `ExtinctionReborn.h/.cpp` vormen het module-ingangspunt. `ExtinctionReborn.Build.cs` declareert Core, CoreUObject, Engine, InputCore, EnhancedInput, UMG, Slate, SlateCore, AIModule, NavigationSystem en GameplayTasks.
- `Config/DefaultEngine.ini` kiest ER_MainWorld voor editor en game en ERGameMode als standaard voor game en server. De game gebruikt de standaard APlayerController. Een serverinstelling alleen bevestigt geen multiplayerondersteuning.

### Klassenregister

Elke rij verwijst naar het gelijknamige paar `.h` en `.cpp` zonder de Unreal-klasseprefix A of U. Zo staat AERCharacter in `ERCharacter.h` en `ERCharacter.cpp`.

| Klasse | Verantwoordelijkheid en koppelingen |
| --- | --- |
| AERGameMode | AGameModeBase die AERCharacter, APlayerController en AERHUD kiest. BeginPlay meldt dat de wereld geladen is. |
| AERCharacter | ACharacter met first-personcamera, springarm, third-personcamera, survival- en inventariscomponent. Beheert invoer, sprint, hurken, springen, camera, inventarisvenster, focus, interactie en sneltoetsen. |
| UERSurvivalComponent | UActorComponent die per tick gezondheid, honger, dorst en uithoudingsvermogen beheert. Verwerkt sprinten, herstel, eten, drinken, genezen, schade en levensstatus. |
| AERResourceNode | AActor met ResourceMesh, ERResourceType, voorraad, stapelgrootte, interactietekst, verzamellogica, uitputting en respawn. |
| UERInventoryComponent | Beheert FERInventoryItem met ID, naam, aantal en stapellimiet. Toevoegen, verwijderen, tellen, verplaatsen, vrije slots, legen, openingsstatus, hotbarkoppelingen en verbruik. |
| UERCraftingComponent | Definieert FERCraftingIngredient en FERCraftingRecipe. Initialiseert recepten, controleert ingrediënten, trekt ze af, voegt resultaat toe en herstelt inventaris bij fouten. Ververst hotbar na succes. |
| AERHUD | AHUD tekent statusbalken, vizier, sneltoegang, spelinformatie, interactiepaneel en FERHUDNotification-meldingen voor verzamelen en waarschuwingen. |
| UERInventoryWidget | Hoofdvenster voor inventaris en crafting. Verbindt deelwidgets, selectie, itemdetails, verplaatsen en beheren van hotbarsnelkoppelingen. |
| UERBackpackWidget | Bouwt de rugzakslots, toont iconen, houdt selectie en slotteller bij. |
| UERInventorySlotWidget | Verwerkt aanwijzen, klikken, selecteren, slepen en neerzetten van slots. |
| UERHotbarWidget | Toont snelkoppelingen en markeert het geselecteerde slot in de inventarisinterface. |
| UEREquipmentWidget | Bouwt Head, Chest, Hands, Backpack, Legs en Feet. Kan getoonde items instellen en wissen. |
| UERCharacterPreviewWidget | Toont naam en niveau. Accepteert een render target of materiaal en heeft een placeholder. |
| UERItemDetailsWidget | Toont geselecteerd item, categorie, beschrijving, icoon en lege toestand. |
| UERItemIconLibrary | Onderscheidt grondstoffen en gemaakte items, bepaalt assetpaden en laadt iconen. |
| UERCraftingWidget | Zoekt of maakt de craftingcomponent, koppelt de inventaris, toont recepten, verwerkt selectie en start crafting. |
| AERCreature | ACharacter met EERCreatureType en EERCreatureState. Laadt profiel via CreatureID, beheert beweging, gezondheid, stamina, rennen, rusten, slapen en ontwaken. |
| UERCreatureDatabase | Bouwt en zoekt FERCreatureData en past profielen toe. EERCreatureDiet, type, gezondheid, stamina, loop- en rensnelheid, versnelling, vertraging, draaien, sociaal en nachtactief gedrag zijn profielgegevens. |
| AERCreatureAIController | Start en stopt beslissingen bij possession en vrijgave. Plant beslismomenten, laat wezens rondlopen of rusten en verwerkt voltooide bewegingen. |

### Spelverloop en bediening

- BeginPlay van AERCharacter roept `AddTestItems()` aan. De huidige testvoorraad is 50 Wood, 35 Stone, 25 Fiber, 15 Berries, 5 Water en 10 Metal. Dit gedrag behouden totdat expliciet anders gevraagd wordt.
- WASD bestuurt beweging, spatie springt, linker Shift sprint, linker Ctrl hurkt, V wisselt camera, I opent of sluit de inventaris, E gebruikt de interactie en 1 t/m 0 bedienen de tien hotbarslots. De speler gebruikt directe toetsbindingen en toetscontroles.
- Bij open inventaris slaat de lokale speler bewegingsinvoer en interactiecontrole over en wist hij de focus. Bij overlijden stopt sprinten, wordt beweging uitgeschakeld en vervalt interactie.
- Verzamelen loopt van AERCharacter via FindResource en Interact naar AERResourceNode en UERInventoryComponent. De HUD toont feedback, waaronder onvoldoende ruimte.
- De inventaris heeft standaard 30 slots. De hotbar verwijst naar items. Berries en Water zijn gekoppeld aan eten en drinken via de survivalcomponent. De andere items kunnen geselecteerd worden. Verdere gebruikseffecten zijn niet bevestigd.
- De widgets bouwen de interface in C++ met UMG. De HUD tijdens het spelen en de hotbarwidget in het inventarisvenster hebben afzonderlijke weergavecode.

### Recepten en grondstoffen

Elk recept levert één exemplaar op. De zes resource-ID's zijn Wood, Stone, Fiber, Berries, Water en Metal.

| Resultaat-ID | Benodigd | Maximale stapel |
| --- | --- | ---: |
| StoneAxe | 10 Wood, 5 Stone, 5 Fiber | 1 |
| StonePickaxe | 15 Wood, 10 Stone, 5 Fiber | 1 |
| Rope | 10 Fiber | 100 |
| WoodenPlank | 5 Wood | 100 |
| Campfire | 20 Wood, 15 Stone | 10 |

### Profielen in ERCreatureDatabase

- Dinosaurussen — TRex (Tyrannosaurus Rex), Velociraptor, Triceratops, Stegosaurus, Parasaurolophus en Brachiosaurus.
- Wilde dieren — Wolf, Bear, Deer, Rabbit, WildBoar en Bird.
- Zombies — ZombieWalker, ZombieRunner, ZombieHeavy en ZombieMutant.

Profielvelden voor dieet en sociaal of nachtelijk gedrag zeggen nog niets over de uitvoering daarvan in de AI. De aangetroffen beslislogica bestaat vooral uit rondlopen en rusten.

## Content, Blueprints en levels

Unreal-pad `/Game/` komt overeen met `Content/`. Eigen iconen staan in `ExtinctionReborn/UI/Icons/` met vijf bestanden in `crafted` en zes in `Resources`. Externe content staat onder BlackAlder, Fab en MSPresets.

### Blueprint-inventaris

De recursieve Asset Registry-zoekopdracht naar Engine.Blueprint onder /Game leverde twee zelfstandige assets op.

| Assetpad | Waargenomen graphs |
| --- | --- |
| `/Game/MSPresets/MS_Foliage_Material/GlobalFoliageActor/BP_GlobalFoliageActor_UE5` | UserConstructionScript, RunGlobalFoliageActor en EventGraph |
| `/Game/Fab/Megascans/Plants/BP_GlobalFoliageActor` | list_graphs gaf een lege lijst terug |

Geen zelfstandige eigen gameplay-Blueprint gevonden in deze zoekopdracht. Ingebouwde Level Blueprints en de werking van de foliage-graphs zijn niet afzonderlijk onderzocht.

### Levels

- `/Game/ExtinctionReborn/World/Maps/ER_MainWorld` is de hoofdwereld en was geopend tijdens de inspectie. World Partition met 151 geretourneerde actors, waaronder Landscape, 64 LandscapeStreamingProxy-actors, 64 HLOD-actors, PlayerStart, StaticMeshActor, NavMeshBoundsVolume, RecastNavMesh, DirectionalLight, SkyLight, SkyAtmosphere, VolumetricCloud en ExponentialHeightFog. De telling omvat ook interne actors. Ongeladen cellen vallen mogelijk buiten de telling.
- `/Game/BlackAlder/Maps/BlackAlder_Asset_Zoo` is de tweede gevonden map, behorend bij het Black Alder-pakket. Alleen op schijf vastgesteld, niet geopend.

| Geplaatste gameplay-actor in ER_MainWorld | Uitgelezen eigenschappen |
| --- | --- |
| ERResourceNode Wood | MaxResources 250, AmountPerGather 5 |
| ERResourceNode Stone | MaxResources 100, AmountPerGather 5 |
| ERResourceNode Fiber | MaxResources 50, AmountPerGather 5 |
| ERCreature | CreatureID Wolf |

## Unreal MCP

Op 12 december 2026 reageerde unreal-mcp op uitleesverzoeken. De editor rapporteerde ER_MainWorld en 53 toolsets. Controleer dit bij elke nieuwe sessie opnieuw. Een actieve editorverbinding is sessiegebonden.

1. Vraag `list_toolsets` op en lees met `describe_toolset` de actuele invoerschema's.
2. Controleer via `call_tool` met SceneTools.get_current_level of het bedoelde level actief is. Gebruik SceneTools.find_actors en ObjectTools.get_properties voor de livewereld.
3. Gebruik AssetTools.find_assets en BlueprintTools.list_graphs voor asset- en graphinventarisatie. Deze leesacties zijn bij de nulmeting geslaagd.
4. De beschikbare editorfuncties omvatten actors plaatsen en transformeren, eigenschappen en componenten aanpassen, Blueprint-graphs en verbindingen bewerken, Blueprints compileren, assets beheren en levels laden. Schrijfacties zijn bij deze inspectie niet getest. C++-bronwijzigingen en een Unreal-build zijn aparte werkzaamheden.

### Gerapporteerde toolsets per gebied

De korte namen hieronder zijn de laatste delen van de geregistreerde toolsetnamen. Gebruik voor aanroepen de volledige naam uit de actuele lijst.

- **Editor en diagnose** — AgentSkillToolset, FabToolset, AutomationTestToolset, EditorAppToolset, LogsToolset, ConfigSettingsToolset, PluginToolset, SemanticSearchToolset, SlateInspectorToolset.
- **Wereld en content** — ActorTools, AssetTools, BlueprintTools, CurveTableTools, DataAssetTools, DataTableTools, MaterialTools, MaterialInstanceTools, ObjectTools, PrimitiveTools, SceneTools, SkeletalMeshTools, StaticMeshTools, StringTableTools, ProgrammaticToolset, TextureTools.
- **Effecten, fysica en generatie** — DataflowAgentToolset, PhysicsAssetToolset, PCGToolset, PCGSpatialToolset, NiagaraToolset_Info, NiagaraToolset_Component, NiagaraToolset_Blueprint, NiagaraToolset_System, NiagaraToolset_Assets.
- **Animatie** — ControlRigTools, SequencerTools, SequencerKeyframingTools, SequencerControlRigTools, SequencerOutlinerTools, SequencerConditionTools, SequencerCustomBindingTools, SequencerImportExportTools.
- **Gameplay en interface** — GameplayTagsToolset, GameFeaturesToolset, GameplayCueToolset, AttributeSetToolset, AbilitySystemInspectorToolset, DataRegistryTools, WorldConditionTools, UMGToolSet, StateTreeTools, ConversationTools, BehaviorTreeTools.

## Ontwikkelplan

Voorstel in volgorde van afhankelijkheid. Geen van deze stappen is al uitgevoerd als onderdeel van deze documentatie.

1. **Nulmeting in PIE.** Bouw het editortarget en controleer logs, spawn, alle toetsen, cameraposities, HUD en inventarisfocus. Leg resultaten en reproduceerbare fouten vast. Gebruik dit als regressietest.
2. **Verzamelen en crafting testen.** Controleer alle drie de geplaatste nodes, uitputting, respawn, volle slots, stapellimieten, slepen, consumptie en alle vijf recepten. Controleer dat een mislukte actie geen items kost of dupliceert en dat beide hotbarweergaven overeenkomen.
3. **Survival en interface afronden.** Test sprinten, herstel, honger, dorst en overlijden. Bepaal gewenst respawngedrag, koppeling van uitrusting en livepreview. Houd testvoorraad beschikbaar voor regressietests.
4. **Wolf verder verfijnen.** Controleer voetcontact, draaicirkel, obstakels en rust bij uiteenlopende hellingen en ondergronden.
5. **Wereld en voortgang uitbreiden.** Controleer World Partition-cellen en bestaande content vóór plaatsing. Plan spreiding van de andere grondstoffen en meet prestaties. Ontwerp daarna opslag met stabiele ID's en een test voor laden na herstart.
6. **Vervolgscope besluiten.** Bepaal of bouwen en multiplayer gewenst zijn vóór grotere wijzigingen aan wereldopslag en eigenaarschap van spelstatus. Behandel deze uitbreidingen als afzonderlijke keuzes.

## Wijzigingslog

| Datum | Wijziging | Verificatie en vervolg |
| --- | --- | --- |
| 2026-12-12 | PROJECT_CONTEXT.md aangemaakt. Geen wijzigingen in gameplay, assets, levels of configuratie. | Broncode en MCP-uitlezing geïnventariseerd. Eerstvolgende geplande controle is een build en PIE-nulmeting. |
| 2026-12-12 | Eerdere PIE-nulmeting met Win64-game en editor geslaagd. | Startitems, HUD, camera, vijf recepten, hotbar en consumptie getest. Spelermodel ontbrak, preview en layout nog open. |
| 2026-12-12 | Fase 1 in ERCreature.cpp en ERCreatureAIController.h/.cpp. Profiel vóór AI, autonome routes, rust en vastloopcontrole. | Win64 Development game en editor geslaagd. 240 s simulatie, 13 aankomsten en 3 rustmomenten. |
| 2026-12-12 | Fase 2 in ERCreature.h/.cpp en ERCreatureAIController.cpp. Bocht- en remgedrag en optionele animaties. | Beide targets geslaagd. 600 s proef en 1800 s hertest. Volgende stap is visuele validatie. |

## Wolf in ER_MainWorld — 12 december 2026

De eerdere chat ‘Survivalgame C++ Opzetten’ beschrijft een realistische open wereld met dieren, dinosaurussen, mensen en zombies. De beoogde wereld van 16 × 16 km en multiplayer zijn toekomstplannen. Voor de eerste wolf geldt een budget van €0 en een commercieel bruikbare licentie.

- MCP bevestigde Wolf, ERCreatureAIController en Auto Possess AI voor geplaatste en gespawnde dieren. Startpositie (-1020, 3110, 96). De bestaande statische RecastNavMesh heeft radius 35 en hoogte 144 cm, tegenover een capsule van radius 42 en hoogte 192 cm. Controleer smalle passages en lage doorgangen. RVO helpt bij bewegende agents en garandeert geen afstand tot NavMesh-randen.
- De controller zoekt volledige paden naar doelen binnen 25 m van de startpositie, verkiest vooruit lopen en probeert opnieuw bij stagnatie. Na aankomst 2–6 s wachten en 25% kans op 5–12 s rust. Lange voorwaartse trajecten kunnen bij voldoende stamina een renmoment krijgen. De wolf loopt 140 cm/s, versnelt met maximaal 650 cm/s², remt met 700 cm/s² en draait tot 180°/s. Tijdens autonoom rondlopen is de rensnelheid begrensd op 550 cm/s. De databasewaarde van 1250 blijft intact.
- Bij de eerste AI-proef was de capsule onzichtbaar. De daaropvolgende modelkoppeling staat hieronder.
- Tests via UnrealEditor-Cmd -game -nullrhi met 30 vaste stappen per seconde. In de eerste proef gaven editorplugins Python-fouten. Bij de 600 s proef met uitgeschakelde pluginbundel meldde Unreal een GameFeatureData-ensure. De eindproef met normale projectplugins en -DisablePython gaf 81 van 81 aankomsten, 17 rustmomenten, 2538 bewegingsmetingen, maximaal 550 cm/s en geen Error-regels. Wel waarschuwingen voor HLOD-instellingen in game-modus en RecastNavMesh bij afsluiten. De test zonder beeld bevestigt geen animatiekwaliteit of specifieke ontwijkmanoeuvres.
- Back-up van Source, Config, descriptor, context, hoofdmapbestanden en externe actors plus testlogs in `Saved/Backups/Wolf_20261212_144626/`. Zie `Phase2-final.log`. Geen wijziging aan content, database of Build.cs.

## Zichtbare wolf — 12 december 2026

- [Dire Wolf Lite v1.0.0 van Literock Studios](https://literock-studios.itch.io/direwolf-lite) is via GLB in UE 5.8.4 geïmporteerd in `Content/ExtinctionReborn/Creatures/Wolf/Dire_Wolf_Lite`. De 11 assets omvatten de mesh, het skelet, een physics asset, materiaal, drie texturen en vier clips. Alleen idle_loop, walk_loop en run_loop zijn gekoppeld. De vacht is getextureerd. Geen Groom.
- Zie `ThirdPartyNotices/Dire_Wolf_Lite.txt`. Gratis commercieel gebruik en bewerking toegestaan. Alleen als onderdeel van een samengesteld eindproduct verspreiden. Bronassets en bewerkingen niet los publiceren, ook niet via een publieke repository. Geen ML-training. Credit is optioneel. Mesh en texturen zijn met AI gemaakt.
- Bestaande ERCreature in ER_MainWorld, extern actorbestand `C/HH/JVGD52ULC75DN1LTGWW1BF.uasset`. Mesh lokaal Z −98 cm, yaw −90°, schaal 0,8. Uit contactfasen van de pootbotten volgen WalkClipSpeed 95,2 en RunClipSpeed 510 cm/s. Afspeelfactor is horizontale snelheid gedeeld door de clipreferentie. Bij schalen de referenties evenredig aanpassen. ERCreature.h/.cpp behouden de vorige standaard voor andere dieren met WalkClipSpeed 0. De wissel tussen clips is direct, zonder IK of crossfade. Voetcontact in bochten en op hellingen nog verder controleren.
- Game en editor Win64 Development geslaagd voor en na wijziging. Simulate in Editor liet de wolf weglopen. Afzonderlijke proef van 1800 s met 2510 bewegingsmetingen gaf 98 routes, 97 aankomsten, laatste route nog actief, 16 rustmomenten en 3 starts van run_loop. Geen Error-regels in de afzonderlijke proef. Bij afsluiten van Simulate blijft de bestaande RecastNavMesh-waarschuwing zichtbaar.
- Back-up en log in `Saved/Backups/VisibleWolf_20261212_145719/`. Tijdelijke import- en meetbestanden staan in Saved/WolfLite. Gameplay en animatiesturing zijn volledig C++.



## Vaste plaatsing in ER_MainWorld op 12 december 2026

ER_Hert, ER_Velociraptor en ER_Walker staan als afzonderlijke AERCreature-actors naast de vier wolven in de hoofdkaart. De 150 geladen actors zijn zichtbaar voor Play. K maakt nog een extra tijdelijke groep en is niet nodig. De oudere ontwikkelkaart bevat deze plaatsing niet. Synchroniseer nooit de ontwikkelkaart over de hoofdversie.

## 12 december 2026 · Fab in ER_MainWorld

In het hoofdproject zijn acht externe actorpakketten opgeslagen. ER_Hert en ER_Walker kregen nieuwe modellen. ER_Hinde, ER_Vos, ER_PackWolf, ER_Varken, ER_Kraai en ER_Velociraptor_PBR staan vóór Play op X -475, Z 96, Y respectievelijk 3910, 3600, 2700, 3300, 3000 en 2360. Alle vier oorspronkelijke wolven en ER_Velociraptor zijn behouden. De PBR-variant deelt het Velociraptor-profiel. K blijft de oude proefgroep oproepen.

Content/AnimalVarietyPack en Content/Fab bevatten de imports. Onder Content/ExtinctionReborn/Creatures/FaunaA is WalkerFab de gecombineerde versie. Infected is een ongebruikte tussenimport in delen. Geen wijziging van C++ of Blueprints. Saved/FaunaA bevat de bronverwerking, pack.py en viewportbeelden. Back-up in Saved/Backups/BeforeAnimalPack. De ontwikkelkopie heeft dezelfde C++-bron maar een oudere kaart. Overschrijf de hoofdkaart nooit met die kopie.

UnrealBuildTool Development Editor geslaagd, doel al actueel. PIE op de hoofdkaart startte 13 AI-controllers en is gestopt. Saved/Logs/ERPackCheck.log bevat 67 aankomsten in 120 gesimuleerde seconden, waarvan 12 voor het gedeelde raptorprofiel. Rusten en lopen per nieuw model bevestigd.
## Hervatpunt na Fab-import op 12 december 2026

Test eerst rennen en voetcontact onder belasting. Controleer de rechteronderarm en kleding van WalkerFab op vervorming en de grote referentiegrenzen van de PBR-raptor op culling. De kraai loopt en gebruikt een hopclip voor snel bewegen. Vliegen ontbreekt. Crow, PackWolf en Pig gebruiken lokale waarden zonder databaseprofiel. Controleer soortgedrag, voeding en de standaardcapsules van kleine dieren voordat deze modellen definitief worden.

## 13 december 2026 · ER_MainWorld en diergedrag

De hoofdkaart loopt langs X en Y van -800000 tot +800000 cm. De oorspronkelijke 2465 Landscape-componenten blijven behouden. De uitbreiding gebruikt 224 ruimtelijk geladen Static Mesh-actors ER16_* met complexe collision en 27720 aansluitpunten. Content/ExtinctionReborn/World/Outer16 bevat de meshes. De buitenzone beslaat 216,86566 km² van de 256 km². Sculpt werkt alleen op het oude Landscape. Bij wijzigingen aan de buitenrand van dat Landscape moeten de aansluitingen opnieuw gecontroleerd worden.

Er zijn 27 AERCreature-actors. ER_Kraai gebruikt vlieg-, opstijg-, zweef- en landingsclips. ER_Bat blijft vliegen. De nieuwe dieren zijn Elephant, Hippopotamus, Rhinoceros, Zebra, Lion, Lioness, Crocodile en de tweede neushoorn RhinoWalk. Daarnaast zijn RobotDog, Griffon, MountainDragon, Barghest en Centaur geplaatst. RobotOstrich, MechanicalHeron en MotorcycleDog zijn statische modellen. Alle nieuwe soorten hebben lokale instellingen. De oude vier wolven staan er nog. De T. rex-import is opgeslagen als asset.

ERCreature.h en .cpp sturen vliegen en de stilstand van RhinoWalk. ERCreatureAIController.h en .cpp controleren de lokale speler elke 0,22 seconde. Hert, hinde, zebra, vos en varken vluchten binnen 11,5 m. Vijandige dieren en zombies achtervolgen binnen 13,5 m en doen 6 contactschade binnen 1,55 m met zicht op het doel. Bij vertrouwen vanaf 50 vervalt de reactie. ERSurvivalComponent.h en .cpp beperken schade door alle dieren samen tot één treffer per 1,25 seconde. Honger en dorst blijven onafhankelijk.

Back-up onder Saved/Backups/World16Start met merged.txt voor de 241 nieuwe actorbestanden en de aangepaste kraai. World16Test is de afzonderlijke testkopie. De terreinbouwer EROuter16.cpp met meetcode is uitsluitend in die testkopie gecompileerd. De verouderde kaart in Development mag de hoofdkaart niet overschrijven.

De Win64 Development Editor-build slaagde. De testkopie vond grond op 10 m van de vier hoeken en op X 5 km. De hoofdkaart gaf nul Map Check-fouten en waarschuwingen. Play In Editor startte 27 controllers en is afgesloten. Saved/Logs/Main16Final.log bevestigt rennen bij beide herten, vlieghoogtes, landing van de kraai en contactschade zonder runtimefouten. De stilstaande testspeler midden in de groep bereikte na circa 22 spelseconden nul gezondheid.
## 13 december 2026 · Vervolg na de wereldvergroting

De buitenzone gebruikt het standaardmateriaal en heeft nog geen biomen, vegetatie, HLOD-afwerking of wereldwijde diernavigatie. De NavMesh bij de start meet circa 100 × 100 m. Controleer de aansluitnaden te voet en test streaming bij normale snelheid. De botsingstest gebruikte verticale traces. De twee bekende LogAutomationTest-meldingen Condition failed bij het starten van de editor zijn nog aanwezig.

Contactschade heeft geen aparte aanvalsmontages. Test per soort het bereik, de capsules en de balans. De vluchtpatronen gebruiken een thuispunt en eenvoudige obstakelcontrole. RhinoWalk heeft één clip. Controleer huid, accessoires en voetcontact van de nieuwe modellen. De nieuwe profielen staan lokaal op de actors. Controleer later ook multiplayer, momenteel detecteert de AI speler 0.

## 13 december 2026 · Atlas92

ER_MainWorld bevat nu alle 102 gevraagde soorten als werkende prototypes of eerdere modellen. Van de 119 actieve AERCreature-actors zijn 92 nieuwe, nadrukkelijk gestileerde proefmodellen. Deze zijn geen definitieve realistische assets. De overige 27 bevatten varianten en extra soorten. De gebruiker wil uiteindelijk realisme zoals de bestaande wolf. Zie CREATURE_LOCATIONS.md voor vindplaatsen vóór Play.

Onder Content/ExtinctionReborn/Creatures/Atlas92 staan de modellen, skeletten, clips en materialen. De 102 nieuwe externe actorbestanden omvatten 92 wezens en tien bassindelen. De vorige actors zijn behouden. ERCreature.h, ERCreature.cpp en ERCreatureAIController.cpp regelen de lokale zwemroutes, vleugelhoogte en extra vlucht- en achtervolgingsreacties. 59 nieuwe actors bewegen op land, 13 in de lucht en 20 in het transparante proefbassin. De struisvogel en kip blijven op de grond.

Back-up onder Saved/Backups/Before92 inclusief merged.txt. Blender-bronnen en plaatsingsscripts onder Saved/FaunaA met export in Atlas92. World16Test/Saved/Logs/atlasAudit.log bevestigt voor alle 92 na 80 gesimuleerde seconden een mesh, animatie-instantie en minstens 201 cm maximale verplaatsing vanaf de start. Hoofdproject Win64 Editor-build geslaagd. Map Check zonder fouten of waarschuwingen. Play In Editor startte alle 119 controllers. De twee bekende opstartmeldingen Condition failed blijven aanwezig.
## Vervolg Atlas92

De 92 proefmodellen hebben eenvoudige vormen en vlakke kleuren. Vervang ze per soort door anatomisch overtuigende modellen met passende animaties en huid, veren of vacht. Behoud de bestaande ID en AI. De test bevestigt verplaatsing en controleert geen realistisch voetcontact. Het bassin gebruikt begrensde routes zonder echt watersysteem. De dieren staan dicht bij elkaar, delen standaardcapsules en kunnen elkaar kruisen. De alligator kon in de test de stilstaande speler bij de start bereiken. Controleer de spreiding en balans voordat deze opstelling als speelwereld dient.

## 13 december 2026 – PBR01
ER_MainWorld. Vier opgeslagen vervangingen op bestaande posities. ER_Velociraptor gebruikt nu de PBR-raptor, Atlas_DireWolf gebruikt Dire Wolf Lite op schaal 1. Atlas_Stegosaurus en Atlas_Pachycephalosaurus gebruiken twee nieuwe Ferocious Industries-modellen met eigen materialen in Content/ExtinctionReborn/Creatures/PBR01. De oorspronkelijke PBR-raptor en vier wolven zijn niet aangepast. Geen wijzigingen in C++ of Blueprints.
World16Test bind.log 0 fouten en 0 waarschuwingen. pbrgame.log t=40 Stegosaurus 2230 cm, Pachycephalosaurus 2312 cm, DireWolf 2102 cm, alle drie mesh=1 clip=1. Raptor heeft geen afzonderlijke Atlas-meting. Hoofdeditor visueel gecontroleerd via Saved/PBR01/StegoSide.png en PachySide.png. FBX-import meldde ontbrekende smoothing groups. Voetcontact en snelheden nog handmatig te beoordelen. Back-up Saved/Backups/BeforePBR01. Scripts in Saved/PBR01.
89 van de 92 Atlas-proefmodellen resteren inclusief zombies. PBR_KANDIDATEN.csv bevat zoekresultaten, geen goedgekeurde assets. Sketchfab-downloadtest HTTP 401. Controleer herkomst, licentie, anatomie en clips vóór elke volgende vervanging. Het Enterables-standbeeld is nog geen geanimeerde T. rex.

## 13 december 2026 – PBR02 en Size02
ER_MainWorld. Atlas_Hyena (1590, -1450, 96) en Atlas_Tuna (6300, 4350, 495) vervangen door Animated3D Hyena_A1 en GoldenZtuff Tuna Fish. 87 van 92 Atlas-proefmodellen resteren inclusief zombies. Content/ExtinctionReborn/Creatures/PBR02Ready, 21 assets. Zie ASSET_LICENSES.md. Geen gameplaycode, Blueprints of spelersinstellingen gewijzigd. Spelercapsule 192 cm, oogpunt circa 160 cm. Geen bevestigde zichtbare lichaamslengte.
World16Test import04 nul fouten, twee waarschuwingen over parent transforms. bind02 en scale02 nul fouten en waarschuwingen. pbr02game t=40 vóór schaalcorrectie Hyena 2194 cm, Tuna 244 cm, beide mesh=1 clip=1. Daarna 30 bestaande Atlas-acteurs verkleind volgens Saved/PBR01/scale02.py en gemarkeerd Size02. Herladen en gemeten via ms02.py. Hyena verticale bounds 111 cm, tonijn horizontale Y-bounds 145 cm. Dit zijn benaderingen. Hoofdeditor bevestigt Size02 saved 30. Beelden Saved/PBR01/HyenaFixed.png en TunaFixed.png. Back-ups Saved/Backups/BeforePBR02 en BeforeScale02. De grote T. rex-decoratie is niet gewijzigd.
Open punten. Originele Fab-import gaf FBX-fouten, daarom aparte GLB-conversie gebruikt. Geen bevestigde afronding van de automatische Fab-import voor ijsbeer en tonijn. Geen automatische opslag van overige dirty packages. IJsbeerbron mist animaties. Controleer in PIE na schaalwijziging voetcontact, haartransparantie hyena, zwembeweging en collision. Daarna resterende soorten via PBR_KANDIDATEN.csv beoordelen.

## 13 december 2026 – dieren op verzoek verwijderd
Actuele toestand ER_MainWorld gaat vóór alle vorige plaatsingslijsten. Geen geplaatste dieren meer. 106 dierpersonages inclusief de vier wolven, dinosaurussen en dierlijke fantasiefiguren plus drie losse robotdieren verwijderd. 12 zombies en de centaur behouden. Geen wijziging aan C++, assets van de modellen, terrein of bassin. De optionele oude preview via ERWildlife is geen standaardspawn. Geen dieren terugplaatsen zonder nieuwe opdracht.
Testkopie en hoofdeditor bevestigden 109 verwijderingen en nul resterende doelen. 955 van 1064 externe actorbestanden behouden. Verschillen gecontroleerd tegen Saved/Backups/BeforeClearAnimals met removed.json en oorspronkelijke kaart. Historische Forma-modellen blijven beschikbaar in Content/ExtinctionReborn/Creatures/Forma.

## 13 december 2026 – actuele kwaliteitsafspraak
Volg CREATURE_QUALITY.md en CREATURE_QUALITY_102.csv boven oudere plaatsingslijsten. Geen tijdelijke modellen of low-poly creatures in de speelwereld. Laat alle niet-goedgekeurde soorten ontbreken. Behoud de twee statische decoraties SM_trex_highpoly en velociraptor. De opgeslagen ER_MainWorld bevat geen ERCreature, ook geen zombies of centaur meer. Historische plaatsingsnotities zijn achterhaald. Geen creature-assets verwijderd of geïmporteerd.

## H2 – houten fundering in Development
Alleen in de ontwikkelkopie zijn ERFoundation.cpp en ERCharacter.h/.cpp gewijzigd. H start of annuleert het voorbeeld. Enter bevestigt. 300 cm zijde, 520 cm bereik, 80 cm snapping en acht hout zijn voorlopige testwaarden. Negen grondmetingen, overlapcontrole en aftrek na plaatsing. Tijdelijke constructies bestaan alleen gedurende de sessie. Development Editor Win64 UE 5.8 build geslaagd. Test -ERFoundationTest -game -nullrhi geslaagd voor preview, annuleren, houttekort, afstand, overlap, snapping en kosten. H2game.log toont 74 naar 66 hout. Kaartbestand identiek na test. Geen visuele PIE-test, geen multiplayer of opslag van bouwdelen. Volgende stap is handmatige beeldcontrole en het koppelen van bouwdelen aan een geïsoleerd testslot. Niet naar de hoofdversie gesynchroniseerd.

## 13 december 2026 – Tools & Equipment
H1 is actief. De hoofdbron bevat de geteste H1-wijzigingen. H2 blijft uitsluitend als bewaarde proef in Development. Hoofdeditor nog niet herbouwd of herstart. Zie [H1_STATUS.md](H1_STATUS.md).

## 13 december 2026 – tweede H1-build
Huidige hoofdeditor herbouwd en open, PIE gestopt. H1 met 35 recepten, duiklucht, weerinvoer, stationplaatsing en hamerpreview. H2 gepauzeerd. Zie [visuele tests](H1_VISUAL.md).

## 14 december 2026 – hoofdstuk 1
H1 bevat een plaatsbare opslagkist, zeven previewmodellen inclusief de bouwhamer, verlichte 3D-preview, zwemsturing en 18 UI-iconen. De H2-proef blijft in Development. Zie [H1_POLISH.md](H1_POLISH.md).

14 december 2026 – Storage Chest. ERCraftingComponent, ERCraftingWidget en Tests/ERChapterOneTests.cpp onderscheiden ontbrekende werkbank, ingrediënten, gewicht en volle vakken. Recept behouden. Getest in Development met een volle tas en met een vrijkomend touwvak. Back-up in Saved/Backups/ChestMessage.

## 14 december 2026 – opslagkisten
Kisten worden met F6 per speler en kaart bewaard en via F9 geladen. Een plaatsing verbruikt de kit. E opent de kist, L pakt een lege kist terug. Zie [H1_CHESTS.md](H1_CHESTS.md).

## 14 december 2026 – herstartproef
Withdraw vult geschikte stapels aan. Bij te weinig ruimte of draaggewicht blijft de inhoud ongemoeid. Zie [H1_CHESTS.md](H1_CHESTS.md).

## 14 december 2026 – zwemmen en duiken
De zwemproef is uitgevoerd in Development. Geen waterzone opgeslagen in ER_MainWorld. Zie [H1_WATER.md](H1_WATER.md).

## 14 december 2026 – speler
C++ bewegingskeuze getest, beide builds 9/9. Model en zichtbare animaties ontbreken. Twee eerdere opstartmeldingen blijven open. Zie [H1_SURVIVOR.md](H1_SURVIVOR.md).

## 14 december 2026 – richtingskeuze
Beide builds 9/9. PIE uitgevoerd zonder spelersmodel. De twee opstartmeldingen zijn ook in een leeg UE-project gereproduceerd. Zie [H1_SURVIVOR.md](H1_SURVIVOR.md).

## 14 december 2026 – inventory en uitrusting
Actuele waarden bij ontbrekend personage. Verouderde kisttest bijgewerkt, plaatsing en inpakken in PIE bevestigd. Beide builds 9/9. Zie [H1_SURVIVOR.md](H1_SURVIVOR.md).

## 14 december 2026 – itemweergave
Grotere voorvertoning, draaien en scrollen getest in PIE. Beide builds 9/9. Verrekijker nog donker. Zie [H1_VISUAL.md](H1_VISUAL.md).

## 19 december 2026 – alleen Development

### Wereldcontrole
[Wereldrapport en vervolg](../../ChatGPT/ExtinctionReborn/Development/WORLD_V2_AUDIT.md). De hoofdkaart heeft overlappende landschappen en een gat in Landscape4. De herstelversie staat in de ontwikkelkopie. Volledige V2 van 16 × 16 km met Z 400, geen hoogteverschil tussen opgeslagen tegelranden. Alle 80 overige actorbestanden gelijk. Oude landschapslagen zijn gearchiveerd. Beoordeel handmatige verschillen en verwijzingen vóór overdracht. Streamingpieken en de twee bekende opstartmeldingen blijven open.

### Hoofdstuk 1
[Stations, tests en acties](../../ChatGPT/ExtinctionReborn/Development/H1_STATIONS_V2.md). UE 5.8 Development Editor gebouwd. 11/11 regressietests, 35 recepten, negen gereedschappen, vier stations met herstel na herstart en afzonderlijke bestaande opslagkisten. Volgende stap is de smeltoven en de interfacecontrole. Draagbare modellen en karakteranimaties ontbreken. H2 blijft gepauzeerd.


## 20 december 2026 – voortzetting H2 op GitHub
De afzonderlijke branch chatgpt/h2-basebuilding bevat grid-, occupancy- en logische snapshotregels. De bestaande lokale ERFoundation-proef is niet in deze branch beschikbaar. Geen synchronisatie naar de hoofdkaart, H1 of de lokale editor. Standalone tests geslaagd; UE 5.8 compile/PIE nog niet uitgevoerd. Exact hervatpunt en beperkingen: H2_BUILDING_LAYOUT.md, ronde 3.


## 20 december 2026 – H2 ronde 4 op GitHub
Native previewactor en geteste 3D-geometrie toegevoegd op chatgpt/h2-basebuilding. De afzonderlijke lokale funderingsproef is nog niet beschikbaar via GitHub; geen runtime-integratie of mapwijziging. Zie H2_BUILDING_LAYOUT.md ronde 4 voor afmetingen, tests, beperkingen en hervatpunt.


## 20 december 2026 – geïsoleerde H2 ronde 5
De GitHub-branch chatgpt/h2-basebuilding ondersteunt nu dakoccupancy en preview. Snapshot v2 blijft compatibel met roofless v1. Geen daadwerkelijke SaveGame- of runtime-integratie; actuele lokale ERFoundation-bron ontbreekt nog op GitHub. Zie H2_BUILDING_LAYOUT.md ronde 5 voor hervatpunt en beperkingen.


## 20 december 2026 – geïsoleerde H2 ronde 6
De GitHub-branch chatgpt/h2-basebuilding heeft nu native gerichte bouwplaatsingslogica en een optionele editor-only sandbox voor bevestigen/annuleren. Alle zes zelfstandige suites geslaagd. Werkelijke spelerinvoer, terrein, collision, kosten, actorplaatsing en opslag moeten worden gekoppeld na vergelijking van de nog niet gepubliceerde lokale funderingsbron. Zie H2_BUILDING_LAYOUT.md ronde 6.


## 20 december 2026 – geïsoleerde H2 ronde 7
chatgpt/h2-basebuilding bevat nu betaalde logische plaatsing en optionele inventorybridge zonder wijziging van H1-bestanden. Terrein- en obstakelgegevens moeten nog door echte traces worden aangeleverd; sandboxwaarden zijn gesimuleerd. Alle zeven standalone suites geslaagd, UE-tests niet uitgevoerd. Zie H2_BUILDING_LAYOUT.md ronde 7 voor exact vervolg.


## 20 december 2026 – geïsoleerde H2 ronde 8
chatgpt/h2-basebuilding heeft een native world-queryadapter en sandboxoptie voor actuele terrein- en overlapqueries. Acht standalone suites geslaagd, geen UE 5.8 build/PIE. Native queries nog niet geverifieerd, lokale ERFoundation-bron ontbreekt nog op GitHub. Zie H2_BUILDING_LAYOUT.md ronde 8.


## 20 december 2026 – geïsoleerde H2 ronde 9
chatgpt/h2-basebuilding bevat native optionele standalone bouwruntime met staging, logisch debiteren, fysiek constructieactor en opruimingsregels. Negen standalone suites geslaagd; UE 5.8 build/PIE ontbreekt. Geen spelerinput of echte saves. Zie H2_BUILDING_LAYOUT.md ronde 9 voor hervatpunt.

## 20 december 2026 – geïsoleerde H2 ronde 10
chatgpt/h2-basebuilding bevat native opt-in numpad-testbediening, bouwpreview en geïsoleerde layout-save/load voor ER_H2Test_* maps. Tien standalone suites geslaagd; UE 5.8 build/PIE ontbreekt. Geen productie-input, occlusiecontrole of inventoryherstel bij load. Zie H2_BUILDING_LAYOUT.md ronde 10.

## 20 december 2026 – geïsoleerde H2 ronde 11
chatgpt/h2-basebuilding bevat native testdeurpanelen, zichtlijncontrole, optionele gesloten-deurrecords en nederzettingsanalyse; materiaalupgrades Wood/Stone/Metal alleen pure testlogica. Twaalf standalone suites geslaagd, UE 5.8 build/PIE ontbreekt. Zie H2_BUILDING_LAYOUT.md ronde 11.

## 20 december 2026 – geïsoleerde H2 ronde 12
chatgpt/h2-basebuilding bevat native test-upgrades voor bestaande Stone/Metal, hekken en poorten, afzonderlijke materiaalniveaus en v3 save-layout. Veertien standalone suites geslaagd. Alle runtimeacties zijn beperkt tot ER_H2Test_*; UE-build/PIE ontbreekt. Zie H2_ACCEPTANCE.md en H2_BUILDING_LAYOUT.md ronde 12.

## 20 december 2026 – geïsoleerde H2 ronde 13
chatgpt/h2-basebuilding bevat native testmeubels, grondstoffenkisten, lege-meubelrecords en voorgestelde zon/lichtnetwerken. Zestien zelfstandige suites geslaagd. Native runtime nog niet UE-geverifieerd. H1 en hoofdwereld ongewijzigd.

## 20 december 2026 – geïsoleerde H2 ronde 14
chatgpt/h2-basebuilding bevat native traptestprototypes naar aangrenzende dakvloer. Zeventien zelfstandige suites geslaagd; UE 5.8 build/PIE ontbreekt. Geen volwaardig meerlaagssysteem.

## 20 december 2026 – geïsoleerde H2 ronde 15
chatgpt/h2-basebuilding bevat native testbruggen, virtuele water-/plantbaknetwerken, tweede bouwlaag en v6 testopslag. Twintig standalone suites geslaagd. UE 5.8 nog niet beschikbaar, geen native build/playtest. H1 en hoofdwereld behouden.

## 20 december 2026 – geïsoleerde H2 ronde 16
Native opt-in testportemonnee, v7 testopslag met kistinhoud en A/B checkpoints, en een read-only Slate-bedieningspaneel toegevoegd. 22 zelfstandige C++17-suites geslaagd. UE-build en lokale speeltest blijven open; H1/main/wereld/assets niet gewijzigd.

## 21 december 2026 – geïsoleerde H2 ronde 17
Deuren op de onderste en bovenste bouwlaag hebben gescheiden standen; test-save v8 bewaart bovenste deurpanelen. 23 zelfstandige C++17-suites geslaagd. Native build, speeltest en definitieve modellen ontbreken.

## 21 december 2026 – geïsoleerde H2 ronde 18
Bovenste wanden, raam-/deurframes en daken ondersteunen nu de bestaande Wood/Stone/Metal test-economie, geometrie en v9 test-save. Virtuele vloeren blijven de bestaande onderste daken. 24 zelfstandige C++17-suites geslaagd. Unreal en definitieve visuals ontbreken.

## 21 december 2026 – geïsoleerde H2 ronde 19
Kist, tafel en bed op bovenverdieping, afzonderlijke voorraad en v10 testopslag toegevoegd. 25 zelfstandige C++17-suites geslaagd. UE-native build en speelsessie blijven open.

## 21 december 2026 – geïsoleerde H2 ronde 20
Native shelter-zoneanalyse voor twee verdiepingen toegevoegd: overdekte zones, openingen, gesloten deuren, bedden en visueel testoverzicht. 26 zelfstandige C++17-suites geslaagd. UE-build en speeltest open.

## 21 december 2026 – geïsoleerde H2 ronde 21
Abstract generatorprototype met begrensde reserve, staged betaling, handmatige energiepuls, zonneprioriteit en v11 testopslag. 27 zelfstandige C++17-suites geslaagd. Native build en speeltest open.

## 21 december 2026 – geïsoleerde H2 ronde 22
Opt-in expliciete nutsverbindingen, staged aanleg/verwijdering, gescheiden utiliteitsgroepen, debugweergave en v12 testopslag. 28 zelfstandige C++17-suites geslaagd. UE-build en speeltest open.

## 21 december 2026 – geïsoleerde H2 ronde 23
Opt-in nederzettingsclaims met twee lokale testidentiteiten, bouw-/interactiecontrole en v13 testopslag toegevoegd. 29 zelfstandige C++17-suites geslaagd. Werkelijke Unreal-build en speeltest open.

## 21 december 2026 – geïsoleerde H2 ronde 24
Originele procedurele architectuurdetails voor Wood/Stone/Metal met afzonderlijke niet-colliding instancing, detailbudget en Blender-previewrecept. 30 zelfstandige C++17-suites geslaagd. Werkelijke UE-build/rendering blijft open.

## 21 december 2026 – geïsoleerde H2 ronde 25
Meubelaccenten (beide verdiepingen), brug-/trapdetails en zichtbare abstracte conduitmarkeringen toegevoegd boven de bestaande collision-geometrie. Geen wijziging aan saveformaat v13, kosten, inventaris, H1, map of assets. 31 zelfstandige C++17-suites geslaagd. Eerstvolgende taak: lokale UE-build en het gehele H2-acceptatieplan met huidige H1-ontwikkelkopie uitvoeren; zie H2_ACCEPTANCE.md.

## 21 december 2026 – geïsoleerde H2 ronde 26
Optionele gescheiden stroom- en waternetwerken op grondfunderingen met onafhankelijke verbindingen, betaling, analyse en zichtmarkeringen. Automatisch en gedeeld expliciet gedrag blijven beschikbaar. Test-save v14, aparte Split-slots, oudere v1-v13 compatibel in de oude modi. UE-build en speeltest open. Volgende: lokale UE5.8-validatie plus de open productie- en masterlijstonderdelen in H2_ACCEPTANCE.md. H1 en hoofdwereld behouden.

## 21 december 2026 – geïsoleerde H2 ronde 27
Bouwbare compacte kasmodule met eigen frame-/afdekgeometrie, daglicht, 6 in-game watereenheden per groeipuls en virtuele oogst; grondfundering zonder dak verplicht. Afgeleide dierenverblijfanalyse van onoverdekte funderingen, omheining, gesloten poorten en vrije tegels. Geen dieren geplaatst. Test-save v15 en 34 zelfstandige C++17-suites geslaagd. Werkelijke UE-build/rendering, native save/restart, productie-integratie en resterende havens/modernbouw blijven open; zie H2_ACCEPTANCE.md.

## 27 december 2026 – taakverdeling en geïsoleerde H2 ronde 28
Codex: H1, personage, animaties, inventory, gereedschappen, visuele effecten en Unreal-tests. Claude: C++-codecontrole, optimalisatie en bugonderzoek. Antigravity: wereldontwikkeling, landschap, vegetatie, rivieren en biomen. ChatGPT: H2, basebuilding, architectuur en GitHub-coördinatie. Werk in eigen branches, behoud elkaars wijzigingen, overleg bij grensoverschrijdende aanpassingen. Houten steigerprototype met vier bankoriëntaties, 16 Wood, opt-in editor-geconfigureerde testwatertegels, exacte éénbanksteun, bestaande clearance- en claimcontroles, detailgeometrie en v16 opslag. 35 zelfstandige suites geslaagd. Werkelijke UE-build/rendering/save-restart, echt water/oevers/vaartuigen, moderne bouwassets en productie-integratie blijven open; zie H2_ACCEPTANCE.md.
## 19 december 2026 – GitHub H1 herstelvoorstel
In aparte branch: ERGathering.cpp gebruikt StationAvailable voor reparatiekorting, consistent met crafting; draagbaar station blijft werken en een geplaatst station buiten bereik hoort geen korting te geven. ERGatheringTests.cpp breidt de bestaande Gathering-test uit voor het ontbreken en bezit van een station. UpdateAndPlay.bat en Tools/UpdateAndPlay.ps1 met beperkt manifest controleren oude blob-hashes, maken bronback-up, bouwen UE 5.8 en openen editor uitsluitend na succesvolle build. Alleen statisch beoordeeld; Windows-uitvoering, build, regressietests en PIE nog niet uitgevoerd. De nieuwere lokale Development-versie is niet toegankelijk via deze repository; bij verschillende bronbestanden niet overschrijven. Hervat met lokale bronvergelijking, compilatie en reparatietest (draagbaar, dichtbij, buiten bereik), vervolgens smeltoven en interface volgens H1_STATIONS_V2.md.


## 19 december 2026 – GitHub H1: 3D-inspectie
Gebruiker toont PIE met inventory en hoofdkaart met schaakbordmateriaal. Dit bevestigt de geopende UI, niet de nieuwste build; map en Content blijven lokaal. EREquipmentView maakt afzonderlijke scene-captures voor personage en item (768×768), posevolgende scene-capture-only weergave van aanwezige skeletmesh en kleding, eigen belichting en tweede itemlicht. Volledig kader via acht wereldbounds-hoeken. ERCharacterPreviewWidget houdt vitals zichtbaar en ververst het karakter maximaal viermaal per seconde als inventory open is; draaibeweging boven de preview. Geen tijdelijke mesh of nieuwe asset geïmporteerd. ERItemDetailsWidget toont reparatiekosten via StationAvailable. Nieuwe InspectionFit-automatiseringstest toegevoegd; onafhankelijke rekencontrole 768 hoekgevallen geslaagd, geen UE-compilatie of grafische test uitgevoerd. SK_Survivor, SK_Arms, compatibele clips en kleding ontbreken volgens bestaande documentatie; visuele acceptatie vereist lokale assets en een herbouw van de GitHub-kopie. Hervat met test van afzonderlijke item- en personagepreview, inventory status, draaien, sluiten en heropenen. Meet framebelasting en bevestig dat previewonderdelen niet zichtbaar zijn in de echte wereld. H2 gepauzeerd; geen wijziging aan kaart, configuratie of savegames.

## 19 december 2026 – H1: Windows-buildcorrectie 3D-preview
De lokale build van de GitHub-kopie op commit ea4a8d2 faalde: EREquipmentView.cpp vereist de bijbehorende header als eerste include en ERCharacterPreviewWidget.cpp kreeg C2248 bij IsInventoryOpen (private). EREquipmentView.h staat nu eenmaal en als eerste include; de bestaande const-query IsInventoryOpen is publiek gemaakt zonder wijziging van de implementatie of Blueprint-exposure. Dubbele render-target-include van de widget verwijderd. UpdateManifest bijgewerkt inclusief ERCharacter.h. Geen wijzigingen aan wereld, assets of saves. Correcties statisch gecontroleerd; nieuwe Windows-build, automatiseringstests en PIE nog niet uitgevoerd. Volgende handeling: pull van chatgpt/h1-safe-update, Editor Win64 Development-build van de GitHub-kopie en daarna 3D-preview en reparatie testen.

## 19 december 2026 – Windows-build en visuele acceptatie
GitHub-kopie op commit be625e6: gebruiker toont Result: Succeeded (18,97 s; module gecompileerd en gelinkt). PIE ER_MainWorld start, bestaande wereldobjecten, HUD, dalende survivalwaarden, inventory en vervaardigde Stone Pickaxe zichtbaar in de interface. De nieuwe melding '3D character model unavailable' is zichtbaar: de personagepreview heeft geen geladen skeletmesh; gebruiksmodel, armen en itempreview zijn nog niet visueel bevestigd. De gebruiker meldt onzichtbare gameplaymodellen. De kaart toont schaakbordmateriaal. Git-tree gecontroleerd: geen Content-bestanden; Content/ wordt genegeerd. Geen assets of wereld aangepast. Volgende actie: lokale Equipment-map inventariseren (SK_Survivor, SK_Arms, SM_StonePickaxe en bestaande goedgekeurde modellen), daarna geschikte assets koppelen en in PIE testen. Geen claim dat H1 visueel af is.

## 19 december 2026 – modulair personage
Lokale inventaris via gebruikersscreenshot bevestigt zeven Equipment-uassets (verrekijker, bouwhamer, zaklamp, metalen bijl, schep, kist, laarzen), maar geen SK_Survivor, SK_Arms, SM_StonePickaxe of animaties op het verwachte directe pad. Eigen personageconcept gemaakt buiten de repository; geen persoonlijke foto's of afgeleide afbeelding toegevoegd. Native C++-keuzelogica voor Hair, Beard en Brows (acht genummerde varianten per categorie), alleen bij aangetroffen USkeletalMesh met hetzelfde skeleton als SK_Survivor. Base verwijdert slechts het aanvullende onderdeel. Bestaande Outfit-koppeling met LeaderPose en afzonderlijke scene-capture hergebruikt. Drie inventoryknoppen alleen zichtbaar bij compatibele assets; keuzes zijn lokaal voor de speelsessie, nog geen save/load, kleur of multiplayer. Toegevoegde test AppearanceChoices voor namen, grenzen en cyclus; nog niet uitgevoerd met Unreal. Geen model geïmporteerd en geen visuele verbetering claimen tot mesh en animaties aanwezig zijn. Zie H1_CHARACTER_ASSETS.md. Volgende actie: echt gekleed skeletmodel importeren en compatibele onderdelen voorbereiden, compileer en test in GitHub-kopie. H2 blijft gepauzeerd.

## 19 december 2026 – H1: smeltoven en wachtrij
In de bestaande GitHub-broncode werd werktijd afgeteld terwijl brandstof, ingrediënten, ruimte of het vereiste station niet aanwezig waren; daarna viel de wachtrij terug op een halve seconde. Advance pauzeert nu zonder tijdverlies of verbruik bij ontbrekende voorwaarden; hervatten vereist de resterende werktijd. Grote tijdstappen gebruiken de eigen snelheid van iedere opdracht. Describe toont de concrete pauzereden voor de actieve opdracht, onafhankelijk van een andere geselecteerde recipe. Processing-regressietest uitgebreid met brandstofverlies, herstart, stationverlies, exact materiaalverbruik en lege wachtrij. Broncode en testverwachtingen gecontroleerd, UE-build en tests nog niet uitgevoerd. Geen assets, wereld of saveformaat veranderd. Volgende stap: Windows Editor-build en regressietests; echte personage- en stationsassets blijven open. H2 blijft gepauzeerd.

## 19 december 2026 – lokale build- en testprocedure
Nieuwe BuildAndCheck.bat in de GitHub-root controleert de aparte checkout, Content en het opgegeven UE-pad, stopt wanneer editorprocessen actief zijn of procescontrole faalt, inventariseert verwachte H1-assetbestanden, bouwt Editor en start de ExtinctionReborn automation suite met NullRHI. Rapport per run in Saved/ERChecks. Geen PowerShell-policywijziging, procesbeëindiging, git pull, bronkopie of verwijdering van saves. Positieve status vereist proces-exitcode, vers JSON-rapport, succesvolle testafsluitregel en elf verwachte testnamen met Success. Statische controle op labels, veiligheidsbeperkingen en alle elf testnamen uitgevoerd; geen Windows-uitvoering, compile of visuele test mogelijk in deze omgeving. Volgende stap: gebruiker voert deze batch eenmaal uit op de GitHub-kopie en deelt het resultaat; vervolgens fouten en ontbrekende 3D-assets gericht herstellen. H1 blijft open; hoofdversie ongewijzigd.
