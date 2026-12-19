# H1 – persoonlijk personage: assetcontract

De C++-runtime zoekt in `/Game/ExtinctionReborn/Equipment/`. Geen bronfoto's in Git; houd deze privé. Het concept is een referentie, geen mesh. Gebruik uitsluitend eigen of aantoonbaar commercieel toegestane assets. Geen tijdelijke blokmodellen en geen Blueprint-logica.

| Asset | Type | Vereiste |
|---|---|---|
| SK_Survivor | Skeletal Mesh | Gekleed lichaam, correct geschaald en uitgelijnd, eigen rig; gezicht zonder vast gemodelleerde haar/baard voor echte vervanging |
| SK_Arms | Skeletal Mesh | First-person armen met geschikte rig en sockets |
| SK_Hair_01 t/m SK_Hair_08 | Skeletal Mesh | Zelfde skeleton en referentiepose als lichaam |
| SK_Beard_01 t/m SK_Beard_08 | Skeletal Mesh | Zelfde skeleton en referentiepose |
| SK_Brows_01 t/m SK_Brows_08 | Skeletal Mesh | Zelfde skeleton en referentiepose |
| A_TP_Idle, Walk, Run, CrouchIdle, CrouchWalk, Jump, Fall, Float, Swim (prefix op elk) | AnimSequence | Bijpassend skeleton, in-place |
| A_FP_... | AnimSequence | Bijpassende armenrig |

- Base betekent geen extra mesh; geïntegreerde haren in het lichaam worden niet verwijderd. Variants zoeken alleen bij eerste succesvolle body-load; heropen PIE na import. Alleen werkelijke compatibele varianten worden aangeboden. De knoppen veranderen lokaal de outfit en de inventorypreview. Geen materiaalvarianten, groom-simulatie, opslag of netwerkreplicatie in deze ronde.
- Importeer FBX/GLB via de editor, geen wijziging aan hoofdkaart. Houd een geïsoleerde Development-kopie, schaal op de bestaande capsule, test voetcontact, schouderbeweging, de drie keuzecycli, verschillende camerastanden, 3D-preview en geen clipping. Controleer ontbrekende en incompatibele varianten. Controleer dat de opties verborgen blijven wanneer alle varianten afwezig zijn. Run ExtinctionReborn.H1.AppearanceChoices en bestaande regressietests. UE-build en visuele acceptatie staan open.


## 19 december 2026 – door eigenaar goedgekeurde visuele referentie

De eigenaar heeft het persoonlijke survivalconcept (voorkant, zijkant, achterkant en portret) expliciet bevestigd als uiterlijk van het uiteindelijke speelbare personage. Gebruik de lokaal door de eigenaar aangeleverde referentieafbeelding, niet een willekeurige andere avatar. De referentie en bronfoto's blijven buiten GitHub; er zijn geen beeldbestanden aan deze commit toegevoegd.

### Visuele richting

- Realistische, herkenbare digitale weergave van de aangeleverde referentie. Geen stilering, lichaamsidealisering, tijdelijke mannequin of low-poly vervanging in de speelwereld.
- Donker olijfgroene, praktische outdoorjas met capuchon, ritssluiting, zakken en natuurlijke stofplooien. Antracietkleurige cargobroek en stevige neutrale wandelschoenen. Geen logo's, militaire bepantsering of wapens als onderdeel van de standaardoutfit.
- Afzonderlijk verwisselbare haar-, baard- en wenkbrauwonderdelen. De eerste stijl per categorie benadert de goedgekeurde referentie. Variaties pas toevoegen na een werkende, goedgekeurde basis.
- PBR-materialen voor huid, verschillende stoffen en schoenmaterialen; consistente referentiebelichting, juiste UV's, normal/roughness maps. Gebruik waar nodig LOD's en meet werkelijk verbruik. Geen visuele claim op grond van een plaatje of code alleen.

### Werkverdeling voor de lokale ontwikkelomgeving

1. Codex behoudt de nieuwere Development-code en voltooit de huidige integratie/build. Deze documentwijziging bevat geen parallelle C++-wijzigingen.
2. Maak eerst lokaal een gekleed, daadwerkelijk rigged model. Een mogelijke gratis lokale basis is MakeHuman/MPFB voor Blender; de kernassets zijn CC0 volgens [het officiële licentieregister](https://static.makehumancommunity.org/about/license.html). [MPFB](https://static.makehumancommunity.org/mpfb.html) is een gratis Blender-personagegenerator. Controleer herkomst en licentie van aanvullende kleding, texturen en bewegingen afzonderlijk. De generator produceert niet automatisch een exacte gelijkenis; handmatige sculpt/fit en visuele beoordeling blijven nodig.
3. Bewaar privébronmateriaal lokaal. MetaHuman is een mogelijke alternatieve productiepijplijn, maar [Mesh to MetaHuman](https://dev.epicgames.com/documentation/metahuman/mesh-to-metahuman) vereist een geschikte mesh of opname en gebruikt een cloudbackend bij het aanmaken van een MetaHuman. Gebruik deze route alleen na afzonderlijke toestemming voor overdracht van persoonsgebonden materiaal. Geen upload in deze ronde.
4. Exporteer en importeer in de aparte Development-kopie, schaal op de bestaande capsule en volg de runtime assetnamen hierboven. Test eerst één body, compatible armrig en basisclips. Maak pas daarna onderdelen voor kleding en cosmetische varianten, inclusief grip-sockets voor gereedschap. Geen Blueprint-gamelogica of animatiegraphs nodig voor het bestaande sequence-afspeelpad.
5. Voer de bestaande C++-regressietests uit, daarna handmatige PIE-validatie van third-person, first-person, bewegen, springen, inventoryinspectie, verwisseling en gebruik van gereedschap. Controleer clipping, voetcontact, zichtbaarheid, framerate en geheugen. Vergelijk met de goedgekeurde referentie vanuit dezelfde hoeken. Documenteer afwijkingen en vraag eindbeoordeling door eigenaar.

Status: concept goedgekeurd; productie en import van het daadwerkelijke model nog niet voltooid. Geen externe modelbestanden geïmporteerd, niets gekocht, geen C++ of wereldbestanden in deze wijziging aangepast.
