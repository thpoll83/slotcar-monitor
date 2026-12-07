#!/usr/bin/env python3
"""Track ideas for Carrera GO!!! / DIGITAL 143, checked by geometry.

Each layout is a list of piece codes. The script walks the pieces, checks
that the track closes, fits the floor area and does not run over itself,
counts the pieces and writes a drawing to docs/tracks/.

    python3 tools/track_layouts.py

Sizes from Carrera's product pages: track width 114 mm, straights 342 and
114 mm, curve 1 centre radius 171 mm, curve 2 centre radius 285 mm,
junction 342 mm long with a crossing through its middle third, double and
single lane changes 456 mm.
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
    "X": ("Junction, 342 mm", "s", 3),      # along the piece
    "Xc": ("Junction, 342 mm", "s", 1),     # across the same piece, through its middle third
    "L": ("Curve 1/90", "c", 1.5), "R": ("Curve 1/90", "c", 1.5),
    "l": ("Curve 1/45", "c", 1.5), "r": ("Curve 1/45", "c", 1.5),          # two 45 degree pieces per corner
    "L2": ("Curve 2/45", "c", 2.5), "R2": ("Curve 2/45", "c", 2.5),        # two pieces per corner
    "B2L": ("Banked curve 2/45", "c", 2.5), "B2R": ("Banked curve 2/45", "c", 2.5),
    "L3": ("Curve 3/45", "c", 3.5), "R3": ("Curve 3/45", "c", 3.5),        # two pieces per corner
    # single 45 degree pieces, for diagonals
    "l1": ("Curve 1/45", "c", 1.5), "r1": ("Curve 1/45", "c", 1.5),
    "l2": ("Curve 2/45", "c", 2.5), "r2": ("Curve 2/45", "c", 2.5),
    "bl": ("Banked curve 2/45", "c", 2.5), "br": ("Banked curve 2/45", "c", 2.5),
    "l3": ("Curve 3/45", "c", 3.5), "r3": ("Curve 3/45", "c", 3.5),
}
# "OL" / "OR": a looping. Seen from above the car comes out one track width to the left or right of where it went in.
PIECES["OL"] = PIECES["OR"] = ("Looping", "o", 0)
# "Q": cross switch, 684 mm. Where two tracks lie side by side, a double lane change sits across the seam
# between them and takes the two inner lanes. Two 1/3 straights extend it to 684 mm, and two single-lane
# straights on each side carry the outer lanes. Each of the two tracks holds one "Q" at the same place.
PIECES["Q"] = ("Cross switch", "s", 6)
CROSS_PARTS = {"DIGITAL 143 double lane change, 456 mm": 0.5, "1/3 straight, 114 mm": 1, "Single-lane straight, 342 mm": 2}
MARKS = ("^", "v")   # "^" starts an elevated section on supports, "v" ends it


class Up(str):
    """A piece code on an elevated section."""


def plain(codes):
    return [c for c in codes if c not in MARKS]


HALF = ("l1", "r1", "l2", "r2", "bl", "br", "l3", "r3")       # these turn 45 degrees, all other curves 90
LEFT = ("L", "l", "L2", "B2L", "L3", "l1", "l2", "bl", "l3")
PER_CORNER = {"l": 2, "r": 2, "L2": 2, "R2": 2, "B2L": 2, "B2R": 2, "L3": 2, "R3": 2}
COLORS = {"T": "#d6221a", "D": "#e08a00", "WL": "#e0b000", "WR": "#e0b000", "X": "#7a4fd0", "Xc": "#7a4fd0", "l": "#3d444c", "r": "#3d444c",
          "OL": "#c23b8a", "OR": "#c23b8a", "Q": "#00a3c4",
          "L2": "#1f6fb5", "R2": "#1f6fb5", "B2L": "#1a9a8a", "B2R": "#1a9a8a", "L3": "#b5327a", "R3": "#b5327a",
          "l1": "#3d444c", "r1": "#3d444c", "l2": "#1f6fb5", "r2": "#1f6fb5", "bl": "#1a9a8a", "br": "#1a9a8a", "l3": "#b5327a", "r3": "#b5327a"}
DIRS = [(math.cos(math.radians(45 * i)), math.sin(math.radians(45 * i))) for i in range(8)]  # E NE N NW W SW S SE

# Driving rules, from the owner's experience and the guides linked in docs/tracks.md
LOOP_APPROACH = 12         # u of plain straight before a looping, so the car has the speed
RAMP = 9                   # u of track between the end of an elevated section and the point where it crosses
LANE_CHANGE_GAP = 3        # u of straight between any curve and a lane change, on both sides
MAX_RUN_INTO_CURVE_1 = 14  # u: a longer straight must end in curve 2
MAX_GAP_MM = 4.0           # diagonals do not always close exactly; the joints take up a few mm

OWNED = {"Standard straight, 342 mm": 40, "1/3 straight, 114 mm": 14, "Start piece on the Control Unit, 114 mm": 2,
         "Curve 1/90": 24, "Curve 1/45": 8, "Curve 2/45": 4, "Banked curve 2/45": 4,
         "DIGITAL 143 double lane change, 456 mm": 2, "DIGITAL 143 lane change left, 456 mm": 3,
         "DIGITAL 143 lane change right, 456 mm": 3, "Junction, 342 mm": 2, "Curve 3/45": 0, "Looping": 6, "Support pairs": 30,
         "Single-lane straight, 342 mm": 10}


def walk(codes, start=(0.0, 0.5), heading=0):
    """heading counts in steps of 45 degrees from east, anticlockwise.
    Returns segments [(code, kind, data)], end position, end heading."""
    x, y = start
    h = heading
    segs = []
    up = False
    for c in codes:
        if c in MARKS:
            up = c == "^"
            continue
        _, kind, size = PIECES[c]
        if up:
            c = Up(c)
        dx, dy = DIRS[h]
        if kind == "o":
            sg = 1 if c == "OL" else -1
            nx, ny = x - sg * dy, y + sg * dx
            segs.append((c, "o", (x, y, nx, ny)))
            x, y = nx, ny
        elif kind == "s":
            nx, ny = x + dx * size, y + dy * size
            segs.append((c, "s", (x, y, nx, ny)))
            x, y = nx, ny
        else:
            left = c in LEFT
            steps = 1 if c in HALF else 2
            sg = 1 if left else -1
            cx, cy = x - sg * dy * size, y + sg * dx * size      # centre lies beside the car
            nh = (h + sg * steps) % 8
            ex, ey = DIRS[nh]
            nx, ny = cx + sg * ey * size, cy - sg * ex * size
            segs.append((c, "c", (x, y, nx, ny, cx, cy, size, left, math.radians(45 * steps))))
            x, y, h = nx, ny, nh
    return segs, (x, y), h


def samples(segs):
    """Points along the centre line: (x, y, distance along track, code)."""
    pts, dist = [], 0.0
    for c, kind, d in segs:
        if kind == "o":
            continue
        if kind == "s":
            x0, y0, x1, y1 = d
            n = max(2, int(math.hypot(x1 - x0, y1 - y0) / 0.25))
            for i in range(n):
                t = i / n
                pts.append((x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, dist + t * math.hypot(x1 - x0, y1 - y0), c))
            dist += math.hypot(x1 - x0, y1 - y0)
        else:
            x0, y0, x1, y1, cx, cy, r, left, ang = d
            a0 = math.atan2(y0 - cy, x0 - cx)
            sweep = ang * (1 if left else -1)
            n = max(3, int(r * ang / 0.25))
            for i in range(n):
                t = i / n
                a = a0 + sweep * t
                pts.append((cx + r * math.cos(a), cy + r * math.sin(a), dist + t * r * ang, c))
            dist += r * ang
    return pts, dist


# The Control Unit housing lies beside the start piece: 342 mm along the track,
# about 175 mm deep (measured off a photo). Keep 1.5 u clear beside the track.
HOUSING_LEN, HOUSING_DEPTH = 3.0, 1.5
HOUSING_CLEAR = 0.25   # free space around the housing, about 3 cm, because its size is an estimate


def clear_start(codes):
    """Moves the first straight after the start piece in front of it: a standard straight, or a
    1/3 straight where a lane change follows. Straights on one line can swap places, so the track
    stays the same, but the housing of the Control Unit then lies 342 mm (or 114 mm) away from
    the bend before the start instead of touching it."""
    codes = list(codes)
    first = codes.index("T") + 1
    run = []
    for i in range(first, len(codes)):
        if codes[i] not in ("S", "s"):
            break
        run.append(i)
    pick = next((i for i in run if codes[i] == "S"), run[0] if run else None)
    if pick is None:
        return codes
    return [codes[pick]] + codes[:pick] + codes[pick + 1:]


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
    all_pts, lengths, counts, gaps, crosses = [], [], {}, [], []
    for ti, (codes, _, _, _) in enumerate(tracks):
        codes = plain(codes)
        i = codes.index("T")
        for nb in (codes[i - 1], codes[(i + 1) % len(codes)]):
            if PIECES[nb][1] != "s":
                sys.exit(f"{name}: track {ti} has a curve next to the start piece. The housing needs a straight on both sides.")
    longest = 0
    for ti, (codes, _, _, _) in enumerate(tracks):
        codes = plain(codes)
        n = len(codes)
        first = next(i for i, c in enumerate(codes) if PIECES[c][1] == "c")
        order = [codes[(first + 1 + k) % n] for k in range(n)]  # starts after a curve, ends with that curve
        run = []
        for c in order:
            if PIECES[c][1] != "c":
                run.append(c)
                continue
            total = sum(PIECES[r][2] for r in run)
            longest = max(longest, total)
            if total > MAX_RUN_INTO_CURVE_1 and PIECES[c][2] < 2:
                sys.exit(f"{name}: track {ti}: a straight of {total * U:.0f} mm ends in a curve 1. Use curve 2 there or shorten it.")
            pos = 0
            for ri, r in enumerate(run):
                if r in ("D", "WL", "WR", "Q") and (pos < LANE_CHANGE_GAP or total - pos - PIECES[r][2] < LANE_CHANGE_GAP):
                    sys.exit(f"{name}: track {ti}: lane change {r} is closer than {LANE_CHANGE_GAP * U:.0f} mm to a curve.")
                if r in ("OL", "OR"):
                    # the pieces inside the run-up, counted back from the looping
                    approach, left = [], LOOP_APPROACH
                    for b in reversed(run[:ri]):
                        if left <= 0:
                            break
                        approach.append(b)
                        left -= PIECES[b][2]
                    if pos < LOOP_APPROACH or total - pos < LANE_CHANGE_GAP or any(b in ("D", "WL", "WR", "Q", "X", "Xc", "OL", "OR") for b in approach):
                        sys.exit(f"{name}: track {ti}: a looping needs {LOOP_APPROACH * U:.0f} mm of plain straight before it and a straight after it.")
                pos += PIECES[r][2]
            run = []
    for ti, (codes, start, heading, mirror) in enumerate(tracks):
        segs, end, h = walk(codes, start, heading)
        gap = math.hypot(end[0] - start[0], end[1] - start[1]) * U
        gaps.append(gap)
        if gap > MAX_GAP_MM or h != heading:
            sys.exit(f"{name}: track {ti} does not close: ends at {end} heading {h}, started {start} heading {heading}")
        pts, length = samples(segs)
        lengths.append(length * U)
        # the track must not run over itself, except on a junction
        for i, (x, y, d, c) in enumerate(pts):
            for (x2, y2, d2, c2) in pts[i + 1:]:
                gap = min(abs(d - d2), length - abs(d - d2))
                if gap > 4 and math.hypot(x - x2, y - y2) < 0.99 and c not in ("X", "Xc") and c2 not in ("X", "Xc"):
                    if isinstance(c, Up) == isinstance(c2, Up):
                        sys.exit(f"{name}: track {ti} overlaps itself near ({x:.1f}, {y:.1f})")
                    (du, cu), (dl, cl) = ((d, c), (d2, c2)) if isinstance(c, Up) else ((d2, c2), (d, c))
                    if math.hypot(x - x2, y - y2) < 0.3:   # the crossing itself
                        lo = max((p[2] for p in pts if not isinstance(p[3], Up) and p[2] < du), default=None)
                        hi = min((p[2] for p in pts if not isinstance(p[3], Up) and p[2] > du), default=None)
                        if lo is None or hi is None or du - lo < RAMP or hi - du < RAMP:
                            sys.exit(f"{name}: track {ti}: the bridge needs {RAMP * U:.0f} mm of ramp on both sides of the crossing.")
                        if cu not in ("S", "s") or cl not in ("S", "s"):
                            sys.exit(f"{name}: track {ti}: a bridge crosses on plain straights only, found {cu} over {cl}.")
        sign = -1 if mirror else 1
        all_pts.append([(x, sign * y) for x, y, _, _ in pts])
        crosses += [((d[0] + d[2]) / 2, sign * (d[1] + d[3]) / 2) for c, _, d in segs if c == "Q"]
        ups = [c for c, _, _ in segs if isinstance(c, Up)]
        if ups:
            counts["Support pairs"] = counts.get("Support pairs", 0) + len(ups) + 1   # one pair under every joint
        for c in plain(codes):
            if c == "Xc":
                continue  # the same junction piece as its "X"
            if c == "Q":
                for label, n in CROSS_PARTS.items():
                    counts[label] = counts.get(label, 0) + n
                continue
            if mirror and c in ("WL", "WR"):
                c = "WR" if c == "WL" else "WL"  # a mirrored left lane change is a right one
            label = PIECES[c][0]
            counts[label] = counts.get(label, 0) + PER_CORNER.get(c, 1)
        # every junction is driven along (X) and across (Xc), and both ways meet in its centre
        mids = {k: sorted((round((d[0] + d[2]) / 2, 3), round((d[1] + d[3]) / 2, 3)) for c, _, d in segs if c == k) for k in ("X", "Xc")}
        if mids["X"] != mids["Xc"]:
            sys.exit(f"{name}: track {ti}: junction centres do not match: {mids}")
    # every cross switch needs its other half on the neighbouring track, exactly one track width away
    for (x, y) in crosses:
        if sum(1 for (x2, y2) in crosses if abs(math.hypot(x - x2, y - y2) - 1) < 0.01) != 1:
            sys.exit(f"{name}: the cross switch near ({x:.1f}, {y:.1f}) has no partner on the track beside it")
    counts = {k: (int(v) if float(v).is_integer() else v) for k, v in counts.items()}
    # different tracks must not touch each other
    for a in range(len(all_pts)):
        for b in range(a + 1, len(all_pts)):
            for (x, y) in all_pts[a]:
                for (x2, y2) in all_pts[b]:
                    if math.hypot(x - x2, y - y2) < 0.99:
                        sys.exit(f"{name}: tracks {a} and {b} overlap near ({x:.1f}, {y:.1f})")
    # nothing may lie on the Control Unit housing
    hp = housing_rect(tracks, housing)
    # Every point of a centre line must stay half a track width (0.49 u) plus HOUSING_CLEAR off the
    # housing's rectangle. Only the start straight itself, which runs along one edge, may touch it.
    (ax, ay), (bx, by), (cx_, cy_) = hp[0], hp[1], hp[2]
    e1, e2 = math.hypot(bx - ax, by - ay), math.hypot(cx_ - bx, cy_ - by)
    for t in all_pts:
        for (x, y) in t:
            u = ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / e1
            v = ((x - bx) * (cx_ - bx) + (y - by) * (cy_ - by)) / e2
            du, dv = max(-u, 0, u - e1), max(-v, 0, v - e2)
            if math.hypot(du, dv) < 0.49 + HOUSING_CLEAR and v > -0.49:
                sys.exit(f"{name}: track runs over the Control Unit housing near ({x:.1f}, {y:.1f})")
    xs = [p[0] for t in all_pts for p in t] + [p[0] for p in hp]
    ys = [p[1] for t in all_pts for p in t] + [p[1] for p in hp]
    w = (max(xs) - min(xs) + 1) * U
    d = (max(ys) - min(ys) + 1) * U
    if w > area_mm[0] + 1 or d > area_mm[1] + 1:
        sys.exit(f"{name}: needs {w:.0f} x {d:.0f} mm, area is {area_mm[0]} x {area_mm[1]} mm")
    return {"size": (w, d), "gap": max(gaps), "longest": longest * U, "lengths": lengths, "counts": counts, "box": (min(xs), min(ys), max(xs), max(ys)), "housing": hp}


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
        segs = [g for g in segs if not isinstance(g[0], Up)] + [g for g in segs if isinstance(g[0], Up)]   # bridges on top
        for layer in ("case", "road", "edge", "slot"):
            for c, kind, d in segs:
                col = COLORS.get(c, "#2a2e33")
                if kind == "o":
                    xa, ya, xb, yb = d
                    if layer == "road":
                        out.append(f'<circle cx="{X((xa + xb) / 2):.1f}" cy="{Y((ya + yb) / 2):.1f}" r="{px * 1.25:.1f}" fill="none" stroke="{col}" stroke-width="{px * 0.45:.1f}"/>')
                    continue
                if kind == "s":
                    xa, ya, xb, yb = d
                    geo = f'M{X(xa):.1f} {Y(ya):.1f} L{X(xb):.1f} {Y(yb):.1f}'
                else:
                    xa, ya, xb, yb, cx, cy, r, left, _ = d
                    sweep = (0 if left else 1) if sg == 1 else (1 if left else 0)
                    geo = f'M{X(xa):.1f} {Y(ya):.1f} A{r * px:.1f} {r * px:.1f} 0 0 {sweep} {X(xb):.1f} {Y(yb):.1f}'
                if layer == "case":
                    if isinstance(c, Up):   # light edge, so the bridge reads as lying on top
                        out.append(f'<path d="{geo}" stroke="#f3f4f1" stroke-width="{px + 5:.1f}" fill="none"/>')
                        out.append(f'<path d="{geo}" stroke="#e0603a" stroke-width="{px + 2.4:.1f}" fill="none"/>')
                elif layer == "road":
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
    """Two mirrored 2-lane tracks. The start pieces lie side by side on the mirror line.
    The second track uses the banked curve 2 where the first uses the flat one."""
    banked = [{"L2": "B2L", "R2": "B2R"}.get(c, c) for c in codes]
    return [(codes, (0.0, 0.5), 0, False), (banked, (0.0, 0.5), 0, True)]


AREA = (5000, 2500)
LAYOUTS = []

# 1. Twin speedway: long start straight into a wide 180, back straight split by a kink.
speedway = rep_codes("s", "T", ("S", 4), "D", "S", "S", "L2", "L2", "S", "WL", "S", "R", "L", "S", "WR", "S", "s", "L", "S", "s", "s", "L")
LAYOUTS.append(("1-twin-speedway", "Twin speedway",
                "Two mirrored tracks. All four lanes run side by side down a 2.7 m start straight into a wide curve 2 bend, flat on one track and banked on the other. A kink splits the way back into two short straights, each with a single lane change.",
                twin(speedway), (0, "L")))

# 2. Twin grand prix: longer main straight, kink and a four-corner section before the start.
gp = rep_codes("s", "T", ("S", 5), "D", "S", "S", "L2", "L2", "S", "WL", "S", "R", "L", "S", "WR", "S", "L", "s", "R", "s", "L", "s", "L")
LAYOUTS.append(("2-twin-grand-prix", "Twin grand prix",
                "Like the speedway, with a 3.1 m main straight and a tight four-corner section before the start. The short straights inside that section let the car settle between the corners.", twin(gp), (0, "L")))

# 3. Twin figure eight: the two ways cross diagonally on a junction. No bridge needed.
f8 = rep_codes("s", "T", "S", "S", "S", "l1", "X", "r1", "S", "WL", "S", "R", "R", "S", "D", "S", "r1", "s", "Xc", "s", "l1", "S", "WR", "S", "s", "L", "L")
LAYOUTS.append(("3-twin-figure-eight", "Twin figure eight",
                "Each track is a lying eight. The two ways cross diagonally on a junction, so left and right turns even out and no bridge is needed. Cars can collide on the crossing. The guides advise against junctions for that reason, so build this one for fun, not for a championship. Uses all eight curve 1/45.",
                twin(f8), (0, "L")))

# 4. Four-lane oval: curve 1 inside, curve 2 outside, one end banked. Short straights, for beginners.
inner = rep_codes("s", "T", "S", "D", "S", "L", "L", "s", "S", "WL", "S", "s", "L", "L")
outer = rep_codes("s", "T", "S", "D", "S", "B2L", "B2L", "s", "S", "WL", "S", "s", "L2", "L2")
LAYOUTS.append(("4-four-lane-oval", "Four-lane oval",
                "A small true 4-lane oval for beginners. The straights are 1.4 m, short enough for the tight curve 1 of the inner track. The outer track uses curve 2 with one banked end. The outer lap is 716 mm longer, so swap tracks between heats.",
                [(inner, (0.0, 1.5), 0, False), (outer, (0.0, 0.5), 0, False)], (1, "R")))

# 5. One long 2-lane track for all cars (DIGITAL: up to 6 cars share two lanes).
long2 = rep_codes("s", "T", "S", "S", "D", ("S", 3), "B2L", "B2L",
                  "S", "WL", "S", "r1", "S", "l1", "S", "s", "R", "R",
                  "S", "s", "r1", "S", "l1", "S", "WR", "S", "L", "L",
                  "S", "WL", "S", "r1", "S", "l1", "S", "s", "R", "R",
                  "S", "s", "r1", "S", "l1", "S", "WR", "S", "L", "S", "L",
                  "S", "S", "D", ("S", 3), "s", "s", "L2", ("S", 5), "L2")
LAYOUTS.append(("5-long-two-lane", "Long two-lane track",
                "One track for all cars, using one start piece. Two 2.4 m straights end in curve 2, one of them in the banked 180 degree bend. The four rows between them each step sideways over a diagonal, so the infield is a band of S-bends between hairpins.",
                [(long2, (0.0, 0.5), 0, False)], (0, "L")))

# 6. Big figure eight: one round loop of curve 1/45, one wide banked loop, diagonal crossing.
big8 = rep_codes("s", "T", "S", "D", "S", "S", "l2", "s", "X", "S", "r1", "S", "WL", "S", "r1", "S", "r1", "r1", "S", "r1", "S", "WR", "S", "r1", "S", "s", "Xc", "s", "s",
                 "l2", "S", "S", "D", "S", "s", "s", "B2L", "B2L")
LAYOUTS.append(("6-big-figure-eight", "Big figure eight",
                "One track for all cars. The left loop runs through the banked 180 degree bend, the right loop is a five-sided ring of curve 1/45. The two ways cross diagonally on a junction, so mind the crossing.",
                [(big8, (0.0, 0.5), 0, False)], (0, "L")))

# 7. Twin hexagon: both ends are 45 + 90 + 45 degrees with diagonals between.
hexa = rep_codes("s", "T", "S", "D", "S", "l1", "S", "L", "S", "l1", "s", "S", "WL", "S", "s", "l1", "S", "L", "S", "l1")
LAYOUTS.append(("7-twin-hexagon", "Twin hexagon",
                "Two mirrored six-cornered tracks. Each end is a 45, a 90 and a 45 degree curve with diagonal straights between, so no corner follows a long straight. Uses all eight curve 1/45.",
                twin(hexa), (0, "L")))

# 8. Needs 8 more curve 2/45: wide bends at both ends of both tracks.
wide = rep_codes("s", "T", ("S", 5), "D", "S", "S", "L2", "L2", "S", "S", "WL", "S", "S", "WR", "S", "S", "s", "L2", "L2")
wide_b = list(wide)
wide_b[wide_b.index("L2")] = "B2L"
wide_b[wide_b.index("L2")] = "B2L"
LAYOUTS.append(("8-twin-wide-oval", "Twin wide oval (needs 8 more curve 2/45)",
                "To buy: 8 x curve 2/45 (20061617). Two mirrored ovals with curve 2 at both ends, so both 3.1 m straights end in a wide bend. One bend of the second track is banked. Fast and easy to drive, with all four lanes side by side on the start straight.",
                [(wide, (0.0, 0.5), 0, False), (wide_b, (0.0, 0.5), 0, True)], (0, "L")))

# 9. Needs 4 more curve 2/45 and 8 curve 3/45: all four lanes side by side for the whole lap.
in4 = rep_codes("s", "T", ("S", 5), "D", "S", "S", "L2", "L2", "S", "S", "WL", "S", "S", "WR", "S", "S", "s", "L2", "L2")
out4 = [{"L2": "L3"}.get(c, c) for c in in4]
LAYOUTS.append(("9-wide-four-lane-oval", "Wide four-lane oval (needs 4 more curve 2/45 and 8 curve 3/45)",
                "To buy: 4 x curve 2/45 (20061617) and 8 x curve 3/45 (20061645). All four lanes run side by side for the whole lap, like a club track. The inner track uses curve 2, the outer track curve 3. The outer lap is 716 mm longer, so swap tracks between heats. Check the angle printed under the curve 3 pieces first: Carrera's page says 30 degrees in one place, and then the bends need 12 pieces.",
                [(in4, (0.0, 1.5), 0, False), (out4, (0.0, 0.5), 0, False)], (1, "R")))


# 10. Needs 16 more curve 1/45: twin figure eight with round loops.
round8 = rep_codes("s", "T", "S", "D", "S", "l1", "S", "X", "S", "r1", "S", "WL", "S", "r1", "S", "r1", "r1", "S", "r1", "S", "WR", "S", "r1", "S", "s", "Xc", "S", "s",
                   "l1", ("S", 4), "l1", "S", "l1", "l1", "S", "l1")
LAYOUTS.append(("10-twin-round-figure-eight", "Twin round figure eight (needs 16 more curve 1/45)",
                "To buy: 16 x curve 1/45 (20061611). Two mirrored figure eights with five-sided loops, built from curve 1/45 only. The two ways cross diagonally on a junction, so mind the crossing. No straight is longer than 1.4 m, and every corner is a gentle 45 degrees except the two loop ends.",
                twin(round8), (0, "L")))


# 11. Twin bridge eight: the diagonal figure eight with a bridge in place of the junction.
bridge8 = rep_codes("s", "T", "S", "D", "S", "l1", "S", "r1", "S", "WL", "S", "R", "R",
                    "^", "S", "S", "S", "s", "r1", "s", "s", "s", "l1", ("S", 4), "v", "L", "L")
LAYOUTS.append(("11-twin-bridge-eight", "Twin bridge eight",
                "Each track is a lying eight that crosses itself on a bridge, so nothing can collide at the crossing and both lanes are equally long. The track climbs along the lower right straight, crosses diagonally and comes down along the upper left straight. Uses all eight curve 1/45.",
                twin(bridge8), (0, "L")))

# 12. Twin flyover: long elevated straight over a short cross way, wide bend at the end.
fly = rep_codes("s", "T", "S", "D", "S", "R", "R", "^", ("S", 5), ("S", 3), "s", "v", "L2", "L2", "S", "WL", "S", "L", "S", "s", "s", "R")
fly_b = [{"L2": "B2L"}.get(c, c) for c in fly]
LAYOUTS.append(("12-twin-flyover", "Twin flyover",
                "Each track is an eight with a right-angle crossing. A 2.9 m straight climbs over the cross way and comes down into a wide curve 2 bend, flat on one track and banked on the other. The fastest of the bridge layouts.",
                [(fly, (0.0, 0.5), 4, False), (fly_b, (0.0, 0.5), 4, True)], (0, "R")))

# 13. Big bridge eight: one track, round loop, banked loop, bridge.
bigb = rep_codes("s", "T", "S", "D", "S", "S", "l2", "s", "S", "S", "r1", "S", "WL", "S", "r1", "S", "r1", "r1", "S", "r1",
                 "^", "S", "S", "S", "s", "r1", "S", "s", "s", "s", "s", "l2", "S", "S", "v", "D", "S", "s", "s", "B2L", "B2L")
LAYOUTS.append(("13-big-bridge-eight", "Big bridge eight",
                "One track for all cars. The big figure eight with a bridge in place of the junction. The track climbs along the bottom of the five-sided loop, crosses diagonally and comes down before the double lane change that leads into the banked bend.",
                [(bigb, (0.0, 0.5), 0, False)], (0, "L")))

# 14. Twin looping speedway: a looping on the start straight of each track.
loop1 = rep_codes("s", "T", ("S", 5), "OL", "S", "D", "S", "L2", "L2", "S", "WL", "S", "S", "R", "L", "S", "WR", "S", "s", "L", "S", "S", "L")
LAYOUTS.append(("14-twin-looping-speedway", "Twin looping speedway",
                "The speedway with a looping on each start straight. The cars get 1.9 m of plain straight to build up speed, go through the looping and then brake for the wide curve 2 bend. The two loopings stand side by side.",
                twin(loop1), (0, "L")))

# 15. Long looping track: one track, two loopings.
loop2 = rep_codes("s", "T", ("S", 4), "OR", "S", "S", "s", "B2L", "B2L",
                  "S", "WL", "S", "r1", "S", "l1", "S", "s", "R", "R",
                  "S", "s", "r1", "S", "l1", "S", "WR", "S", "L", "L",
                  "S", "WL", "S", "r1", "S", "l1", "S", "s", "R", "R",
                  "S", "s", "r1", "S", "l1", "S", "WR", "S", "L", "s", "s", "L",
                  ("S", 4), "OR", ("S", 3), "L2", "S", "D", "S", "S", "s", "L2")
LAYOUTS.append(("15-long-looping-track", "Long looping track",
                "One track for all cars, with a looping on each of the two long straights. Both loopings come after 1.4 m or more of plain straight and well before the wide bend. Between them lies the band of S-bends and hairpins from the long two-lane track.",
                [(loop2, (0.0, 0.5), 0, False)], (0, "L")))


# 16-18. Linked layouts: a cross switch on the start straight joins the two tracks.
link1 = rep_codes("s", "T", "S", "S", "Q", "S", "S", "S", "s", "L2", "L2", "S", "WL", "S", "R", "L", "S", "WR", "S", "s", "L", "S", "s", "s", "L")
LAYOUTS.append(("16-linked-speedway", "Linked speedway",
                "The twin speedway with a cross switch on the start straight. A car can move from one track to the other there, so all four lanes are one circuit.",
                twin(link1), (0, "L")))

link_gp = rep_codes("s", "T", "S", "S", "Q", ("S", 4), "s", "L2", "L2", "S", "WL", "S", "R", "L", "S", "WR", "S", "L", "s", "R", "s", "L", "s", "L")
link_sp = [{"L2": "B2L"}.get(c, c) for c in link1]
LAYOUTS.append(("17-linked-grand-prix-and-speedway", "Linked grand prix and speedway",
                "Two different tracks side by side: the grand prix above, the speedway below, joined by a cross switch. The laps differ by about half a metre, so the choice of track becomes part of the race.",
                [(link_gp, (0.0, 0.5), 0, False), (link_sp, (0.0, 0.5), 0, True)], (0, "L")))

link_8 = rep_codes("s", "T", "s", "Q", "S", "l1", "X", "r1", "S", "WL", "S", "R", "R", "S", "S", "S", "s", "r1", "s", "Xc", "s", "l1", "S", "WR", "S", "s", "s", "L", "L")
link_hex = rep_codes("s", "T", "s", "Q", "S", "l1", "S", "L", "S", "l1", "s", "S", "WL", "S", "s", "l1", "S", "L", "S", "l1")
LAYOUTS.append(("18-linked-eight-and-hexagon", "Linked eight and hexagon",
                "A figure eight with a junction above, a hexagon below, joined by a cross switch right after the start. The eight is the longer and trickier way round, the hexagon the short one. Uses all eight curve 1/45.",
                [(link_8, (0.0, 0.5), 0, False), (link_hex, (0.0, 0.5), 0, True)], (0, "L")))


# ---------------------------------------------------------------- firmware data
# The monitor shows the layouts on its own screen. This writes them as line
# strips in screen pixels, so the firmware only has to draw lines.
VIEW_W, VIEW_H = 468, 186
BRIDGE_LIFT = 2.6   # height of a bridge in the 3D view, in track widths
KIND = {"T": 1, "D": 2, "Q": 8, "WL": 3, "WR": 3, "X": 4, "Xc": 4, "L2": 5, "R2": 5, "l2": 5, "r2": 5,
        "B2L": 6, "B2R": 6, "bl": 6, "br": 6, "L3": 7, "R3": 7, "l3": 7, "r3": 7,
        "s": 9, "l1": 10, "r1": 10, "l": 10, "r": 10}


def screen_data(tracks, rep):
    """Returns (line width, [(kind, [(x, y)])], [(x, y, r)] for loopings) in 1/8 pixel of the drawing area. Every point carries its height in the same unit."""
    x0, y0, x1, y1 = rep["box"]
    scale = min(VIEW_W / (x1 - x0 + 1.2), VIEW_H / (y1 - y0 + 1.2))
    ox = (VIEW_W - (x1 - x0) * scale) / 2
    oy = (VIEW_H - (y1 - y0) * scale) / 2
    lines, loops, joints = [], [], []
    width = max(24, round(8 * scale * 0.86))
    half = width / 2
    for codes, start, heading, mirror in tracks:
        sg = -1 if mirror else 1
        P = lambda x, y: (round(8 * (ox + (x - x0) * scale)), round(8 * (oy + (y1 - sg * y) * scale)))
        segs, _, _ = walk(codes, start, heading)
        # Height of an elevated section: 0 at both ends, full (BRIDGE_LIFT track widths) after a ramp of 9 units, about 1 m.
        # The pieces are flat and flex a little, so a ramp spreads over three standard straights or more.
        seg_len = lambda kind, d: 0 if kind == "o" else math.hypot(d[2] - d[0], d[3] - d[1]) if kind == "s" else d[6] * d[8]
        spans, pos = [], 0.0
        for c, kind, d in segs:
            n = seg_len(kind, d)
            if isinstance(c, Up):
                if spans and abs(spans[-1][1] - pos) < 1e-9:
                    spans[-1][1] = pos + n
                else:
                    spans.append([pos, pos + n])
            pos += n
        def height(at):
            for a, b in spans:
                if a - 1e-9 <= at <= b + 1e-9:
                    t = max(0.0, min(1.0, min(at - a, b - at) / min(9.0, (b - a) / 2)))
                    return round(BRIDGE_LIFT * width * t * t * (3 - 2 * t))
            return 0
        last, pos = None, 0.0
        for c, kind, d in segs:
            seg_start = pos
            pos += seg_len(kind, d)
            if kind == "o":
                loops.append(P((d[0] + d[2]) / 2, (d[1] + d[3]) / 2) + (round(8 * 1.25 * scale),))
                # The same looping for the 3D view: one turn of a standing spiral as a band. Each step
                # stores the two edges of the band, ordered so that the surface the cars drive on
                # faces the middle of the looping.
                lsg = 1 if c == "OL" else -1
                sx_, sy_ = d[2] - d[0], d[3] - d[1]
                hx_, hy_ = lsg * sy_, -lsg * sx_
                def spot(i, side):
                    a_ = 2 * math.pi * i / 48
                    off = i / 48 + side * 0.43
                    return P(d[0] + hx_ * 1.25 * math.sin(a_) + sx_ * off, d[1] + hy_ * 1.25 * math.sin(a_) + sy_ * off) \
                        + (round(8 * scale * 1.25 * (1 - math.cos(a_))),)
                band = [(spot(i, -1), spot(i, 1)) for i in range(49)]
                (l0, r0), (l1, _) = band[11], band[12]          # a step near the quarter turn, where the band is steep
                u, v = [r0[k] - l0[k] for k in range(3)], [l1[k] - l0[k] for k in range(3)]
                nrm = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
                mid = P(d[0] + sx_ * 0.5, d[1] + sy_ * 0.5) + (round(8 * scale * 1.25),)
                if sum(nrm[k] * (mid[k] - l0[k]) for k in range(3)) < 0:
                    band = [(r, l) for l, r in band]
                lines.append((7 | 0x40, [p for pair in band for p in pair]))
                last = None
                continue
            k = KIND.get(c, 0) | (0x80 if isinstance(c, Up) else 0)
            if kind == "s":
                n = max(1, round((pos - seg_start) / 1.5)) if isinstance(c, Up) else 1
                pts = [P(d[0] + (d[2] - d[0]) * i / n, d[1] + (d[3] - d[1]) * i / n) + (height(seg_start + (pos - seg_start) * i / n),) for i in range(n + 1)]
            else:
                xa, ya, xb, yb, cx, cy, r, left, ang = d
                a0 = math.atan2(ya - cy, xa - cx)
                n = max(2, round(math.degrees(ang) / 5))
                pts = [P(cx + r * math.cos(a0 + (ang if left else -ang) * i / n), cy + r * math.sin(a0 + (ang if left else -ang) * i / n)) + (height(seg_start + (pos - seg_start) * i / n),) for i in range(n + 1)]
            # A joint: a stroke across the track where this piece begins.
            (ax, ay, az), (bx, by, _) = pts[0], pts[1]
            n = math.hypot(bx - ax, by - ay) or 1
            hx, hy = -(by - ay) / n * half, (bx - ax) / n * half
            joints.append(((round(ax + hx), round(ay + hy), az), (round(ax - hx), round(ay - hy), az)))
            if last is not None and lines[last][0] == k and lines[last][1][-1] == pts[0]:
                lines[last][1].extend(pts[1:])
            else:
                lines.append((k, pts))
                last = len(lines) - 1
    joints.sort(key=lambda j: j[0][2] > 0)   # floor first, then the ones on bridges
    unit = [(round(8 * (ox + (x - x0) * scale)), round(8 * (oy + (y1 - y) * scale)), 0) for x, y in rep["housing"]]
    return width, lines, loops, joints, unit


# German and Korean texts for the screen of the monitor. docs/tracks.md stays English.
PIECE_NAMES = {
    "Standard straight, 342 mm": ("Standardgerade, 342 mm", "표준 직선, 342 mm"),
    "1/3 straight, 114 mm": ("1/3-Gerade, 114 mm", "1/3 직선, 114 mm"),
    "Start piece on the Control Unit, 114 mm": ("Anschlussstück der Control Unit, 114 mm", "컨트롤 유닛 연결 트랙, 114 mm"),
    "Curve 1/90": ("Kurve 1/90", "커브 1/90"),
    "Curve 1/45": ("Kurve 1/45", "커브 1/45"),
    "Curve 2/45": ("Kurve 2/45", "커브 2/45"),
    "Banked curve 2/45": ("Steilkurve 2/45", "뱅크 커브 2/45"),
    "Curve 3/45": ("Kurve 3/45", "커브 3/45"),
    "DIGITAL 143 double lane change, 456 mm": ("DIGITAL 143 Doppelweiche, 456 mm", "DIGITAL 143 더블 차선 변경, 456 mm"),
    "DIGITAL 143 lane change left, 456 mm": ("DIGITAL 143 Weiche links, 456 mm", "DIGITAL 143 차선 변경 좌, 456 mm"),
    "DIGITAL 143 lane change right, 456 mm": ("DIGITAL 143 Weiche rechts, 456 mm", "DIGITAL 143 차선 변경 우, 456 mm"),
    "Junction, 342 mm": ("Kreuzung, 342 mm", "교차로, 342 mm"),
    "Looping": ("Looping", "루프"),
    "Support pairs": ("Stützenpaare", "지지대 쌍"),
    "Single-lane straight, 342 mm": ("Einspurige Gerade, 342 mm", "1차선 직선, 342 mm"),
}
LAYOUT_NAMES = {
    "Twin speedway": ("Doppel-Speedway", "트윈 스피드웨이"),
    "Twin grand prix": ("Doppel-Grand-Prix", "트윈 그랑프리"),
    "Twin figure eight": ("Doppel-Acht", "트윈 8자"),
    "Four-lane oval": ("Vierspur-Oval", "4차선 오벌"),
    "Long two-lane track": ("Lange Zweispurbahn", "긴 2차선 트랙"),
    "Big figure eight": ("Große Acht", "큰 8자"),
    "Twin hexagon": ("Doppel-Sechseck", "트윈 육각형"),
    "Twin wide oval": ("Breites Doppeloval", "넓은 트윈 오벌"),
    "Wide four-lane oval": ("Breites Vierspur-Oval", "넓은 4차선 오벌"),
    "Twin round figure eight": ("Runde Doppel-Acht", "둥근 트윈 8자"),
    "Twin bridge eight": ("Doppel-Brückenacht", "트윈 다리 8자"),
    "Twin flyover": ("Doppel-Überführung", "트윈 고가도로"),
    "Big bridge eight": ("Große Brückenacht", "큰 다리 8자"),
    "Twin looping speedway": ("Doppel-Looping-Speedway", "트윈 루프 스피드웨이"),
    "Long looping track": ("Lange Loopingbahn", "긴 루프 트랙"),
    "Linked speedway": ("Verbundener Speedway", "연결 스피드웨이"),
    "Linked grand prix and speedway": ("Grand Prix + Speedway", "그랑프리 + 스피드웨이"),
    "Linked eight and hexagon": ("Acht + Sechseck", "8자 + 육각형"),
}


def write_firmware_header(path, items):
    """items: [(title, rep, tracks)]"""
    cq = lambda t: t.replace("\\", "\\\\").replace('"', '\\"')
    pts, lines, loops, infos, joints, units = [], [], [], [], [], []
    for title, rep, tracks in items:
        width, ls, lp, js, unit = screen_data(tracks, rep)
        units += unit
        first_joint, up_joints = len(joints), sum(1 for j in js if j[0][2] > 0)
        joints += js
        first_line, first_loop = len(lines), len(loops)
        for k, p in ls:
            lines.append(f"{{{len(pts)}, {len(p)}, {k}}}")
            pts += p
        loops += lp
        parts = [[], [], []]   # de, en, ko
        for label in OWNED:
            if label in rep["counts"]:
                n = rep["counts"][label]
                de, ko = PIECE_NAMES[label]
                for lang, text in enumerate((de, label, ko)):
                    parts[lang].append(f"{n} x {text}")
        laps = sorted(set(round(l / 10) * 10 for l in rep["lengths"]))
        name = title.split(" (needs")[0]
        de, ko = LAYOUT_NAMES[name]
        cstr = lambda t: '"' + cq(t).replace(chr(10), chr(92) + "n") + '"'
        names = ", ".join(cstr(t) for t in (de, name, ko))
        lists = ",\n    ".join(cstr(chr(10).join(p)) for p in parts)
        infos.append(f'  {{{{{names}}}, {round(rep["size"][0] / 10)}, {round(rep["size"][1] / 10)}, {{{laps[0]}, {laps[-1] if len(laps) > 1 else 0}}}, '
                     f'{width}, {first_line}, {len(ls)}, {first_loop}, {len(lp)}, {first_joint}, {len(js) - up_joints}, {up_joints},\n   {{{lists}}}}},')
    out = ["// Generated by tools/track_layouts.py. Do not edit.", "#pragma once", "#include <stdint.h>", "",
           f"#define LAYOUT_VIEW_W {VIEW_W}", f"#define LAYOUT_VIEW_H {VIEW_H}", "",
           "// kind: 0 road, 1 start, 2 double lane change, 3 single lane change, 4 junction, 5 curve 2,",
           "// 6 banked curve 2, 7 curve 3, 8 cross switch, 9 1/3 straight, 10 curve 1/45.",
           "// Bit 7 set: the piece lies on a bridge.",
           "// Bit 6 set: a standing looping for the 3D view only, as pairs of points on the two edges of its band.",
           "// The flat view draws kLayoutLoops instead.",
           "// Points, loops and lineWidth are in 1/8 pixel. The screen draws them anti-aliased.",
           "// z: height above the floor in 1/8 pixel. The 3D view uses it.",
           "struct LayoutPoint { int16_t x, y, z; };",
           "struct LayoutLine { uint16_t first; uint16_t count; uint8_t kind; };",
           "struct LayoutLoop { int16_t x, y, r; };",
           "// name and parts: German, English, Korean, the order of Lang in lib/core/model.h.",
           "struct LayoutInfo {", "  const char* name[3];", "  uint16_t widthCm, depthCm;", "  uint32_t lapMm[2];  // second is 0 unless the two tracks differ",
           "  uint16_t lineWidth;", "  uint16_t firstLine, lineCount, firstLoop, loopCount;",
           "  uint16_t firstJoint, floorJoints, bridgeJoints;  // joints on the floor come first", "  const char* parts[3];", "};", "",
           "static const LayoutPoint kLayoutPoints[] = {"]
    for i in range(0, len(pts), 10):
        out.append("  " + " ".join(f"{{{x},{y},{z}}}," for x, y, z in pts[i:i + 10]))
    out += ["};", "", "static const LayoutLine kLayoutLines[] = {"]
    for i in range(0, len(lines), 6):
        out.append("  " + ", ".join(lines[i:i + 6]) + ",")
    out += ["};", "", "static const LayoutLoop kLayoutLoops[] = {", "  " + " ".join(f"{{{x},{y},{r}}}," for x, y, r in loops) + " {0,0,0}", "};", "",
            "// Four corners of the Control Unit's housing per layout, in the order of kLayouts.",
            "static const LayoutPoint kLayoutUnits[] = {"] + ["  " + " ".join(f"{{{x},{y},{z}}}," for x, y, z in units[i:i + 4]) for i in range(0, len(units), 4)] + ["};", "",
            "// Two points per joint between pieces: the ends of a stroke across the track.",
            "static const LayoutPoint kLayoutJoints[] = {"] + ["  " + " ".join(f"{{{a[0]},{a[1]},{a[2]}}},{{{b[0]},{b[1]},{b[2]}}}," for a, b in joints[i:i + 5]) for i in range(0, len(joints), 5)] + ["};", "",
            "static const LayoutInfo kLayouts[] = {"] + infos + ["};", f"#define LAYOUT_COUNT {len(infos)}", ""]
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(out))


HEADER = """# Track ideas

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

"""


def main():
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "docs", "tracks")
    os.makedirs(root, exist_ok=True)
    md, items = [], []
    for slug, title, text, tracks, housing in LAYOUTS:
        tracks = [(clear_start(codes), start, heading, mirror) for codes, start, heading, mirror in tracks]
        rep = check(title, tracks, AREA, housing)
        items.append((title, rep, tracks))
        svg(title, tracks, rep, os.path.join(root, slug + ".svg"))
        laps = " and ".join(f"{l / 1000:.2f} m" for l in sorted(set(round(l) for l in rep["lengths"])))
        md.append(f"## {title}\n\n{text}\n\n![{title}](tracks/{slug}.svg)\n")
        md.append(f"Footprint {rep['size'][0] / 10:.0f} x {rep['size'][1] / 10:.0f} cm. Lap length {laps}. Longest straight {rep['longest'] / 1000:.2f} m.\n")
        md.append("| Piece | Needed | You have |\n|---|---:|---:|")
        for label in OWNED:
            if label in rep["counts"]:
                n, have = rep["counts"][label], OWNED[label]
                md.append(f"| {label} | {n} | {have}{' (short by ' + str(n - have) + ')' if n > have else ''} |")
        md.append("")
        print(title, "ok", "%.0f x %.0f mm" % rep["size"], laps, rep["counts"])
    with open(os.path.join(root, "..", "tracks.md"), "w", encoding="utf-8") as f:
        f.write(HEADER + "\n".join(md))
    write_firmware_header(os.path.join(root, "..", "..", "lib", "ui", "layout_data.h"), items)


if __name__ == "__main__":
    main()
