#!/usr/bin/env python3
"""Closed desk case for the JC3248W535 display.

A box with one long edge cut at 45 degrees. The display slides into that face
from its upper end. Sockets sit in the rear wall. The bottom is a separate
plate, so you can reach the plugs from below.

Run: python3 case/make_case.py   (needs manifold3d, numpy, pillow)
Writes slotcar_case.stl (top face down, ready to print), base_plate.stl,
fit_test.stl and preview.png next to this file.

Outline from the maker's data, thickness and socket estimated from photos.
Measure the values marked MEASURE, print fit_test.stl first, then print the case.
"""
import math
import os
import struct

import numpy as np
from manifold3d import Manifold

# ---- device ------------------------------------------------------------------
# Width and height come from the maker's specification (module size 94.5 x 62).
# BODY_W and the posts come from the maker's panel cutout drawing: cutout
# 82.94 x 58.36 mm, four posts of 6.1 mm at 84.3 x 52.3 mm.
DEV_W = 94.5       # width of the front flange
DEV_H = 62.0       # height of the front flange
DEV_T = 14.0       # MEASURE: front face to the tips of the corner posts
BODY_W = 82.94     # width of the back body between the posts
USB_FROM_TOP = 27.0  # USB-C port, distance from the top edge (only for checks)

# ---- mini-DIN panel socket ---------------------------------------------------
# Seller's data: flange 25 x 14 mm, 18 mm deep, mounting holes 19 mm apart.
DIN_HOLE = 13.0    # MEASURE: hole for the barrel, must stay under the 14 mm flange
DIN_SCREW = 19.0   # distance between the two screw holes
DIN_SCREW_D = 3.2  # M3 clearance
USB_SLOT = (15.0, 9.0)  # hole for the USB-C plug (plug is about 12 x 6.5)

# ---- case -------------------------------------------------------------------
GAP = 0.35         # clearance around the device in the rails
WALL = 3.0         # side walls
SKIN = 2.0         # front lip in front of the screen glass
LIP = 2.5          # how far the lip covers the flange edge
STRIP_W = 5.5      # back rail width (must stay outside BODY_W)
STRIP_T = 3.0
LEDGE = 3.0        # bottom stop
FLOOR = 2.4
REAR = 2.4
Z0 = 24.0          # height of the lower screen edge above the table
DEPTH = 110.0      # front tip to rear wall
GRIP = 4.0         # how far the display corner stands above the flat top
RIM_H = 4.0        # rim of the base plate that plugs into the box
RIM_FIT = 0.2      # clearance of that rim
PORT_Z = 24.0      # height of both rear holes
PORT_X = 20.0      # socket at -PORT_X, USB hole at +PORT_X
FRONT_CUT = 10.0   # where the vertical front wall starts; it is about this high

S = math.sqrt(0.5)
HALF = DEV_W / 2 + GAP            # inner half width
OUT = HALF + WALL                 # outer half width
BACK_N = -(DEV_T + GAP)           # plane the posts rest on
Y0 = Z0 + (GAP + SKIN) * 2 * S    # so the front face meets the table at y = 0
BIG = 500.0


def box(x0, x1, y0, y1, z0, z1):
    return Manifold.cube([x1 - x0, y1 - y0, z1 - z0]).translate([x0, y0, z0])


def to_world(m):
    """Local frame (x, v up the incline, n out of the screen) to the table frame."""
    return m.rotate([45, 0, 0]).translate([0, Y0, Z0])


def rails(v0, v1, with_window=True):
    """Front lip and back strips in the local frame between v0 and v1."""
    skin = box(-OUT, OUT, v0, v1, GAP, GAP + SKIN)
    if with_window:
        skin -= box(-(DEV_W / 2 - LIP), DEV_W / 2 - LIP, LIP, BIG, -1, 10)
    parts = skin
    for sx in (-1, 1):
        a, b = sorted((sx * (DEV_W / 2 - STRIP_W), sx * OUT))
        parts += box(a, b, v0, v1, BACK_N - STRIP_T, BACK_N)
    return parts


TOP_Z = Z0 + DEV_H * S - GRIP


def build_case():
    """The box without its bottom, standing upright."""
    low = -GAP - LEDGE
    local = rails(-BIG, DEV_H) - box(-BIG, BIG, -BIG, low, BACK_N - STRIP_T - 1, BACK_N + 1)
    local += box(-OUT, OUT, low, -GAP, BACK_N - STRIP_T, GAP + SKIN)
    sloped = to_world(local)

    behind = to_world(box(-BIG, BIG, -BIG, BIG, -BIG, GAP + SKIN))
    walls = box(-OUT, -HALF, 0, DEPTH, 0, BIG) + box(HALF, OUT, 0, DEPTH, 0, BIG)
    walls += box(-OUT, OUT, FRONT_CUT, FRONT_CUT + REAR, 0, BIG)
    walls ^= behind
    rear = box(-OUT, OUT, DEPTH - REAR, DEPTH, 0, TOP_Z)
    # flat top, from the back of the display to the rear wall
    top = box(-OUT, OUT, 0, DEPTH, TOP_Z - FLOOR, TOP_Z)
    top ^= to_world(box(-BIG, BIG, -BIG, BIG, -BIG, BACK_N))

    case = sloped + walls + rear + top
    case ^= box(-OUT, OUT, FRONT_CUT, DEPTH, 0, TOP_Z)

    # rear holes
    def bore(d, x, z):
        return Manifold.cylinder(40, d / 2, d / 2, 64, True).rotate([90, 0, 0]).translate([x, DEPTH, z])

    case -= bore(DIN_HOLE, -PORT_X, PORT_Z)
    for sx in (-1, 1):
        case -= bore(DIN_SCREW_D, -PORT_X + sx * DIN_SCREW / 2, PORT_Z)
    w, h = USB_SLOT
    case -= bore(h, PORT_X - (w - h) / 2, PORT_Z) + bore(h, PORT_X + (w - h) / 2, PORT_Z)
    case -= box(PORT_X - (w - h) / 2, PORT_X + (w - h) / 2, DEPTH - 20, DEPTH + 20, PORT_Z - h / 2, PORT_Z + h / 2)
    return case


def build_base():
    """Bottom plate with a rim that plugs into the box."""
    f = RIM_FIT
    plate = box(-OUT, OUT, FRONT_CUT, DEPTH, 0, FLOOR)
    x1, y0, y1 = HALF - f, FRONT_CUT + REAR + f, DEPTH - REAR - f
    rim = box(-x1, x1, y0, y1, FLOOR, FLOOR + RIM_H) - box(-x1 + 1.6, x1 - 1.6, y0 + 1.6, y1 - 1.6, 0, BIG)
    return plate + rim


def build_fit_test(height=12.0):
    """A 12 mm slice of the rails. Slide it over the display to check the fit."""
    ring = rails(0, height, with_window=False)
    ring -= box(-(DEV_W / 2 - LIP), DEV_W / 2 - LIP, -1, BIG, -1, 10)
    for sx in (-1, 1):
        a, b = sorted((sx * HALF, sx * OUT))
        ring += box(a, b, 0, height, BACK_N - STRIP_T, GAP + SKIN)
    # bar across the back, behind the body
    ring += box(-OUT, OUT, 0, height, BACK_N - STRIP_T - 2.0, BACK_N - STRIP_T)
    return ring.rotate([90, 0, 0])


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
    assert DEV_W / 2 - STRIP_W >= BODY_W / 2, "back rails hit the body"
    # the USB plug (about 30 mm long) must stay above the floor
    plug_z = Z0 + (DEV_H - USB_FROM_TOP) * S - DEV_T * S - 30 * S
    assert plug_z > FLOOR + RIM_H + 8, "raise Z0, the USB cable has no room to bend"
    case = build_case()
    base = build_base()
    tri, nrm = mesh_of(case + base.translate([0, 0, -FLOOR]))
    preview(tri, nrm, os.path.join(here, "preview.png"))
    parts = (("slotcar_case.stl", case.rotate([0, 180, 0]).translate([0, 0, TOP_Z])),
             ("base_plate.stl", base), ("fit_test.stl", build_fit_test()))
    for name, m in parts:
        assert m.status().name == "NoError" and m.num_tri() > 0
        tri, _ = write_stl(m, os.path.join(here, name))
        lo, hi = tri.reshape(-1, 3).min(0), tri.reshape(-1, 3).max(0)
        print(f"{name}: {len(tri)} triangles, {hi[0]-lo[0]:.1f} x {hi[1]-lo[1]:.1f} x {hi[2]-lo[2]:.1f} mm, "
              f"volume {m.volume()/1000:.1f} cm3, parts {len(m.decompose())}")


if __name__ == "__main__":
    main()
