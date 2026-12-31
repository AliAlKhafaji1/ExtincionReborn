# Bekende problemen

- De NavMesh-waarschuwing bleef in drie tests met -game weg na de wijziging in UERCrowdManager. Ook bij afsluiten van PIE bleef die waarschuwing weg. Normale vervanging tijdens streaming is nog niet getest.
- De wolfcapsule heeft radius 42 cm en hoogte 192 cm. De NavMesh is berekend voor 35 en 144 cm. Smalle doorgangen en lage obstakels vereisen een gerichte proef.
- De nieuwe wolf mengt poses en gebruikt IK. Test optisch op hellingen, bij plotselinge bochten, lage framesnelheid en naast rotsen. De gemeten afwijking betreft belaste poten op het testterrein. De verankering werkt in wereldcoördinaten en volgt geen bewegend platform.
- De hotbar verwijst naar een type. Bij meerdere identieke gereedschappen gebruikt de sneltoets de eerste kopie in slotvolgorde. Unieke item-ID’s zijn nog nodig voor individuele selectie en opslag.
- Woven Pack en Trail Boots hebben nog geen eigen iconen of zichtbare kledingmesh. Controleer de nieuwe labels en de weergave van de extra slots in PIE.
- PIE-nulmeting van 12 december 2026 liet geen spelersmodel in derde persoon zien. Preview is een placeholder. Lange itemnamen overlappen aantallen, equipment steekt uit het paneel en sommige iconen hebben een witte achtergrond.
- De editor meldde al vóór de wolfwijzigingen twee fouten bij interne opstarttests. De simulatie zonder beeld gaf HLOD-waarschuwingen. Toets herhaalbaarheid apart van gameplay.


## Masterlijst ronde 1

- De profielen zijn voorlopige gegevens. Drie nieuwe soorten hebben gestileerde, geanimeerde Skeletal Meshes. Overgangen en contact op hellingen vragen visuele controle. De poten gebruiken nog geen terrein-IK. De overige 98 doelsoorten hebben nog geen eigen speelmodel. Vliegen, zwemmen, volledige populaties en afzonderlijk gedrag ontbreken.
- Dierverzorging en XP werken lokaal. Voeding en vocht hebben nog geen overlevingsgevolgen. Vertrouwen wordt niet bewaard. Test F en G visueel met beide camera’s.
- F6 en F9 bewaren uitsluitend de speler per kaart. Nog geen wereldsave, cloudsync, automatisch opslaan of migraties. De vorige geldige save wordt bij opnieuw opslaan bewaard. Valideer een ontbrekend hoofdslot en een geblokkeerde bestemming. Test streaming voor laden op grote afstand.
- Zonder Python verdwenen de experimentele toolset-opstartfouten uit de testlogs. HLOD- en editorwidgetwaarschuwingen blijven aanwezig.


## Hervatpunt na Fab-import op 12 december 2026

Test eerst rennen en voetcontact onder belasting. Controleer de rechteronderarm en kleding van WalkerFab op vervorming en de grote referentiegrenzen van de PBR-raptor op culling. De kraai loopt en gebruikt een hopclip voor snel bewegen. Vliegen ontbreekt. Crow, PackWolf en Pig gebruiken lokale waarden zonder databaseprofiel. Controleer soortgedrag, voeding en de standaardcapsules van kleine dieren voordat deze modellen definitief worden.

## 13 december 2026 · Vervolg na de wereldvergroting

De buitenzone gebruikt het standaardmateriaal en heeft nog geen biomen, vegetatie, HLOD-afwerking of wereldwijde diernavigatie. De NavMesh bij de start meet circa 100 × 100 m. Controleer de aansluitnaden te voet en test streaming bij normale snelheid. De botsingstest gebruikte verticale traces. De twee bekende LogAutomationTest-meldingen Condition failed bij het starten van de editor zijn nog aanwezig.

Contactschade heeft geen aparte aanvalsmontages. Test per soort het bereik, de capsules en de balans. De vluchtpatronen gebruiken een thuispunt en eenvoudige obstakelcontrole. RhinoWalk heeft één clip. Controleer huid, accessoires en voetcontact van de nieuwe modellen. De nieuwe profielen staan lokaal op de actors. Controleer later ook multiplayer, momenteel detecteert de AI speler 0.

## Vervolg Atlas92

De 92 proefmodellen hebben eenvoudige vormen en vlakke kleuren. Vervang ze per soort door anatomisch overtuigende modellen met passende animaties en huid, veren of vacht. Behoud de bestaande ID en AI. De test bevestigt verplaatsing en controleert geen realistisch voetcontact. Het bassin gebruikt begrensde routes zonder echt watersysteem. De dieren staan dicht bij elkaar, delen standaardcapsules en kunnen elkaar kruisen. De alligator kon in de test de stilstaande speler bij de start bereiken. Controleer de spreiding en balans voordat deze opstelling als speelwereld dient.

PBR01 – FBX smoothing groups ontbreken volgens Interchange. Controleer voetcontact en materiaaldetails in beweging. Sketchfab-downloadtest HTTP 401. Volgende controle betreft Animated3D Hyena_A1 en de beschikbare loopclips.

Size02 – controleer haartransparantie hyena en contact tijdens bewegen. Ruwe FBX-import gaf fouten. Gebruik de PBR02Ready-modellen. Statische ijsbeer nog niet gekoppeld.

## 13 december 2026 – dieren op verzoek verwijderd
Actuele toestand ER_MainWorld gaat vóór alle vorige plaatsingslijsten. Geen geplaatste dieren meer. 106 dierpersonages inclusief de vier wolven, dinosaurussen en dierlijke fantasiefiguren plus drie losse robotdieren verwijderd. 12 zombies en de centaur behouden. Geen wijziging aan C++, assets van de modellen, terrein of bassin. De optionele oude preview via ERWildlife is geen standaardspawn. Geen dieren terugplaatsen zonder nieuwe opdracht.
Testkopie en hoofdeditor bevestigden 109 verwijderingen en nul resterende doelen. 955 van 1064 externe actorbestanden behouden. Verschillen gecontroleerd tegen Saved/Backups/BeforeClearAnimals met removed.json en oorspronkelijke kaart. Historische Forma-modellen blijven beschikbaar in Content/ExtinctionReborn/Creatures/Forma.

## 13 december 2026 – actuele kwaliteitsafspraak
Volg CREATURE_QUALITY.md en CREATURE_QUALITY_102.csv boven oudere plaatsingslijsten. Geen tijdelijke modellen of low-poly creatures in de speelwereld. Laat alle niet-goedgekeurde soorten ontbreken. Behoud de twee statische decoraties SM_trex_highpoly en velociraptor. De opgeslagen ER_MainWorld bevat geen ERCreature, ook geen zombies of centaur meer. Historische plaatsingsnotities zijn achterhaald. Geen creature-assets verwijderd of geïmporteerd.

## 13 december 2026 – Tools & Equipment
Open beperkingen van H1 zijn onzichtbare gevallen stapels, ontbrekende visuele assets, een wachtrij die bij laden vervalt en ontbrekende weerinvoer. Stations werken via bezit. Nog geen visuele PIE-controle. Herstart geblokkeerd door onopgeslagen actor. Zie [H1_STATUS.md](H1_STATUS.md).

## 13 december 2026 – tweede H1-build
Eerdere herstartblokkade vervallen. Preview bij eerste render verbeterd, smalle zijde donker. Invoerfocus met MCP, kitverlies, tijdelijke stations, water en weer nog valideren. Geen afgeronde visuele acceptatie. Zie [visuele tests](H1_VISUAL.md).

## 14 december 2026 – hoofdstuk 1
Glaswaarschuwing en ontbrekende flesweergave verholpen. Nog open zijn visuele controle onder water, kleding op het personage, donkere kijkhoeken en ontbrekende stationposities na laden. Zie [H1_POLISH.md](H1_POLISH.md).

14 december 2026 – Storage Chest. ERCraftingComponent, ERCraftingWidget en Tests/ERChapterOneTests.cpp onderscheiden ontbrekende werkbank, ingrediënten, gewicht en volle vakken. Recept behouden. Getest in Development met een volle tas en met een vrijkomend touwvak. Back-up in Saved/Backups/ChestMessage.

## 14 december 2026 – opslagkisten
Eerdere beperking van één gedeelde geplaatste opslag opgelost. Next en muisbediening nog apart te testen. Het volgnummer kan wijzigen na inpakken. Zie [H1_CHESTS.md](H1_CHESTS.md).

## 14 december 2026 – herstartproef
De eerdere open controles voor Next, Withdraw en herstart zijn uitgevoerd. Openen in hetzelfde frame als laden lukte niet. Na 0,5 seconde werkte het wel. Zie [H1_CHESTS.md](H1_CHESTS.md).

## 14 december 2026 – zwemmen en duiken
Ongewenst doorzakken na het duiken verminderd tot 34,6 cm. Zuurstofwaarschuwing ook in inventory zichtbaar. Testvolume had geen wateroppervlak. Zie [H1_WATER.md](H1_WATER.md).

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

## 20 december 2026 – H2 ronde 11 (afzonderlijke branch)
Native deurcollision, zichtlijn, weergave en test-save I/O zijn niet in UE 5.8 uitgevoerd. Deur is een testpaneel zonder animatie; upgrade-economie heeft nog geen inventory- of materiaaladapter. Nederzettingsanalyse is geen gameplay. Layout-only testload herstelt geen inventory. Zie H2_BUILDING_LAYOUT.md ronde 11.

## 20 december 2026 – H2 ronde 12 (afzonderlijke branch)
Upgrades hebben nu native test-inventory- en tieropslagcode; daadwerkelijke UE-betalingen, materiaalcomponenten en save-I/O niet geverifieerd. Als geen drie materialen zijn toegewezen blijven de kubussen visueel gelijk. Deuren/poorten zijn niet geanimeerd. Layout-only load herstelt of verrekent geen inventory; alleen wegwerp-testmap/slot gebruiken. Zie H2_ACCEPTANCE.md.

## 20 december 2026 – H2 ronde 13 (afzonderlijke branch)
Kistinhoud is alleen tijdelijk; test-save/-load geweigerd zolang een kist niet leeg is. Uitloggen of beëindigen met kistinhoud kan grondstoffen verliezen; uitsluitend wegwerpinventory gebruiken. Native licht, collisions, invoer en opslag nog niet UE-geverifieerd. Water en plantbakken zijn geen farming/waternetwerk. Geen productie-integratie.

## 20 december 2026 – H2 ronde 14 (afzonderlijke branch)
Trap is boxgeometrie naar één dakniveau. Werkelijke capsule/step-up, zichtbaarheid en collision nog niet bevestigd in UE. Geen algemene verdiepingen of bruggen.

## 20 december 2026 – H2 ronde 15 (afzonderlijke branch)
Brug en tweede bouwlaag zijn boxprototypes, traversal/collision en UE-opslag niet bevestigd. Water/plantbak is handmatige testsimulatie zonder fysieke leidingen, weersysteem, zaden of echte oogstitems. Upper doorframes hebben geen deurpanelen; upper upgrades/meubels niet ondersteund. Test-save blijft layout-only en kistinhoud vluchtig. Productie-integratie en definitieve modellen ontbreken.

## 20 december 2026 – H2 ronde 16
In de expliciete geïsoleerde economie zijn kistinhoud en testportemonnee nu onderdeel van v7 checkpoints; in de normale H1-voorraadmodus blijft de eerdere layout-only beperking gelden. A/B-regels zijn zelfstandig getest, maar echte schrijffouten, schijfcorruptie, viewport/HUD en UE-build nog niet geverifieerd. Geen checksum of productie-savegarantie. Overige openstaande punten uit ronde 15 blijven gelden.

## 21 december 2026 – H2 ronde 17
Bovenste deurframes hebben nu optionele panelen in de H2-testcode. Deuren blijven statisch aan/uit, zonder scharnieranimatie. De Unreal-collision, zichtlijn, v8 migratie en herstart moeten nog lokaal worden gecontroleerd. Bovenste upgrades en meubels ontbreken. Geen productie-integratie of wijziging aan de bestaande wereld.

## 21 december 2026 – H2 ronde 18
Bovenste constructies hebben nu Wood/Stone/Metal tiers in testcode; echte materialen moeten lokaal geconfigureerd en visueel beoordeeld worden. Geen derde bouwlaag, bovenste meubels, bewegende deuren, echte leidingen/bedrading, eigendom of productie-save. Native compile, playtest, migratie en collision niet geverifieerd.

## 21 december 2026 – H2 ronde 19
Bovenste kisten/tafels/bedden zijn boxprototypes, één meubel per tegel; traplanding blijft leeg. Kistinhoud wordt alleen in de opt-in wallet-modus opgeslagen. Geen bovenste nutsvoorzieningen, slaapfunctionaliteit of definitieve meubels. Native UE-build, zichtlijn, collision en echte save/restart niet geverifieerd. Eerdere openstaande beperkingen blijven gelden.

## 21 december 2026 – H2 ronde 20
Shelter is een horizontale roosteranalyse van overdekte tegels en openingen; ramen, lage hekken en open deuren tellen als open. Geen volledige weersafdichting, ventilatie, pathfinding, temperatuur of eigendom. Debugweergave en Unreal-build niet geverifieerd; overige open punten blijven gelden.

## 21 december 2026 – H2 ronde 21
Generator is boxprototype met uitsluitend spelwaarden en handmatige energiepulsen. Geen tijdgestuurd verbruik, fysieke kabels, echte elektrische/fuel-simulatie of bovenste generator. Normale H1-inventory testmodus weigert save/load met aanwezige generatorlading (walletmodus ondersteunt v11). Werkelijke UE-invoer/licht/rendering/opslag ontbreekt.

## 21 december 2026 – H2 ronde 22
Expliciete nutsverbindingen zijn gedeelde abstracte conduits op grondfunderingen, zichtbaar als tijdelijke debuglijnen. Geen gescheiden fysieke kabels/leidingen, bovenste netwerken of brugconduits. Automatische modus blijft default. Native input, rendering, collision en opslag niet geverifieerd. Geen productie-integratie of eigendom.

## 21 december 2026 – H2 ronde 23
Claims zijn alleen voor twee verwisselbare testidentiteiten binnen één stand-alone testactor; geen echte accounts, multiplayerbeveiliging, replicatie of afzonderlijke portemonnees. Uitbreiding blijft ongeclaimd tot opnieuw geclaimd; gemengde groepen kunnen niet als geheel geclaimd/vrijgegeven worden. Globale omgevingspulsen en geïsoleerde save/load gelden voor de testwereld, niet per eigenaar. Native build, UI en echte speeltest niet geverifieerd; eerdere beperkingen blijven gelden.

## 21 december 2026 – H2 ronde 24
Structuurdetails zijn visuele reliefprototypes boven de bestaande boxen, geen definitieve sculpted/PBR assets. Blender-preview gebruikt aparte originele procedurele materialen, niet de UE-materialen. UE-build, material setup, collision/zichtlijn, rendering en performance blijven ongeverifieerd. Bij te groot detailbudget valt de overlay terug op bestaande boxen. Meubelmodellen blijven prototypes.

## 21 december 2026 – H2 ronde 25
Meubel- en conduitdetails zijn niet-colliding boxaccenten. De bestaande drie detailmaterialen worden hergebruikt: Wood = hout, Metal = trim, Stone = neutrale placeholder. Geen echte stoffen, glas, kabels of afzonderlijke fysieke leidingnetwerken. De twee vloermarkeringen tonen dezelfde abstracte verbinding. Planteraccenten veranderen niet met groeifase. Bij te groot detailbudget valt de gehele overlay terug op de oorspronkelijke boxen. Werkelijke UE-build/rendering, collision/zichtlijn, performance, definitieve assets en productie-integratie blijven open.

## 21 december 2026 – H2 ronde 26
Opt-in Separate modus heeft nu gescheiden abstracte spelgrafen voor water/stroom, niet werkelijke vloeistof-/stroomsimulatie. Elke verbinding heeft één niet-colliding vloermarkering; afzonderlijke definitieve kabel-/leidingmeshes ontbreken. Beide grafen blijven beperkt tot grondfunderingen. Oude gedeelde en automatische modi blijven compatibel; split gebruikt een eigen slot, geen automatische omzetting van gedeelde verbindingen. UE-build, input/UI, save-restart, materialen en definitieve productie-integratie nog niet geverifieerd.

## 21 december 2026 – H2 ronde 27
Kas is een compacte spelmodule, geen wandelbare kas/volwaardig farming-systeem. Afdekpanelen gebruiken optioneel GreenhouseCoverMaterial; zonder toegewezen transparant materiaal blijven standaard kubusvlakken opaak. De groei gebruikt alleen handmatige testpulsen, daglichtschakelaar en een abstracte waterhoeveelheid; geen zaden, oogstitems, temperatuur, gewasmodellen of zichtbare groeifasen. Dierenverblijfanalyse is horizontale roostervalidatie van onoverdekte funderingsgebieden; geen dieren, soortspecifieke behoeften, echte capaciteit, navmesh of ontsnappingssimulatie. Native UE-build/visuele controle/save-restart nog niet uitgevoerd. Definitieve assets, havens en productie-integratie blijven open.

## 27 december 2026 – H2 ronde 28
Steigers zijn losse ééntegelprototypes; geen echte waterdetectie, dynamisch waterniveau, drijfvermogen, aanlegplaatsen of boten. Testwater is een afgebakende lokale, door de editor aangewezen set die bij BeginPlay wordt bevroren; een ontbrekende, te grote, dubbele of ongeldige configuratie staat geen dockplaatsing toe. Niet geschikt voor een willekeurige terrein-/waterhoogte of voor productie. Een bestaande v16 steigersave kan alleen worden herladen wanneer locatie, steun en testwaterset nog geschikt zijn; maak een uniek testslot per testconfiguratie. Geometrie, doorsnede, collision, traversal, native save/restart en UE5.8 compile zijn niet lokaal geverifieerd. 35 draagbare suites geslaagd; geen wereld- of assetwijzigingen.
## 27 december 2026 – voedsel en bederf
- Bedorven voedsel kan niet meer worden gegeten of verwerkt. Het blijft in de rugzak tot je het weggooit of neerlegt.
- Oudere saves bevatten voedsel zonder houdbaarheid. Dat bederft niet en stapelt niet met nieuw voedsel.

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
