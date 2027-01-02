# Hoofdmenu

![Hoofdmenu in Play](Screenshots/MainMenu.png)

De foto met het logo is de standaardachtergrond. De knoppen en de kaart met de laatste opslag zijn interactieve onderdelen. De beelden in [DesignReferences](DesignReferences/) zijn AI-ontwerpen. De beelden in [Screenshots](Screenshots/) komen uit Unreal. De waarschuwing voor het raytracingbudget blijft in de editor zichtbaar.

## Spelen

1. Start Play in ER_MainWorld of open ER_MainMenu. Kies New Game voor een eigen wereld.
2. Geef de wereld een naam, kies het opslaginterval en stel dagcyclus en weer in. Start via Create.
3. Sluit de inventaris en sta op vaste grond. Gebruik het pauzemenu voor opslaan en terugkeren.
4. Met Continue speel je verder in de laatst opgeslagen wereld. Via Load Game beheer je afzonderlijke werelden.

USWMenu is een UUserWidget. De C++-bestanden SWLayout en SWMenu in Source/ExtinctionReborn/UI/MainMenu regelen de schaalbare 16:9-indeling en de acties. Op afwijkende schermformaten kunnen er balken verschijnen. De foto bevat het logo, zodat het meeschuift met de afbeelding. Settings biedt ook een [bewegende 3D-scène](Screenshots/LiveScene-Preview.png). De functies van de fotoversie blijven beschikbaar.

## Schermen uit de ontwikkeltest

| Onderdeel | Wat je kunt doen |
|---|---|
| [New Game](Screenshots/NewGame.png) | Een wereld aanmaken |
| [Load Game](Screenshots/LoadGame.png) en [selectie](Screenshots/Select.png) | Laden, kopiëren, [hernoemen](Screenshots/Rename.png) of [verwijderen met bevestiging](Screenshots/Delete.png) |
| [Character](Screenshots/Character.png) | Spelerinformatie bekijken |
| [Settings](Screenshots/Settings.png) | Weergave, geluid, muis en menuachtergrond instellen |
| [Multiplayer](Screenshots/Multiplayer.png) | Ontwikkelstatus bekijken |
| [Credits](Screenshots/Credits.png) | Aftiteling bekijken |
| [Pauze](Screenshots/Pause.png) | Hervatten, opslaan of terug naar het hoofdmenu |

Zie ook [opslag](SAVE_SYSTEM.md) en [testdekking](TEST_REPORT.md).
