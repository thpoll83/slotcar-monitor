#!/usr/bin/env python3
"""Desk housing for the JC3248W535 display.

A sleeve with the outline of the display. The display sits on its open end
like a lid, its back body inside. The sleeve runs straight for STRAIGHT mm
and then bends through 45 degrees, so it ends in a flat foot of the same
outline on the table and the screen stands at 45 degrees. The curved back
wall carries the mini-DIN socket and the hole for the USB-C cable.

Run: python3 case/make_case.py   (needs manifold3d, numpy, pillow)
Writes slotcar_case.stl (standing on its foot, ready to print), fit_test.stl and
preview.png next to this file.
"""
import math
import os
import struct

import numpy as np
from manifold3d import CrossSection, Manifold

# ---- device ------------------------------------------------------------------
# Width and height come from the maker's specification (module size 94.5 x 62).
# The body and the posts come from the maker's panel cutout drawing.
DEV_W = 94.5       # width of the front flange
DEV_H = 62.0       # height of the front flange
BODY_W = 82.94     # cutout for the back body, long side
BODY_H = 58.36     # cutout for the back body, short side
POST_D = 6.1       # corner posts
POST_X = 84.3      # post spacing, long side
POST_V = 52.3      # post spacing, short side
CORNER_R = 3.0     # MEASURE: corner radius of the flange
FLANGE_T = 3.0     # MEASURE: thickness of the flange (only for the preview)
DEV_T = 14.0       # MEASURE: front glass to the tips of the posts
USB_FROM_TOP = 27.0  # MEASURE: USB-C port, distance from the top edge

# ---- mini-DIN panel socket ---------------------------------------------------
# Seller's data: flange 25 x 14 mm, 18 mm deep, mounting holes 19 mm apart.
DIN_HOLE = 13.0    # MEASURE: hole for the barrel, must stay under the 14 mm flange
DIN_SCREW = 19.0
DIN_SCREW_D = 3.2  # M3 clearance
USB_SLOT = (15.0, 9.0)  # hole for the USB-C plug (plug is about 12 x 6.5)

# ---- housing -----------------------------------------------------------------
GAP = 0.3          # clearance around the body and the posts
STRAIGHT = 6.0     # straight length behind the display before the bend
BEND_R = 14.0      # radius of the bend at the lower display edge
FLOOR = 1.2        # solid foot
BACK = 1.6         # back wall behind the display body, carries the socket
SIDE = 1.2         # side walls at their thinnest
TAPER = 20.0       # length over which the side walls thin out below the display body
PAD = (28.0, 16.0)  # flat area for the socket flange, across and along the wall
FRONT = 1.2        # lower wall behind the display body
PORT_A = 16.0      # both holes sit at this angle of the bend, from the table
DIN_X = -14.0      # socket position across the back wall
USB_X = 22.0       # cable hole position across the back wall

BIG = 500.0

# Straight part: x across, v up the display (0 = lower edge), d = depth
# behind the open end, built as z = -d.


def box(x0, x1, v0, v1, d0, d1):
    return Manifold.cube([x1 - x0, v1 - v0, d1 - d0]).translate([x0, v0, -d1])


def outer(depth=STRAIGHT):
    r = CORNER_R
    rods = [Manifold.cylinder(depth, r, r, 48).translate([sx * (DEV_W / 2 - r), v, -depth])
            for sx in (-1, 1) for v in (r, DEV_H - r)]
    return Manifold.batch_hull(rods)


def opening(depth):
    """The maker's cutout for the body and the posts, from the open end to depth."""
    bw, bh, c = BODY_W / 2 + GAP, BODY_H / 2 + GAP, DEV_H / 2
    cut = box(-bw, bw, c - bh, c + bh, -1, depth)
    for sx in (-1, 1):
        for sv in (-1, 1):
            post = Manifold.cylinder(depth + 1, POST_D / 2 + GAP, POST_D / 2 + GAP, 48)
            cut += post.translate([sx * POST_X / 2, c + sv * POST_V / 2, -depth])
    return cut


def place_straight(m):
    """Put the straight part on the upper end of the bend."""
    return m.translate([0, BEND_R, STRAIGHT]).rotate([45, 0, 0]).translate([0, 0, FLOOR])


def rounded_rect(x0, x1, y0, y1, r):
    pts = []
    for cx, cy, a0 in ((x1 - r, y1 - r, 0), (x0 + r, y1 - r, 90), (x0 + r, y0 + r, 180), (x1 - r, y0 + r, 270)):
        for k in range(13):
            a = math.radians(a0 + 90 * k / 12)
            pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return CrossSection([pts])


# revolve() turns a profile (radius, x) about the z axis; this puts the axis
# along x and the turn into the y-z plane
TURN = np.array([[0, 0, 1, 0], [1, 0, 0, 0], [0, 1, 0, 0]], float)
UPPER = DEV_T - FLANGE_T + 1.5          # depth the body and posts need


def cavity():
    """Inside of the housing. Below the display body the walls change
    step by step: front and back within BACK mm, the sides over TAPER mm."""
    bw, bh, c = BODY_W / 2 + GAP, BODY_H / 2 + GAP, DEV_H / 2
    mid = BEND_R + DEV_H / 2

    def slab(s):
        """Thin slice of the cavity, s mm below the display body."""
        k = min(s / BACK, 1.0)
        v0 = (c - bh) + (FRONT - (c - bh)) * k
        v1 = (c + bh) + (DEV_H - BACK - (c + bh)) * k
        k = min(s / TAPER, 1.0)
        k = k * k * (3 - 2 * k)
        hw = bw + (DEV_W / 2 - SIDE - bw) * k
        d = UPPER + s
        if s == 0 or d <= STRAIGHT:   # the pocket for the body always ends straight
            return place_straight(box(-hw, hw, v0, v1, d - 0.01, d))
        a = 45 - math.degrees((d - STRAIGHT) / mid)
        flat = Manifold.cube([2 * hw, v1 - v0, 0.01]).translate([-hw, BEND_R + v0, 0])
        return flat.rotate([max(a, 0), 0, 0]).translate([0, 0, FLOOR])

    total = STRAIGHT - UPPER + mid * math.radians(45)
    stops = sorted(set(np.linspace(0, total, 40)) | {max(STRAIGHT - UPPER, 0), min(BACK, total), min(TAPER, total)})
    slabs = [slab(x) for x in stops]
    parts = [Manifold.batch_hull([a, b]) for a, b in zip(slabs, slabs[1:])]
    return place_straight(opening(UPPER)) + sum(parts[1:], parts[0])


def outer_shape():
    w = DEV_W / 2
    profile = rounded_rect(BEND_R, BEND_R + DEV_H, -w, w, CORNER_R)
    bend = Manifold.revolve(profile, 96, 45).transform(TURN).translate([0, 0, FLOOR])
    foot = Manifold.extrude(rounded_rect(-w, w, BEND_R, BEND_R + DEV_H, CORNER_R), FLOOR)
    return place_straight(outer()) + bend + foot


def build_case():
    case = outer_shape() - cavity()
    r_out, r_in = BEND_R + DEV_H, BEND_R + DEV_H - BACK

    def at_port(m):
        return m.rotate([PORT_A, 0, 0]).translate([0, 0, FLOOR])

    # flat faces for the socket: a pad inside, a shallow cut outside
    pw, ph = PAD
    sag = r_out - math.sqrt(r_out ** 2 - (ph / 2) ** 2)
    flat_out = r_out - sag
    flat_in = r_in - sag - 0.4
    case += at_port(Manifold.cube([pw, r_in + 0.5 - flat_in, ph]).translate([DIN_X - pw / 2, flat_in, -ph / 2]))
    case -= at_port(Manifold.cube([pw, 10, ph]).translate([DIN_X - pw / 2, flat_out, -ph / 2]))

    def bore(d, x):
        c = Manifold.cylinder(30, d / 2, d / 2, 64, True).rotate([90, 0, 0])
        return at_port(c.translate([x, r_out, 0]))

    case -= bore(DIN_HOLE, DIN_X)
    for sx in (-1, 1):
        case -= bore(DIN_SCREW_D, DIN_X + sx * DIN_SCREW / 2)
    w, h = USB_SLOT
    slot = Manifold.batch_hull([bore(h, USB_X - (w - h) / 2), bore(h, USB_X + (w - h) / 2)])
    print(f"socket wall: {flat_out - flat_in:.2f} mm between two flat faces of {pw:.0f} x {ph:.0f} mm")
    return case - slot


def build_fit_test():
    """The first 6 mm of the open end. Set the display on it to check the fit."""
    return outer(6) - opening(BIG)


def display_dummy():
    r = CORNER_R
    rods = [Manifold.cylinder(FLANGE_T, r, r, 48).translate([sx * (DEV_W / 2 - r), v, 0])
            for sx in (-1, 1) for v in (r, DEV_H - r)]
    return place_straight(Manifold.batch_hull(rods))


def mesh_of(m):
    mesh = m.to_mesh()
    v = np.asarray(mesh.vert_properties)[:, :3]
    tri = v[np.asarray(mesh.tri_verts)]
    nrm = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
    nrm /= np.maximum(np.linalg.norm(nrm, axis=1, keepdims=True), 1e-12)
    return tri, nrm


def write_stl(m, path):
    tri, nrm = mesh_of(m)
    with open(path, "wb") as f:
        f.write(b"slotcar-monitor case".ljust(80, b" "))
        f.write(struct.pack("<I", len(tri)))
        for n, t in zip(nrm, tri):
            f.write(struct.pack("<12fH", *n, *t.ravel(), 0))
    return tri, nrm


def preview(tri, nrm, path, size=900):
    """Two shaded views with a z-buffer, saved as one PNG."""
    from PIL import Image

    def view(az, el):
        az, el = math.radians(az), math.radians(el)
        right = np.array([math.cos(az), math.sin(az), 0])
        fwd = np.array([-math.sin(az) * math.cos(el), math.cos(az) * math.cos(el), -math.sin(el)])
        up = np.cross(right, fwd)
        p = np.stack([tri @ right, tri @ up, tri @ fwd], axis=-1)
        lo, hi = p.reshape(-1, 3).min(0), p.reshape(-1, 3).max(0)
        k = (size - 40) / max(hi[0] - lo[0], hi[1] - lo[1])
        p[..., 0] = (p[..., 0] - lo[0]) * k + 20
        p[..., 1] = (hi[1] - p[..., 1]) * k + 20
        img = np.full((size, size, 3), 255, np.uint8)
        zbuf = np.full((size, size), np.inf)
        light = 0.25 + 0.75 * np.abs(nrm @ (0.5 * right + 0.6 * up - 0.62 * fwd))
        for t, l in zip(p, np.clip(light, 0, 1)):
            x0, y0 = np.floor(t[:, :2].min(0)).astype(int)
            x1, y1 = np.ceil(t[:, :2].max(0)).astype(int) + 1
            xs, ys = np.meshgrid(np.arange(x0, x1) + 0.5, np.arange(y0, y1) + 0.5)
            (ax, ay, az_), (bx, by, bz), (cx, cy, cz) = t
            den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
            if abs(den) < 1e-9:
                continue
            w0 = ((by - cy) * (xs - cx) + (cx - bx) * (ys - cy)) / den
            w1 = ((cy - ay) * (xs - cx) + (ax - cx) * (ys - cy)) / den
            w2 = 1 - w0 - w1
            z = w0 * az_ + w1 * bz + w2 * cz
            sub = zbuf[y0:y1, x0:x1]
            hit = (w0 >= -1e-6) & (w1 >= -1e-6) & (w2 >= -1e-6) & (z < sub)
            sub[hit] = z[hit]
            img[y0:y1, x0:x1][hit] = (np.array([240, 140, 40]) * l).astype(np.uint8)
        return img

    Image.fromarray(np.hstack([view(-35, 25), view(150, 30)])).save(path)


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    # end of a straight USB-C plug (about 30 mm long), seen from the bend axis
    def behind(v, depth):
        back = depth - STRAIGHT
        return (BEND_R + v + back) * math.sqrt(0.5), (BEND_R + v - back) * math.sqrt(0.5)

    y, z = behind(DEV_H - USB_FROM_TOP, DEV_T - FLANGE_T + 30)
    print(f"USB-C plug end: {z:.1f} mm above the foot, {BEND_R + DEV_H - BACK - math.hypot(y, z):.1f} mm before the back wall")
    y, z = behind((DEV_H - BODY_H) / 2 - GAP, UPPER)
    assert z > 1.0, "the display body would hit the foot: raise STRAIGHT or BEND_R"
    y, z = behind((DEV_H + BODY_H) / 2 + GAP, UPPER)
    print(f"back wall at the deepest point of the body: {BEND_R + DEV_H - math.hypot(y, z):.2f} mm")
    case = build_case()
    tri, nrm = mesh_of(case)
    preview(tri, nrm, os.path.join(here, "preview.png"))
    tri, nrm = mesh_of(case + display_dummy())
    preview(tri, nrm, os.path.join(here, "preview_with_display.png"))
    parts = (("slotcar_case.stl", case), ("fit_test.stl", build_fit_test().rotate([180, 0, 0])))
    for name, m in parts:
        assert m.status().name == "NoError" and m.num_tri() > 0
        tri, _ = write_stl(m, os.path.join(here, name))
        lo, hi = tri.reshape(-1, 3).min(0), tri.reshape(-1, 3).max(0)
        print(f"{name}: {len(tri)} triangles, {hi[0]-lo[0]:.1f} x {hi[1]-lo[1]:.1f} x {hi[2]-lo[2]:.1f} mm, "
              f"volume {m.volume()/1000:.1f} cm3, parts {len(m.decompose())}")


if __name__ == "__main__":
    main()
