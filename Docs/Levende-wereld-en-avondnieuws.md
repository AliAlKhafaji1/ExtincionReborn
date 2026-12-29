# Extinction Reborn — Levende wereld en avondnieuws

**Ontwerpvoorstel voor ER_MainWorld.** De uitvoering en tests staan nog open. Eerst de dieren en het gebeurtenissenlogboek, later de uitzendingen.

## Wat de speler merkt

Bij het starten of laden ziet de speler de dieren die in de omgeving thuishoren. Tijdens een tocht worden nieuwe gebieden actief. Bij terugkeer kan dezelfde gewonde wolf er nog zijn, inmiddels hersteld zijn of een spoor naar een ander leefgebied hebben achtergelaten. Afstand alleen mag een dier nooit genezen, verdubbelen of laten verdwijnen uit de opgeslagen wereld.

## Dieren dichtbij en ver weg

| Afstand tot dichtstbijzijnde speler | Voorgestelde simulatie |
| --- | --- |
| 0–150 m | Volledige AI, bewegen, jagen, vluchten en interactie |
| 150–500 m | Minder frequente beslissingen en eenvoudiger animaties |
| 500–1.500 m | Groepsbeweging en populaties per leefgebied |
| Verder dan 1.500 m | Opgeslagen toestand per regio en belangrijke individuele dieren |

Dit zijn startwaarden voor prestatiemetingen. Houd zichtbare dieren in beeld en gebruik verschillende afstanden voor in- en uitschakelen om flikkeren te voorkomen. Activeer nieuwe dieren buiten zicht op geldige grond, in water of in de lucht. Houd rekening met de zeven biomen en met bestaande plaatsingen bij de spawn.

Bewaar voor gewonde, getemde, zeldzame en gemuteerde dieren een vaste identiteit, soort, locatie, gezondheid en laatste simulatietijd. Voorkom dubbeltelling wanneer een dier wisselt tussen een groep en volledige AI. Sla de toestand op bij het verlaten van een regio en bij het opslaan van het spel. Nog te beslissen of tijd tijdens afsluiten doorloopt.

## Wereldgeschiedenis

Leg vanaf de eerste fase gebeurtenissen vast met een uniek nummer, speldag, tijd, regio, type, betrokken dieren en uitkomst. Gebruik hetzelfde nummer om dubbele meldingen na herladen te voorkomen. Mogelijke gebeurtenissen zijn migraties, ontdekte mutaties, vulkaanuitbarstingen, stormen en uitzonderlijke kustgolven.

Breid de simulatie later uit met voedselketens, voortplanting, seizoenen, lokale uitsterving en zeldzame individuen. Onderzoek mutaties door bijvoorbeeld straling of vulkanische activiteit.

## ER News — avondjournaal

Elke spelavond rond 20.00 uur vat een eigen nieuwsredactie via radio of televisie de belangrijkste gebeurtenissen sinds de vorige uitzending samen. Gebruik alleen vastgelegde gebeurtenissen. Maak onderscheid tussen bevestigde gebeurtenissen en voorspellingen. Bij een rustige dag volstaat een kort weerbericht. Bewaar eerdere uitzendingen in een archief.

Voorbeeld van een bericht na een geregistreerde migratie

> Dag 37, 06.43 uur — Een kudde mammoeten is vanuit Frostlands naar Pine Valley getrokken.

Mogelijke uitbreiding voor later — noodberichten bij acuut gevaar, regionale ontvangst via herstelbare zendmasten en meldingen over vermiste overlevenden wanneer de simulatie dat ondersteunt.

## Uitvoering en acceptatietests

1. Controleer de bestaande C++-systemen voor leefgebieden, World Partition en opslag. Voeg afstandsbeheer en het logboek toe. Behoud bestaande handmatige plaatsingen.
2. Volg een gewond dier, verlaat de regio en laad de save opnieuw. Controleer identiteit, gezondheid en aantallen. Herhaal bij de afstandsgrenzen en meet frametijd en geheugen.
3. Voeg ecologie, migratie en daarna mutaties toe. Controleer of veranderingen in aantallen verklaarbaar zijn.
4. Bouw het avondjournaal. Test een rustige dag, een uitbarsting en opnieuw laden vlak voor en na 20.00 uur. Elk bericht moet naar een echte gebeurtenis of expliciete voorspelling verwijzen.

Unreal Engine 5.8, gameplay in C++, geen Blueprint-logica, budget €0. Werk met back-ups en test in Development vóór integratie in de oorspronkelijke wereld.
