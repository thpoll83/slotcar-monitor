# Track ideas

Layouts for Carrera GO!!! / DIGITAL 143 track with the Control Unit 30352 on a
143 adapter. `tools/track_layouts.py` generates this page. It walks every piece
of a layout, checks that the track closes, that it does not run over itself and
that it fits a floor of 500 x 250 cm, and counts the pieces.

The "You have" column is the estimate from December 2026. Edit `OWNED` in the
script to change it.

Colours in the drawings: red = start piece with driving direction, orange =
double lane change, yellow = single lane change, violet = junction, blue =
curve 2, green = banked curve 2, pink = curve 3, turquoise = cross switch, grey = a 90 degree bend made of two curve
1/45 pieces or a single curve 1/45, black = standard pieces. White marks show the piece joints.

Before the start piece lies a 1/3 straight and at least one more straight.
The housing of the Control Unit is longer than the start piece, and this
keeps it 114 mm or more away from the bend before the start. A straight or
a lane change follows the start piece. The script stops if any track comes
closer than about 3 cm to the housing.

The four-lane layouts use two start pieces side by side on the one Control
Unit, which feeds both. Each pair of lanes is its own track. Cars cannot move
from one track to the other, except in the linked layouts (16 to 18), where a
cross switch joins the two tracks.

Checked sizes: straights 342 and 114 mm, curve 1 and curve 2, double lane
change 456 mm (Carrera's product pages), single lane change 456 mm (dealer
listing for 42003). The junction is a 342 mm straight. The crossing track
plugs into its long sides at the middle third, so the way across is 114 mm. Assumed, please check before building:

- The start piece on the Control Unit is 114 mm long.
- The Control Unit housing (grey box "CU" in the drawings) lies beside the
  start piece, 342 mm along the track and about 175 mm deep. The script keeps
  171 mm beside the track clear for it.

Bridges and loopings are drawn from assumptions, because Carrera's pages give
no sizes for them. Check these on your parts before building:

- A bridge is a section of normal track on supports, drawn with an orange
  edge. The script wants 103 cm of track (three standard straights) between
  each end of the raised section and the crossing, and plain straights at the
  crossing itself. It counts one support pair per joint.
- A looping is the pink ring. Seen from above, the car leaves it one track
  width (114 mm) beside the point where it entered, at the same place along
  the straight. Lap lengths do not include the way through the looping
  itself, so the real lap is longer by the length of the looping track. The script wants 137 cm of plain straight before a looping,
  with no lane change on it, and a straight after it.

The cross switch (turquoise) links the two tracks of a four-lane layout. A
double lane change lies across the seam between the tracks and takes the two
inner lanes. Two 1/3 straights extend it to 684 mm. Two single-lane straights
(342 mm, from set 20061657) on each side carry the outer lanes. A car on an
inner lane can then move to the other track, and with the normal lane changes
it reaches all four lanes. The two tracks no longer need the same lap length.
Not tried here: whether the lane change and the 1/3 straights plug in firmly
across the seam between two tracks.

Not used: lane change section 20061609.

Any standard straight plus a 1/3 straight on the same run can be swapped for a
lane change (456 mm), and the other way round, as long as rule 2 below holds.

## Rules the script enforces

1. At least a 1/3 straight before and after the start piece.
2. At least one standard straight (342 mm) between any curve and a lane
   change, on both sides. A car that still slides out of a corner does not
   switch cleanly, and a car that has just switched is not ready to turn.
3. A straight longer than 1.6 m never ends in curve 1. Long straights end in
   curve 2 or curve 3. Curve 1 has an inner lane radius of about 14 cm, which
   is too tight to brake for from full speed.

## What else makes a good track

Collected from two guides: Chris Frost's
[track design article](https://slotcarracing.org.uk/trackbuild/track1.htm) for
the British Slot Car Racing Association and the
[Slot Racer manual](https://slotracer.online/manual/track.php).

- One long straight where the cars reach full speed. Straights under about
  1.2 m blur into the corners on both ends. A short straight is useful inside
  an S-bend, where it lets the car settle.
- Mix corner radii, corner angles and straight lengths. A lap of equal
  corners is boring.
- Equal lap length for all lanes. A true figure eight evens the lanes out. A
  loop inside a loop makes the difference bigger. The twin layouts here give
  both tracks the same lap.
- Cars come off at the corner entry (braking too late) and at the corner exit
  (full power too early), then slide on along the next straight. Keep those
  places free and within reach.
- Nobody reaches further than about 1.2 m. The layouts here are at most
  205 cm deep, so each spot is within 103 cm of a long side. The long
  two-lane track is 239 cm deep and sits right at that limit.
- Stand where you see every corner. You do not need to see the car on the
  parts you drive at full power.
- Bridges go over a straight, away from corners, and not over a braking
  point. The track under a bridge should be a plain straight.
- On digital track, avoid junctions and squeezes. More cars share a lane, so
  every extra crash site costs more. The figure eight breaks this rule on
  purpose.
- Put the lane change near the end of a straight, where the cars slow down
  anyway.

## Twin speedway

On the monitor: "Turbotal".

Two mirrored tracks. All four lanes run side by side down a 2.7 m start straight into a wide curve 2 bend, flat on one track and banked on the other. A kink splits the way back into two short straights, each with a single lane change.

![Twin speedway](tracks/1-twin-speedway.svg)

Footprint 331 x 205 cm. Lap length 7.67 m. Longest straight 2.74 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 22 | 40 |
| 1/3 straight, 114 mm | 8 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 1/90 | 8 | 24 |
| Curve 2/45 | 4 | 4 |
| Banked curve 2/45 | 4 | 4 |
| DIGITAL 143 double lane change, 456 mm | 2 | 2 |
| DIGITAL 143 lane change left, 456 mm | 2 | 3 |
| DIGITAL 143 lane change right, 456 mm | 2 | 3 |

## Twin grand prix

On the monitor: "Kiesbett-Ring".

Like the speedway, with a 3.1 m main straight and a tight four-corner section before the start. The short straights inside that section let the car settle between the corners.

![Twin grand prix](tracks/2-twin-grand-prix.svg)

Footprint 365 x 205 cm. Lap length 8.21 m. Longest straight 3.08 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 22 | 40 |
| 1/3 straight, 114 mm | 8 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 1/90 | 12 | 24 |
| Curve 2/45 | 4 | 4 |
| Banked curve 2/45 | 4 | 4 |
| DIGITAL 143 double lane change, 456 mm | 2 | 2 |
| DIGITAL 143 lane change left, 456 mm | 2 | 3 |
| DIGITAL 143 lane change right, 456 mm | 2 | 3 |

## Twin figure eight

On the monitor: "Brezelkurs".

Each track is a lying eight. The two ways cross diagonally on a junction, so left and right turns even out and no bridge is needed. Cars can collide on the crossing. The guides advise against junctions for that reason, so build this one for fun, not for a championship. Uses all eight curve 1/45.

![Twin figure eight](tracks/3-twin-figure-eight.svg)

Footprint 333 x 91 cm. Lap length 7.08 m. Longest straight 1.25 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 18 | 40 |
| 1/3 straight, 114 mm | 8 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 1/90 | 8 | 24 |
| Curve 1/45 | 8 | 8 |
| DIGITAL 143 double lane change, 456 mm | 2 | 2 |
| DIGITAL 143 lane change left, 456 mm | 2 | 3 |
| DIGITAL 143 lane change right, 456 mm | 2 | 3 |
| Junction, 342 mm | 2 | 2 |

## Four-lane oval

On the monitor: "Nudeltopf".

A small true 4-lane oval for beginners. The straights are 1.4 m, short enough for the tight curve 1 of the inner track. The outer track uses curve 2 with one banked end. The outer lap is 716 mm longer, so swap tracks between heats.

![Four-lane oval](tracks/4-four-lane-oval.svg)

Footprint 205 x 91 cm. Lap length 3.81 m and 4.53 m. Longest straight 1.37 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 8 | 40 |
| 1/3 straight, 114 mm | 6 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 1/90 | 4 | 24 |
| Curve 2/45 | 4 | 4 |
| Banked curve 2/45 | 4 | 4 |
| DIGITAL 143 double lane change, 456 mm | 2 | 2 |
| DIGITAL 143 lane change left, 456 mm | 2 | 3 |

## Long two-lane track

On the monitor: "Schlangengrube".

One track for all cars, using one start piece. Two 2.4 m straights end in curve 2, one of them in the banked 180 degree bend. The four rows between them each step sideways over a diagonal, so the infield is a band of S-bends between hairpins.

![Long two-lane track](tracks/5-long-two-lane.svg)

Footprint 308 x 239 cm. Lap length 19.61 m. Longest straight 2.39 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 32 | 40 |
| 1/3 straight, 114 mm | 7 | 14 |
| Start piece on the Control Unit, 114 mm | 1 | 2 |
| Curve 1/90 | 8 | 24 |
| Curve 1/45 | 8 | 8 |
| Curve 2/45 | 4 | 4 |
| Banked curve 2/45 | 4 | 4 |
| DIGITAL 143 double lane change, 456 mm | 2 | 2 |
| DIGITAL 143 lane change left, 456 mm | 2 | 3 |
| DIGITAL 143 lane change right, 456 mm | 2 | 3 |

## Big figure eight

On the monitor: "Achterbahn".

One track for all cars. The left loop runs through the banked 180 degree bend, the right loop is a five-sided ring of curve 1/45. The two ways cross diagonally on a junction, so mind the crossing.

![Big figure eight](tracks/6-big-figure-eight.svg)

Footprint 455 x 94 cm. Lap length 10.13 m. Longest straight 1.71 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 14 | 40 |
| 1/3 straight, 114 mm | 7 | 14 |
| Start piece on the Control Unit, 114 mm | 1 | 2 |
| Curve 1/45 | 6 | 8 |
| Curve 2/45 | 2 | 4 |
| Banked curve 2/45 | 4 | 4 |
| DIGITAL 143 double lane change, 456 mm | 2 | 2 |
| DIGITAL 143 lane change left, 456 mm | 1 | 3 |
| DIGITAL 143 lane change right, 456 mm | 1 | 3 |
| Junction, 342 mm | 1 | 2 |

## Twin hexagon

On the monitor: "Wabenring".

Two mirrored six-cornered tracks. Each end is a 45, a 90 and a 45 degree curve with diagonal straights between, so no corner follows a long straight. Uses all eight curve 1/45.

![Twin hexagon](tracks/7-twin-hexagon.svg)

Footprint 231 x 188 cm. Lap length 5.18 m. Longest straight 1.37 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 16 | 40 |
| 1/3 straight, 114 mm | 6 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 1/90 | 4 | 24 |
| Curve 1/45 | 8 | 8 |
| DIGITAL 143 double lane change, 456 mm | 2 | 2 |
| DIGITAL 143 lane change left, 456 mm | 1 | 3 |
| DIGITAL 143 lane change right, 456 mm | 1 | 3 |

## Twin wide oval (needs 8 more curve 2/45)

On the monitor: "Breitmaul".

To buy: 8 x curve 2/45 (20061617). Two mirrored ovals with curve 2 at both ends, so both 3.1 m straights end in a wide bend. One bend of the second track is banked. Fast and easy to drive, with all four lanes side by side on the start straight.

![Twin wide oval (needs 8 more curve 2/45)](tracks/8-twin-wide-oval.svg)

Footprint 376 x 137 cm. Lap length 7.95 m. Longest straight 3.08 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 26 | 40 |
| 1/3 straight, 114 mm | 4 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 2/45 | 12 | 4 (short by 8) |
| Banked curve 2/45 | 4 | 4 |
| DIGITAL 143 double lane change, 456 mm | 2 | 2 |
| DIGITAL 143 lane change left, 456 mm | 2 | 3 |
| DIGITAL 143 lane change right, 456 mm | 2 | 3 |

## Wide four-lane oval (needs 4 more curve 2/45 and 8 curve 3/45)

On the monitor: "Stadionrund".

To buy: 4 x curve 2/45 (20061617) and 8 x curve 3/45 (20061645). All four lanes run side by side for the whole lap, like a club track. The inner track uses curve 2, the outer track curve 3. The outer lap is 716 mm longer, so swap tracks between heats. Check the angle printed under the curve 3 pieces first: Carrera's page says 30 degrees in one place, and then the bends need 12 pieces.

![Wide four-lane oval (needs 4 more curve 2/45 and 8 curve 3/45)](tracks/9-wide-four-lane-oval.svg)

Footprint 399 x 114 cm. Lap length 7.95 m and 8.66 m. Longest straight 3.08 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 26 | 40 |
| 1/3 straight, 114 mm | 4 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 2/45 | 8 | 4 (short by 4) |
| DIGITAL 143 double lane change, 456 mm | 2 | 2 |
| DIGITAL 143 lane change left, 456 mm | 2 | 3 |
| DIGITAL 143 lane change right, 456 mm | 2 | 3 |
| Curve 3/45 | 8 | 0 (short by 8) |

## Twin round figure eight (needs 16 more curve 1/45)

On the monitor: "Doppelknoten".

To buy: 16 x curve 1/45 (20061611). Two mirrored figure eights with five-sided loops, built from curve 1/45 only. The two ways cross diagonally on a junction, so mind the crossing. No straight is longer than 1.4 m, and every corner is a gentle 45 degrees except the two loop ends.

![Twin round figure eight (needs 16 more curve 1/45)](tracks/10-twin-round-figure-eight.svg)

Footprint 441 x 188 cm. Lap length 10.05 m. Longest straight 1.37 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 36 | 40 |
| 1/3 straight, 114 mm | 6 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 1/45 | 24 | 8 (short by 16) |
| DIGITAL 143 double lane change, 456 mm | 2 | 2 |
| DIGITAL 143 lane change left, 456 mm | 2 | 3 |
| DIGITAL 143 lane change right, 456 mm | 2 | 3 |
| Junction, 342 mm | 2 | 2 |

## Twin bridge eight

On the monitor: "Brückenschlag".

Each track is a lying eight that crosses itself on a bridge, so nothing can collide at the crossing and both lanes are equally long. The track climbs along the lower right straight, crosses diagonally and comes down along the upper left straight. Uses all eight curve 1/45.

![Twin bridge eight](tracks/11-twin-bridge-eight.svg)

Footprint 345 x 91 cm. Lap length 7.31 m. Longest straight 1.37 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 24 | 40 |
| 1/3 straight, 114 mm | 10 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 1/90 | 8 | 24 |
| Curve 1/45 | 8 | 8 |
| DIGITAL 143 double lane change, 456 mm | 2 | 2 |
| DIGITAL 143 lane change left, 456 mm | 1 | 3 |
| DIGITAL 143 lane change right, 456 mm | 1 | 3 |
| Support pairs | 28 | 30 |

## Twin flyover

On the monitor: "Überflieger".

Each track is an eight with a right-angle crossing. A 2.9 m straight climbs over the cross way and comes down into a wide curve 2 bend, flat on one track and banked on the other. The fastest of the bridge layouts.

![Twin flyover](tracks/12-twin-flyover.svg)

Footprint 342 x 205 cm. Lap length 7.90 m. Longest straight 2.85 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 26 | 40 |
| 1/3 straight, 114 mm | 8 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 1/90 | 8 | 24 |
| Curve 2/45 | 4 | 4 |
| Banked curve 2/45 | 4 | 4 |
| DIGITAL 143 double lane change, 456 mm | 2 | 2 |
| DIGITAL 143 lane change left, 456 mm | 1 | 3 |
| DIGITAL 143 lane change right, 456 mm | 1 | 3 |
| Support pairs | 20 | 30 |

## Big bridge eight

On the monitor: "Hochbahn".

One track for all cars. The big figure eight with a bridge in place of the junction. The track climbs along the bottom of the five-sided loop, crosses diagonally and comes down before the double lane change that leads into the banked bend.

![Big bridge eight](tracks/13-big-bridge-eight.svg)

Footprint 455 x 94 cm. Lap length 10.13 m. Longest straight 1.71 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 16 | 40 |
| 1/3 straight, 114 mm | 9 | 14 |
| Start piece on the Control Unit, 114 mm | 1 | 2 |
| Curve 1/45 | 6 | 8 |
| Curve 2/45 | 2 | 4 |
| Banked curve 2/45 | 4 | 4 |
| DIGITAL 143 double lane change, 456 mm | 2 | 2 |
| DIGITAL 143 lane change left, 456 mm | 1 | 3 |
| Support pairs | 14 | 30 |

## Twin looping speedway

On the monitor: "Loopingfieber".

The speedway with a looping on each start straight. The cars get 1.9 m of plain straight to build up speed, go through the looping and then brake for the wide curve 2 bend. The two loopings stand side by side.

![Twin looping speedway](tracks/14-twin-looping-speedway.svg)

Footprint 365 x 228 cm. Lap length 8.47 m. Longest straight 3.08 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 28 | 40 |
| 1/3 straight, 114 mm | 4 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 1/90 | 8 | 24 |
| Curve 2/45 | 4 | 4 |
| Banked curve 2/45 | 4 | 4 |
| DIGITAL 143 double lane change, 456 mm | 2 | 2 |
| DIGITAL 143 lane change left, 456 mm | 2 | 3 |
| DIGITAL 143 lane change right, 456 mm | 2 | 3 |
| Looping | 2 | 6 |

## Long looping track

On the monitor: "Magenheber".

One track for all cars, with a looping on each of the two long straights. Both loopings come after 1.4 m or more of plain straight and well before the wide bend. Between them lies the band of S-bends and hairpins from the long two-lane track.

![Long looping track](tracks/15-long-looping-track.svg)

Footprint 308 x 239 cm. Lap length 19.38 m. Longest straight 2.39 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 32 | 40 |
| 1/3 straight, 114 mm | 9 | 14 |
| Start piece on the Control Unit, 114 mm | 1 | 2 |
| Curve 1/90 | 8 | 24 |
| Curve 1/45 | 8 | 8 |
| Curve 2/45 | 4 | 4 |
| Banked curve 2/45 | 4 | 4 |
| DIGITAL 143 double lane change, 456 mm | 1 | 2 |
| DIGITAL 143 lane change left, 456 mm | 2 | 3 |
| DIGITAL 143 lane change right, 456 mm | 2 | 3 |
| Looping | 2 | 6 |

## Linked speedway

On the monitor: "Wechselstrom".

The twin speedway with a cross switch on the start straight. A car can move from one track to the other there, so all four lanes are one circuit.

![Linked speedway](tracks/16-linked-speedway.svg)

Footprint 331 x 205 cm. Lap length 7.67 m. Longest straight 2.74 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 20 | 40 |
| 1/3 straight, 114 mm | 12 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 1/90 | 8 | 24 |
| Curve 2/45 | 4 | 4 |
| Banked curve 2/45 | 4 | 4 |
| DIGITAL 143 double lane change, 456 mm | 1 | 2 |
| DIGITAL 143 lane change left, 456 mm | 2 | 3 |
| DIGITAL 143 lane change right, 456 mm | 2 | 3 |
| Single-lane straight, 342 mm | 4 | 10 |

## Linked grand prix and speedway

On the monitor: "Zwillingskurs".

Two different tracks side by side: the grand prix above, the speedway below, joined by a cross switch. The laps differ by about half a metre, so the choice of track becomes part of the race.

![Linked grand prix and speedway](tracks/17-linked-grand-prix-and-speedway.svg)

Footprint 365 x 205 cm. Lap length 7.67 m and 8.21 m. Longest straight 3.08 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 20 | 40 |
| 1/3 straight, 114 mm | 12 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 1/90 | 10 | 24 |
| Curve 2/45 | 4 | 4 |
| Banked curve 2/45 | 4 | 4 |
| DIGITAL 143 double lane change, 456 mm | 1 | 2 |
| DIGITAL 143 lane change left, 456 mm | 2 | 3 |
| DIGITAL 143 lane change right, 456 mm | 2 | 3 |
| Single-lane straight, 342 mm | 4 | 10 |

## Linked eight and hexagon

On the monitor: "Wabenacht".

A figure eight with a junction above, a hexagon below, joined by a cross switch right after the start. The eight is the longer and trickier way round, the hexagon the short one. Uses all eight curve 1/45.

![Linked eight and hexagon](tracks/18-linked-eight-and-hexagon.svg)

Footprint 369 x 140 cm. Lap length 5.18 m and 7.31 m. Longest straight 1.37 m.

| Piece | Needed | You have |
|---|---:|---:|
| Standard straight, 342 mm | 15 | 40 |
| 1/3 straight, 114 mm | 13 | 14 |
| Start piece on the Control Unit, 114 mm | 2 | 2 |
| Curve 1/90 | 6 | 24 |
| Curve 1/45 | 8 | 8 |
| DIGITAL 143 double lane change, 456 mm | 1 | 2 |
| DIGITAL 143 lane change left, 456 mm | 1 | 3 |
| DIGITAL 143 lane change right, 456 mm | 2 | 3 |
| Junction, 342 mm | 1 | 2 |
| Single-lane straight, 342 mm | 4 | 10 |
