# Slotcar Monitor

Race monitor for the Carrera DIGITAL 124/132 Control Unit (30352) on an
ESP32-S3 board with a 3.5" 480x320 touch display.

- Up to 6 drivers, names entered on the touch screen
- Tracks with a lap record each
- Practice, lap race, time race
- Start lights, false start, pause, live ranking with gaps, results
- Optional fuel bar and pit stop count (when the CU runs in fuel mode)
- German and English
- Live view in the browser (phone, tablet, TV) over Wi-Fi
- Firmware updates over Wi-Fi

| | |
|---|---|
| ![Home](docs/screens/01_home.png) | ![Race setup](docs/screens/02_race_setup.png) |
| ![Start lights](docs/screens/05_start_lights.png) | ![Live race](docs/screens/06_live_race.png) |
| ![Results](docs/screens/07_results.png) | ![Web view](docs/screens/web_live.png) |

The screenshots come from the host simulator (`sim/run.sh`), which draws the
real UI code without hardware.

## Status

Tested on the PC: protocol parser, race logic (9 unit tests), all screens, web
page. The firmware compiles for ESP32-S3 (1.2 MB of 1.9 MB).

Not yet tested on hardware. Three things need a check on the real parts:

1. `include/board_config.h` holds placeholder pins for the display and touch.
2. The pin order of the CU's PC socket (see wiring).
3. The start light sequence of the CU as the firmware expects it
   (`lib/core/race_engine.cpp`, phase `Arming`).

## Wiring

The "PC Unit" socket of the Control Unit is a 6-pin mini-DIN (PS/2 style). It
carries serial data at 5 V logic level, 19200 baud, 8N1. The same socket also
carries the track voltage (about 15 V). Connect three wires only.

```
 Control Unit, PC socket                      ESP32-S3 board

   GND  ───────────────────────────────────►  GND
   TX   ───[ 10 kΩ ]───┬───────────────────►  CU_PIN_RX  (default GPIO 18)
                       │
                    [ 20 kΩ ]
                       │
                      GND
   RX   ◄──────────────────────────────────   CU_PIN_TX  (default GPIO 17)
   +15V     leave open. It destroys the board.

 Power the ESP32 board from its own USB supply.
```

The divider brings the CU's 5 V signal down to 3.3 V for the ESP32. The CU reads
the ESP32's 3.3 V output as a valid high level.

Parts: a PS/2 extension cable (cut it in half), a 10 kΩ and a 20 kΩ resistor.

### Finding the pins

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

## Board setup

Edit `include/board_config.h`:

- `BOARD_PANEL`, `BOARD_BUS`, the `LCD_PIN_*` values
- `BOARD_TOUCH`, the `TOUCH_PIN_*` values
- `CU_PIN_RX`, `CU_PIN_TX`: any two free GPIOs on a header

Signs of a wrong setting: white or black screen (bus pins or panel type),
inverted colours (`BOARD_INVERT_COLORS`), red and blue swapped
(`BOARD_BGR_ORDER`), touches land mirrored (`TOUCH_ROTATION_OFFSET`).

## Build and flash

Install [PlatformIO](https://platformio.org/install), then:

```bash
pio run -t upload
```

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
tools      font generator (umlauts for LVGL)
```

## Protocol

Taken from [carreralib](https://github.com/tkem/carreralib), which builds on
Stephan Heß's (slotbaer) analysis. Summary in `lib/core/cu_protocol.h`.

Carrera is a trademark of Carrera Toys GmbH. This project has no connection to
that company.
