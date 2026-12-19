# Extinction Reborn

Realistische openwereldsurvival voor Windows in Unreal Engine 5.8. De speler begint met weinig middelen, verzamelt grondstoffen, maakt en onderhoudt uitrusting, bouwt een basis en ontwikkelt een nederzetting. De huidige testinventaris blijft beschikbaar tijdens ontwikkeling.

De speler kan wisselen tussen eerste en derde persoon. De wereld moet leesbaar zijn door natuurlijke beweging, passend geluid, vegetatie, weer en een dagritme. Dieren, dinosaurussen, mensen en zombies delen de wereld. Eerst een betrouwbare individuele wolf, daarna groepen, territoria en populaties. De beoogde kaart van 16 × 16 km is een ontwerpdoel.

Eerst lokaal speelbaar, daarna coöperatief met tribes en dedicated servers. Maak eigendom en toestand van items, bouwdelen en dieren expliciet voor latere opslag en replicatie. Zie DEVELOPMENT_ROADMAP.md voor de beoogde omvang en DEVELOPMENT_PROGRESS.md voor werkelijk getest gedrag.

## Eerste speelbalans

Selecteer gereedschap op de hotbar en gebruik E. Een Stone Axe verdubbelt de houtopbrengst. Een Stone Pickaxe verdubbelt steen en metaal. Elke geslaagde passende verzamelactie kost 5 van 100 duurzaamheid. Op 0 blijft handmatig verzamelen werken. R repareert het geselecteerde gereedschap volledig voor 2 Stone en 1 Fiber.

Maak Rope uit 10 Fiber. Een Woven Pack kost 1 Rope en 10 Fiber en voegt 10 slots toe. Trail Boots kosten 1 Rope en 5 Fiber en verlagen het staminaverbruik bij sprinten met 15%. Bij gesloten inventaris schakelt B de rugzak en J de laarzen. Maak bij afleggen voldoende ruimte voor het teruggegeven voorwerp. Dit zijn voorlopige balanskeuzes.

## Masterlijst en speelbare basis

De [volledige masterlijst](COMPLETE_DEVELOPMENT_MASTER_LIST.md) vult dit ontwerp aan. Werk eerst met de kleine wereld en speelbare systemen uit verschillende hoofdstukken. De 102 doelsoorten hebben dataproﬁelen met voorlopige balanswaarden. Bear staat voor bruine beer. Bird blijft een extra generiek profiel. Groepen beschrijven inhoud, geen bewegingsmogelijkheden. Een zee- of vliegprofiel krijgt pas een natuurlijke spawn na implementatie van passend gedrag.

Voorlopige balans voor de singleplayerproef. Verzamel één XP per ontvangen grondstof en vijf XP per geslaagde verzorging. Elke honderd XP geeft een level tot level 100. P toont de stand. Richt op een dier van dichtbij en geef met F één portie bessen of met G één water. Bij maximaal 80 van 100 stijgt de betreffende waarde met maximaal 25 en het vertrouwen met 10. Carnivoren weigeren bessen. Geïnfecteerden weigeren beide. Voeding en vocht dalen per seconde met 0,04 en 0,06. Vertrouwen is per dier en heeft nog geen gedragseffect.

K start in Development een eenmalige proefgroep nabij de wolf. F6 bewaart op vaste bodem de speler per kaart. F9 laadt de speler. Gebruik bij gesloten inventaris. Wereld, bronnen en dieren blijven onafhankelijk van deze spelerssave.

K toont in Development een gewei dragend hert, Velociraptor en Walker met eigen kleuren en animaties. De groep verschijnt bij voorkeur ongeveer zes meter voor de speler, op de NavMesh. Als die plek ongeschikt is wordt rond een geladen wolf gezocht. De proefgroep verdwijnt met de speelsessie. Een vaste populatie volgt later.

## 12 december 2026 · Fab in ER_MainWorld

In het hoofdproject zijn acht externe actorpakketten opgeslagen. ER_Hert en ER_Walker kregen nieuwe modellen. ER_Hinde, ER_Vos, ER_PackWolf, ER_Varken, ER_Kraai en ER_Velociraptor_PBR staan vóór Play op X -475, Z 96, Y respectievelijk 3910, 3600, 2700, 3300, 3000 en 2360. Alle vier oorspronkelijke wolven en ER_Velociraptor zijn behouden. De PBR-variant deelt het Velociraptor-profiel. K blijft de oude proefgroep oproepen.



## 13 december 2026 · ER_MainWorld en diergedrag

De hoofdkaart loopt langs X en Y van -800000 tot +800000 cm. De oorspronkelijke 2465 Landscape-componenten blijven behouden. De uitbreiding gebruikt 224 ruimtelijk geladen Static Mesh-actors ER16_* met complexe collision en 27720 aansluitpunten. Content/ExtinctionReborn/World/Outer16 bevat de meshes. De buitenzone beslaat 216,86566 km² van de 256 km². Sculpt werkt alleen op het oude Landscape. Bij wijzigingen aan de buitenrand van dat Landscape moeten de aansluitingen opnieuw gecontroleerd worden.

Er zijn 27 AERCreature-actors. ER_Kraai gebruikt vlieg-, opstijg-, zweef- en landingsclips. ER_Bat blijft vliegen. De nieuwe dieren zijn Elephant, Hippopotamus, Rhinoceros, Zebra, Lion, Lioness, Crocodile en de tweede neushoorn RhinoWalk. Daarnaast zijn RobotDog, Griffon, MountainDragon, Barghest en Centaur geplaatst. RobotOstrich, MechanicalHeron en MotorcycleDog zijn statische modellen. Alle nieuwe soorten hebben lokale instellingen. De oude vier wolven staan er nog. De T. rex-import is opgeslagen als asset.

ERCreature.h en .cpp sturen vliegen en de stilstand van RhinoWalk. ERCreatureAIController.h en .cpp controleren de lokale speler elke 0,22 seconde. Hert, hinde, zebra, vos en varken vluchten binnen 11,5 m. Vijandige dieren en zombies achtervolgen binnen 13,5 m en doen 6 contactschade binnen 1,55 m met zicht op het doel. Bij vertrouwen vanaf 50 vervalt de reactie. ERSurvivalComponent.h en .cpp beperken schade door alle dieren samen tot één treffer per 1,25 seconde. Honger en dorst blijven onafhankelijk.



## 13 december 2026 · Atlas92

ER_MainWorld bevat nu alle 102 gevraagde soorten als werkende prototypes of eerdere modellen. Van de 119 actieve AERCreature-actors zijn 92 nieuwe, nadrukkelijk gestileerde proefmodellen. Deze zijn geen definitieve realistische assets. De overige 27 bevatten varianten en extra soorten. De gebruiker wil uiteindelijk realisme zoals de bestaande wolf. Zie CREATURE_LOCATIONS.md voor vindplaatsen vóór Play.

Onder Content/ExtinctionReborn/Creatures/Atlas92 staan de modellen, skeletten, clips en materialen. De 102 nieuwe externe actorbestanden omvatten 92 wezens en tien bassindelen. De vorige actors zijn behouden. ERCreature.h, ERCreature.cpp en ERCreatureAIController.cpp regelen de lokale zwemroutes, vleugelhoogte en extra vlucht- en achtervolgingsreacties. 59 nieuwe actors bewegen op land, 13 in de lucht en 20 in het transparante proefbassin. De struisvogel en kip blijven op de grond.

Back-up onder Saved/Backups/Before92 inclusief merged.txt. Blender-bronnen en plaatsingsscripts onder Saved/FaunaA met export in Atlas92. World16Test/Saved/Logs/atlasAudit.log bevestigt voor alle 92 na 80 gesimuleerde seconden een mesh, animatie-instantie en minstens 201 cm maximale verplaatsing vanaf de start. Hoofdproject Win64 Editor-build geslaagd. Map Check zonder fouten of waarschuwingen. Play In Editor startte alle 119 controllers. De twee bekende opstartmeldingen Condition failed blijven aanwezig.
## Vervolg Atlas92

De 92 proefmodellen hebben eenvoudige vormen en vlakke kleuren. Vervang ze per soort door anatomisch overtuigende modellen met passende animaties en huid, veren of vacht. Behoud de bestaande ID en AI. De test bevestigt verplaatsing en controleert geen realistisch voetcontact. Het bassin gebruikt begrensde routes zonder echt watersysteem. De dieren staan dicht bij elkaar, delen standaardcapsules en kunnen elkaar kruisen. De alligator kon in de test de stilstaande speler bij de start bereiken. Controleer de spreiding en balans voordat deze opstelling als speelwereld dient.

## 13 december 2026 – Tools & Equipment
H1 gebruikt voorlopig stations in de tas en een wachtrij met 34 recepten. H2 gepauzeerd. Zie [H1_STATUS.md](H1_STATUS.md).

## 13 december 2026 – tweede H1-build
L voor tijdelijke stations met passend model. Duikmasker en fles samen verlengen luchtvoorraad. Spelweer gebruikt twee consolevariabelen. Zie [visuele tests](H1_VISUAL.md).

## 14 december 2026 – hoofdstuk 1
L plaatst of verpakt de kist, de bijbehorende kit blijft beschermd. In zwemmodus stijgt de speler met spatie en daalt met linker Ctrl. Zie [H1_POLISH.md](H1_POLISH.md).

## 14 december 2026 – opslagkisten
Elke kist heeft 24 stapels. Open met E, wissel met Next en haal terug met Withdraw. Maximaal 256 plaatsingen per profiel. Zie [H1_CHESTS.md](H1_CHESTS.md).

## 14 december 2026 – zwemmen en duiken
Bij onderdompeling daalt de luchtvoorraad. De duikset verlaagt het verbruik tot een kwart. Vanaf 20% lucht volgt een waarschuwing. Zie [H1_WATER.md](H1_WATER.md).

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
