# EspTel

[English](README.md) | [Français](LISEZMOI.md) | **Nederlands**

Firmware voor een ESP32 aangesloten op de randapparatuuraansluiting van de
Minitel: de Minitel wordt een Telnet-, WebSocket- en SSH-terminal, bediend met
pagina's in Télétel-stijl (startscherm, hoofdmenu, dienstengids, oproep, einde
van de verbinding met de kosten in francs). Via een webportaal stel je alles in
vanuit een browser en werk je de firmware bij zonder kabel.

Hardware: de EspTel-kaart of een ESP32-WROOM-32-devkit, bedraad zoals de kaart
van iodeo: UART0 op USB (debuggen), UART2 op de Minitel-aansluiting (pinnen
16/17). De firmware stuurt geen enkele andere pin aan: de vrije GPIO's blijven
voor de gebruiker.

Versie: **0.9.1-j9**. Bedoeld voor de Minitel 1B en 2; de Minitel 1 werkt in
beperkte modus (1200 baud, 40 kolommen).

## Inhoud

1. [Installeren en compileren](#installeren-en-compileren)
2. [Eerste start](#eerste-start)
3. [Gebruik op de Minitel](#gebruik-op-de-minitel)
4. [Webportaal](#webportaal)
5. [Wat de ESP32 bewaart](#wat-de-esp32-bewaart)
6. [Mappenstructuur](#mappenstructuur)
7. [Uitproberen op een pc](#uitproberen-op-een-pc)
8. [Technische keuzes](#technische-keuzes)
9. [Geschiedenis](#geschiedenis)

## Installeren en compileren

De map `EspTel` is een Arduino-sketch: de IDE opent `EspTel.ino` en compileert
heel `src/`. De menunamen hieronder zijn die van de Engelstalige IDE.

1. **ESP32-core 2.0.17**: Tools > Board > Boards Manager, "esp32" van
   Espressif, versie **2.0.17** (geen 3.x).
2. **Bibliotheken**:
   - **LibSSH-ESP32** van Ewan Parker, via de Library Manager (getest met
     5.10.0);
   - **WebSockets** van Markus Sattler, via de Library Manager (getest met
     2.7.3);
   - **Minitel1B_Hard**, de fork van iodeo: zip van
     https://github.com/iodeo/Minitel1B_Hard (Code > Download ZIP), daarna
     Sketch > Include Library > Add .ZIP Library. Het moet deze fork zijn, niet
     het origineel, voor de constructor met de ESP32-pinnen.
3. **Board-instellingen**, menu Tools:
   - Board: **ESP32 Dev Module** of **ESP32 WROOM DA**;
   - Partition Scheme: **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)**;
   - Flash Mode: **DIO**;
   - de rest standaard. Seriële monitor op **115200** baud.

> Mislukt het compileren met "Sketch too big ... Maximum is 1310720 bytes",
> dan is de IDE teruggegaan naar het standaard partitieschema (1,25 MB): kies
> opnieuw Minimal SPIFFS. De firmware is 1,4 MB van de 1,9 MB.
> Upload na een wijziging van het schema via USB: de update via het netwerk
> herschrijft de partitietabel niet.

`src/secrets.h` is optioneel voor de firmware (zie
[Eerste start](#eerste-start)); git negeert het.

## Eerste start

- De Minitel vraagt eerst de taal (P01): `1` Frans, `2` Engels,
  `3` Nederlands, dan ENVOI. Later te wijzigen in P50 (keuze `7`).
- De bestandspartitie (LittleFS) wordt geformatteerd: de seriële monitor meldt
  het met `[Fichiers]`.
- De dienstengids krijgt de vooraf ingestelde diensten van iodeo: TEASER,
  HACKER, PAVI (MiniPavi), RETRO (Retrocampus BBS), 3611, CODE (3615co.de),
  SM. TEASER en SM antwoorden niet meer aan de serverkant.
- WiFi: als `src/secrets.h` (een kopie van `src/secrets.example.h`)
  `WIFI_SSID` en `WIFI_MDP` definieert, komt dat netwerk één keer in de lijst
  van bewaarde netwerken. Anders blijft het startscherm staan en opent ENVOI
  het zoeken naar netwerken (P41).
- De Minitel mag voor of na de ESP32 worden aangezet: zolang hij niet
  antwoordt, wordt hij elke 5 seconden gezocht, daarna wordt de pagina
  opnieuw getekend.

## Gebruik op de Minitel

De namen van de toetsen blijven in elke taal Frans, zoals op het toetsenbord
(ENVOI = verzenden, RETOUR = terug, SUITE = volgende, SOMMAIRE = hoofdmenu,
GUIDE = hulp, ANNULATION = annuleren, CORRECTION = wissen, RÉPÉTITION =
opnieuw tekenen).

Overal: SOMMAIRE gaat terug naar het hoofdmenu, RETOUR naar de vorige pagina,
GUIDE opent de hulp van de pagina (behalve P70, tijdens de oproep),
RÉPÉTITION tekent opnieuw. In een veld wist CORRECTION één teken, ANNULATION
het hele veld; het toetsenbord staat in kleine letters, Shift + letter geeft
een hoofdletter.

Rij 0 toont de WiFi-status en de tijd (NTP, tijd van Parijs), hoogstens één
keer per minuut herschreven en nooit voorbij kolom 36; een tijdelijk bericht
met piep verschijnt er als een invoer geweigerd wordt. .vdt-pagina's laten
haar leeg.

### De pagina's

De commandoletters volgen de taal: hieronder staan de Nederlandse.

| Pagina | Rol |
|---|---|
| **P01 Taal** | alleen bij de eerste start (geen taal bewaard, of na "Alles" in P54): nummer en dan ENVOI kiest de taal en opent het startscherm. |
| **P00 Startscherm** | model en snelheid van de Minitel, netwerk, IP-adres. Gaat naar het hoofdmenu bij ENVOI of na de ingestelde wachttijd (P50). Vervangen door de pagina `MIRE` als die is geüpload. |
| **P10 Hoofdmenu** | `1` dienstengids, `2` directe verbinding, `3` WiFi, `4` instellingen, `5` informatie (het cijfer en dan ENVOI). Een dienstcode en dan CONNEXION/FIN of ENVOI roept hem op; de naam van een .vdt-pagina toont die. |
| **P11 Lokale pagina** | een .vdt-pagina geüpload via het portaal, schermvullend. RETOUR of SOMMAIRE verlaten haar. |
| **P20 Dienstengids** | 8 diensten per pagina (SUITE, RETOUR). Nummer en dan ENVOI opent de fiche, nummer en dan CONNEXION/FIN roept op, `+` en dan ENVOI maakt een dienst aan. Hoogstens 30 diensten. |
| **P21 Fiche** | CONNEXION/FIN roept op, `W` wijzigt, `V` verwijdert (P23 bevestigt). Datum van de laatste oproep en totale duur. |
| **P22 Wijzigen** | twee schermen, SUITE en RETOUR gaan van veld naar veld, ENVOI bewaart. Scherm 2: weergave (Videotex, tekst in 40 of 80 kolommen), lokale echo, scrollen, CONNEXION/FIN doorgegeven aan de server (verlaten met Ctrl+R), subprotocol, ping en herverbinden (WebSocket), gebruiker, wachtwoord en sleutel (SSH). |
| **P30 Directe verbinding** | `telnet://host[:poort]` (of zonder voorvoegsel), `ws://`, `wss://`, `ssh://gebruiker@host[:poort]`. SUITE wijzigt de weergave. Na de oproep voegt `T` op de eindpagina de dienst toe aan de gids. |
| **P40 WiFi-netwerk** | status, netwerk, signaal, adres, reden van een mislukking. `1` zoeken, `2` bewaarde netwerken, `3` opnieuw proberen. |
| **P41 WiFi-netwerken** | het zoekresultaat, sterkste eerst. Nummer en dan ENVOI verbindt (P42 als er een wachtwoord nodig is). `*` markeert een bewaard netwerk, `Z` zoekt opnieuw, `V` voert een verborgen netwerk in. 802.1X wordt geweigerd. |
| **P42 WiFi-wachtwoord** | 64 tekens, leesbaar getoond, vooraf ingevuld als het netwerk bekend is. |
| **P43 Bewaarde netwerken** | nummer en dan ENVOI verbindt, `V` en het nummer (`V2`) vergeet. |
| **P50 Instellingen** | het nummer en dan ENVOI laat de waarde doorlopen, meteen bewaard (tabel hieronder). `6` opent het webportaal (P52), `7` wijzigt de taal, `9` de fabrieksinstelling (P54). |
| **P52 Webportaal** | adres, gebruikersnaam en code van het portaal; het portaal leeft alleen zolang deze pagina getoond wordt. Zie [Webportaal](#webportaal). |
| **P54 Fabrieksinstelling** | de gids wissen (de voorinstellingen komen terug), de WiFi-netwerken, de geaccepteerde SSH-hostsleutels, of alles (ook privésleutels en pagina's) en dan herstarten. ENVOI bevestigt, ANNULATION ziet ervan af. |
| **P60 Informatie** | versie, Minitel, geheugen, looptijd, WiFi, MAC, auteur. |
| **P70 Verbinden** | voortgangsbalk; CONNEXION/FIN breekt af. |
| **P71 Aanmelden** | SSH-wachtwoord, als sterretjes (het laatst getypte teken 1,5 s zichtbaar), nooit bewaard, drie pogingen. |
| **P72 Beveiliging** | eerste oproep van een SSH-host: SHA256-vingerafdruk van zijn sleutel, te vergelijken met `ssh-keygen -lf` op de server. ENVOI accepteert en bewaart hem. |
| **P73 Mislukt** | de reden (DNS, TCP, HTTP, hostsleutel gewijzigd...). RÉPÉTITION roept opnieuw op. Als de hostsleutel gewijzigd is, vergeet `V` de oude. |
| **P90 Einde verbinding** | duur en kosten tegen het 3615-tarief van 1990; ENVOI of de ingestelde wachttijd brengen terug naar de beginpagina. |

### Instellingen (P50)

| Nr. | Instelling | Waarden |
|---|---|---|
| 1 | Verbindingsgeluid: twee piepjes bij het begin van de oproep | ja, nee |
| 2 | Kosten na afloop (P90, 1,29 F/min) | ja, nee |
| 3 | Wachttijd van het startscherm voor het hoofdmenu | 3, 8, 15, 30 s |
| 4 | Automatisch terug na het einde van de verbinding | 5, 15, 30 s, nooit |
| 5 | Snelheid van de Minitel, bij de volgende start | auto (`MINITEL_VITESSE_MAX`), 1200, 4800, 9600 |
| 6 | Webportaal | opent P52 |
| 7 | Taal van de pagina's en het portaal, meteen toegepast | Frans, Engels, Nederlands |
| 9 | Fabrieksinstelling | opent P54 |

De commandoletters volgen de taal. Op P21 zijn wijzigen en verwijderen
bijvoorbeeld `M`/`S` in het Frans, `E`/`D` in het Engels en `W`/`V` in het
Nederlands; de pagina's tonen ze.

### Tijdens de oproep (P80)

De Minitel is van de server; CONNEXION/FIN hangt op.

- **Videotex**: alles gaat ongewijzigd door. Voor fiches uit de gids staat het
  toetsenbord in hoofdletters, zoals bij iodeo (Shift + letter voor een kleine
  letter).
- **Tekst in 40 of 80 kolommen** (Telnet, SSH): ENVOI wordt CR, CORRECTION
  DEL, de pijltjes VT100-reeksen. Accenten ontvangen in UTF-8 worden omgezet
  naar Videotex (é, è, à, ç, ô, ½, £...); hoofdletters met accent verliezen
  hun accent. Reeksen die de Minitel niet kent worden verwijderd (titels,
  privémodi, kleuren); in 80 kolommen blijven cursorbewegingen, wissen,
  invoegen, verwijderen, onderstrepen, knipperen en invers.
- In 80 kolommen toont de Minitel 1B accenten die met SS2 gestuurd worden
  slecht: `TEXTE80_ACCENTS` (bovenaan `src/app/Appel.cpp`) staat op 0 en de
  letter verliest daar zijn accent.
- **SSH**: standaard 80 kolommen op de 1B en later. De privésleutel van de
  fiche wordt eerst geprobeerd, dan het wachtwoord (dan keyboard-interactive
  met hetzelfde wachtwoord). Sleutel geweigerd of afwezig: P71.
- **WebSocket met herverbinden**: een verbroken verbinding wordt tot drie keer
  hersteld (na 1, 4 en dan 10 s), gemeld op rij 0; CONNEXION/FIN tijdens het
  wachten ziet ervan af.

## Webportaal

P50, keuze `6`. P52 toont het adres (`http://192.168.x.y` of
`http://esptel.local`), de gebruikersnaam `esptel` en een code van 6 cijfers,
bij elke opening opnieuw gekozen, die de browser vraagt. Zonder WiFi wacht P52
op de verbinding. RETOUR of SOMMAIRE sluit het portaal.

- **Dienstengids**: lijst, wijzigen en aanmaken van een fiche (het veld
  "volledig adres" aanvaardt `wss://host:poort/pad` of `ssh://ik@host`),
  verwijderen, JSON-export (`annuaire-esptel.json`) en import (toevoegen, of
  "alles vervangen"). De SSH-wachtwoorden staan leesbaar in de export.
- **SSH-sleutels**: hoogstens vier privésleutels, met namen uit
  `a-z 0-9 - _` (15 tekens). Een Ed25519-sleutel genereren op de ESP32, of een
  bestaande sleutel uploaden (bestand of tekst, OpenSSH of PEM, met zijn
  wachtwoordzin). De pagina toont de publieke regel voor
  `~/.ssh/authorized_keys` op de server, en de vingerafdruk.
- **Pagina's**: uploaden, downloaden en verwijderen van .vdt-pagina's
  (hoogstens 16 KB, naam uit het bestand: 8 letters of cijfers, geen los
  cijfer). `MIRE.vdt` vervangt het startscherm.
- **Instellingen**: die van P50.
- **WiFi**: bewaarde netwerken (vergeten, toevoegen zonder te verbinden, om
  het portaal niet te onderbreken).
- **Update**: een `EspTel.ino.bin` uploaden (in de IDE: Sketch > Export
  Compiled Binary, de map `build` van de sketch, niet de `.merged.bin`). P52
  toont de voortgang, daarna herstart de ESP32.

Zolang P52 getoond wordt, ziet de IDE de ESP32 ook onder Tools > Port,
rubriek netwerk (`esptel`): uploaden zonder kabel, met de code van P52 als
wachtwoord.

Het portaal gebruikt de webserver en de updater van de ESP32-core: geen extra
bibliotheek.

## Wat de ESP32 bewaart

| Waar | Wat |
|---|---|
| NVS "wifi" | hoogstens 5 netwerken, wachtwoorden leesbaar, het laatst gebruikte eerst |
| NVS "annuaire" | 30 fiches van de gids (formaat v2; v1-fiches worden nog gelezen) |
| NVS "ssh_hotes" | de geaccepteerde SSH-hostsleutels (één per host:poort) |
| NVS "reglages" | de instellingen van P50, waaronder de taal |
| LittleFS `/cles/` | de SSH-privésleutels, **ontsleuteld**: wie de kaart in handen heeft kan ze lezen |
| LittleFS `/vdt/` | de .vdt-pagina's |

LittleFS gebruikt de partitie "spiffs" van het schema Minimal SPIFFS (190 KB).

## Mappenstructuur

```
EspTel.ino                leeg: setup() en loop() staan in src/
src/config.h              pinnen, gewenste snelheid, versie
src/secrets.example.h     sjabloon voor src/secrets.h (optioneel)
src/Langue/               taalkeuze en vertaalde teksten (tr())
src/MinitelIO/            randapparatuuraansluiting: snelheid, identificatie,
                          toetsenbord, rij 0
src/Pages/                pagina-engine, Télétel-stijl, invoervelden
src/Sessions/             gemeenschappelijke Session-interface, Telnet,
                          WebSocket, SSH
src/app/                  de firmware: pagina's, WiFi, gids, oproep
                          (sessietaak), hostsleutels, instellingen,
                          webportaal, LittleFS-bestanden (privésleutels,
                          .vdt-pagina's)
test/decodeur/            test van de toetsenborddecoder (pc)
test/rendu/               de firmware op een pc tegenover een gesimuleerde Minitel
test/portail/             de pagina's van het portaal als HTML (pc)
```

De broncode, het commentaar en het seriële logboek zijn in het Frans.

## Uitproberen op een pc

`test/rendu/simulateur.cpp` laat de echte firmware draaien tegenover een
gesimuleerde Minitel 2, die Videotex interpreteert en op PRO-commando's
antwoordt. Hij drukt elk scherm af en het aantal verzonden bytes (dus de
weergavetijd op 4800 baud). Het compileercommando staat bovenaan het bestand
(Linux of WSL, g++).

Scenario's: zonder argument de gids en oproepen tegenover een nepserver; `j8`
(startscherm en .vdt-pagina, SSH-sleutel, WebSocket-herverbinding); `j7`
(portaal, JSON heen en terug); `j6` (instellingen, fabrieksinstelling);
`allumage` (Minitel aangezet na de ESP32); `j5` (SSH: hostsleutel,
wachtwoord, 80 en 40 kolommen); `j3` (WiFi vanaf de Minitel); `j2` (vraagt
een `src/secrets.h`); `langue` (controleert de GUIDE-teksten in de drie
talen); `premier` (eerste start: taalkeuze op P01). Een tweede argument `en`
of `nl` speelt het scenario in die taal.

`test/portail/apercu.cpp` roept de echte routes van het portaal aan achter een
nepwebserver en schrijft elke pagina als HTML, te openen in een browser.
Commando bovenaan het bestand.

## Technische keuzes

- **arduino-esp32-core 2.0.17**, zoals iodeo; LibSSH-ESP32 5.10.0 is erop
  getest.
- **Minitel1B_Hard voor de weergave**, maar MinitelIO doet zijn eigen
  snelheidsdetectie (begrensd: het origineel blijft eindeloos lussen als de
  Minitel uit staat) en zijn eigen toetsenborddecodering (niet-blokkerend,
  ruwe bytes bewaard voor Videotex).
- **Eén sessie = één FreeRTOS-taak**, de enige die naar de Minitel schrijft
  zolang ze loopt, met een stack die eens en voor altijd bij de start
  gereserveerd wordt: 50 KB toewijzen en vrijgeven bij elke oproep
  versnipperde de heap. `ssh_init` één keer, nooit `ssh_finalize`, om oproepen
  achter elkaar te doen zonder te herstarten. De hoofdlus heeft een stack van
  16 KB om sleutels te ontsleutelen die via het portaal geüpload zijn.
- **CONNEXION/FIN op de Minitel 1B**: de toets start ook de modem, die de
  toets een veertigtal seconden later opnieuw zou sturen. Elke druk stuurt
  daarom PRO1 DECONNEXION; de bevestiging van de Minitel wordt genegeerd.
- **Beveiligde WebSocket (wss) zonder certificaatcontrole**, zoals iodeo; nog
  niet geprobeerd op de Minitel, bij gebrek aan een werkende wss-server.
- **Geen vrije pin aangestuurd**: de niet-bedrade GPIO's blijven beschikbaar
  op de kaart (de blauwe led die op sommige devkits knippert is een zwevende
  pin, zonder gevolg).

## Geschiedenis

Alle mijlpalen zijn gevalideerd op een Minitel, tenzij anders vermeld.

| Mijlpaal | Versie | Inhoud |
|---|---|---|
| J0 | | basis MinitelIO: snelheid, identificatie, toetsenbord, rij 0 |
| J2 | 0.2 | pagina-engine, Télétel-stijl: startscherm, hoofdmenu, informatie |
| J3 | 0.3 | WiFi vanaf de Minitel (P40 tot P43) |
| J4 | 0.4 | dienstengids, directe verbinding, oproep via Telnet en WebSocket |
| J5 | 0.5 | SSH: hostsleutel, wachtwoord, 80 kolommen, ontvangen accenten |
| J6 | 0.6 | instellingen, fabrieksinstelling, GUIDE overal; naam EspTel |
| J7 | 0.7 | webportaal en OTA-update |
| J8 | 0.8 | SSH-sleutels, .vdt-pagina's, WebSocket-herverbinding (uploaden van pagina's gecontroleerd, de rest nog te proberen) |
| J9 | 0.9 | taal: Frans, Engels, Nederlands, gevraagd bij de eerste start (nog te proberen) |

Nog open: accenten typen op het toetsenbord tijdens een SSH-sessie (er wordt
nu niets verzonden).
