# Track ideas

Layouts for Carrera GO!!! / DIGITAL 143 track with the Control Unit 30352 on a
143 adapter. `tools/track_layouts.py` generates this page. It walks every piece
of a layout, checks that the track closes, that it does not run over itself and
that it fits a floor of 500 x 250 cm, and counts the pieces.

The "You have" column is the estimate from December 2026. Edit `OWNED` in the
script to change it.

Colours in the drawings: red = start piece with driving direction, orange =
double lane change, yellow = single lane change, violet = junction, blue =
curve 2, green = banked curve 2, grey = a 90 degree bend made of two curve
1/45 pieces, black = standard pieces. White marks show the piece joints.

Every layout has at least a 1/3 straight before and after the start piece.
A curve does not fit there, because the Control Unit housing is in the way.

The four-lane layouts use two start pieces side by side on the Control Unit.
Each pair of lanes is its own track. Cars cannot move from one track to the
other.

Checked sizes: straights 342 and 114 mm, curve 1 and curve 2, double lane
change 456 mm (Carrera's product pages), single lane change 456 mm (dealer
listing for 42003). Assumed, please check before building:

- The start piece on the Control Unit is 114 mm long.
- The Control Unit housing (grey box "CU" in the drawings) lies beside the
  start piece, 342 mm along the track and about 175 mm deep. The script keeps
  171 mm beside the track clear for it.
- The junction is a cross of 342 x 342 mm with each arm 114 mm wide.

Not used, because their sizes are not confirmed: lane change section 20061609,
loopings, single-lane pieces, supports and bridges. All layouts are flat.

Any standard straight plus a 1/3 straight on the same run can be swapped for a
lane change (456 mm), and the other way round.

## Twin speedway

Two mirrored ovals. All four lanes run side by side down the start straight. Both ovals have the same lap length.

![Twin speedway](tracks/1-twin-speedway.svg)

Footprint 376 x 91 cm. Lap length 7.69 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 36 | 40 |
| 1/3 straight, 114 mm | 6 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 1/90 | 8 | 24 |

## Twin grand prix

Two mirrored tracks with hairpins. Each has a double lane change after the start and two single lane changes on the back straight.

![Twin grand prix](tracks/2-twin-grand-prix.svg)

Footprint 285 x 228 cm. Lap length 9.67 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 34 | 40 |
| 1/3 straight, 114 mm | 4 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 1/90 | 12 | 24 |
| Curve 1/45 | 8 | 8 |
| DIGITAL 143 double lane change, 456 mm | 2 | 2 |
| DIGITAL 143 lane change left, 456 mm | 2 | 3 |
| DIGITAL 143 lane change right, 456 mm | 2 | 3 |

## Twin figure eight

Each track crosses itself on a junction, so cars can meet at the crossing. No bridge needed.

![Twin figure eight](tracks/3-twin-figure-eight.svg)

Footprint 376 x 228 cm. Lap length 8.91 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 36 | 40 |
| 1/3 straight, 114 mm | 6 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 1/90 | 12 | 24 |
| Junction, 342 mm | 2 | 2 |

## Four-lane oval

A true 4-lane oval. The inner track uses curve 1, the outer track curve 2 with one banked end. The outer lap is 716 mm longer.

![Four-lane oval](tracks/4-four-lane-oval.svg)

Footprint 365 x 91 cm. Lap length 7.00 m and 7.72 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 32 | 40 |
| 1/3 straight, 114 mm | 6 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 1/90 | 4 | 24 |
| Curve 2/45 | 4 | 4 |
| Banked curve 2/45 | 4 | 4 |

## Long two-lane track

One track for all cars, using one start piece. Six rows, a banked 180 degree bend and both double lane changes.

![Long two-lane track](tracks/5-long-two-lane.svg)

Footprint 296 x 228 cm. Lap length 17.85 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 35 | 40 |
| 1/3 straight, 114 mm | 8 | 14 |
| Start piece on the Control Unit, 114 mm | 1 | 2 |
| Curve 1/90 | 5 | 24 |
| Curve 1/45 | 6 | 8 |
| Curve 2/45 | 4 | 4 |
| Banked curve 2/45 | 4 | 4 |
| DIGITAL 143 double lane change, 456 mm | 2 | 2 |
