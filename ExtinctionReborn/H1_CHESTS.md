# Opslagkisten • 14 december 2026

Dit vervangt de eerdere beschrijving van één gedeelde inventaris en tijdelijke kistposities. H2 blijft gepauzeerd. Alleen de zelfstandige spelmodus is getest.

- Maak Storage Chest met drie planken, één touw en een beschikbare werkbank. Selecteer de kit op de hotbar en druk op L op vlakke grond. De kit gaat uit de tas. Per plaatsing is een nieuwe kit nodig.
- Richt van dichtbij op de kist en druk E. Het vakje onder de rugzakbediening toont het kistnummer, de bezetting en de geselecteerde stapel. Ctrl + rechtermuisknop bergt een hele stapel op. Next wisselt van stapel. Withdraw neemt de geselecteerde stapel terug en gebruikt eerst ruimte in bestaande stapels.
- Sluit de inventory met I. Richt op een lege kist en druk op L om de kit terug te nemen. Gevulde kisten kunnen niet worden ingepakt. Richt voor een nieuwe plaatsing naast bestaande kisten.
- F6 bewaart op vaste grond met de inventory dicht. F9 laadt. Geen automatisch opslaan. Elke kist heeft een eigen GUID, positie, draaihoek en maximaal 24 stapels. De getoonde volgnummers kunnen veranderen na inpakken. De ingestelde bovengrens is 256 geplaatste kisten per profiel.
- Oudere saves blijven leesbaar via de bestaande Stored-gegevens. Opslag in de tas blijft beschikbaar met een ongeplaatste kit. Bij plaatsing wordt die inhoud naar de nieuwe kist verplaatst. De oude bronbestanden en kaart zijn niet vervangen door testdata.

## Testbewijs

In de ontwikkelkopie zijn in ER_MainWorld twee kisten gevuld, tegen inpakken beschermd, opgeslagen in een apart ER_Test-profiel, uit het geheugen verwijderd en via de spelerlaadfunctie teruggezet. Beide posities, ID’s, soorten en aantallen zijn gecontroleerd. De eerste is geleegd en ingepakt. In de tweede bleef steen bewaard. Zie Development/Saved/Logs/ChestPIE.log en Saved/Quality102/ChestUI.png. De proef gebruikte de gamefuncties rechtstreeks. De eerste proef testte herladen binnen één PIE-sessie. Zie de vervolgproef voor de muis en herstart. Een echte oude gebruikerssave is niet geopend.

Back-up onder Saved/Backups/ChestWorld. De lijst van acht gewijzigde bronbestanden in het hoofdproject staat in Saved/Quality102/ChestWorldChanges.txt. De aparte testcode met ERChestProbe in Development vereist ook ERCheckSave. Geen testvoorwerpen in de hoofdversie.

Hoofdproject gebouwd met UE 5.8 en Visual Studio Community 2026. Saved/ChestWorldBuild.txt meldt Succeeded en Saved/Logs/ChestWorldTests.log bevat 8/8 geslaagd, inclusief ChestWorld voor de oude opslagstructuur, serialisatie, maximale capaciteit, dubbele ID’s en geneste kits.
## Vervolgproef na volledige herstart

Twee aparte Unreal-editorprocessen met PIE en een geïsoleerd ER_Test_Restart-profiel. Het eerste plaatste een kist, borg 50 hout en 35 steen op via gesimuleerde Ctrl-rechtsklikken in Slate en sloot na opslag af. Het volgende proces laadde de opgeslagen kist met dezelfde GUID, positie, rotatie en beide soorten. Bij openen in exact hetzelfde frame als laden werd de kist niet geraakt. De succesvolle proef opende de kist 0,5 seconde na laden. De synthetische aanwijzer bewoog eerst naar de knoppen. Next selecteerde de houtstapel en Withdraw haalde die terug. Alle steen bleef achter. Beelden staan in Saved/Quality102/ChestNext.png en ChestAfter.png. Logs staan onder Development/Saved/Logs/RestartWrite.log en RestartRead.log. Geen persoonlijke saves gebruikt.

Bij terugnemen worden geschikte stapels eerst aangevuld. Gereedschap en items met een eigen ID blijven afzonderlijk. Bij onvoldoende ruimte of draagvermogen blijft de hele stapel in de kist en toont de interface de reden. Automatische controle met een volle tas en drie stuks hout. 98 plus 3 geweigerd zonder verlies, 97 plus 3 geslaagd. Gewijzigde bestanden in het hoofdproject zijn EREquipment.cpp, ERInventoryComponent.h, ERBackpackWidget.cpp en Tests/ERChapterOneTests.cpp. De extra proefcode voor herstart en muisinvoer blijft uitsluitend in de ontwikkelkopie. Back-up in Saved/Backups/ChestRestart.
De hoofdversie compileerde succesvol. Saved/Logs/RestartTests.log bevat 8/8 geslaagde tests, exitcode 0.
