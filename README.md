# Slotcar Monitor

Race monitor for the Carrera DIGITAL 124/132 Control Unit (30352) on the
Guition JC3248W535, an ESP32-S3 board with a 3.5" 480x320 touch display
(sold by diymore as "ESP32-S3 3.5 inch", 94.5 x 62 mm).

- Up to 6 drivers, names entered on the touch screen
- Tracks with a lap record each
- Practice, lap race, time race
- Start lights, false start, pause, live ranking with gaps, results
- Optional fuel bar and pit stop count (when the CU runs in fuel mode)
- German, English and Korean
- Live view in the browser (phone, tablet, TV) over Wi-Fi
- Firmware updates over Wi-Fi, protected by a password

| | |
|---|---|
| ![Home](docs/screens/01_home.png) | ![Race setup](docs/screens/02_race_setup.png) |
| ![Start lights](docs/screens/05_start_lights.png) | ![Live race](docs/screens/06_live_race.png) |
| ![Results](docs/screens/07_results.png) | ![Web view](docs/screens/web_live.png) |
| ![Korean](docs/screens/06_live_race_ko.png) | ![Settings](docs/screens/09_settings_ko.png) |

The screenshots come from the host simulator (`sim/run.sh`), which draws the
real UI code without hardware.

## DIGITAL 143 track

The Control Unit 30352 is made for the wide 124/132 track. A printed adapter
fits it to GO!!! / DIGITAL 143 track:
[Adapter for Carrera Digital 143, Control Unit conversion](https://www.printables.com/model/79487-adapter-for-carrera-digital-143-control-unit-conve)
on Printables. The monitor works the same on both track systems.

Eighteen layouts for 143 track, drawn and checked by `tools/track_layouts.py`.
[Track ideas](docs/tracks.md) has the larger drawings, a parts list for each
layout and the rules behind them: a straight on both sides of the start piece,
342 mm of straight between a curve and a lane change, and no straight over
1.6 m into curve 1. "Twin" layouts use two start pieces side by side, so four
lanes line up at the start and each pair of lanes is its own track. Layouts 11 to
13 cross on a bridge, 14 and 15 have loopings. Their sizes are assumptions,
listed on the track page. Layouts 16 to 18 join the two tracks with a cross
switch on the start straight, so a car can reach all four lanes and the two
tracks may differ.

| Layout | Drawing | Footprint | Lap | To buy |
|---|---|---|---|---|
| [Twin speedway](docs/tracks.md) | <img src="docs/tracks/1-twin-speedway.svg" width="260" alt="Twin speedway"> | 331 x 205 cm | 7.67 m | nothing |
| [Twin grand prix](docs/tracks.md) | <img src="docs/tracks/2-twin-grand-prix.svg" width="260" alt="Twin grand prix"> | 365 x 205 cm | 8.21 m | nothing |
| [Twin figure eight](docs/tracks.md) | <img src="docs/tracks/3-twin-figure-eight.svg" width="260" alt="Twin figure eight"> | 333 x 91 cm | 7.08 m | nothing |
| [Four-lane oval](docs/tracks.md) | <img src="docs/tracks/4-four-lane-oval.svg" width="260" alt="Four-lane oval"> | 205 x 91 cm | 3.81 m and 4.53 m | nothing |
| [Long two-lane track](docs/tracks.md) | <img src="docs/tracks/5-long-two-lane.svg" width="260" alt="Long two-lane track"> | 308 x 239 cm | 19.61 m | nothing |
| [Big figure eight](docs/tracks.md) | <img src="docs/tracks/6-big-figure-eight.svg" width="260" alt="Big figure eight"> | 455 x 94 cm | 10.13 m | nothing |
| [Twin hexagon](docs/tracks.md) | <img src="docs/tracks/7-twin-hexagon.svg" width="260" alt="Twin hexagon"> | 231 x 188 cm | 5.18 m | nothing |
| [Twin wide oval](docs/tracks.md) | <img src="docs/tracks/8-twin-wide-oval.svg" width="260" alt="Twin wide oval"> | 376 x 137 cm | 7.95 m | 8 x curve 2/45 (20061617) |
| [Wide four-lane oval](docs/tracks.md) | <img src="docs/tracks/9-wide-four-lane-oval.svg" width="260" alt="Wide four-lane oval"> | 399 x 114 cm | 7.95 m and 8.66 m | 4 x curve 2/45 (20061617) and 8 x curve 3/45 (20061645) |
| [Twin round figure eight](docs/tracks.md) | <img src="docs/tracks/10-twin-round-figure-eight.svg" width="260" alt="Twin round figure eight"> | 441 x 188 cm | 10.05 m | 16 x curve 1/45 (20061611) |
| [Twin bridge eight](docs/tracks.md) | <img src="docs/tracks/11-twin-bridge-eight.svg" width="260" alt="Twin bridge eight"> | 345 x 91 cm | 7.31 m | nothing |
| [Twin flyover](docs/tracks.md) | <img src="docs/tracks/12-twin-flyover.svg" width="260" alt="Twin flyover"> | 342 x 205 cm | 7.90 m | nothing |
| [Big bridge eight](docs/tracks.md) | <img src="docs/tracks/13-big-bridge-eight.svg" width="260" alt="Big bridge eight"> | 455 x 94 cm | 10.13 m | nothing |
| [Twin looping speedway](docs/tracks.md) | <img src="docs/tracks/14-twin-looping-speedway.svg" width="260" alt="Twin looping speedway"> | 365 x 228 cm | 8.47 m | nothing |
| [Long looping track](docs/tracks.md) | <img src="docs/tracks/15-long-looping-track.svg" width="260" alt="Long looping track"> | 308 x 239 cm | 19.38 m | nothing |
| [Linked speedway](docs/tracks.md) | <img src="docs/tracks/16-linked-speedway.svg" width="260" alt="Linked speedway"> | 331 x 205 cm | 7.67 m | nothing |
| [Linked grand prix and speedway](docs/tracks.md) | <img src="docs/tracks/17-linked-grand-prix-and-speedway.svg" width="260" alt="Linked grand prix and speedway"> | 365 x 205 cm | 7.67 m and 8.21 m | nothing |
| [Linked eight and hexagon](docs/tracks.md) | <img src="docs/tracks/18-linked-eight-and-hexagon.svg" width="260" alt="Linked eight and hexagon"> | 369 x 140 cm | 5.18 m and 7.31 m | nothing |

## Status

Tested on the PC: protocol parser, race logic (9 unit tests), all screens, web
page. The firmware compiles for the board (1.2 MB of a 6.5 MB slot).

Not yet tested on hardware. Three things need a check on the real parts:

1. Display and touch. The pins come from the vendor schematic and the driver
   setup from working community projects, but this build has not run on a board.
2. The pin order of the CU's PC socket (see wiring).
3. The start light sequence of the CU as the firmware expects it
   (`lib/core/race_engine.cpp`, phase `Arming`).

## Wiring

The "PC Unit" socket of the Control Unit is a 6-pin mini-DIN (PS/2 style). It
carries serial data at 5 V logic level, 19200 baud, 8N1. The same socket also
carries the track voltage (about 15 V). Connect three wires only.

On the board, use connector **P3**: the 4-pin JST 1.25 mm socket next to the
smaller 4-pin socket (P4, 1.0 mm), on the bottom edge at the far end from
USB-C. The cable that comes with the board (JST to four single pins) fits it.
The pin names GND, 3V3, IO17, IO18 are printed above the socket.

![Back of the board with connector P3 marked](docs/board_back.svg)

The drawing follows the photo of the open board on
[done.land](https://done.land/components/microcontroller/families/esp/esp32/developmentboards/esp32-s3/guitionjc3248w535/).

![Wiring between the Control Unit and the board](docs/wiring.svg)

| Control Unit | Wire | Board, connector P3 |
|---|---|---|
| GND | direct | pin 1, GND |
| | | pin 2, 3.3 V: leave open |
| RX (data in) | direct | pin 3, IO17 (TX) |
| TX (data out, 5 V) | through 10 kΩ, then 20 kΩ from that point to GND | pin 4, IO18 (RX) |
| +15 V | leave open and insulate. It destroys the board. | |

Power the board through USB-C (charger or power bank).

The divider brings the CU's 5 V signal down to 3.3 V for the ESP32. The CU reads
the ESP32's 3.3 V output as a valid high level.

Do not use the 4-pin socket right next to USB-C (P1, "Power"). Its pin 1 is the
5 V supply input.

To check the cable, power the board and measure against pin 1: pin 2 shows
3.3 V.

Parts: a PS/2 extension cable (cut it in half), a 10 kΩ and a 20 kΩ resistor.

### Finding the pins of the CU socket

I could not confirm the pin numbers of the socket from a written source, so
measure before you solder. CU powered on, nothing else connected to the socket:

1. Set the multimeter to DC volts. The cable shield / outer metal ring is GND.
2. Measure each wire against GND.
   - About 15 V (18 V on a 124 supply): track voltage. Insulate this wire.
   - About 5 V, steady: either the CU's TX line (idle high) or a 5 V supply.
   - 0 V: GND or an unused pin. Check with the continuity tester.
3. Connect GND. Try a 5 V wire as "CU TX" through the divider. The home screen
   shows "CU verbunden" within a second once RX and TX are right. If not, swap.

A wrong TX/RX guess does no harm. Only the 15 V wire is dangerous.

## Board

| Part | Detail |
|---|---|
| MCU | ESP32-S3-WROOM-1 N16R8: 16 MB flash, 8 MB PSRAM, native USB |
| Display | 3.5" IPS, 320x480, AXS15231B over QSPI (CS 45, SCK 47, D0-D3 21/48/40/39), backlight GPIO 1 |
| Touch | capacitive, part of the AXS15231B, I2C address 0x3B (SDA 4, SCL 8) |
| P3 / P4 | GND, 3.3 V, IO17, IO18 |
| P2 | IO5, IO6, IO7, IO15, IO16, IO46, IO9, IO14 |
| P1 | 5 V in, TXD0, RXD0, GND |

All pins are in `include/board_config.h`. `BOARD_ROTATION 3` turns the picture
by 180 degrees. If touches land a few millimetres off at the edges, adjust the
`TOUCH_*_MIN/MAX` values.

The panel does not accept partial updates over QSPI, so the firmware draws
into a full frame in PSRAM and sends that.

## Setup

The steps run in this order: flash the board, check the screen, set up Wi-Fi,
then wire it to the Control Unit. Flash first, because the wiring check in the
last step needs the running firmware.

### 1. What you need

- The board and a USB-C cable that carries data. Many charger cables carry
  power only. If the PC does not react when you plug the board in, try another
  cable.
- A PC with Windows, macOS or Linux, about 2 GB of free disk space and an
  internet connection for the first build.
- Python 3.8 or newer.
- Git, or the ZIP download from GitHub.

Install Python:

| System | How |
|---|---|
| Windows | Installer from [python.org](https://www.python.org/downloads/). Tick "Add python.exe to PATH" on the first page. |
| macOS | `brew install python`, or the installer from python.org |
| Debian, Ubuntu | `sudo apt install python3 python3-venv git` |

### 2. Get the code

```bash
git clone https://github.com/thpoll83/slotcar-monitor.git
```

```bash
cd slotcar-monitor
```

Without Git: on the GitHub page choose Code → Download ZIP and unpack it. The
folder is then named after the branch, for example `slotcar-monitor-main`.
Change into that folder instead.

### 3. Run the installer

Plug the board into the PC. Then:

Linux and macOS:

```bash
./install.sh
```

Windows: double-click `install.bat`. To see the output after it ends, open a
terminal in the folder and type `.\install.bat` there.

The script does five things:

1. It looks for Python 3 and stops with a hint if Python is missing.
2. It creates the folder `.venv` in the project and installs PlatformIO there.
   Nothing goes into the system. Delete `.venv` to remove it again.
3. It asks for an update password on the first run. See
   [Update password](#update-password).
4. It builds the firmware. The first build downloads the ESP32 compiler (about
   1 GB, into `~/.platformio`) and the libraries (into `.pio/libdeps` in the
   project) and takes 5 to 10 minutes. Later builds take under a minute.
5. It finds the board's serial port, writes the firmware (about 1.3 MB, 20
   seconds) and restarts the board.

Options:

| Command | Effect |
|---|---|
| `./install.sh` | build and flash over USB, port found automatically |
| `./install.sh /dev/ttyACM0` | use this port (macOS: `/dev/cu.usbmodem...`) |
| `.\install.bat COM5` | the same on Windows |
| `./install.sh --ota` | flash over Wi-Fi to `slotcar.local`, no cable |
| `./install.sh --build-only` | build without flashing |
| `./install.sh --password` | choose a new update password, then flash over USB |

If you already use [PlatformIO](https://platformio.org/install), this does the
same as the script:

```bash
pio run -t upload
```

### 4. If the upload fails

| Message | Fix |
|---|---|
| No serial port found, or "Failed to connect" | Put the board into download mode: hold BOOT, press and release RESET, release BOOT. Run the script again. Press RESET once after the upload. |
| The PC shows no new device at all | The cable carries power only. Use a data cable. |
| "Permission denied" on Linux | `sudo usermod -aG dialout $USER`, then log out and in again. |
| Wrong port chosen | Unplug other serial devices, or pass the port as an argument. Windows lists ports in the Device Manager under "Ports (COM & LPT)". |
| "Could not create .venv" | Debian, Ubuntu: `sudo apt install python3-venv`. |

BOOT and RESET are the two small buttons on the board. The labels are printed
next to them.

### 5. First start

After the upload the screen shows the home screen with eight tiles within a
few seconds, in German. Check these points:

- The picture fills the screen in landscape. If it is upside down, set
  `BOARD_ROTATION` to `3` in `include/board_config.h` and run the installer
  again.
- A tap on a tile opens that screen. If taps land a few millimetres off, adjust
  the `TOUCH_*_MIN/MAX` values in the same file.
- Einstellungen → System → Displaytest checks the colours and the touch panel,
  see [Display test](#display-test).
- The status line says "CU nicht verbunden". That is correct until step 7.

The screen stays black: press RESET once. If it stays black, the board may be
a different model than the JC3248W535. Open an issue with a photo of the back.

### 6. Wi-Fi

Without Wi-Fi settings the board opens its own network `SlotcarMonitor` with no
password. Join it with a phone and open `http://192.168.4.1` to see the live
view.

To put the board into the home network: tap WLAN on the home screen, pick the
network from the list, type the password. The home screen then shows the
address.
`http://slotcar.local` works on most devices too. If the home network is out of
reach for 20 seconds, the board opens `SlotcarMonitor` again.

### 7. Connect the Control Unit

Build the cable from the [wiring](#wiring) section and plug it into the "PC
Unit" socket of the Control Unit. Power the board from a USB charger or a power
bank. The status line changes to "CU verbunden" within a second. If it does not, swap the RX and TX wires.

### 8. Language and first race

Einstellungen → Sprache (the third tab) switches between Deutsch, English and 한국어. Then
see [Screens and flow](#screens-and-flow).

### Later updates

Get the new code with `git pull`. If you used the ZIP download, download and
unpack the ZIP again. Then use one of these. All settings, drivers and records
stay on the board.

- USB: run the installer again.
- Wi-Fi from the PC: `./install.sh --ota` (or `pio run -e ota -t upload`).
- Wi-Fi from a browser: build first with `./install.sh --build-only` (or
  `pio run`). Then open `http://slotcar.local/update` and upload
  `.pio/build/esp32s3/firmware.bin`.

### Update password

The board accepts new firmware over Wi-Fi only with the update password.

- The installer asks for it on the first run and stores it in
  `ota_password.txt` in the project folder. Press Enter alone at the prompt to
  get a random 16-character password. Git ignores that file. Open it to
  read the password again.
- The build compiles the password into the firmware.
- `./install.sh --ota` and `pio run -e ota -t upload` read it from the file.
- The browser page `/update` asks for a user name and a password. The user name
  is `admin`.
- To change it, run `./install.sh --password` with the board on USB (Windows:
  delete `ota_password.txt` and run `install.bat`). An update over Wi-Fi cannot
  change it, because the board still checks the old password.
- If the flash fails during a change, `install.sh` puts the old password back
  into the file, because the board still has it.
- Five wrong passwords block every attempt for one minute.
- A build without `ota_password.txt` accepts no updates over Wi-Fi at all.
  `/update` then answers "Updates over Wi-Fi are off".

Limits: the browser sends the password without encryption, like every page on
the board. Someone who records the Wi-Fi traffic during an update can read it.
The board's own network `SlotcarMonitor` is open unless you set
`NET_AP_PASSWORD` in `include/board_config.h`, so update through the home
network. The live view needs no password.

## Screens and flow

The screenshots show the English texts. The board starts in German, so each
button is named in English first and in German in brackets. All pictures come
from the simulator (`sim/run.sh`).

### Map

```mermaid
flowchart TD
    Home[Home]
    Home --> Setup[Race setup]
    Home --> PSetup[Practice setup]
    Home --> Records[Records]
    Home --> Drivers[Drivers]
    Home --> Tracks[Tracks]
    Home --> Ideas[Track ideas]
    Home --> Wifi[Wi-Fi]
    Home --> Settings[Settings]
    Drivers --> Editor[Name editor]
    Tracks --> Editor
    Settings --> Wifi
    Settings --> Test[Display test]
    Wifi --> Editor
    Setup -->|START| Lights[Start lights]
    PSetup -->|START| Live
    Lights -->|lights out| Live[Live timing]
    Live -->|Pause / Resume| Lights
    Live -->|race over, or End| Results[Results]
    Results -->|Rematch| Lights
    Results -->|Menu| Home
```

Every screen below Home has the same header: a back arrow at the top left and
the title in the centre. Buttons are at least 42 pixels high (6.4 mm), and a
tap up to 6 pixels outside a button still counts. The arrow returns to the screen one level up. The
settings save when you leave them.

Short notes such as "Saved" (Gespeichert) or "Wi-Fi connected" (WLAN
verbunden) appear at the bottom of the screen and fade after two seconds. They
need no tap.

![Note](docs/screens/22_note_en.png)

### Home

![Home](docs/screens/01_home_en.png)

Eight tiles with racing icons: Race (Rennen), Practice (Training), Records (Rekorde), Track
ideas (Bahnideen), Drivers (Fahrer), Tracks (Strecken), Wi-Fi (WLAN), Settings
(Einstellungen). The status bar at the top shows whether the Control Unit
answers. The Wi-Fi symbol next to it is green when the board is in the home
network, yellow while it connects, red when the connection failed and grey
when the board runs its own network. The line at the bottom is the address of
the live view in the browser.

### Drivers and tracks

![Drivers](docs/screens/03_drivers_en.png)

Do this once before the first race. Drivers and Tracks work the same way. The
`+` button at the top right adds an entry, the pencil renames it, the bin
deletes it after a confirmation. The board stores up to 12 drivers and 8
tracks.

![Name editor](docs/screens/04_name_editor_en.png)

`+` and the pencil open the name editor. Type up to 14 characters. The tick on
the keyboard saves and returns to the list. The back arrow returns without
saving. The same editor asks for the Wi-Fi password and the name of a hidden
network.

### Race setup

![Race setup](docs/screens/02_race_setup_en.png)

Race on the home screen opens this. Pick the track, then Laps (Runden) or Time
(Zeit) and the number next to it. Below that, each hand controller number 1 to
6 gets a driver or "- free -" ("- frei -"). The board remembers the whole
setup, so the next race needs only a tap on START.

Practice opens the same screen without the laps and time choice. START goes
straight to the live timing, without start lights. Practice has no end, no
Pause button, and ranks the drivers by best lap.

### Start lights

![Start lights](docs/screens/05_start_lights_en.png)

START switches the start lights of the Control Unit on and shows them on the
screen. All five lights stay on for 1.5 seconds, then they count down. Timing
starts when the lights go out. You do not touch the Control Unit.

A car that moves too early causes "False start!" ("Fehlstart!"). Restart
(Neustart) runs the lights again.

If the screen says "Waiting for Control Unit ..." the cable or the CU power is
missing.

### Live timing

![Live race](docs/screens/06_live_race_en.png)

One row per driver, sorted by position: laps, last lap, best lap, gap to the
leader. The best lap of the race is highlighted. The header shows the current
lap or the remaining time. The first crossing of the line starts lap 1.

- Pause cuts the track power through the CU, the same as its start button.
  Resume (Weiter) runs the start lights again. A lap that includes a pause
  sets no best time.
- End (Beenden) asks for confirmation in a race and then shows the results. If nobody
  has finished a lap, it returns to Home.
- A lap race ends when the leader completes the last lap. The others finish
  their current lap. A time race ends the same way once the time is up. The
  screen then changes to the results without a tap.

Crossings faster than "Shortest lap" (default 1.5 s, in the settings) are
ignored.

![Practice with fuel](docs/screens/11_practice_fuel_en.png)

With "Fuel / pit stops" switched on in the settings, each row also shows a fuel
bar. This needs the fuel mode of the Control Unit.

### Results

![Results](docs/screens/07_results_en.png)

The final order with laps and best laps. A new track record gets its own line
and is saved. Rematch (Nochmal) starts the same race again and goes straight to
the start lights. Menu (Menü) returns to Home.

### Track ideas

The Track ideas tile on the home screen opens the eighteen layouts from
[docs/tracks.md](docs/tracks.md) on the board itself.

![Track idea](docs/screens/13_track_idea_en.png)

The arrows at the top right step through the layouts. Below the drawing are
the footprint and the lap length. The box marked "Start" is the Control Unit beside its start piece.
A legend beside the buttons names the colours the layout uses.
Colours: white = start, red = lane change
(double, single and cross switch), blue = curve 2, green = banked curve 2.
A 1/3 straight is a darker grey and a curve 1/45 a lighter grey than the
other pieces.

![Bridge](docs/screens/14_track_idea_bridge_en.png)
![Looping](docs/screens/15_track_idea_looping_en.png)

A raised section on supports has an orange edge and is drawn over the track
below it. A pink ring marks a looping.

![3D view](docs/screens/23_track_idea_3d_en.png)

A black stroke marks every joint between two pieces, and a fine line runs
between the two lanes, so the pieces can be counted off the drawing.

The 3D button under the drawing shows the layout from above at an angle.
Bridges rise on supports with a ramp of about 1 m at both ends, spread over
several pieces, and a looping stands
upright as a band in driving direction, with exit and entry side by side. The button next to it turns the view by 30 degrees.

![Parts](docs/screens/16_track_idea_parts_en.png)

The list button swaps the drawing for the parts list, in the language of the
board. Every layout has a made-up name such as "Turbotal" or "Brezelkurs",
the same in every language. `docs/tracks.md` is in English, lists the pieces
to buy for each layout and names the made-up name beside its own title.

The drawings come from `tools/track_layouts.py`, which writes
`lib/ui/layout_data.h` together with the page and the SVG files. Run it again
after changing a layout, then run `python3 tools/gen_fonts.py`, because the
Korean names need their characters in the fonts.

### Records

![Records](docs/screens/08_records_en.png)

The fastest lap of each track with the driver's name. The button in a row
clears that record after a confirmation.

### Settings

Four tabs below the header.

![Settings, Race](docs/screens/09_settings_en.png)

Race (Rennen): the shortest lap that counts, and the fuel display.

![Settings, System](docs/screens/17_settings_system_en.png)

System: screen brightness, the Wi-Fi screen and the display test.

![Settings, Language](docs/screens/18_settings_language_en.png)

Language (Sprache): German, English or Korean.

![Settings, About](docs/screens/19_settings_about_en.png)

About (Info): firmware version of the board and of the Control Unit, the
address of the live view, the Wi-Fi name with its signal strength, free
memory, uptime and the MAC address.

### Wi-Fi

![Wi-Fi](docs/screens/10_wifi_en.png)

Open it from the home screen or from Settings, System. The card at the top
shows the network the board uses and its state. The bin on the card forgets
that network, and the board goes back to its own network `SlotcarMonitor`.

The list below shows the networks in range, strongest first, with a padlock
for networks that need a password. The board scans when the screen opens. The
button at the top right scans again. A tap on a network asks for the password
and connects. A network without a padlock connects at once. "Other network
..." (Anderes Netz ...) is for hidden networks. A note reports "Wi-Fi
connected" or, after 15 seconds without success, "Wi-Fi connection failed".

### Display test

![Colour test](docs/screens/20_display_test_colour_en.png)

Settings, System, Display test. Five taps show red, green, blue, white and
black over the whole panel. Wrong colours mean a wrong colour order in the
display driver. Dead pixels show as dots.

![Touch test](docs/screens/21_display_test_touch_en.png)

The sixth step checks the touch panel. Touch the four corner dots and the
centre dot. Each turns green when the reported position reaches it, and the
screen shows the coordinates. A dot that turns green in the wrong corner means
a wrong rotation or a mirrored axis in `src/board.cpp`.

### Live view in the browser

![Web view](docs/screens/web_live.png)

Open the address from the home screen on a phone, tablet or TV. The page shows
the same table as the live timing screen and refreshes on its own. It only
displays. Starting and stopping happens on the touch screen.

### A typical evening

1. Home → Race. The setup from last time is still there. Change a driver if
   someone new plays.
2. START. Lights, countdown, race.
3. The results appear on their own. Rematch for the next round.
4. Menu → Records to see who holds the track record.

## Project layout

```
lib/core   protocol, race logic, data model, translations (no hardware code)
lib/ui     LVGL screens and fonts
src        ESP32: display, storage, Wi-Fi, web view, OTA
sim        PC renderer for the screens
test       unit tests:  pio test -e native
tools      font generator (umlauts and Hangul for LVGL)
           track_layouts.py: checks and draws the layouts in docs/tracks.md,
           writes lib/ui/layout_data.h for the track ideas screen
```

## Languages

Einstellungen → Sprache: Deutsch, English, 한국어. The texts are in
`lib/core/i18n.h`, one line per text. The fonts hold only the Hangul characters
that the texts use, so run `python3 tools/gen_fonts.py` after changing Korean
texts. Driver and track names use the on-screen keyboard, which has Latin
letters only.

The same script writes the home screen icons (`lib/ui/fonts/font_icons_44.c`)
from Font Awesome 5 Free Solid (SIL OFL 1.1, `tools/fonts/FontAwesome5-Solid.woff`).
To change an icon, edit `ICONS` in the script and the `ICON_*` lines in
`lib/ui/ui.cpp`.

## Protocol

Taken from [carreralib](https://github.com/tkem/carreralib), which builds on
Stephan Heß's (slotbaer) analysis. Summary in `lib/core/cu_protocol.h`.

Carrera is a trademark of Carrera Toys GmbH. This project has no connection to
that company.
