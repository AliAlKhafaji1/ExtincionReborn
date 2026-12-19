# Roadmap V1.0

De onderstaande lijst beschrijft doelen. Teststatus en hervatpunt staan in DEVELOPMENT_PROGRESS.md. De [masterlijst](COMPLETE_DEVELOPMENT_MASTER_LIST.md) vult H1–H8 aan. Werk in zes rondes over alle hoofdstukken heen. Begin met een kleine speelbare wereld, daarna content, integratie, presentatie, optimalisatie en release. Geef grafische details van de wolf nu geen voorrang. Controleer tijdens elk hoofdstuk regressies en prestaties. Vrijgave vereist expliciete toestemming.

## H1 — Tools & Equipment

- Functioneel gereedschap.
- Duurzaamheid en reparaties.
- Uitrusting en kleding.
- Rugzakken.
- 3D-spelerpersonage.
- Uitgebreid crafting-systeem.

## H2 — Basebuilding

- Funderingen, muren, vloeren en daken.
- Deuren en ramen.
- Bouwplaatsing en snapping.
- Opslag.
- Bouwupgrades.
- Nederzettingen.

## H3 — Open World

- Beoogde wereldgrootte van 16 × 16 kilometer.
- Procedurele wereldgeneratie.
- Realistische landschappen.
- Bossen, jungles, bergen en sneeuwgebieden.
- Oceanen, rivieren, meren en watervallen.
- Verlaten steden, bunkers en grotten.
- Dag-nachtcyclus.
- Dynamisch weer en seizoenen.
- World Partition en streaming.

## H4 — Dinosaurs, Animals & Zombies

- Realistische 3D-modellen.
- Dinosaurussen.
- Wilde dieren.
- Verschillende zombies.
- Zelfstandig AI-gedrag.
- Natuurlijke acceleratie en draaibewegingen.
- Vloeiende animaties.
- Foot IK.
- Minimale foot sliding.
- Groepsgedrag.
- Territoria.
- Rusten en slapen.
- Ecosystemen.
- Creature spawning en populaties.

## H5 — Advanced Gameplay & Multiplayer

- Dieren temmen en verzorgen.
- Farming.
- Cooking.
- Uitgebreide survival.
- Spelersprogressie.
- Skills en levels.
- Tribes.
- Coöperatieve multiplayer.
- Dedicated servers.
- Netwerkreplicatie.

## H6 — Game Systems

- Save- en loadsysteem.
- Hoofdmenu.
- Pauzemenu.
- Grafische instellingen.
- Audio-instellingen.
- Besturingsinstellingen.
- Wereldkaart.
- Character customization.
- Geluidseffecten en muziek.

## H7 — Optimization

- FPS-optimalisatie.
- CPU- en GPU-optimalisatie.
- Geheugenoptimalisatie.
- LOD-systemen.
- AI-optimalisatie.
- Multiplayer-optimalisatie.
- Bugfixes.
- Stabiliteitstests.

## H8 — Official Release

- Volledige gameplay-integratie.
- Uitgebreide eindtests.
- Professionele gebruikersinterface.
- Loading screens.
- Windows-build.
- Speelbare EXE-versie.
- Releasevoorbereiding.


## Hervatpunt na Fab-import op 12 december 2026

Test eerst rennen en voetcontact onder belasting. Controleer de rechteronderarm en kleding van WalkerFab op vervorming en de grote referentiegrenzen van de PBR-raptor op culling. De kraai loopt en gebruikt een hopclip voor snel bewegen. Vliegen ontbreekt. Crow, PackWolf en Pig gebruiken lokale waarden zonder databaseprofiel. Controleer soortgedrag, voeding en de standaardcapsules van kleine dieren voordat deze modellen definitief worden.

## 13 december 2026 · Vervolg na de wereldvergroting

De buitenzone gebruikt het standaardmateriaal en heeft nog geen biomen, vegetatie, HLOD-afwerking of wereldwijde diernavigatie. De NavMesh bij de start meet circa 100 × 100 m. Controleer de aansluitnaden te voet en test streaming bij normale snelheid. De botsingstest gebruikte verticale traces. De twee bekende LogAutomationTest-meldingen Condition failed bij het starten van de editor zijn nog aanwezig.

Contactschade heeft geen aparte aanvalsmontages. Test per soort het bereik, de capsules en de balans. De vluchtpatronen gebruiken een thuispunt en eenvoudige obstakelcontrole. RhinoWalk heeft één clip. Controleer huid, accessoires en voetcontact van de nieuwe modellen. De nieuwe profielen staan lokaal op de actors. Controleer later ook multiplayer, momenteel detecteert de AI speler 0.

## Vervolg Atlas92

De 92 proefmodellen hebben eenvoudige vormen en vlakke kleuren. Vervang ze per soort door anatomisch overtuigende modellen met passende animaties en huid, veren of vacht. Behoud de bestaande ID en AI. De test bevestigt verplaatsing en controleert geen realistisch voetcontact. Het bassin gebruikt begrensde routes zonder echt watersysteem. De dieren staan dicht bij elkaar, delen standaardcapsules en kunnen elkaar kruisen. De alligator kon in de test de stilstaande speler bij de start bereiken. Controleer de spreiding en balans voordat deze opstelling als speelwereld dient.

## 13 december 2026 – actuele kwaliteitsafspraak
Volg CREATURE_QUALITY.md en CREATURE_QUALITY_102.csv boven oudere plaatsingslijsten. Geen tijdelijke modellen of low-poly creatures in de speelwereld. Laat alle niet-goedgekeurde soorten ontbreken. Behoud de twee statische decoraties SM_trex_highpoly en velociraptor. De opgeslagen ER_MainWorld bevat geen ERCreature, ook geen zombies of centaur meer. Historische plaatsingsnotities zijn achterhaald. Geen creature-assets verwijderd of geïmporteerd.

## H2 – houten fundering in Development
Alleen in de ontwikkelkopie zijn ERFoundation.cpp en ERCharacter.h/.cpp gewijzigd. H start of annuleert het voorbeeld. Enter bevestigt. 300 cm zijde, 520 cm bereik, 80 cm snapping en acht hout zijn voorlopige testwaarden. Negen grondmetingen, overlapcontrole en aftrek na plaatsing. Tijdelijke constructies bestaan alleen gedurende de sessie. Development Editor Win64 UE 5.8 build geslaagd. Test -ERFoundationTest -game -nullrhi geslaagd voor preview, annuleren, houttekort, afstand, overlap, snapping en kosten. H2game.log toont 74 naar 66 hout. Kaartbestand identiek na test. Geen visuele PIE-test, geen multiplayer of opslag van bouwdelen. Volgende stap is handmatige beeldcontrole en het koppelen van bouwdelen aan een geïsoleerd testslot. Niet naar de hoofdversie gesynchroniseerd.

## 13 december 2026 – Tools & Equipment
H2 blijft gepauzeerd. Eerst veilige herbouw en PIE, muisbediening en opslag controleren, goedgekeurde modellen en animaties integreren, weer en duiken afronden, prestaties meten. Zie [H1_STATUS.md](H1_STATUS.md).

## 13 december 2026 – tweede H1-build
H1 blijft actief. Eerst de overige modellen, personage en animaties, waterproef, controle op stationplaatsing en opslag, daarna volledige visuele regressie en prestatietest. Zie [visuele tests](H1_VISUAL.md).

## 14 december 2026 – hoofdstuk 1
H1 blijft actief. Prioriteit voor de zwemproef in een echte waterzone, grotere preview via muis, personage en animaties, daarna ontbrekende stations en opgeslagen plaatsingen. Zie [H1_POLISH.md](H1_POLISH.md).

14 december 2026 – Storage Chest. ERCraftingComponent, ERCraftingWidget en Tests/ERChapterOneTests.cpp onderscheiden ontbrekende werkbank, ingrediënten, gewicht en volle vakken. Recept behouden. Getest in Development met een volle tas en met een vrijkomend touwvak. Back-up in Saved/Backups/ChestMessage.

## 14 december 2026 – opslagkisten
Afzonderlijke kistopslag gerealiseerd. Volgende controle is de bediening met meerdere stapels en opnieuw starten van het spel. H2 blijft gepauzeerd. Zie [H1_CHESTS.md](H1_CHESTS.md).

## 14 december 2026 – herstartproef
Kistbediening en laden na herstart getest. H1 blijft actief. Volgende open proef is zwemmen en zuurstof in een waterzone. Zie [H1_CHESTS.md](H1_CHESTS.md).

## 14 december 2026 – zwemmen en duiken
H1 blijft actief. Volgende controles zijn de camera bij de waterlijn en een begaanbare oever in de ontwikkelkopie. Draagbare modellen en animaties ontbreken. Zie [H1_WATER.md](H1_WATER.md).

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
