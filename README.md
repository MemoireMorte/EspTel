# EspTel

**English** | [Français](LISEZMOI.md) | [Nederlands](LEESMIJ.md)

Firmware for an ESP32 plugged into the Minitel's peripheral socket: the Minitel
becomes a Telnet, WebSocket and SSH terminal, driven by pages with the Télétel
look (welcome screen, main menu, directory, call, end of call with the cost in
francs). A web portal lets you set everything from a browser and update the
firmware without a cable.

Hardware: the EspTel board or an ESP32-WROOM-32 devkit, wired like iodeo's
board: UART0 on USB (debugging), UART2 on the Minitel socket (pins 16/17). The
firmware drives no other pin: the free GPIOs are left to the user.

Version: **0.9.1-j9**. Target Minitels: 1B and 2; the Minitel 1 works in a
reduced mode (1200 baud, 40 columns).

## Contents

1. [Install and build](#install-and-build)
2. [First start](#first-start)
3. [Using it on the Minitel](#using-it-on-the-minitel)
4. [Web portal](#web-portal)
5. [What the ESP32 stores](#what-the-esp32-stores)
6. [Source tree](#source-tree)
7. [Trying it on a PC](#trying-it-on-a-pc)
8. [Technical choices](#technical-choices)
9. [History](#history)

## Install and build

The `EspTel` folder is an Arduino sketch: the IDE opens `EspTel.ino` and
builds all of `src/`.

1. **ESP32 core 2.0.17**: Tools > Board > Boards Manager, "esp32" by
   Espressif, version **2.0.17** (not a 3.x).
2. **Libraries**:
   - **LibSSH-ESP32** by Ewan Parker, from the Library Manager (tested with
     5.10.0);
   - **WebSockets** by Markus Sattler, from the Library Manager (tested with
     2.7.3);
   - **Minitel1B_Hard**, iodeo's fork: zip from
     https://github.com/iodeo/Minitel1B_Hard (Code > Download ZIP), then
     Sketch > Include Library > Add .ZIP Library. It must be this fork, not
     the original, for the constructor that takes the ESP32 pins.
3. **Board settings**, Tools menu:
   - Board: **ESP32 Dev Module** or **ESP32 WROOM DA**;
   - Partition Scheme: **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)**;
   - Flash Mode: **DIO**;
   - everything else as default. Serial monitor at **115200** baud.

> If the build fails with "Sketch too big ... Maximum is 1310720 bytes", the
> IDE went back to the default partition scheme (1.25 MB): select Minimal
> SPIFFS again. The firmware takes 1.4 MB out of 1.9 MB.
> After changing the scheme, upload over USB: the network update does not
> rewrite the partition table.

`src/secrets.h` is optional for the firmware (see
[First start](#first-start)); git ignores it.

## First start

- The Minitel first asks for the language (P01): `1` French, `2` English,
  `3` Dutch, then ENVOI. It can be changed later in P50 (choice `7`).
- The file partition (LittleFS) is formatted: the serial monitor reports it
  with `[Fichiers]`.
- The directory gets iodeo's preset services: TEASER, HACKER, PAVI
  (MiniPavi), RETRO (Retrocampus BBS), 3611, CODE (3615co.de), SM. TEASER and
  SM no longer answer on the server side.
- WiFi: if `src/secrets.h` (a copy of `src/secrets.example.h`) defines
  `WIFI_SSID` and `WIFI_MDP`, that network seeds the list of saved networks,
  once. Otherwise the welcome screen stays up and ENVOI opens the network
  search (P41).
- The Minitel can be switched on before or after the ESP32: as long as it
  does not answer, it is looked for every 5 seconds, then the page is redrawn.

## Using it on the Minitel

The key names stay in French in every language, as printed on the keyboard
(ENVOI = send, RETOUR = back, SUITE = next, SOMMAIRE = main menu, GUIDE =
help, ANNULATION = cancel, CORRECTION = delete, RÉPÉTITION = redraw).

Everywhere: SOMMAIRE goes back to the main menu, RETOUR to the previous page,
GUIDE opens the page's help (except P70, during the call), RÉPÉTITION redraws.
In a field, CORRECTION deletes one character, ANNULATION the whole field; the
keyboard is in lowercase, Shift + letter gives a capital.

Row 0 shows the WiFi state and the time (NTP, Paris time), rewritten at most
once a minute and never past column 36; a temporary message with a beep shows
there when an entry is refused. .vdt pages leave it empty.

### The pages

Command letters follow the language: the letters below are the English ones.

| Page | Purpose |
|---|---|
| **P01 Language** | on first start only (no language saved, or after "Everything" in P54): number then ENVOI picks the language and opens the welcome screen. |
| **P00 Welcome screen** | Minitel model and speed, network, IP address. Goes to the main menu on ENVOI or after the set delay (P50). Replaced by the `MIRE` page if one was uploaded. |
| **P10 Main menu** | `1` directory, `2` direct connection, `3` WiFi, `4` settings, `5` information (the digit then ENVOI). A service code then CONNEXION/FIN or ENVOI calls it; a .vdt page name shows it. |
| **P11 Local page** | a .vdt page uploaded through the portal, full screen. RETOUR or SOMMAIRE leave it. |
| **P20 Directory** | 8 services per page (SUITE, RETOUR). Number then ENVOI opens the entry, number then CONNEXION/FIN calls, `+` then ENVOI creates a service. 30 services at most. |
| **P21 Entry** | CONNEXION/FIN calls, `E` edits, `D` deletes (P23 confirms). Date of the last call and total time. |
| **P22 Edit** | two screens, SUITE and RETOUR move between fields, ENVOI saves. Screen 2: display (Videotex, 40 or 80 column text), local echo, scrolling, CONNEXION/FIN passed to the server (then leave with Ctrl+R), subprotocol, ping and reconnection (WebSocket), user, password and key (SSH). |
| **P30 Direct connection** | `telnet://host[:port]` (or no prefix), `ws://`, `wss://`, `ssh://user@host[:port]`. SUITE changes the display. After the call, `A` on the end page adds the service to the directory. |
| **P40 WiFi network** | state, network, signal, address, reason for a failure. `1` search, `2` saved networks, `3` try again. |
| **P41 WiFi networks** | the search, strongest first. Number then ENVOI connects (P42 if a password is needed). `*` marks a saved network, `R` searches again, `H` enters a hidden network. 802.1X is refused. |
| **P42 WiFi password** | 64 characters, shown in clear, filled in if the network is known. |
| **P43 Saved networks** | number then ENVOI connects, `F` and the number (`F2`) forgets. |
| **P50 Settings** | the number then ENVOI cycles the value, saved at once (table below). `6` opens the web portal (P52), `7` changes the language, `9` the reset page (P54). |
| **P52 Web portal** | portal address, user name and code; the portal only lives while this page is shown. See [Web portal](#web-portal). |
| **P54 Reset** | erase the directory (the presets come back), the WiFi networks, the accepted SSH host keys, or everything (private keys and pages included) then restart. ENVOI confirms, ANNULATION gives up. |
| **P60 Information** | version, Minitel, memory, uptime, WiFi, MAC, author. |
| **P70 Connecting** | progress bar; CONNEXION/FIN gives up. |
| **P71 Login** | SSH password, shown as stars (the last typed character visible for 1.5 s), never saved, three tries. |
| **P72 Security** | first call to an SSH host: SHA256 fingerprint of its key, to compare with `ssh-keygen -lf` on the server. ENVOI accepts and saves it. |
| **P73 Failure** | the reason (DNS, TCP, HTTP, host key changed...). RÉPÉTITION calls again. If the host key changed, `F` forgets the old one. |
| **P90 End of connection** | duration and cost at the 1990 3615 rate; ENVOI or the set delay go back to the starting page. |

### Settings (P50)

| No. | Setting | Values |
|---|---|---|
| 1 | Connection sound: two beeps when the call starts | yes, no |
| 2 | Cost after a call (P90, 1.29 F/min) | yes, no |
| 3 | Welcome screen delay before the main menu | 3, 8, 15, 30 s |
| 4 | Automatic return after the end of a connection | 5, 15, 30 s, never |
| 5 | Minitel speed, at next start | auto (`MINITEL_VITESSE_MAX`), 1200, 4800, 9600 |
| 6 | Web portal | opens P52 |
| 7 | Language of the pages and the portal, applied at once | French, English, Dutch |
| 9 | Reset | opens P54 |

Command letters follow the language. For example, on P21 edit and delete are
`M`/`S` in French, `E`/`D` in English and `W`/`V` in Dutch; the pages show
them.

### During the call (P80)

The Minitel belongs to the server; CONNEXION/FIN hangs up.

- **Videotex**: everything goes through as is. For directory entries, the
  keyboard is in capitals like iodeo's (Shift + letter for lowercase).
- **40 or 80 column text** (Telnet, SSH): ENVOI becomes CR, CORRECTION DEL,
  the arrows VT100 sequences. Accents received in UTF-8 are turned into
  Videotex (é, è, à, ç, ô, ½, £...); accented capitals lose their accent.
  Sequences the Minitel does not know are removed (titles, private modes,
  colours); in 80 columns, cursor moves, erasing, insert, delete, underline,
  blink and reverse remain.
- In 80 columns, the Minitel 1B shows accents sent with SS2 badly:
  `TEXTE80_ACCENTS` (at the top of `src/app/Appel.cpp`) is 0, and the letter
  loses its accent there.
- **SSH**: 80 columns by default on the 1B and later. The entry's private key
  is tried first, then the password (then keyboard-interactive with the same
  password). Key refused or missing: P71.
- **WebSocket with reconnection**: a dropped link is restored up to three
  times (after 1, 4 then 10 s), announced on row 0; CONNEXION/FIN while
  waiting gives up.

## Web portal

P50, choice `6`. P52 shows the address (`http://192.168.x.y` or
`http://esptel.local`), the user name `esptel` and a 6-digit code drawn at
each opening, which the browser asks for. Without WiFi, P52 waits for the
connection. RETOUR or SOMMAIRE closes the portal.

- **Directory**: list, edit and create an entry (the "full address" field
  takes `wss://host:port/path` or `ssh://me@host`), delete, JSON export
  (`annuaire-esptel.json`) and import (append, or "replace all"). SSH
  passwords are in clear in the export.
- **SSH keys**: four private keys at most, named `a-z 0-9 - _` (15
  characters). Generate an Ed25519 key on the ESP32, or upload an existing key
  (file or text, OpenSSH or PEM, with its passphrase). The page shows the
  public line to put in the server's `~/.ssh/authorized_keys`, and its
  fingerprint.
- **Pages**: upload, download and delete .vdt pages (16 KB at most, name
  taken from the file: 8 letters or digits, not a lone digit). `MIRE.vdt`
  replaces the welcome screen.
- **Settings**: those of P50.
- **WiFi**: saved networks (forget, add without connecting, so the portal is
  not cut off).
- **Update**: upload an `EspTel.ino.bin` (in the IDE: Sketch > Export
  Compiled Binary, the sketch's `build` folder, not the `.merged.bin`). P52
  shows the progress, then the ESP32 restarts.

While P52 is shown, the IDE also sees the ESP32 under Tools > Port, network
section (`esptel`): upload without a cable, with the P52 code as password.

The portal uses the ESP32 core's web server and updater: no extra library.

## What the ESP32 stores

| Where | What |
|---|---|
| NVS "wifi" | 5 networks at most, passwords in clear, the last used first |
| NVS "annuaire" | 30 directory entries (v2 format; v1 entries are still read) |
| NVS "ssh_hotes" | the accepted SSH host keys (one per host:port) |
| NVS "reglages" | the P50 settings, including the language |
| LittleFS `/cles/` | the SSH private keys, **decrypted**: anyone holding the board can read them |
| LittleFS `/vdt/` | the .vdt pages |

LittleFS uses the "spiffs" partition of the Minimal SPIFFS scheme (190 KB).

## Source tree

```
EspTel.ino                empty: setup() and loop() are in src/
src/config.h              pins, target speed, version
src/secrets.example.h     template for src/secrets.h (optional)
src/Langue/               language choice and translated texts (tr())
src/MinitelIO/            peripheral socket: speed, identification, keyboard, row 0
src/Pages/                page engine, Télétel style, input fields
src/Sessions/             common Session interface, Telnet, WebSocket, SSH
src/app/                  the firmware: pages, WiFi, directory, call (session
                          task), host keys, settings, web portal,
                          LittleFS files (private keys, .vdt pages)
test/decodeur/            keyboard decoder test (PC)
test/rendu/               the firmware on a PC against a simulated Minitel
test/portail/             the portal pages written out as HTML (PC)
```

The source code, its comments and the serial log are in French.

## Trying it on a PC

`test/rendu/simulateur.cpp` runs the real firmware against a simulated
Minitel 2, which interprets Videotex and answers PRO commands. It prints each
screen and the number of bytes sent (so the display time at 4800 baud). The
build command is at the top of the file (Linux or WSL, g++).

Scenarios: with no argument, the directory and calls against a fake server;
`j8` (welcome screen and .vdt page, SSH key, WebSocket reconnection); `j7`
(portal, JSON round trip); `j6` (settings, reset); `allumage` (Minitel
switched on after the ESP32); `j5` (SSH: host key, password, 80 and 40
columns); `j3` (WiFi from the Minitel); `j2` (needs a `src/secrets.h`);
`langue` (checks the GUIDE texts in all three languages); `premier` (first
start: language choice on P01). A second argument `en` or `nl` plays the
scenario in that language.

`test/portail/apercu.cpp` calls the real portal routes behind a fake web
server and writes each page as HTML, to open in a browser. Command at the top
of the file.

## Technical choices

- **arduino-esp32 core 2.0.17**, like iodeo; LibSSH-ESP32 5.10.0 is tested on
  it.
- **Minitel1B_Hard for display**, but MinitelIO does its own speed detection
  (bounded: the original loops forever if the Minitel is off) and its own
  keyboard decoding (non-blocking, raw bytes kept for Videotex).
- **One session = one FreeRTOS task**, the only one writing to the Minitel
  while it runs, with a stack reserved once and for all at start-up:
  allocating and freeing 50 KB on each call fragmented the heap. `ssh_init`
  once, never `ssh_finalize`, to chain calls without restarting. The main loop
  has a 16 KB stack to decrypt keys uploaded through the portal.
- **CONNEXION/FIN on the Minitel 1B**: the key also starts the modem, which
  would send the key again about forty seconds later. Each press therefore
  sends PRO1 DECONNEXION; the Minitel's acknowledgement is ignored.
- **Secure WebSocket (wss) without certificate checking**, like iodeo; not
  yet tried on the Minitel, for lack of a running wss server.
- **No free pin driven**: the unwired GPIOs stay available on the board (the
  blue LED blinking on some devkits is a floating pin, harmless).

## History

All milestones are validated on a Minitel unless stated otherwise.

| Milestone | Version | Content |
|---|---|---|
| J0 | | MinitelIO base: speed, identification, keyboard, row 0 |
| J2 | 0.2 | page engine, Télétel style: welcome screen, main menu, information |
| J3 | 0.3 | WiFi from the Minitel (P40 to P43) |
| J4 | 0.4 | directory, direct connection, Telnet and WebSocket calls |
| J5 | 0.5 | SSH: host key, password, 80 columns, received accents |
| J6 | 0.6 | settings, reset, GUIDE everywhere; EspTel name |
| J7 | 0.7 | web portal and OTA update |
| J8 | 0.8 | SSH keys, .vdt pages, WebSocket reconnection (page upload checked, the rest to be tried) |
| J9 | 0.9 | language: French, English, Dutch, asked on first start (to be tried) |

Still open: typing accents on the keyboard during an SSH session (nothing is
sent today).
