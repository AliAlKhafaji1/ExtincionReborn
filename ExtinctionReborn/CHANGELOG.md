# Wijzigingen

## 12 december 2026

- Eerdere nulmeting, AI-routes, rust, animatiekoppeling en Dire Wolf Lite in ER_MainWorld. Zie PROJECT_CONTEXT.md voor de historische tests.
- Werkafspraken, ontwerp, roadmap, voortgang, bekende problemen, licenties en wijzigingslog toegevoegd. Ontwikkelkopie gemaakt voor afzonderlijke builds.
- H4 — ERCrowdManager en DefaultEngine.ini regelen de opruiming bij afsluiten. ERWolfAnimInstance, ERCreature.cpp en AnimationCore in ExtinctionReborn.Build.cs verzorgen C++-posemenging, terreinmetingen en Two Bone IK met begrensde voetverankering.
- H1 — ERGathering, ERInventoryComponent, ERCharacter, ERResourceNode, ERHUD en ERItemDetailsWidget verzorgen opbrengst, slijtage en reparaties. ERCraftingComponent, ERCraftingWidget, ERInventoryWidget en ERSurvivalComponent ondersteunen twee nieuwe recepten en uitrusting. ERInventorySlotWidget reserveert ruimte voor aantallen.
- Nieuwe C++-tests in Source/ExtinctionReborn/Tests/ERGatheringTests.cpp. Geen asset- of levelwijzigingen in deze fase.


## Masterlijst ronde 1

- ERCreatureDatabase.h/.cpp breiden de catalogus met 87 profielen uit. ERCreature.h/.cpp, ERCreatureAIController.cpp en ERGameMode.h/.cpp delen de routeplanning met drie tijdelijke soorten.
- ERProgression.h/.cpp en ERCharacter.h/.cpp voegen voeding, vocht, vertrouwen, XP en invoer toe.
- ERPlayerSave.h/.cpp en ERInventoryComponent.h verzorgen lokale speleropslag en het herstellen van uitrusting.
- Tests/ERMasterTests.cpp controleert profielen, verzorging, progressie, savevalidatie en serialisatie. ERGameMode bevat een aparte proef via -ERCheckSave met een uniek testslot.

## Diermodellen ronde A

- ERGameMode.cpp koppelt Stag, Raptor en Walker aan de K-proef, met een startpositie op de NavMesh voor de speler indien mogelijk. Bij een ongeschikte positie blijft plaatsing bij een wolf beschikbaar. Het blokmodel is alleen een terugvaloptie.
- ERCreature.cpp gebruikt de C++-animatieproxy voor alle drie de proefmodellen en beperkt de snelheid bij routevolging. ERWolfAnimInstance.cpp mengt de nieuwe clips met een pasfase op basis van afstand. Alleen de wolf gebruikt zijn bestaande poot-IK.
- 46 nieuwe assets onder Content/ExtinctionReborn/Creatures/FaunaA. Originele Blender-generator, bronbestanden en Unreal-importscripts in Saved/FaunaA. Er is geen level gewijzigd.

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
C++ uitgebreid met bronnen, gereedschap, inventaris, uitrusting, opslag, crafting en tests. Geen level- of assetwijzigingen. Zie [H1_STATUS.md](H1_STATUS.md).

## 13 december 2026 – tweede H1-build
H1 tweede ronde met tien bronbestanden en Poly Haven-hamer. Hoofdproject opnieuw gebouwd en getest. Zie [visuele tests](H1_VISUAL.md).

## 14 december 2026 – hoofdstuk 1
Tien C++-bestanden en 51 Unreal-assets voor H1 bijgewerkt of toegevoegd. Geen aanpassing aan opgeslagen kaart of dinosaurussen. Zie [H1_POLISH.md](H1_POLISH.md).

14 december 2026 – Storage Chest. ERCraftingComponent, ERCraftingWidget en Tests/ERChapterOneTests.cpp onderscheiden ontbrekende werkbank, ingrediënten, gewicht en volle vakken. Recept behouden. Getest in Development met een volle tas en met een vrijkomend touwvak. Back-up in Saved/Backups/ChestMessage.

## 14 december 2026 – opslagkisten
Afzonderlijke plaatsingen en opslag toegevoegd met compatibiliteit voor Stored uit oudere saves. Zie [H1_CHESTS.md](H1_CHESTS.md).

## 14 december 2026 – herstartproef
Stapeloverdracht en foutmeldingen verbeterd, ChestWorld-tests uitgebreid. Zie [H1_CHESTS.md](H1_CHESTS.md).

## 14 december 2026 – zwemmen en duiken
Zwemremming, drijfvermogen, camera, zuurstofmeter, menuwaarschuwing en tests bijgewerkt. Zie [H1_WATER.md](H1_WATER.md).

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

## 31 december 2026 – sfeer en begroeiing (Claude)
- Tools/claude_wereld.py: editorscript voor zon, lucht, wolken, mist en het verspreiden van geselecteerde objecten. Slaat niets op.
- Alleen met een nagebootste unreal-module doorlopen. Niet in Unreal getest.
- Volgende stap: in ER_MainWorld draaien na een back-up en met Antigravity afstemmen.
- Tools/claude_vervang.py: vervangt een model op alle plekken door een geselecteerd nieuw model (bedoeld voor CC0-modellen van Poly Haven). Niet in Unreal getest.
- Tools/claude_landschap.py: maakt M_Claude_Landschap (gras, rots, zand, sneeuw op helling en hoogte), koppelt het aan de geladen landschappen en meldt meerdere landschappen. Niet in Unreal getest.

## 20 december 2026 – H2 ronde 3 (afzonderlijke branch)
- ERBuildingOccupancy.h: versieerbare deterministische snapshot en transactioneel herstel van funderingen en canonieke muurslots, met validatie.
- ERBuildingSnapshotTests.cpp en Tools/H2SnapshotTests.cpp: regressie- en hersteltests. Drie standalone H2-suites geslaagd; geen Unreal-build of PIE. Geen wijziging aan H1, kaart, assets of echte saves. Zie H2_BUILDING_LAYOUT.md.


## 20 december 2026 – H2 ronde 4 (afzonderlijke branch)
- ERBuildingGeometry.h, ERH2StructurePreview.h/.cpp, ERBuildingGeometryTests.cpp en Tools/H2GeometryTests.cpp: gevalideerde 3D-boxweergave en optionele native editor-preview van een testhuis, met openingen en optionele OBJ-export. Vier standalone testsuites geslaagd, geen UE-build of PIE. Geen H1-, map-, asset- of savewijziging.


## 20 december 2026 – H2 ronde 5 (afzonderlijke branch)
- ERBuildingOccupancy.h: dakslots, steun- en verwijderregels, snapshot v2 met compatibele v1-migratie. ERBuildingGeometry.h en ERH2StructurePreview: vier platte dakpanelen met zichtbaarheidsschakelaar. Tests/ERBuildingRoofTests.cpp en Tools/H2RoofTests.cpp plus bijgewerkte snapshot- en geometrietests. Vijf standalone suites geslaagd; geen Unreal-build of PIE.


## 20 december 2026 – H2 ronde 6
- ERBuildingPlacement.h, ERH2PlacementSandbox.h/.cpp, Tests/ERBuildingPlacementTests.cpp en Tools/H2PlacementTests.cpp: getypeerde plaatsingscommando's, bereik, snapping, preview, confirm, annuleren en optionele editor-sandbox. Zes standalone suites geslaagd. Unreal-build en editorproef nog niet uitgevoerd.


## 20 december 2026 – H2 ronde 7 (afzonderlijke branch)
- ERBuildingTransaction.h, ERH2InventoryBridge.h/.cpp, editor-sandbox en tests: voorlopige houtkosten, blokkade-/terreingegevensvalidatie, transactionele logische plaatsing en gesimuleerd budget. Alle zeven zelfstandige suites geslaagd. Unreal-build, echte traces en gameplay-integratie nog niet uitgevoerd.


## 20 december 2026 – H2 ronde 8
- ERBuildingWorldQueries.h, ERH2WorldQueryBridge.h/.cpp, sandbox en tests: native grondtraces en overlapquerybroncode, exacte querygeometrie, optionele wereldchecks. Acht zelfstandige suites geslaagd; Unreal-build en werkelijke wereldqueries nog niet uitgevoerd.


## 20 december 2026 – H2 ronde 9
- ERBuildingStaging.h, ERH2PhysicalStructure.h/.cpp, ERH2BuildRuntime.h/.cpp, inventorybridge en tests: transactionele staging en native fysieke testconstructie. Negen standalone suites geslaagd. UE-collision/publicatie en gameplay nog niet getest.

## 20 december 2026 – H2 ronde 10
- ERBuildingAim.h, ERBuildingRestore.h, ERH2TestDriver.h/.cpp, ERH2TestSave.h/.cpp, ERH2BuildRuntime.h/.cpp en tests: projectie, preview, testinvoer, begrensde en gevalideerde geïsoleerde layoutopslag. Tien standalone suites geslaagd; UE-build en speeltest niet uitgevoerd. Geen productie-save of echte assets.

## 20 december 2026 – H2 ronde 11
- ERBuildingDoors.h, ERBuildingSettlement.h, ERBuildingUpgrades.h, testdriver/runtime, physical structure, test-save, tests en reproduceerbaar testscript: deurpanelen, zichtlijn, groepsanalyse, voorlopige materiaalupgrade-regels. Twaalf standalone suites geslaagd. Werkelijke UE-build, gameplay-upgrades en definitieve opslag ontbreken.

## 20 december 2026 – H2 ronde 12
- Materiaalupgrade-adapter, staged debits, tier-geometrie, save records, hekken/poorten, roof support, v3 migratie en testinput. Veertien zelfstandige C++17-suites geslaagd. Unreal-build en speeltests niet uitgevoerd; geen definitieve assets.

## 20 december 2026 – H2 ronde 13
- Meubels, testkisten, transactionele grondstoffenoverdracht, v4 test-save, zonnepaneel-/lampnetwerk, watercapaciteit- en plantbakprototype, testbediening. Zestien standalone suites geslaagd; UE en echte gameplay/persistentie niet geverifieerd.

## 20 december 2026 – H2 ronde 14
- Vier traprichtingen, daklandingondersteuning, geometrie en testinvoer, testdekking. Zeventien zelfstandige suites geslaagd; UE-looptest niet uitgevoerd.

## 20 december 2026 – H2 ronde 15
- Bruggen, virtuele water-/gewassimulatie, tweede bouwlaag, v6 save-records en regressietests. Twintig zelfstandige suites geslaagd; UE en productie-integratie niet uitgevoerd.

## 20 december 2026 – H2 ronde 16
- Opt-in testwallet, begrensde voorraad, v7 snapshots inclusief kistinhoud en A/B checkpointrotatie. Native read-only F1 Slate-bedieningspaneel. 22 zelfstandige suites geslaagd; UE-validatie ontbreekt.

## 21 december 2026 – H2 ronde 17
- Afzonderlijke upper-doorstand, clearance en staged publish; v8 records en v1–v7 leescompatibiliteit. 23 zelfstandige suites geslaagd. UE-build en speeltest open.

## 21 december 2026 – H2 ronde 18
- Upper material-tier progression, staged payment, panel material participation, v9 save/load records and independent regression suite. 24 zelfstandige suites geslaagd; UE-validatie open.

## 21 december 2026 – H2 ronde 19
- Upper chest/table/bed placement, preview, stock transfer, landing protection and v10 migration. 25 zelfstandige suites geslaagd; UE-validatie open.

## 21 december 2026 – H2 ronde 20
- Roofed shelter zones on both levels, door-aware openings, furnishing counts, debug overlay and native test. 26 zelfstandige suites geslaagd; UE-validatie open.

## 21 december 2026 – H2 ronde 21
- Abstract ground generator, staged charge, demand-driven manual consumption, solar priority and v11 save rules. 27 zelfstandige suites geslaagd; UE-validatie open.

## 21 december 2026 – H2 ronde 22
- Optional explicit conduit graph, staged link costs, support guard, shared power/water network, debug lines and v12 records. 28 zelfstandige suites geslaagd; UE-validatie open.

## 21 december 2026 – H2 ronde 23
- Opt-in local settlement claims, two test identities, request guards, overview and v13 records. 29 zelfstandige suites geslaagd; UE-validatie open.

## 21 december 2026 – H2 ronde 24
- Material-specific procedural facade/deck details, non-colliding instance components, configurable accents, detail budget, Blender preview recipes. 30 zelfstandige suites geslaagd; UE-validatie open.

## 21 december 2026 – H2 ronde 25
- Original non-colliding furnishing accents on both storeys, bridge/stair surfaces and persistent markers for explicit abstract utility links. Shared architectural detail budget and fallback; no schema or gameplay changes. 31 standalone C++17 suites passed under UBSan. Added native test, not executed. Updated local acceptance and remaining-scope checklist.

## 21 december 2026 – H2 ronde 26
- Independent opt-in power and water connectivity, channel-specific staged costs/removal/support validation, isolated pulses, non-colliding channel markings and UI selection. v14 test-save with separate slot namespace and backward compatibility for shared/auto modes. 32 portable suites passed under UBSan; native save test added to existing suite, not run.

## 21 december 2026 – H2 ronde 27
- Ground greenhouse module, independent cover instance material, daylight-dependent abstract water/growth/virtual harvest, v15 save compatibility. Derived outdoor pen planning with enclosure, gates, free tile counts and overview debug boxes. 34 portable suites passed under UBSan. Native facility/save tests added, not executed. No world/creature/asset changes.

## 27 december 2026 – H2 ronde 28
- Four oriented one-bank wood dock modules with explicit opt-in test-water cells, staged 16 Wood cost, clearance/claim/support checks, decorative deck planks, F10 selection and read-only settlement count. Appended furniture kinds in v16 isolated saves; older records readable, old schemas cannot contain docks. 35 portable C++17 suites passed under UBSan; native save-record test extended, not run. Preserved newer H2 test-driver/runtime changes and untouched H1 inventory/equipment and world/creature/assets.
## 27 december 2026 – voedsel en bederf (Claude)
- Voedselstapels met verschillende leeftijd gaan samen; het bederf wordt gemiddeld naar aantal. Bedorven en vers blijven gescheiden.
- Eten, koken, verzorging en RemoveItem gebruiken alleen niet-bedorven voorraad, oudste eerst.
- Bij terughalen uit een kist en oprapen van de grond blijft het bederf behouden.
- Nieuwe test: Tests/ERSpoilageTests.cpp. Niet gecompileerd en niet in Unreal getest.
- Volgende stap: Development Editor bouwen en de tests onder ExtinctionReborn.Inventory draaien.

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

## 31 december 2026 – alles samengevoegd (Claude)
- Branch claude/alles-samen: H1, H1-preview, H2, voedselfix, editorscripts en het nieuwsontwerp samengevoegd. In documenten zijn bij botsingen beide versies behouden.
- Niet gecompileerd en niet in Unreal getest. main is niet met deze samenvoeging bijgewerkt.
