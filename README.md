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
- Firmware updates over Wi-Fi

| | |
|---|---|
| ![Home](docs/screens/01_home.png) | ![Race setup](docs/screens/02_race_setup.png) |
| ![Start lights](docs/screens/05_start_lights.png) | ![Live race](docs/screens/06_live_race.png) |
| ![Results](docs/screens/07_results.png) | ![Web view](docs/screens/web_live.png) |
| ![Korean](docs/screens/06_live_race_ko.png) | ![Settings](docs/screens/09_settings_ko.png) |

The screenshots come from the host simulator (`sim/run.sh`), which draws the
real UI code without hardware.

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
smaller 4-pin socket (HQ 1.0), on the side away from USB-C. The cable that
comes with the board (JST to four single pins) fits it.

```
 Control Unit, PC socket                      Board, connector P3

   GND  ───────────────────────────────────►  pin 1  GND
                                              pin 2  3.3 V   leave open
   RX   ◄──────────────────────────────────   pin 3  IO17  (TX)
   TX   ───[ 10 kΩ ]───┬───────────────────►  pin 4  IO18  (RX)
                       │
                    [ 20 kΩ ]
                       │
                      GND
   +15V     leave open. It destroys the board.

 Power the board through USB-C (charger or power bank).
```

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

## Build and flash

The installer script needs Python 3 and a USB-C data cable. It installs
PlatformIO into `.venv` inside this folder, builds the firmware and flashes it.

Linux and macOS:

```bash
./install.sh
```

Windows: double-click `install.bat`, or run it in a terminal.

Both take a serial port as an argument if the automatic search picks the wrong
one, for example `./install.sh /dev/ttyACM0` or `install.bat COM5`.
`./install.sh --ota` flashes over Wi-Fi, `./install.sh --build-only` only builds.

If you already have [PlatformIO](https://platformio.org/install):

```bash
pio run -t upload
```

The board has native USB. If the upload does not start, hold BOOT, press and
release RESET, release BOOT, and upload again. Press RESET afterwards.

Later updates need no cable. Either:

```bash
pio run -e ota -t upload
```

or open `http://slotcar.local/update` in a browser and upload
`.pio/build/esp32s3/firmware.bin`.

## Wi-Fi

Without Wi-Fi settings the board opens its own network `SlotcarMonitor`. Join it
and open `http://192.168.4.1`.

To use the home network: Einstellungen → WLAN → Netze suchen, pick the network,
type the password. The home screen then shows the address. `http://slotcar.local`
works on most devices too.

## Using it

1. Fahrer: add the drivers. Strecken: add the track.
2. Rennen: pick the track, laps or time, and a driver for each hand controller
   number. The setup stays stored.
3. START. The monitor switches the CU's start lights on, runs the countdown and
   starts timing when the lights go out. The first crossing of the line starts
   lap 1.
4. Pause cuts track power through the CU (same as its start button). Weiter runs
   the countdown again. A lap that includes a pause sets no best time.
5. A lap race ends when the leader completes the last lap. The others finish
   their current lap. A time race ends the same way once the time is up.
6. Nochmal starts the same race again.

Crossings faster than "Kürzeste Runde" (default 1.5 s) are ignored.

## Project layout

```
lib/core   protocol, race logic, data model, translations (no hardware code)
lib/ui     LVGL screens and fonts
src        ESP32: display, storage, Wi-Fi, web view, OTA
sim        PC renderer for the screens
test       unit tests:  pio test -e native
tools      font generator (umlauts and Hangul for LVGL)
```

## Languages

Einstellungen → Sprache: Deutsch, English, 한국어. The texts are in
`lib/core/i18n.h`, one line per text. The fonts hold only the Hangul characters
that the texts use, so run `python3 tools/gen_fonts.py` after changing Korean
texts. Driver and track names use the on-screen keyboard, which has Latin
letters only.

## Protocol

Taken from [carreralib](https://github.com/tkem/carreralib), which builds on
Stephan Heß's (slotbaer) analysis. Summary in `lib/core/cu_protocol.h`.

Carrera is a trademark of Carrera Toys GmbH. This project has no connection to
that company.
