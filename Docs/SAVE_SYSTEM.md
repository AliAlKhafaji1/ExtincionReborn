# Opslaan en laden

USWSession in Gameplay/SaveSystem bewaart de actieve wereld tussen kaartwissels. Elke wereld heeft een eigen GUID. De bestandsnaam verandert bij dupliceren, terwijl hernoemen de sleutel behoudt. De lijst sorteert geldige werelden op opslagtijd. Continue gebruikt de nieuwste.

## Bestanden per wereld

De lokale map Saved/SaveGames/SurvivalWorld bevat een .sw-hoofdbestand, een eventuele .bak van de vorige geldige versie en een PNG-voorbeeld. Deze bestanden horen buiten Git. De oude ER_Player_ER_MainWorld kan als kopie worden ingelezen.

1. De speler en wereld leveren hun gegevens aan UERPlayerSave. De schrijver controleert de kaart en de geldigheid van de gegevens.
2. Unreal serialiseert de gegevens. De schrijver voegt een CRC32 toe, schrijft naar .tmp, kopieert de bestaande geldige versie naar .bak en vervangt daarna het hoofdbestand.
3. Bij het laden worden grootte, controlesom, gegevenstype, kaart en metadata getoetst. Bij een ongeldige hoofdversie volgt een poging met .bak. Hierbij kan voortgang sinds de vorige geldige opslag verloren gaan.
4. De speler, voorraad, bouwdelen, opslagkisten en de ondersteunde wereldgegevens worden teruggezet. De sessie bewaart ook speeltijd, tijd- en weerinstellingen. Voor grondstoffen wordt rekening gehouden met later ingeladen gebieden.

Standaardinterval voor automatische opslag is vijf minuten. Handmatig opslaan kan via het pauzemenu. Bij een geweigerde opslag blijft de speler in de sessie. De limiet per bestand inclusief controlesom is 32 MiB. Dit is lokale singleplayeropslag. Volledige opslag van ieder dier, tijdelijke meteorieten en gelijktijdige netwerkspelers is nog open.

De [hersteltest](TEST_REPORT.md) gebruikte een afzonderlijke ontwikkelkopie. Beschadig nooit een spelersbestand voor een test.
