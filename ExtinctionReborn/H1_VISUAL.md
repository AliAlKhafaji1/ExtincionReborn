# Hoofdstuk 1 – visuele controle en tweede bouwronde

13 december 2026. Deze ronde vervangt de eerdere melding dat de hoofdeditor alleen de oude module bevat. H2 blijft gepauzeerd. Geen wijzigingen in de opgeslagen kaart, dinosaurussen of gebruikerssaves. Back-up in Saved/Backups/H1Visual. De tien gewijzigde bronbestanden staan in Saved/Quality102/H1visualchanges.txt.

## Visuele tests in ER_MainWorld

Op de eerste herbouwde hoofdversie zijn in Play In Editor het HUD, de rugzak, crafting, itemdetails, de zoekopdracht axe, slepen naar hotbarslot 1, selectie met 1 en wisselen met V gecontroleerd. De gemaakte Stone Axe verscheen in de rugzak en de hotbar. De camera veranderde. Het speelbare lichaam, de handen en de bijl waren niet zichtbaar. De overige toetsen, combinaties, kleding, individuele ingrediënten en alle 35 recepten zijn niet afzonderlijk met de muis doorlopen.

Stat FPS in de kleine editorviewport van circa 840 × 755 pixels, stilstaande speler en geen actieve 3D-preview. Drie aflezingen in de wereld gaven 119,96 / 119,97 / 119,93 fps bij 8,34 ms. Met inventory 119,64 / 118,99 / 117,99 fps bij 8,36–8,48 ms. Korte momentopnames. Nog meten op volledig scherm met previews, drukke wereld, GPU-tijden, geheugen en percentielen.

## Bouwhamer en 3D-preview

[Wooden Hammer 01](https://polyhaven.com/a/wooden_hammer_01) van Poly Haven. [CC0](https://polyhaven.com/license), €0, commercieel gebruik toegestaan. Bronbestanden in Saved/Quality102/Hammer, vijf bestanden gecontroleerd tegen MD5 van de aanbieder. Eén mesh van circa 28 cm, één materiaalinstantie en drie 4096 × 4096 texturen. Runtimepad /Game/ExtinctionReborn/Equipment/SM_BuildingHammer. Bronmesh bewaard in Equipment/Hammer.

De eerste opname was leeg, bij draaien verscheen tijdelijk een schaakbord. Voorladen en herhaalde opname op 0,12, 0,65 en 2 seconden toegevoegd. De afzonderlijke grafische test gebruikte de werkelijke C++-preview via Inspect en een stap van 90 graden. De twee opnamen in Saved/Quality102/hammer0.png en hammer1.png tonen het materiaal en de rotatie. De smalle zijde blijft donker. Bij trage eerste shadercompilatie kan nog een extra draai nodig zijn. Muiswiel en weergave in de hand moeten nog in PIE worden beoordeeld. Geen modellen van lage kwaliteit geplaatst.

## Technische uitbreiding

- L plaatst de geselecteerde stationskit bij vlakke grond en vrije ruimte. Opnieuw L binnen 3,5 m pakt hem in. Eén tijdelijke plaatsing per type per speler. De kit blijft in de tas. Recepten en kist vereisen nabijheid na plaatsing. Zonder plaatsing blijft het bestaande inventorygedrag behouden. Plaatsingen worden niet opgeslagen. Nog controleren op randen, blokkades, laden, verliezen van de kit en afzonderlijke kistinhoud.
- De werkbank, oven, het kampvuur en de kist vereisen respectievelijk SM_Workbench, SM_Furnace, SM_Campfire en SM_StorageChest met eenvoudige collision. Alle vier ontbreken. Ook SM_RepairStation en SM_CookStation ontbreken. Er wordt geen vervangende geometrie geplaatst.
- DiveTank als 35e recept via werkbank, 5 metaal en 2 leer. Met masker en fles daalt de spelvoorraad viermaal langzamer. De zuurstofmeter verschijnt bij een ondergedompeld gezicht in een water-PhysicsVolume en tijdens herstel. Lucht herstelt boven water. Dit is een spelmechaniek. Geen onderwatertest in de kaart, geen aparte flesvulling of zwemanimaties.
- er.Weather.Celsius en er.Weather.Rain sturen de bestaande blootstellingsberekening geleidelijk. Normaal 20 en 0. De consolewaarden zijn gedeeld binnen het proces. Een zelfstandig dynamisch weermodel en visuele neerslag ontbreken. De functies voor lucht en begrenzing van regen hebben automatische tests.

## Ontbrekende inhoud

Goedgekeurde modellen ontbreken voor de overige acht gereedschappen, kleding, rugzakken, duikset, personage en armen. Grip-sockets, eerste- en derdepersoonsclips, pasvorm, belichting vanuit alle richtingen en collision moeten nog worden gevalideerd. Voer een volledige visuele regressietest uit zodra die inhoud beschikbaar is. H2 blijft uitgesteld.
## Afsluiting

Hoofdproject opnieuw gebouwd met UE 5.8 en VS Community 2026. Saved/H1build.txt meldt Succeeded. Saved/Logs/H1tests.log bevat 7/7 geslaagd, exitcode 0. Saved/Logs/H1field.log bevat PASS voor save en veld. Heropend met 0 kaartfouten en 0 kaartwaarschuwingen. Tweede PIE via MCP gestart en beëindigd, HUD en dalende waarden zichtbaar. De synthetische I-toets via Slate opende zonder bevestigde viewportfocus geen menu. Eerste PIE met focus en fysieke invoersimulatie werkte. Controleer invoer met focus opnieuw. De editor is open. Geen actieve test meer. Twee algemene LogAutomationTest-meldingen "Condition failed" vóór engine-initialisatie bij de eerste start zijn niet herleid tot een mislukte projecttest.

## 14 december 2026 – 3D-itemweergave
ERItemDetailsWidget.cpp en .h en EREquipmentView.cpp. Modelvak van 72 naar 122 UMG-eenheden, dynamische camera op acht hoeken van het model, verrekijker onder 42 graden, één naam en hergebruikte tooltip. Muiswiel draait boven het model en scrolt ernaast. Development ERFieldEquipment.cpp test beide via Slate. Eerste test zocht op ongeschaalde breedte, hersteld met de geometrie van de ScaleBox. PIE bevestigd met verrekijker, kist plaatsen en inpakken, inventory en uitrusting. 3971 frames offscreen, gemiddeld 8,54 ms en p95 9,27 ms. Bewijs in Development/Saved/ItemViewBeforeWheel.png, ItemViewInspect.png en ItemViewAfterScroll.png. Logs ItemViewPIE.log en ItemViewTests.log. Back-up Saved/Backups/ItemView.
Nog te beoordelen bij andere resoluties. Verrekijker oogt donker. Geen spelersmodel geïmporteerd. De gratis versie van https://3dpeople.com/en/product/30017-vivian/ is alleen voor evaluatie. Volgende stap blijft een commercieel bruikbaar, gekleed model met passende clips.

## 19 december 2026 – Windows-build en visuele acceptatie
GitHub-kopie op commit be625e6: gebruiker toont Result: Succeeded (18,97 s; module gecompileerd en gelinkt). PIE ER_MainWorld start, bestaande wereldobjecten, HUD, dalende survivalwaarden, inventory en vervaardigde Stone Pickaxe zichtbaar in de interface. De nieuwe melding '3D character model unavailable' is zichtbaar: de personagepreview heeft geen geladen skeletmesh; gebruiksmodel, armen en itempreview zijn nog niet visueel bevestigd. De gebruiker meldt onzichtbare gameplaymodellen. De kaart toont schaakbordmateriaal. Git-tree gecontroleerd: geen Content-bestanden; Content/ wordt genegeerd. Geen assets of wereld aangepast. Volgende actie: lokale Equipment-map inventariseren (SK_Survivor, SK_Arms, SM_StonePickaxe en bestaande goedgekeurde modellen), daarna geschikte assets koppelen en in PIE testen. Geen claim dat H1 visueel af is.
