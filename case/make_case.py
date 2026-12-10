#!/usr/bin/env python3
"""Desk housing for the JC3248W535 display.

A sleeve with the outline of the display. The display sits on its open end
like a lid, its back body inside. The sleeve runs straight for STRAIGHT mm
and is then cut at 45 degrees. The cut face is the closed bottom, so the
screen stands at 45 degrees. The long back wall carries the mini-DIN socket
and the hole for the USB-C cable.

Run: python3 case/make_case.py   (needs manifold3d, numpy, pillow)
Writes slotcar_case.stl (open end down, ready to print), fit_test.stl and
preview.png next to this file.
"""
import math
import os
import struct

import numpy as np
from manifold3d import Manifold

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
STRAIGHT = 20.0    # straight length at the lower display edge before the cut
FLOOR = 2.4        # bottom, measured square to the table
BACK = 3.0         # back wall behind the display body, carries the socket
SIDE = 3.0         # side walls behind the display body
FRONT = 2.0        # lower wall behind the display body
PORT_D = 44.0      # centre of both holes, distance from the open end
DIN_X = -14.0      # socket position across the back wall
USB_X = 22.0       # cable hole position across the back wall

S = math.sqrt(0.5)
LONG = STRAIGHT + DEV_H          # length of the back wall
BIG = 500.0

# Frame: x across, v up the display (0 = lower edge), d = depth behind the
# open end, built as z = -d.


def box(x0, x1, v0, v1, d0, d1):
    return Manifold.cube([x1 - x0, v1 - v0, d1 - d0]).translate([x0, v0, -d1])


def outer():
    r = CORNER_R
    rods = [Manifold.cylinder(LONG + 10, r, r, 48).translate([sx * (DEV_W / 2 - r), v, -LONG - 5])
            for sx in (-1, 1) for v in (r, DEV_H - r)]
    return Manifold.batch_hull(rods) ^ box(-BIG, BIG, -BIG, BIG, 0, BIG)


def opening(depth):
    """The maker's cutout for the body and the posts, from the open end to depth."""
    bw, bh, c = BODY_W / 2 + GAP, BODY_H / 2 + GAP, DEV_H / 2
    cut = box(-bw, bw, c - bh, c + bh, -1, depth)
    for sx in (-1, 1):
        for sv in (-1, 1):
            post = Manifold.cylinder(depth + 1, POST_D / 2 + GAP, POST_D / 2 + GAP, 48)
            cut += post.translate([sx * POST_X / 2, c + sv * POST_V / 2, -depth])
    return cut


def build_case():
    upper = DEV_T - FLANGE_T + 1.5          # depth the body and posts need
    bw, bh, c = BODY_W / 2 + GAP, BODY_H / 2 + GAP, DEV_H / 2
    cavity = opening(upper)
    # below the body the walls get thicker; a 45 degree step joins both shapes
    step = BACK
    top = box(-bw, bw, c - bh, c + bh, upper - 0.01, upper)
    low = box(-(DEV_W / 2 - SIDE), DEV_W / 2 - SIDE, FRONT, DEV_H - BACK, upper + step, upper + step + 0.01)
    cavity += Manifold.batch_hull([top, low])
    cavity += box(-(DEV_W / 2 - SIDE), DEV_W / 2 - SIDE, FRONT, DEV_H - BACK, upper + step, BIG)

    # the table plane: depth = STRAIGHT + v
    def below(offset):
        return box(-BIG, BIG, -BIG, BIG, 0, BIG).rotate([-45, 0, 0]).translate([0, 0, -STRAIGHT - offset])

    shell = outer() - (cavity - below(-FLOOR / S))
    case = shell - below(0)

    def bore(d, x, depth):
        return Manifold.cylinder(40, d / 2, d / 2, 64, True).rotate([90, 0, 0]).translate([x, DEV_H, -depth])

    case -= bore(DIN_HOLE, DIN_X, PORT_D)
    for sx in (-1, 1):
        case -= bore(DIN_SCREW_D, DIN_X + sx * DIN_SCREW / 2, PORT_D)
    w, h = USB_SLOT
    case -= bore(h, USB_X - (w - h) / 2, PORT_D) + bore(h, USB_X + (w - h) / 2, PORT_D)
    case -= box(USB_X - (w - h) / 2, USB_X + (w - h) / 2, DEV_H - 20, DEV_H + 20, PORT_D - h / 2, PORT_D + h / 2)
    return case


def build_fit_test():
    """The first 6 mm of the open end. Set the display on it to check the fit."""
    return (outer() - opening(BIG)) ^ box(-BIG, BIG, -BIG, BIG, 0, 6)


def display_dummy():
    r = CORNER_R
    rods = [Manifold.cylinder(FLANGE_T, r, r, 48).translate([sx * (DEV_W / 2 - r), v, 0])
            for sx in (-1, 1) for v in (r, DEV_H - r)]
    return Manifold.batch_hull(rods)


def upright(m):
    """From the build frame to standing on the table."""
    return m.rotate([45, 0, 0])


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
    # room behind the USB plug (about 30 mm long) down to the bottom
    v_usb = DEV_H - USB_FROM_TOP
    room = STRAIGHT + v_usb - FLOOR / S - (DEV_T - FLANGE_T) - 30
    print(f"room behind a straight USB-C plug: {room:.1f} mm")
    case = build_case()
    tri, nrm = mesh_of(upright(case))
    preview(tri, nrm, os.path.join(here, "preview.png"))
    tri, nrm = mesh_of(upright(case + display_dummy()))
    preview(tri, nrm, os.path.join(here, "preview_with_display.png"))
    parts = (("slotcar_case.stl", case.rotate([180, 0, 0])),
             ("fit_test.stl", build_fit_test().rotate([180, 0, 0])))
    for name, m in parts:
        assert m.status().name == "NoError" and m.num_tri() > 0
        tri, _ = write_stl(m, os.path.join(here, name))
        lo, hi = tri.reshape(-1, 3).min(0), tri.reshape(-1, 3).max(0)
        print(f"{name}: {len(tri)} triangles, {hi[0]-lo[0]:.1f} x {hi[1]-lo[1]:.1f} x {hi[2]-lo[2]:.1f} mm, "
              f"volume {m.volume()/1000:.1f} cm3, parts {len(m.decompose())}")


if __name__ == "__main__":
    main()
