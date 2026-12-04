#!/usr/bin/env python3
"""Track ideas for Carrera GO!!! / DIGITAL 143, checked by geometry.

Each layout is a list of piece codes. The script walks the pieces, checks
that the track closes, fits the floor area and does not run over itself,
counts the pieces and writes a drawing to docs/tracks/.

    python3 tools/track_layouts.py

Sizes from Carrera's product pages: track width 114 mm, straights 342 and
114 mm, curve 1 centre radius 171 mm, curve 2 centre radius 285 mm,
junction 342 x 342 mm, double and single lane changes 456 mm.
Unit below: 1 u = 114 mm.
"""
import math
import os
import sys

U = 114.0  # mm

# code: (label, kind, size)   kind s = straight (size = length in u), c = 90 degree corner (size = radius in u)
PIECES = {
    "T": ("Start piece on the Control Unit, 114 mm", "s", 1),
    "S": ("Standard straight, 342 mm", "s", 3),
    "s": ("1/3 straight, 114 mm", "s", 1),
    "D": ("DIGITAL 143 double lane change, 456 mm", "s", 4),
    "WL": ("DIGITAL 143 lane change left, 456 mm", "s", 4),
    "WR": ("DIGITAL 143 lane change right, 456 mm", "s", 4),
    "X": ("Junction, 342 mm", "s", 3),
    "L": ("Curve 1/90", "c", 1.5), "R": ("Curve 1/90", "c", 1.5),
    "l": ("Curve 1/45", "c", 1.5), "r": ("Curve 1/45", "c", 1.5),          # two 45 degree pieces per corner
    "L2": ("Curve 2/45", "c", 2.5), "R2": ("Curve 2/45", "c", 2.5),        # two pieces per corner
    "B2L": ("Banked curve 2/45", "c", 2.5), "B2R": ("Banked curve 2/45", "c", 2.5),
}
PER_CORNER = {"l": 2, "r": 2, "L2": 2, "R2": 2, "B2L": 2, "B2R": 2}
COLORS = {"T": "#d6221a", "D": "#e08a00", "WL": "#e0b000", "WR": "#e0b000", "X": "#7a4fd0", "l": "#3d444c", "r": "#3d444c",
          "L2": "#1f6fb5", "R2": "#1f6fb5", "B2L": "#1a9a8a", "B2R": "#1a9a8a"}
DIRS = [(1, 0), (0, 1), (-1, 0), (0, -1)]  # E N W S

OWNED = {"Standard straight, 342 mm": 40, "1/3 straight, 114 mm": 14, "Start piece on the Control Unit, 114 mm": 2,
         "Curve 1/90": 24, "Curve 1/45": 8, "Curve 2/45": 4, "Banked curve 2/45": 4,
         "DIGITAL 143 double lane change, 456 mm": 2, "DIGITAL 143 lane change left, 456 mm": 3,
         "DIGITAL 143 lane change right, 456 mm": 3, "Junction, 342 mm": 2}


def walk(codes, start=(0.0, 0.5), heading=0):
    """Returns segments [(code, kind, data)], end position, end heading."""
    x, y = start
    h = heading
    segs = []
    for c in codes:
        _, kind, size = PIECES[c]
        dx, dy = DIRS[h]
        if kind == "s":
            nx, ny = x + dx * size, y + dy * size
            segs.append((c, "s", (x, y, nx, ny)))
            x, y = nx, ny
        else:
            left = c in ("L", "l", "L2", "B2L")
            nh = (h + (1 if left else -1)) % 4
            sx, sy = DIRS[(h + 1) % 4] if left else DIRS[(h - 1) % 4]
            cx, cy = x + sx * size, y + sy * size
            nx, ny = x + dx * size + sx * size, y + dy * size + sy * size
            segs.append((c, "c", (x, y, nx, ny, cx, cy, size, left)))
            x, y, h = nx, ny, nh
    return segs, (x, y), h


def samples(segs):
    """Points along the centre line: (x, y, distance along track, code)."""
    pts, dist = [], 0.0
    for c, kind, d in segs:
        if kind == "s":
            x0, y0, x1, y1 = d
            n = max(2, int(math.hypot(x1 - x0, y1 - y0) / 0.25))
            for i in range(n):
                t = i / n
                pts.append((x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, dist + t * math.hypot(x1 - x0, y1 - y0), c))
            dist += math.hypot(x1 - x0, y1 - y0)
        else:
            x0, y0, x1, y1, cx, cy, r, left = d
            a0 = math.atan2(y0 - cy, x0 - cx)
            sweep = math.pi / 2 * (1 if left else -1)
            n = max(4, int(r * math.pi / 2 / 0.25))
            for i in range(n):
                t = i / n
                a = a0 + sweep * t
                pts.append((cx + r * math.cos(a), cy + r * math.sin(a), dist + t * r * math.pi / 2, c))
            dist += r * math.pi / 2
    return pts, dist


# The Control Unit housing lies beside the start piece: 342 mm along the track,
# about 175 mm deep (measured off a photo). Keep 1.5 u clear beside the track.
HOUSING_LEN, HOUSING_DEPTH = 3.0, 1.5


def housing_rect(tracks, housing):
    """Corners of the housing in drawing coordinates, from (track index, side)."""
    ti, side = housing
    codes, start, heading, mirror = tracks[ti]
    segs, _, _ = walk(codes, start, heading)
    xa, ya, xb, yb = next(d for c, k, d in segs if c == "T")
    mx, my = (xa + xb) / 2, (ya + yb) / 2
    fx, fy = xb - xa, yb - ya                      # T is 1 u long, so this is a unit vector
    lx, ly = (-fy, fx) if side == "L" else (fy, -fx)
    pts = []
    for a, b in ((-1.5, 0.5), (1.5, 0.5), (1.5, 0.5 + HOUSING_DEPTH), (-1.5, 0.5 + HOUSING_DEPTH)):
        x, y = mx + fx * a + lx * b, my + fy * a + ly * b
        pts.append((x, -y if mirror else y))
    return pts


def check(name, tracks, area_mm, housing):
    """tracks: list of (codes, start, heading, mirror). Returns report dict; exits on a geometry error."""
    all_pts, lengths, counts = [], [], {}
    for ti, (codes, _, _, _) in enumerate(tracks):
        i = codes.index("T")
        for nb in (codes[i - 1], codes[(i + 1) % len(codes)]):
            if PIECES[nb][1] != "s":
                sys.exit(f"{name}: track {ti} has a curve next to the start piece. The housing needs a straight on both sides.")
    for ti, (codes, start, heading, mirror) in enumerate(tracks):
        segs, end, h = walk(codes, start, heading)
        if abs(end[0] - start[0]) > 1e-6 or abs(end[1] - start[1]) > 1e-6 or h != heading:
            sys.exit(f"{name}: track {ti} does not close: ends at {end} heading {h}, started {start} heading {heading}")
        pts, length = samples(segs)
        lengths.append(length * U)
        # the track must not run over itself, except on a junction
        for i, (x, y, d, c) in enumerate(pts):
            for (x2, y2, d2, c2) in pts[i + 1:]:
                gap = min(abs(d - d2), length - abs(d - d2))
                if gap > 4 and math.hypot(x - x2, y - y2) < 0.99 and not (c == "X" and c2 == "X"):
                    sys.exit(f"{name}: track {ti} overlaps itself near ({x:.1f}, {y:.1f})")
        sign = -1 if mirror else 1
        all_pts.append([(x, sign * y) for x, y, _, _ in pts])
        for c in codes:
            label = PIECES[c][0]
            counts[label] = counts.get(label, 0) + PER_CORNER.get(c, 1)
    for label in list(counts):
        if label.startswith("Junction"):
            counts[label] //= 2  # each junction is driven over twice per lap
    # different tracks must not touch each other
    for a in range(len(all_pts)):
        for b in range(a + 1, len(all_pts)):
            for (x, y) in all_pts[a]:
                for (x2, y2) in all_pts[b]:
                    if math.hypot(x - x2, y - y2) < 0.99:
                        sys.exit(f"{name}: tracks {a} and {b} overlap near ({x:.1f}, {y:.1f})")
    # nothing may lie on the Control Unit housing
    hp = housing_rect(tracks, housing)
    hx0, hx1 = min(p[0] for p in hp) - 0.49, max(p[0] for p in hp) + 0.49
    hy0, hy1 = min(p[1] for p in hp) - 0.49, max(p[1] for p in hp) + 0.49
    hmx, hmy = sum(p[0] for p in hp) / 4, sum(p[1] for p in hp) / 4
    for t in all_pts:
        for (x, y) in t:
            # the start straight itself touches the housing edge, so only count points beyond it
            if hx0 < x < hx1 and hy0 < y < hy1 and math.hypot(x - hmx, y - hmy) < HOUSING_DEPTH / 2 + 0.6:
                sys.exit(f"{name}: track runs over the Control Unit housing near ({x:.1f}, {y:.1f})")
    xs = [p[0] for t in all_pts for p in t] + [p[0] for p in hp]
    ys = [p[1] for t in all_pts for p in t] + [p[1] for p in hp]
    w = (max(xs) - min(xs) + 1) * U
    d = (max(ys) - min(ys) + 1) * U
    if w > area_mm[0] + 1 or d > area_mm[1] + 1:
        sys.exit(f"{name}: needs {w:.0f} x {d:.0f} mm, area is {area_mm[0]} x {area_mm[1]} mm")
    return {"size": (w, d), "lengths": lengths, "counts": counts, "box": (min(xs), min(ys), max(xs), max(ys)), "housing": hp}


def svg(name, tracks, rep, path):
    px = 13.0
    x0, y0, x1, y1 = rep["box"]
    pad = 1.2
    W, H = (x1 - x0 + 2 * pad) * px, (y1 - y0 + 2 * pad) * px
    X = lambda x: (x - x0 + pad) * px
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W:.0f} {H:.0f}" width="{W:.0f}" height="{H:.0f}">',
           f'<rect width="{W:.0f}" height="{H:.0f}" fill="#f3f4f1"/>']
    for codes, start, heading, mirror in tracks:
        sg = -1 if mirror else 1
        Y = lambda y: (y1 - sg * y + pad) * px
        segs, _, _ = walk(codes, start, heading)
        for layer in ("road", "edge", "slot"):
            for c, kind, d in segs:
                col = COLORS.get(c, "#2a2e33")
                if kind == "s":
                    xa, ya, xb, yb = d
                    geo = f'M{X(xa):.1f} {Y(ya):.1f} L{X(xb):.1f} {Y(yb):.1f}'
                else:
                    xa, ya, xb, yb, cx, cy, r, left = d
                    sweep = (0 if left else 1) if sg == 1 else (1 if left else 0)
                    geo = f'M{X(xa):.1f} {Y(ya):.1f} A{r * px:.1f} {r * px:.1f} 0 0 {sweep} {X(xb):.1f} {Y(yb):.1f}'
                if layer == "road":
                    out.append(f'<path d="{geo}" stroke="{col}" stroke-width="{px:.1f}" fill="none"/>')
                elif layer == "slot":
                    out.append(f'<path d="{geo}" stroke="#f3f4f1" stroke-width="1" stroke-dasharray="1 0" fill="none" opacity=".55"/>')
                else:  # joint mark at the start of every piece
                    dx, dy = (xb - xa, yb - ya) if kind == "s" else DIRS[0]
                    if kind == "s":
                        n = math.hypot(dx, dy)
                        ox, oy = -dy / n * 0.5, dx / n * 0.5
                    else:
                        n = math.hypot(xa - cx, ya - cy)
                        ox, oy = (xa - cx) / n * 0.5, (ya - cy) / n * 0.5
                    out.append(f'<path d="M{X(xa - ox):.1f} {Y(ya - oy):.1f} L{X(xa + ox):.1f} {Y(ya + oy):.1f}" stroke="#f3f4f1" stroke-width="1.4"/>')
        # direction arrow on the start piece
        for c, kind, d in segs:
            if c == "T":
                xa, ya, xb, yb = d
                out.append(f'<path d="M{X(xa):.1f} {Y(ya):.1f} L{X(xb):.1f} {Y(yb):.1f}" stroke="#fff" stroke-width="2.2" marker-end="url(#a)"/>')
    hp = " ".join(f"{X(x):.1f},{(y1 - y + pad) * px:.1f}" for x, y in rep["housing"])
    out.append(f'<polygon points="{hp}" fill="#8a929b" stroke="#5d6670" stroke-width="1"/>')
    hx = sum(X(x) for x, _ in rep["housing"]) / 4
    hy = sum((y1 - y + pad) * px for _, y in rep["housing"]) / 4
    out.append(f'<text x="{hx:.1f}" y="{hy + 3:.1f}" font-family="sans-serif" font-size="9" fill="#fff" text-anchor="middle">CU</text>')
    out.insert(1, '<defs><marker id="a" viewBox="0 0 6 6" refX="3" refY="3" markerWidth="4" markerHeight="4" orient="auto"><path d="M0 0 L6 3 L0 6 Z" fill="#fff"/></marker></defs>')
    out.append("</svg>")
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(out))


def rep_codes(*parts):
    out = []
    for p in parts:
        if isinstance(p, tuple):
            out += [p[0]] * p[1]
        else:
            out.append(p)
    return out


def twin(codes):
    """Two mirrored 2-lane tracks. The start pieces lie side by side on the mirror line."""
    return [(codes, (0.0, 0.5), 0, False), (codes, (0.0, 0.5), 0, True)]


AREA = (5000, 2500)
LAYOUTS = []

# 1. Twin speedway: two mirrored ovals, 4 lanes side by side on the start straight.
LAYOUTS.append(("1-twin-speedway", "Twin speedway",
                "Two mirrored ovals. All four lanes run side by side down the start straight. Both ovals have the same lap length.",
                twin(rep_codes("s", "T", ("S", 9), "L", "L", "s", "s", ("S", 9), "L", "L")), (0, "L")))

# 2. Twin grand prix: two mirrored tracks with four rows each.
gp = rep_codes("s", "T", ("S", 5), "D", "L", "L", ("S", 4), "r", "r", ("S", 3), "L", "L", ("S", 3), "WL", "WR", "s", "L", ("S", 2), "L")
LAYOUTS.append(("2-twin-grand-prix", "Twin grand prix",
                "Two mirrored tracks with hairpins. Each has a double lane change after the start and two single lane changes on the back straight.", twin(gp), (0, "L")))

# 3. Twin figure eight: each track crosses itself on a junction. No bridge needed.
f8 = rep_codes("s", "T", ("S", 4), "R", "R", "s", "s", ("S", 4), "X", ("S", 4), "L", "S", "L", ("S", 4), "L", "S", "X", "R")
LAYOUTS.append(("3-twin-figure-eight", "Twin figure eight",
                "Each track crosses itself on a junction, so cars can meet at the crossing. No bridge needed.",
                [(f8, (0.0, 0.5), 2, False), (f8, (0.0, 0.5), 2, True)], (0, "R")))

# 4. Four-lane oval: curve 1 inside, curve 2 outside, one end banked.
inner = rep_codes("s", "T", ("S", 8), "L", "L", "s", "s", ("S", 8), "L", "L")
outer = rep_codes("s", "T", ("S", 8), "B2L", "B2L", "s", "s", ("S", 8), "L2", "L2")
LAYOUTS.append(("4-four-lane-oval", "Four-lane oval",
                "A true 4-lane oval. The inner track uses curve 1, the outer track curve 2 with one banked end. The outer lap is 716 mm longer.",
                [(inner, (0.0, 1.5), 0, False), (outer, (0.0, 0.5), 0, False)], (1, "R")))

# 5. One long 2-lane track for all cars (DIGITAL: up to 6 cars share two lanes).
long2 = rep_codes("s", "T", ("S", 5), "D", "L", "L", ("S", 5), "s", "r", "r", ("S", 5), "s", "B2L", "B2L", ("S", 5), "s", "R", "R",
                  ("S", 5), "s", "L2", "L2", ("S", 5), "D", "s", "s", "l", ("S", 5), "s", "L")
LAYOUTS.append(("5-long-two-lane", "Long two-lane track",
                "One track for all cars, using one start piece. Six rows, a banked 180 degree bend and both double lane changes.",
                [(long2, (0.0, 0.5), 0, False)], (0, "L")))


HEADER = """# Track ideas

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

"""


def main():
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "docs", "tracks")
    os.makedirs(root, exist_ok=True)
    md = []
    for slug, title, text, tracks, housing in LAYOUTS:
        rep = check(title, tracks, AREA, housing)
        svg(title, tracks, rep, os.path.join(root, slug + ".svg"))
        laps = " and ".join(f"{l / 1000:.2f} m" for l in sorted(set(round(l) for l in rep["lengths"])))
        md.append(f"## {title}\n\n{text}\n\n![{title}](tracks/{slug}.svg)\n")
        md.append(f"Footprint {rep['size'][0] / 10:.0f} x {rep['size'][1] / 10:.0f} cm. Lap length {laps}.\n")
        md.append("| Piece | Needed | You have |\n|---|---:|---:|")
        for label in OWNED:
            if label in rep["counts"]:
                n, have = rep["counts"][label], OWNED[label]
                md.append(f"| {label} | {n} | {have}{' (short by ' + str(n - have) + ')' if n > have else ''} |")
        md.append("")
        print(title, "ok", "%.0f x %.0f mm" % rep["size"], laps, rep["counts"])
    with open(os.path.join(root, "..", "tracks.md"), "w", encoding="utf-8") as f:
        f.write(HEADER + "\n".join(md))


if __name__ == "__main__":
    main()
