# Learnings

Notes from building this project in December 2026. Each one cost time once.
Facts that nobody has checked on real hardware are marked as open at the end.

## Board: Guition JC3248W535

- The demo that ships on the board reports the real model name. That name led
  to the spec page on done.land, which settled the pinout.
- 16 MB flash, 8 MB octal PSRAM, AXS15231B display on QSPI (CS 45, SCK 47,
  D0 to D3 on 21, 48, 40, 39), backlight on GPIO 1.
- Touch is I2C at 0x3B (SDA 4, SCL 8). It reports in portrait coordinates,
  so the firmware turns them for landscape.
- P3 and P4 on the back carry GND, 3.3 V, IO17 and IO18. P3 is the larger
  JST 1.25 socket. P1 next to USB-C is the battery socket, not a data port.
- The display has no partial update that works well here. The firmware keeps
  a full frame in PSRAM (`Arduino_Canvas`) and sends it after LVGL finishes
  drawing.

## Flashing

- Back up the factory demo before the first flash:
  `esptool read_flash 0 0x1000000 demo-backup.bin`. Writing that file back
  to address 0 restores the demo and erases the settings.
- The esptool package of some Linux distributions lacks the stub files for
  the ESP32-S3 and fails with a missing `stub_flasher_32s3.json`. An esptool
  from pip in a virtual environment works.
- A normal upload keeps the settings. They live in NVS at 0x9000, and the
  upload writes only the app.

## LVGL 8.4

- `lv_scr_load_anim` crashes when a second screen load interrupts a running
  one. The firmware loads screens with `lv_scr_load`, deletes the old one
  with `lv_obj_del_async` and fades a cover on `lv_layer_top` instead.
- A vertical gradient on a 120 px tile shows stripes at 16-bit colour.
  Flat colours look cleaner on this panel.
- `lv_line` takes whole pixels only. Curves made of short lines wobble, and
  round line ends reach half a line width into the next piece.
- Buttons under about 42 px height are hard to hit on this touch panel.
  `lv_obj_set_ext_click_area` adds a margin without changing the look.
- Glyphs of an LVGL font are easy to read directly:
  `lv_font_get_glyph_dsc` and `lv_font_get_glyph_bitmap` return 4-bit
  pixels, packed without row padding.

## Drawing the track ideas

- The screen renders each layout itself into an RGB565 picture in PSRAM
  (468 x 186, about 175 KB, plus an 87 KB mask). Pre-rendered pictures for
  18 layouts would have cost about 1.6 MB of flash.
- Points are stored in 1/8 pixel. Arcs use 5 degree steps.
- Anti-aliasing works through a coverage mask. Every shape writes the larger
  of its own and the stored coverage, then one pass blends the colour. Shapes
  of one run of pieces merge without darker seams.
- A stroke with a fixed width is wrong for a track seen at an angle. The
  track is a flat band: at each point it reaches half its width to both
  sides, across the direction of travel. Only then do colours end at the
  joint strokes in the 3D view, and the band gets narrower with the angle.
- Neighbouring faces of the band overlap by 0.8 px. Without that, a thin
  seam shows at every step of an arc.
- For a height field seen from above, painting low parts first and high
  parts last is enough. The looping breaks that rule, so its faces are
  sorted by distance to the eye.
- The lid of a box hides what lies behind it. The Control Unit box must be
  painted after the track on the floor, or a bend behind it shows through.
- Text on a tilted face: for each pixel of the face, go back through the
  projection to the face, then to the text bitmap, and sample it.

## Track layouts

- The unit of the generator is 114 mm, the length of a 1/3 straight and the
  width of the track.
- Straights on one line can swap places without changing the track. That
  moved the start piece away from the bend in all 18 layouts with the same
  parts, lap length and footprint.
- A check that only looks near the middle of a rectangle misses its corners.
  The first housing check used a circle and let the bend touch the corner of
  the Control Unit in every layout. The check now uses the full rectangle
  plus about 3 cm of clearance.
- Zero clearance is not a fit. A drawing where two parts touch reads as an
  overlap, and the real part may be larger than the estimate.
- Pieces are flat and flex only a little. A bridge rises over about 1 m,
  spread over three standard straights or more.
- A lane change needs 342 mm of straight before the next curve. The
  generator enforces it.

## Process

- Look at the result on the target before calling it done. The simulator
  showed gradient stripes and jagged lines only after a 4x zoom, and the
  device showed them at first glance.
- Render all 18 layouts in one sheet after a change to the drawing code. Two
  of the problems above were visible only in layouts that the standard
  screenshots do not cover.
- When a preview crops the screen, say so. A cropped sheet made the legend
  look missing.
- Fonts and screenshots are generated files. After a change to texts or
  layouts, run `tools/track_layouts.py`, then `tools/gen_fonts.py`, then
  `sim/run.sh`, and copy `sim/out/*.png` to `docs/screens/`.
- The review bots skip pull requests over 150,000 characters of diff.
  Regenerated fonts and screenshots push every larger change over that
  limit, so those pull requests had no review besides build, tests and the
  simulator.
- Photos from done.land are CC BY-ND. The repository holds own drawings
  (`docs/wiring.svg`, `docs/board_back.svg`) instead of edited photos.

## Still open

- The link to the Control Unit and the live view in the browser have not run
  against real hardware.
- The pin positions in the mini-DIN socket of the Control Unit are not
  confirmed. Measure before soldering.
- The housing of the Control Unit is 342 x 175 mm in the generator, taken
  from a photo.
- Nobody has built the cross switch on real track.
- The render time of the 3D view on the ESP32-S3 is unmeasured.
- Bridge height and looping size in the 3D view are chosen for looks, not
  to scale.
