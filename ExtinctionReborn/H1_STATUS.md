> Voor opslag geldt [H1_CHESTS.md](H1_CHESTS.md).

> 14 december 2026. Zie [testresultaten en resterende beperkingen](H1_POLISH.md) voor de meest recente ronde.

> Actuele status in [H1_VISUAL.md](H1_VISUAL.md). De eerdere herstartblokkade is opgelost. Hieronder staat de eerste bouwronde.

# Hoofdstuk 1 – Tools & Equipment | 13 december 2026

H1 blijft actief. H2 staat gepauzeerd. De funderingsproef blijft in Development. Broncode van de afzonderlijk gebouwde H1-versie is per hash gecontroleerd in het hoofdproject. Geen wijziging aan levels, dinosaurussen of assets. Back-up vóór deze ronde in Saved/Backups/BeforeH1Full. Bestandslijst in Saved/Quality102/H1changed.txt.

## 1.1 Verzamelen
ERResourceNode en ERGathering ondersteunen hout, steen, vezels, bessen, water, klei, zand, steenkool, ijzer, koper, goud, zilver, kristal, zeldzame mineralen, leer, wol en botten. Daarnaast blijven metaal en vis beschikbaar. E voor interactie. Bestaande respawn behouden. Geen nieuwe vindplaatsen in de map gezet. Controleer respawntijden en volledige beschikbaarheid later in een aparte testmap.

## 1.2 Gereedschap
Stenen bijl en houweel verdubbelen passende opbrengst, metalen versies verdrievoudigen die. Schep verdubbelt zand en klei. Hengel vereist een visbron. Bouwhamer versnelt planken, werkbank en kist. Zaklamp en verrekijker werken bij selectie. Er is nog geen vrije visserij op water. 

## 1.3 Inventory
I opent de tas. Stapels verslepen, zoektekst, categorie en sortering op naam, gewicht of aantal. Rechtsklik voor uitrusten, Shift + rechtsklik voor halveren, Alt + rechtsklik voor weggooien, T voor terugpakken binnen 210 cm. Maximaal 64 gevallen stapels per speler, opgeslagen als gegevens zonder zichtbaar model. Capaciteit zonder tas, met geweven tas en met expeditietas respectievelijk 30/40/50 slots en 60/75/90 kg. Itemgegevens en draaibare 3D-preview voorbereid. Een zichtbaar model vereist de assets hieronder.

## 1.4 Hotbar
Tien sneltoetsen 1 t/m 0. Sleep vanuit de tas. Koppelingen gebruiken unieke stapel-ID’s. Aantal en slijtage worden getoond. Controleer muisbediening en wisselen in beide camerastanden nog visueel.

## 1.5 Crafting
34 recepten met kosten, bezit, tijd en voorwaarden. Craft maakt één exemplaar, Shift + Craft vraagt vijf. Maximaal 32 wachtende opdrachten. Verbruik tijdens verwerking, geen reservering. Bij ontbrekende materialen wordt opnieuw gecontroleerd. Laden wist de wachtrij. Vrijgave via bezit van stations. Geen permanente onderzoeksboom.

## 1.6 Uitrusting
Muts, shirt, broek, handschoenen, winterjas, regenjas, duikmasker, twee rugzakken en laarzen. B voor rugzak, J voor laarzen. Temperatuur en regen zijn invoerwaarden met standaard 20 °C en droog. Nog te koppelen aan dynamisch weer. Duikmasker heeft een slot, volledige duikuitrusting en zuurstof ontbreken.

## 1.7 Duurzaamheid
Slijtage per gebruik of per tijdseenheid voor licht en optiek. R repareert geselecteerd gereedschap met steen of metaal en vezel. Reparatiestation verlaagt de kosten. Vervangen via andere stapel. Kledingslijtage en uitgebreide kwaliteitsniveaus blijven open.

## 1.8 Stations
Werkbank, smeltoven, kookstation, kampvuur, reparatiestation en kist werken via bezit in de tas. Ctrl + rechtsklik voor opslag, Withdraw haalt de laatste stapel terug en vereist vrije ruimte. Eén opslag per speler met 24 stapels. Fysieke plaatsing en afzonderlijke kisten uitgesteld tot H2.

## Ontbrekende assets en visuele acceptatie
Geen externe imports of aankopen. Alleen commercieel toegestane realistische modellen met gecontroleerde licenties. Geen tijdelijke geometrie. Onder /Game/ExtinctionReborn/Equipment ontbreken goedgekeurde SM_<ItemID> voor gereedschap en voorvertoningen, SK_Survivor, SK_Arms, compatibele SK_<GearID>, Grip_<ItemID> sockets en A_FP_<ItemID> en A_TP_<ItemID> gebruiksclips inclusief Hands. Nog controleren op PBR, schaal, grip, verzamelen, lopen, kleding, clipping, collision en opname in packaged build. Preview gebruikt een 512 × 512 capture bij beschikbare modellen.

## 1.9 Testbewijs en hervatpunt
UE 5.8 met VS 2026 toolchain 14.52.37032. Development en H1Build afzonderlijk gebouwd. Zeven geslaagde automatiseringstests in beide, waaronder Gathering, Equipment, Save, ProfilesAndCare, ChapterOne, Processing en Field. H1Build/Saved/Logs/H1tests.log rapporteert exitcode 0. Development/Saved/Logs/H1field.log meldt ER save test PASS en ER H1 Field PASS voor de zelfstandige sessie met geïsoleerde save, oppakken, verlichting, zoom en menu openen en sluiten. NullRHI valideert geen pixels, muisinteracties of framerate.

De hoofdeditor had één onopgeslagen externe actor in ER_MainWorld. Niet opgeslagen of herstart. Huidige editor gebruikt nog de vorige module. Hervat met controle op wijzigingen en PIE, veilige herbouw van ExtinctionRebornEditor en heropening. Controleer daarna in PIE slepen, filters, wachtrij, reparatie en save/load met geïsoleerd profiel. Meet frametijd en geheugen met actieve previews. Rond ontbrekende H1-assets en functionaliteit af vóór H2.
## 14 december 2026 – zwemmen en duiken
De technische zwemproef is afgerond. Zie het nieuwe verslag voor de beperkingen. Zie [H1_WATER.md](H1_WATER.md).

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

## 19 december 2026 – H1: smeltoven en wachtrij
In de bestaande GitHub-broncode werd werktijd afgeteld terwijl brandstof, ingrediënten, ruimte of het vereiste station niet aanwezig waren; daarna viel de wachtrij terug op een halve seconde. Advance pauzeert nu zonder tijdverlies of verbruik bij ontbrekende voorwaarden; hervatten vereist de resterende werktijd. Grote tijdstappen gebruiken de eigen snelheid van iedere opdracht. Describe toont de concrete pauzereden voor de actieve opdracht, onafhankelijk van een andere geselecteerde recipe. Processing-regressietest uitgebreid met brandstofverlies, herstart, stationverlies, exact materiaalverbruik en lege wachtrij. Broncode en testverwachtingen gecontroleerd, UE-build en tests nog niet uitgevoerd. Geen assets, wereld of saveformaat veranderd. Volgende stap: Windows Editor-build en regressietests; echte personage- en stationsassets blijven open. H2 blijft gepauzeerd.
