# Kwaliteitseisen voor de 102 creatures

Deze afspraak van 13 december 2026 vervangt alle eerdere toestemming voor proefmodellen in de speelwereld. ARK: Survival Ascended en Red Dead Redemption 2 dienen alleen als visuele referentie. Geen assets uit die games kopiëren.

## Huidige stand

Raadpleeg CREATURE_QUALITY_102.csv voor de 102 soorten en CREATURE_ASSET_AUDIT.csv voor individuele bestanden. Ontbrekend betekent dat er geen goedgekeurd speelbaar model is. De kolom met historische assetpaden zegt niets over plaatsing in de huidige wereld. Van de laatste 102 koppelingen zijn 87 gegenereerde tussenmodellen en drie expliciete low-poly-modellen afgekeurd. De overige twaalf zijn niet vrijgegeven. De generieke ID Bird blijft buiten de lijst.

De controle van de opgeslagen ER_MainWorld vond geen ERCreature. De twee statische modellen SM_trex_highpoly en velociraptor blijven op uitdrukkelijk verzoek als decoratie. Verander hun rol niet automatisch. Behoud de bestaande bronbestanden en C++-systemen. Gebruik de oude testoptie -ERWildlife en plaatsingsscripts niet in een speelbare wereld.

## Voorwaarden voor plaatsing

1. Budget €0. Controleer herkomst, maker, licentie, commerciële gebruiksrechten, wijzigingen en verplichte naamsvermelding. Gebruik betrouwbare aanbieders of aangeleverde bestanden met aantoonbare rechten. Bij twijfel blijft de soort ontbreken.
2. Beoordeel een volledig realistisch model in een aparte inspectiewereld. Geen low-poly, cartoon, 2D-dieren, primitieve vormen, slechte anatomie of placeholders. Vergelijk anatomie, silhouet en verhoudingen met soortspecifieke referenties. Controleer huid, schubben, vacht of veren met PBR onder verschillende lichtomstandigheden, bij voorkeur 2K of 4K.
3. Controleer skelet, gewichten, gewrichten, vervorming, voeten en worteltransformatie. Beoordeel alle relevante bewegingen en overgangen in realtime, inclusief bochten, starten, remmen en rust. Stem paslengte en afspeelsnelheid af. Test waar relevant opstijgen, landen en zwemmen.
4. Meet lengte en hoogte in centimeters naast het personage. Behandel de capsule van 192 cm niet als gemeten lichaamslengte. Test PhysicsAsset, capsule, grondcontact, hellingen, obstakels en botsingen met de speler.
5. Integreer uitsluitend via bestaande ID's en C++ voor gameplay en animatie. Maak een back-up, compileer en test in de aparte kopie. Leg beeldcontrole, testresultaten, bron en beperkingen vast. Plaats pas in ER_MainWorld als alle eisen zijn aangetoond en plaatsing is gevraagd.

## Beperkingen van de inventaris

De technische controle gebruikt het UE 5.8-assetregister. Het aantal clips telt sequences op hetzelfde skelet en zegt niets over inhoud of kwaliteit. Een PhysicsAsset-verwijzing bewijst geen correcte botsing. Registergegevens kunnen ontbreken. Er is geen volledige visuele keuring van elke animatie uitgevoerd. De twee CSV's zijn een momentopname. Saved/Quality102/report.py gebruikt de historische koppelingen en mag latere handmatige goedkeuringen niet overschrijven.

## Bronnen

De maker vermeldt low-poly op de Fab-pagina's van [Velociraptor](https://www.fab.com/listings/5d5fa3d3-4459-4677-be46-c686f733908c), [Stegasaurus](https://www.fab.com/listings/b8168028-5a5a-4775-823f-f65db06a5f9f) en [Pachycephalasaurus](https://www.fab.com/listings/17e0841e-f1d6-4e26-8dd0-1024cfe1d661). Deze afwijzing betreft de geanimeerde modellen van Ferocious Industries. De decoratieve Velociraptor is een apart bestand. [Animal Variety Pack](https://www.fab.com/listings/2dd7964c-a601-4264-a53d-465dcae1644c) blijft beschikbaar voor inspectie. Eerdere zoeklijsten zijn geen bewijs van rechten.
