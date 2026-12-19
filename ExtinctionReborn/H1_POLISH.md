# H1 • 14 december 2026

Dit verslag actualiseert H1_VISUAL.md. Hoofdstuk 2 blijft gepauzeerd. Geen wijzigingen in ER_MainWorld, externe actors, dinosaurussen of persoonlijke saves. Back-up van de broncode onder Saved/Backups/H1Polish. Bestandslijst onder Saved/Quality102/PolishChanged.txt.

## 14 december 2026 – Poly Haven voor hoofdstuk 1

[Licentie CC0](https://polyhaven.com/license). Commercieel gebruik toegestaan, €0 betaald. De 4K glTF-bestanden zijn per bestand vergeleken met de MD5-waarden uit de catalogus. Bronbestanden en de controlesommen staan onder Saved/Quality102/Polish. De PNG-inventarisiconen zijn in Blender gerenderd met de bronmaterialen, inclusief een zevende voor de eerder geïmporteerde bouwhamer. Ze dienen alleen voor de interface.

| Model | Runtime asset onder /Game/ExtinctionReborn/Equipment | Aanpassing |
| --- | --- | --- |
| [wooden_crate_01](https://polyhaven.com/a/wooden_crate_01) | SM_StorageChest | Bak, sluiting en deksel samengevoegd. Box collision. |
| [binoculars](https://polyhaven.com/a/binoculars) | SM_Binoculars | Vier onderdelen samengevoegd. Nanite uit voor glas. |
| [vintage_flashlight](https://polyhaven.com/a/vintage_flashlight) | SM_Flashlight | Nanite uit voor glas. |
| [rusted_spade_01](https://polyhaven.com/a/rusted_spade_01) | SM_Shovel | Schop van circa 110 cm. |
| [wooden_axe_02](https://polyhaven.com/a/wooden_axe_02) | SM_MetalAxe | Metalen kop en houten steel. |
| [rubber_boots](https://polyhaven.com/a/rubber_boots) | SM_TrailBoots | Schoon paar samengevoegd. Alleen preview, geen draagbaar skelet. |

## Bediening en ontwerp

Gebruik I en selecteer een item. De preview draait met het muiswiel. Een grotere afbeelding is gekoppeld aan de tooltip, met dezelfde render target. Er is extra verlichting op een afzonderlijk lichtkanaal voor voorwerpen. De instellingen zijn afgestemd op donkere en lichte materialen.

Sleep de Storage Chest naar een hotbarslot, selecteer het en druk op L op vrije vlakke grond. Vier steunpunten en de zichtlijn worden gecontroleerd. De kist blijft een uitgepakte kit in de rugzak. L binnen 3,5 m pakt hem in. De uitgepakte kit is beschermd tegen dumpen, opbergen en volledig verbruiken. Ctrl + rechtsklik slaat een stapel op en Withdraw haalt de laatste terug. Bij laden en beëindigen worden de tijdelijke plaatsingen opgeruimd. De inhoud wordt als speleropslag bewaard. Geen permanente kistpositie of unieke inhoud per kist.

In zwemmodus volgt W de kijkrichting. Spatie stijgt en linker Ctrl daalt. De waterdetectie vereist een geschikt Unreal PhysicsVolume. De fles wordt in het rugvak weergegeven. Temperatuur en regen zijn console-invoer, geen automatische weersimulatie.

## Acceptatiegrenzen

Geen visueel goedgekeurde modellen voor de stenen bijl, beide houwelen, hengel, werkbank, smeltoven, kampvuur, kook- en reparatiestation. Voor handen, lichaam, gedragen kleding, tassen, duikset en gebruiksanimaties ontbreken compatibele rigs en clips. De preview van de laarzen is een statisch paar. De personagepreview en handposities blijven onbevestigd. Niet visueel gevalideerd zijn fysiek duiken en opstijgen in een echt watervolume, de tooltip met muisaanwijzer, alle recepten via muisklikken en de volledige prestatiebelasting met personage en uitrusting. Gebruik geen tijdelijke modellen in de kaart.

## Resultaten van de grafische proef

De aparte Development-editor heeft ER_MainWorld in PIE geladen en de sessie zonder opslaan beëindigd. Tijdelijke testitems werden alleen in die spelerinventaris uitgegeven. Het hoofdproject krijgt geen automatische testitems. De automatische I-toets liep via de spelerscontroller en opende de rugzak. Dit controleert de game-invoer na focus. Het verkrijgen van focus door een fysiek toetsenbord is hiermee niet opnieuw getest.

De proef plaatste de kist, blokkeerde het weggooien en het verwijderen van de laatste kit, en pakte de kist weer in. De 18 iconen werden geladen. Zes nieuwe modellen en de eerdere hamer zijn als 3D-voorvertoning gerenderd. Het glas van de zaklamp en verrekijker gaf eerst Nanite-waarschuwingen. Deze verdwenen na uitschakeling van Nanite op de twee runtime-assets. De 3D-preview werkt los van de 2D-inventarisiconen.

De PIE-proef rustte het masker, de duikfles en laarzen tegelijk uit. Het rugvak toont nu ook de fles. Temperatuur en regen bereikten de ingestelde 5 °C en 0,85. De ingestelde waarden waren alleen actief in het testproces.

Laatste meting in de grafisch gerenderde PIE-testkopie met een editorvenster van 1280 × 720, inclusief inladen, previewwisselingen en teruglezen van afbeeldingen. Na 200 opwarmframes waren er 3.134 samples in de Slate-tick met gemiddeld 14,31 ms en p95 van 22,66 ms. Dit betreft de editor en is geen GPU-meting of garantie voor een verpakte game.

De 51 nieuwe Unreal-bestanden zijn per SHA-256 vergeleken met de testkopie. Zie Saved/Quality102/PolishAssets.txt. Grafisch testlog in Development/Saved/Logs/PolishPIE.log. Controlebeelden staan in Saved/Quality102. Twee bestaande generieke meldingen van LogAutomationTest bij het opstarten zijn opnieuw gezien vóór PIE. Oorzaak niet vastgesteld.
De hoofdversie is gebouwd met UE 5.8 en Visual Studio Community 2026. Saved/PolishBuild.txt meldt Succeeded. Saved/Logs/PolishTests.log bevat zeven geslaagde regressietests en exitcode 0. De hoofdeditor is geopend. De kaartcontrole meldt nul fouten en nul waarschuwingen. Bij opstarten verschenen de twee oudere algemene Condition failed-meldingen en een melding over het ontbrekende tabblad Unknown.
