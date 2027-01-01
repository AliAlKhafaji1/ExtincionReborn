## ExtinctionReborn • ER_MainWorld • stand tot en met Decal62

Dit overzicht beschrijft het werk in het lokale Unreal Engine 5.8-hoofdproject. De actieve kaart is `/Game/ExtinctionReborn/World/Maps/ER_MainWorld`. De repository kan oudere code bevatten. Dit verslag bewaart de ontwikkelgeschiedenis en de testresultaten. De broncode, kaart en modellen zijn afzonderlijk nodig om de game te herstellen.

### Speler, inventaris en survival
- Gewerkt aan het personage, kleding, rugzak, camera in eerste en derde persoon, bukken, sprinten, zijwaarts bewegen, zwemmen en duiken. Handposities en slagbewegingen per gereedschap aangepast, onder meer voor bijl, schep en pikhouweel. Animaties blijven een aandachtspunt.
- Gezondheid, honger, dorst, uithoudingsvermogen, inventaris, snelbalk, uitrusting, opslagkisten, stapelen, droppen, slijtage en crafting. Opslag en herladen getest voor afzonderlijke onderdelen.
- Los hout, kleine stenen en vezels verzamelen. Bomen vereisen een bijl en grote rotsen een pikhouweel. Gewerkt aan splinters, steenbrokken, vallende stammen, verdwijnen en terugkeer van grondstoffen.
- Cabin58 omvat fundering, houten hut, planten en bessen oogsten, jagen, rauw vlees, kampvuur en koken. Vrij bouwen met afzonderlijke muren en daken blijft een uitbreiding.
- Ores59 bevat 1.000 geplaatste grondstofobjecten. De tien materialen omvatten klei, ijzer, steenkool, zilver, kristal, zand, koper, diamant, zeldzaam mineraal en goud. Smeltoven en alternatieve gereedschapsrecepten toegevoegd.
- Meteorieten trekken een zichtbaar vuurspoor en leveren winbaar erts. Op het vasteland zoekt het spel na 12 seconden en daarna om de vier minuten naar een geschikte plek. Een zilverinslag is in het testlog vastgelegd.
- Nanite60 corrigeerde de tien ertsmaterialen. De opgeslagen materiaalinstellingen zijn in een apart proces gecontroleerd.

### Wereld en landschap
- Zeven bioomgebieden behouden. Pine Valley, Frostlands, Volcanic Zone, Lost City, Badlands, Primal Jungle en South Coast aan de oceaan. De inrichting verschilt per gebied en is nog in ontwikkeling.
- Werk aan landschapsdekking, ijsgrenzen, bergketens, grasdichtheid en zichtafstand, verspreiding van bomen, stenen en planten, oeverovergangen en botsingen.
- Beek bij de spawn, verbredingen, doorzichtig stromend water, rivierdelta, aparte groenige kikkerpoel, oceaangolven en een zichtbare scheiding tussen zoet en zout water. Eilanden voor de kust, een groot centraal bergeiland en drie zwevende eilanden.
- Landvulkaan met lava, afkoeling, rook, as, uitbarstingen, geluid en lavabommen. South Coast kreeg diepe, ondiepe en eilandgebonden vulkanische effecten. Werk aan stoom, puimsteen, eilandvorming en instorting, tsunami’s en begrenzing bij land en andere golven. De volledige interactie met alle kusten is nog te controleren.
- Nature61 plaatste 963 objecten in de hoofdkaart, waaronder grotten, waterval, poelen, ravijn, basalt, krater, dam, riet, struiken, bessen, wortels, paddenstoelen en dierenverblijven. Grot bij X 47 en Y 43 meter. Waterval bij X 52 en Y −44 meter.

### Dieren en vissen
- Life40 geeft 13 geplaatste diermodeltypen een individueel honger-, dorst- en dagritme. Gewerkt aan leefgebieden, uitwijken, grondcontact, drinken, eten en rust. Wild39 beperkt beslissingen op afstand. De AI pauzeert boven 550 meter en hervat binnen 500 meter.
- Aqua45 beschrijft 62 visprofielen met leefgebied en voeding. Koi en karper tellen afzonderlijk als spelprofiel. Dit getal zegt niets over het aantal unieke afgewerkte modellen. De voedselketen is gedeeltelijk gesimuleerd.
- Onderwaterweergave en visplekken, hengel, net en magneet. Negen kikkers bij de aparte poel met waterlelies. Zichtbaarheid en schaal blijven onderdeel van de visuele controle.

### Weer en dynamische natuur
- Dag en nacht, regen, onweer, sneeuw, zandstorm en gebiedsgebonden weersinvloeden. De seizoentemperatuur doorloopt een cyclus van acht speeluren.
- Overstroming en wisselende waterstanden via stijgende, dalende en verbredende poelen. Erosie verlaagt oevers. Verzadigde bodem activeert steenverschuiving in het ravijn.
- Bij droogte kan bliksem brand veroorzaken. Vuur kan overslaan, dieren wegjagen en door regen doven. Droogte verhoogt de dorst van dieren en bodemvocht beïnvloedt de hergroei van bessen en vezels.
- Sneeuwophoping en smelten veranderen materiaal en bodemvocht. Eilandvorming gebruikt de eerdere vulkaancyclus.
- Beperkingen van deze versie zijn tijdelijke toestand per speelsessie, gedeeld lokaal weer voor geladen locaties, sneeuw als materiaaleffect en bewegende rotsen en oevers zonder permanente vervorming van het terrein.

### Laatste correctie • Decal62
De grondkleur liep door tot op de benen van de speler en over los hout. In `ERCharacter.cpp`, `EREquipmentView.cpp` en `ERResourceNode.cpp` is de ontvangst van geprojecteerde materialen uitgeschakeld voor speler, uitrusting en losse grondstoffen. Boomvoeten behouden de overgang. Andere geprojecteerde effecten op de uitgesloten onderdelen vallen hierdoor ook weg.

### Testresultaten
| Controle | Uitkomst |
| --- | --- |
| Nature61 in ontwikkelkopie en hoofdwereld | Builds geslaagd. Versnelde proef liet het vuur uitbreiden van één naar drie plekken en weer doven. Poelbreedte varieerde van 0,77 tot 1,46 keer de uitgangsbreedte. |
| Grot en waterval | Doorgang en dak gecontroleerd. Beelden in Play bekeken. Rotsvormen en waterstralen ogen nog gestileerd. |
| Decal62 in beide projecten | Play zonder beeld bevestigde ontvangst op 0 van 4 speleronderdelen, 0 van 25 losse houtobjecten en 217 van 217 bomen. |
| Herstart | Open vulkaanwijzigingen opgeslagen en oorspronkelijke editor opnieuw gestart. |

### Volgende controles
- [ ] Bij regen naast boom en losse takken in derde persoon visueel controleren. Losse stenen en wisselen van uitrusting meenemen.
- [ ] Verschil tussen editor en Play op grote afstand en de geheugenwaarschuwing voor raytracing onderzoeken.
- [ ] Rotsverschuiving in het ravijn bekijken, water op terreinhoogte laten reageren en natuurtoestand per gebied bewaren.
- [ ] Sneeuw, waterval, rotsen, vegetatie, dieren en vissen op detail en prestaties beoordelen.
- [ ] Volledige survivalroute testen van verzamelen en bouwen tot koken, opslaan en hervatten in een verpakte game.
- [ ] Later een avondoverzicht van wereldgebeurtenissen uitwerken.
- [ ] Lokale code en wereld afzonderlijk met de bestaande branches vergelijken en een herstelbare back-up controleren.

Lokale bronnen voor vervolgwerk zijn onder meer CHANGELOG.md, DEVELOPMENT_PROGRESS.md, KNOWN_BUGS.md, SURVIVAL58.md, AQUATIC_ECOSYSTEM.md en de testlogs van Nature61 en Decal62.
