# Omgeving

ER_MainWorld bevat de speelwereld met World Partition. De bestaande vegetatie, bergen, kust en waterpartijen gebruiken de lokale assets. De achtergrond van ER_MainMenu is apart opgebouwd. De menufoto is de standaardkeuze. De alternatieve scène bevat onder andere een hert, wolf, vogels, bergen, zwevende eilanden en water.

## Vulkanen

De landvulkaan, oostelijke en westelijke stoombron en eilandpluim zijn AERVolcanicVent-actors. Voorheen schreef de voorvertoning iedere 0,08 seconde nieuwe instanties naar de opgeslagen AshCloud- en Cinders-componenten. Unreal registreerde daardoor een wijziging in elk extern pakket.

De editor animeert nu tijdelijke componenten buiten de pakketten. De opgeslagen componenten leveren de meshes, materialen en transformaties. Alleen hun oude stilstaande beeld is tijdens de weergave van de voorvertoning tijdelijk verborgen. Bij het afmelden worden de tijdelijke componenten opgeruimd. Play blijft het oorspronkelijke pad gebruiken. De wijzigingsregistratie van Unreal blijft intact.

## Lokale objecten in World/Nature61

- SM_NV61_AntHill
- SM_NV61_Bank
- SM_NV61_Basalt
- SM_NV61_Berries
- SM_NV61_Bluff
- SM_NV61_Cactus
- SM_NV61_Cascade
- SM_NV61_Cave
- SM_NV61_Crater
- SM_NV61_Dam
- SM_NV61_Den
- SM_NV61_Litter
- SM_NV61_Log
- SM_NV61_Mushrooms
- SM_NV61_Nest
- SM_NV61_Pine
- SM_NV61_Ravine
- SM_NV61_Reeds
- SM_NV61_Roots
- SM_NV61_Shrub
- SM_NV61_Snag
- SM_NV61_Vines
- SM_NV61_Water
