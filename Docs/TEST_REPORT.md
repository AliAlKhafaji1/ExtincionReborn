# Testverslag voor SurvivalWorld

Unreal Engine 5.8.4 op Windows, Development Editor. De speeltest draaide via Play In Editor in een aparte kopie. De menustappen riepen de echte actiehandlers aan. Ze bewijzen geen volledige muis-, toetsenbord- of controllertest. De hoofdwereld is daarna ook in de eigen editor geopend.

## Controle van de vier externe vulkaanactors

| Meting | Vóór opslaan | Na 3 seconden | Na 6 seconden |
|---|---:|---:|---:|
| Oude animatie in de kopie | 4 | 4 | 4 |
| Nieuwe animatie in de kopie | 0 | 0 | 0 |
| Nieuwe editorstart in de kopie | 0 | 0 | 0 |
| Vier bewust aangemelde wijzigingen in de kopie | 4 | 0 | 0 |

De test telde de gewijzigde kaart- en inhoudspakketten. Opslaan meldde in alle vier de runs succes. De laatste run gebruikte Modify op de vier actors, zonder hun eigenschappen te veranderen. De tijdelijke rookinstanties veranderden zichtbaar van positie in de gemeten transformaties terwijl de opgeslagen pakketten schoon bleven.

In het eigen ER_MainWorld waren na 3, 10 en 25 seconden vier actors en zeven gevulde tijdelijke buffers aanwezig. Alle drie de metingen leverden nul gewijzigde pakketten op. De statusbalk toonde **All Saved**. De controlesommen voor het projectbestand, de kaart en de vier externe actorbestanden waren voor en na het openen gelijk. Map Check gaf nul fouten en nul waarschuwingen. Elders in de log staan nog [bestaande meldingen](KNOWN_ISSUES.md).

## Diagnose en hertest

- ER Volcanic Zone - Ash and Eruptions, ER53 East steam vent, ER53 West steam vent en ER55 Island plume delen dezelfde C++-klasse. Alle vier de bestanden waren beschrijfbaar. De oorspronkelijke log bevestigde dat Unreal ze met succes wegschreef.
- De klasse overschrijft OnConstruction en PostEditChangeProperty niet en roept MarkPackageDirty niet rechtstreeks aan. Wel activeert PostRegisterAllComponents de voorvertoning. BatchUpdateInstancesTransformsInternal roept in deze engineversie Modify aan. Elke volgende animatiestap kon zo de opgeslagen componenten opnieuw wijzigen.
- Open ER_MainWorld, laat een perspectiefvenster actief en wacht 25 seconden. De [alleen-lezen controle](../Tools/observe_volcanic_vents.py) kan vanuit de Unreal Python-console worden uitgevoerd. Zoek MAIN70 in de Output Log. Gebruik uitsluitend een kopie om doelbewust actors te wijzigen en opnieuw op te slaan.

## Menu, opslag en herstel

| Scenario | Uitkomst |
|---|---|
| 1–4. Start, hoofdmenu, New Game en ER_MainWorld | Geslaagd in PIE. De aparte menukaart opent en de nieuwe wereld bereikt Play. |
| 5–7. Verzamelen, bouwen en opslaan in een kist | Geslaagd met een testopstelling die ook bouwmateriaal toevoegt. Gathered en Built waren beide 1. |
| 8. Opslaan, terugkeren en laden | Geslaagd. Handmatige opslag en terugkeer naar het hoofdmenu zijn doorlopen. |
| 9–11. Volledig afsluiten, herstart en Continue | De testeditor is afgesloten en een nieuw proces heeft de wereld hervat. |
| 12. Herstel van alle gegevens | Steekproef. Eén vloer, één kist, één stapel, 12 hout en positie (-200, 0, 106.392) bleven gelijk. Alle andere mogelijke toestanden zijn niet uitputtend gecontroleerd. |
| 13. Dubbele objecten | Geen verdubbeling van de getelde vloer en kist na laden. |
| 14. Meerdere saves | Twee afzonderlijke sleutels via dupliceren. Selectie, hernoemscherm en verwijderbevestiging zijn doorlopen. |
| 15. Beschadigde hoofdversie | Een opzettelijk beschadigd testbestand herstelde via de reservekopie. Dezelfde aantallen en positie zijn gemeten. |
| 16. Compilatie en regressie | Win64 Development Editor slaagde in de kopie en het eigen project. De suite ExtinctionReborn slaagde op 29 van 29 tests, 0 mislukt en 0 overgeslagen. |

De eerste nulmeting had één falende Inventory.Processing-test. De bijgewerkte test onderscheidt het ingepakte en het geplaatste kampvuur. De suite is na de wijziging aan de vulkanen opnieuw uitgevoerd. Geen persoonlijke saves of volledige logbestanden zijn opgenomen.
