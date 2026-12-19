# Hoofdstuk 1 – zwemmen en duiken, 14 december 2026

## Bediening
W beweegt in de kijkrichting, linker Ctrl duikt en spatie laat de speler stijgen. Laat los om op diepte af te remmen. Bij het oppervlak blijft het hoofd boven water. De speler kan op het land weer sprinten. De achtergrondkleur volgt de positie van de camera, de luchtvoorraad volgt het gezicht van het personage.

Het spel rekent met 45 seconden basislucht. Dive Mask en Dive Tank moeten beide zijn uitgerust om het luchtverbruik tot een kwart te verlagen. De voorraad herstelt boven water. De spelmechaniek heeft geen afzonderlijke flesvulling. Vanaf 20% lucht waarschuwen HUD en inventory. Bij nul lucht daalt de gezondheid tot de speler weer lucht krijgt.

## Metingen
Development/Saved/Logs/WaterPIE.log bevat de laatste grafische PIE-proef in ER_MainWorld. Alleen in de ontwikkelkopie start -ERH1Field -ERWaterPIE een tijdelijk Unreal PhysicsVolume. Geen wateroppervlak of wijzigingen opgeslagen in het level. De proef verplaatste de speler naar het testvolume, bediende linker Ctrl en spatie via de spelerscontroller en verplaatste de speler op het einde terug naar land.

Na loslaten zakte de speler eerst circa 3,77 m verder en bleef zakken. Na correctie was dat 34,6 cm en bleef Z op 499,2 cm tot het opstijgen. De eerste twee seconden kostten 2,008 luchteenheden zonder uitrusting, de volgende twee 0,499 met de set. De test verlaagde daarna de restvoorraad tot 0,1 om de grens te controleren. De gezondheid daalde bij luchttekort en bleef na bovenkomen op 88,66. Na uitdrijven was de luchtvoorraad weer 45. Op land stonden zwemmodus en onderdompeling uit.

Beelden in Saved/Quality102/Diving.png, AirMenu.png en Oxygen.png. De visuele proef toont de kleurcorrectie en de HUD in een tijdelijk, onzichtbaar testvolume. Een afgewerkt wateroppervlak, golven, natuurlijk in- en uitlopen via een oever, gedragen duikmodellen, zwemanimaties en controle van de derde persoon bij de waterlijn blijven open.

De acht aangepaste bronbestanden staan in Saved/Quality102/WaterChanges.txt. De back-up staat in Saved/Backups/WaterPIE. De tijdelijke proefcode in Development/Source/ExtinctionReborn/ERFieldEquipment.cpp is niet overgezet. Hoofdstuk 2 blijft gepauzeerd.

Hoofdproject gebouwd met UE 5.8 en Visual Studio Community 2026. Saved/WaterBuild.txt meldt Succeeded en Saved/Logs/WaterTests.log meldt 8/8 geslaagde tests, exitcode 0.