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
