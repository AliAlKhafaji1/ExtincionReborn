# Voortgang — 12 december 2026

## Getest vóór deze fase

- Win64 Development game en editor bouwden succesvol. PIE bevestigde spawn, HUD, camerawissel, openen en sluiten van de rugzak, startitems, twee hotbarsnelkoppelingen, eten, drinken en vijf recepten.
- H4 heeft één zichtbare wolf. Simulate liet beweging zien. De vorige 1800 s proef registreerde 97 aankomsten, 16 rustmomenten en drie geactiveerde renlussen. Dit is de nulmeting.
- H1 heeft inventaris, crafting en uitrustingsweergave. H3 heeft een World Partition-testwereld. H5 heeft survivalwaarden. H2 en H6–H8 zijn niet als geïntegreerde systemen gevalideerd. Er is geen aangetoonde verpakte V1.0.

## Actieve fase

Back-up van broncode, configuratie, descriptor en projectcontext in Saved/Backups/BeforeLocomotion_20261212. Afzonderlijke ontwikkelkopie in Documents/ChatGPT/ExtinctionReborn/Development. De oorspronkelijke Unreal-projectmap is de hoofdversie.

| Fase | Bewijs | Open |
| --- | --- | --- |
| H4 navigatie | 240 s zonder beeld, 11 aankomsten, opruiming gelogd, geen RecastNavMesh-waarschuwing | Normale streaming en meerdere agents |
| H4 animatie | Eerste proef met 7201 pose-evaluaties. Langere proef van 1800 s op 30 stappen/s, 97 aankomsten, 19 rustmomenten, 683 frames met gedeeltelijk loopgewicht en 9 met gedeeltelijk rengewicht | Visuele beoordeling op ongelijk terrein |
| H4 IK | Saved/Logs/ERWolfStance.log, laatste meetblok bij 72500 contacten. Horizontale afstand tot hetzelfde anker gemiddeld 0,545 cm voor correctie en 0,112 cm erna | Geen vergelijking van volledige video's of aparte hellingtest |
| H1 gereedschap | ExtinctionReborn.Inventory.Gathering geslaagd. Inclusief eerste vijf recepten, tekort, slijtage, reparatie, beperkte voorraad en volle inventaris | Live-invoer bij alle nodes |
| H1 uitrusting | ExtinctionReborn.Inventory.Equipment geslaagd. Inclusief beide nieuwe recepten, uitbreiding, afleggen onder ruimtegebrek en behoud van gereedschapsslijtage | Sprintverbruik meten, eigen iconen en meshes |

De twee tests staan in Saved/Logs/ERInventoryTests.log. Voor IK-diagnostiek in een losse testsessie dienen -ERTestPaws en -LogCmds="LogTemp VeryVerbose". De eerste vlag forceert pose-evaluatie zonder rendering. Gebruik die alleen voor tests.

## Integratie in de hoofdversie

Op 12 december zijn 21 bron- en buildbestanden en Config/DefaultEngine.ini overgenomen na vergelijking met de back-up. Beide Win64 Development-builds (ExtinctionRebornEditor en ExtinctionReborn) zijn geslaagd. Na herstart reageerde MCP weer. In ER_MainWorld startte PIE de wolf-AI en ruimde de wereld na circa 95 seconden op zonder de eerdere RecastNavMesh-waarschuwing. MCP bevestigde dat PIE uit was. Zie Saved/Logs/ERMainPIE_20261212.txt voor het logfragment inclusief de twee eerdere opstartfouten en de tijdelijk verlopen MCP-sessie. Dit was geen visuele beoordeling van alle passen.

## Eerstvolgende taak

Controleer eerst via MCP of de gebruiker speelt. Test in de ontwikkelkopie op een afzonderlijk testterrein de wolf bij een smalle doorgang en een helling. Meet de doorgang bij de huidige capsule en NavMesh, controleer visueel pootcontact bij bochten en stem pas daarna de agentafmetingen af. Herhaal de route- en afsluitproef. Test vervolgens in H1 de invoer R, B en J, slotweergave en het sprintverbruik met en zonder laarzen. Ga daarna verder met unieke item-ID’s en zichtbare uitrusting.

## Masterlijst ronde 1 — ontwikkelkopie

Back-up BeforeMasterList_20261212. Editorbuild geslaagd. Equipment, Gathering en ProfilesAndCare geslaagd in ERMaster.log. De Python-toolsets gaven bij opstarten fouten. Herhaal met -DisablePython. Volgende stap is een tijdelijke groep van drie soorten op de NavMesh testen. De eerdere hellingtest blijft open en blokkeert geen andere ontwikkeling.

Tweede editorbuild geslaagd. ERWildlife.log, 300 s in ER_MainWorld op 30 stappen/s zonder rendering. K of -ERWildlife in Development activeert drie tijdelijke blokmodellen. Bij -ERWildlife bereikten Deer 16, Velociraptor 19, ZombieWalker 11 en Wolf 17 doelen. K zelf en de modellen zijn nog niet visueel beoordeeld. Back-up MasterPhase2 bevat de code. Volgende taak is een lokale spelerssave met terugvalkopie.

Derde editorbuild na correctie van een macro in de test geslaagd. ERMasterFinal.log zonder Python toont vier successen voor Equipment, Gathering, ProfilesAndCare en Save. ERCheckSave.log bevestigt opslag en herstel van locatie, houtvoorraad, rugzak, XP en dorst met een uniek testslot. Niet getest zijn de invoertoetsen, het terugvallen op de vorige save en het laden in een andere World Partition-cel.

15 C++-bestanden en 9 documenten zijn na hashcontrole van de back-up naar de hoofdversie gekopieerd. Win64 Development game geslaagd. Editor was opgeslagen en inactief voor de toegestane herstart. Volgende controle is K in PIE en correcte opruiming bij stoppen. Testlogs ERMasterFinal.log, ERWildlife.log en ERCheckSave.log staan in Saved/Logs van beide projecten.

## Hoofdversie na herstart en exact hervatpunt

Win64 Development Editor en Game geslaagd. De hoofdeditor is heropend met de nieuwe module. PIE in ER_MainWorld startte de wolf. Na klikken in het speelvenster activeerde K de drie extra AI-controllers en bevestigde de log 3/3 spawns. P toonde Level 1 en 0 XP. De drie silhouetten waren buiten beeld. PIE gestopt zonder nieuwe navigatiefout. Zie Saved/Logs/ERMasterPIE_20261212.txt. De twee bekende opstartfouten blijven aanwezig. De MCP-server startte op poort 8000, de connector was tijdens deze laatste controle niet beschikbaar. De test is via de editor uitgevoerd.

Volgende taak bij hervatten — maak na vergelijking en back-up in de ontwikkelkopie een H2-proef met een houten fundering. Gebruik C++ voor een plaatsingsvoorbeeld met grondcontrole, afstand, overlap en snapping. Trek hout pas af bij geldige plaatsing en test dat weigering niets kost. Gebruik tijdelijke Engine-geometrie en verander de opgeslagen kaart niet. Leg daarna het opslaan van bouwdelen naast de spelerssave vast. Houd de open H4-visuele test en H1-uitrusting in de wachtrij.

## Diermodellen ronde A

De prioriteit is op verzoek verschoven van funderingen naar het vervangen van de drie blokmodellen. Back-ups van beide bronversies in Saved/Backups/BeforeFaunaA. Blender 5.3 exporteerde drie originele GLB-modellen. Unreal importeerde negen clips van 2,0 s (idle), 1,0 s (walk) en 0,6 s (run). De drie importwaarschuwingen over bovenliggende transforms zijn gecontroleerd via bounds, botmetingen en de camera. ERRigTest.log bevat de eerste 300 s van de proef met 13 aankomsten voor het hert, 17 voor de raptor, 11 voor de Walker en 15 voor de wolf. De eerste spelopname toonde een ontbrekende SkeletalMesh-materiaalvlag. Controleer materiaal en tweede opname vóór overname.

M_Fauna en 27 kleurinstanties zijn gecontroleerd in een herhaalde render met geladen shaders. Saved/FaunaA/FirstLook.png is een spelopname van de ontwikkelversie. ERPhoto3.log toont alle drie de rigs en ERFaunaTests.log vier geslaagde regressietests. In de hoofdeditor waren 147 actors zichtbaar. Kaart en bestaande assets zijn bewust intact gelaten. De 46 nieuwe assets, drie C++-bestanden en bronbestanden zijn met hashes gecontroleerd.

## Hervatten na integratie FaunaA

De editor- en gamebuild van de hoofdversie zijn geslaagd. In de hoofdwereld startten vier wolfcontrollers op de door de gebruiker geplaatste wolven. K activeerde hert, Velociraptor en Walker met alle drie de juiste rigs. Visueel bevestigd in PIE, inclusief beweging. Zie Saved/Logs/ERFaunaPIE.txt. De twee bekende opstartfouten bestaan nog. Modellen zijn gestileerde tussenversies. Geen bewijs voor correcte pasplaatsing op hellingen of realistische vacht.

Volgende taak bij hervatten — behoud de vier wolven en het actuele level. Gebruik alleen de eigen ontwikkelkopie voor de H2-funderingsproef met plaatsingsvoorbeeld, kosten en overlaptest zoals hierboven beschreven. Voor verdere dierontwikkeling volgt een grondcontacttest voor de drie nieuwe skeletten en gedrag per soort.

## Vaste plaatsing in ER_MainWorld op 12 december 2026

ER_Hert, ER_Velociraptor en ER_Walker staan als afzonderlijke AERCreature-actors naast de vier wolven in de hoofdkaart. De 150 geladen actors zijn zichtbaar voor Play. K maakt nog een extra tijdelijke groep en is niet nodig. De oudere ontwikkelkaart bevat deze plaatsing niet. Synchroniseer nooit de ontwikkelkaart over de hoofdversie.
Back-up Saved/Backups/BeforePlacedFauna. Drie nieuwe World Partition-actorbestanden, bestaande actorbestanden met hashes gecontroleerd. ERPlacedFauna.log bevestigt na opnieuw laden zonder K in 120 gesimuleerde seconden zeven AI-starts, 6 aankomsten voor Deer, 8 voor Velociraptor, 5 voor ZombieWalker en 20 voor de vier wolven samen. Idle en Walk voor alle drie vastgesteld. Geen gameplaycode gewijzigd. Vaste actors gebruiken de bestaande clipwissel zonder de speciale previewproxy. Hervat met de eerder beschreven H2-funderingsproef in de ontwikkelkopie.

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
30 C++-bestanden voor H1 overgezet en gecontroleerd. Beide afzonderlijke builds en elk zeven tests geslaagd. Zelfstandige veld- en savetests geslaagd. Hoofdeditor nog op oude module door één onopgeslagen actor. Zie [H1_STATUS.md](H1_STATUS.md).

## 13 december 2026 – tweede H1-build
Hoofdproject tweemaal gebouwd en heropend, 7/7 tests, veld en save geslaagd. Twee PIE-sessies. 4K-hamer geïmporteerd en gerenderd. Zie [visuele tests](H1_VISUAL.md).

## 14 december 2026 – hoofdstuk 1
Zes modellen en zeven iconen geïmporteerd. De kist, uitrusting, weerinvoer, inventaristoets en previews zijn in de aparte PIE-sessie gecontroleerd. Zie [H1_POLISH.md](H1_POLISH.md).

De hoofdversie is gebouwd met UE 5.8 en Visual Studio Community 2026. Saved/PolishBuild.txt meldt Succeeded. Saved/Logs/PolishTests.log bevat zeven geslaagde regressietests en exitcode 0. De hoofdeditor is geopend. De kaartcontrole meldt nul fouten en nul waarschuwingen. Bij opstarten verschenen de twee oudere algemene Condition failed-meldingen en een melding over het ontbrekende tabblad Unknown.

14 december 2026 – Storage Chest. ERCraftingComponent, ERCraftingWidget en Tests/ERChapterOneTests.cpp onderscheiden ontbrekende werkbank, ingrediënten, gewicht en volle vakken. Recept behouden. Getest in Development met een volle tas en met een vrijkomend touwvak. Back-up in Saved/Backups/ChestMessage.

## 14 december 2026 – opslagkisten
Twee kisten onafhankelijk getest in PIE. Hoofdproject gebouwd, 8/8 tests geslaagd. Zie [H1_CHESTS.md](H1_CHESTS.md).

## 14 december 2026 – herstartproef
De herstartproef met twee editorprocessen en de gesimuleerde muisklikken slaagden. Terugnemen kan nu bestaande stapels aanvullen. Zie [H1_CHESTS.md](H1_CHESTS.md).

## 14 december 2026 – zwemmen en duiken
De zwemproef in een tijdelijk PhysicsVolume is geslaagd. Hoofdproject gebouwd, 8/8 regressietests geslaagd. Zie [H1_WATER.md](H1_WATER.md).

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
