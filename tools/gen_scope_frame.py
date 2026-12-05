#!/usr/bin/env python3
"""Generate the scope overlay field sheets (r235/r236).

Halo-style, per the user's reference shot: the world OUTSIDE the lens stays
visible but dimmed (translucent field), inside the lens it is untouched.

Two shapes share the treatment:
  scope_frame.png          wide rounded RECTANGLE  -> sniper rifle
  scope_frame_circle.png   CIRCLE                  -> magnum (r236, user)

Everything is drawn into a 480x272 RGBA sheet (the Vita frame) and stretched
to the viewport by the engine, so one asset serves both targets. The engine
draws it with GL_ONE / GL_ONE_MINUS_SRC_ALPHA; Draw_CachePic adds
TEXPREF_PREMULTIPLY, so the file itself stores straight (non-premultiplied)
alpha.

The hard rim is NOT in the sheets -- gl_hud.c draws it as vector geometry so
it stays crisp at 1280x720 or Retina (a 480x272 sheet would blur it).

Regenerate:  python3 tools/gen_scope_frame.py
"""
import os
import struct
import zlib

W, H = 480, 272          # authoring frame (Vita native)
SS = 4                   # supersampling factor

CX, CY = W / 2.0, H / 2.0
HW, HH = 132.0, 79.0     # lens half-extent -> 55% x 58% of the frame (H2A)
RADIUS = 9.0             # corner radius
CIRCLE_R = 82.0          # magnum circle radius -> 60% of the frame height

MASK = (7, 10, 20)       # field outside the lens (dark navy)
MASK_A = 0.57
RIM = (198, 218, 242)    # lens border
RIM_A = 0.0    # the rim itself is vector-drawn in gl_hud.c (crisp at any res)
RIM_W = 0.85             # half-width of the border stroke
GLOW = (110, 140, 180)   # faint halo around the rim
GLOW_A = 0.14
GLOW_W = 3.0


def sd_round_rect(x, y):
    """Signed distance to the lens rounded rect (negative inside)."""
    qx = abs(x - CX) - (HW - RADIUS)
    qy = abs(y - CY) - (HH - RADIUS)
    ax, ay = max(qx, 0.0), max(qy, 0.0)
    return (ax * ax + ay * ay) ** 0.5 + min(max(qx, qy), 0.0) - RADIUS


def sd_circle(x, y):
    """Signed distance to the magnum lens circle (negative inside)."""
    return ((x - CX) ** 2 + (y - CY) ** 2) ** 0.5 - CIRCLE_R


SHAPES = {"rect": sd_round_rect, "circle": sd_circle}


def sample(x, y, sdf):
    """Return (r, g, b, a) floats in 0..1 for one point, straight alpha."""
    d = sdf(x, y)

    if d <= 0.0:                        # lens interior: perfectly clear
        return (0.0, 0.0, 0.0, 0.0)

    # the sheet is stretched to the framebuffer (480x272 -> 1280x720), so only
    # the soft field lives here; the hard rim is vector geometry in gl_hud.c.
    a = MASK_A * min(1.0, d)            # 1px anti-aliased inner edge
    col = MASK
    if d < GLOW_W:
        k = 1.0 - d / GLOW_W            # 1 at the rim -> 0 at the halo edge
        col = tuple(int(MASK[i] + (GLOW[i] - MASK[i]) * k * 0.55) for i in range(3))
    return (col[0] / 255.0, col[1] / 255.0, col[2] / 255.0, a)


def build(shape):
    sdf = SHAPES[shape]
    rows = []
    inv = 1.0 / SS
    for y in range(H):
        row = bytearray()
        for x in range(W):
            r = g = b = a = 0.0
            for sy in range(SS):
                for sx in range(SS):
                    px, py = x + (sx + 0.5) * inv, y + (sy + 0.5) * inv
                    sr, sg, sb, sa = sample(px, py, sdf)
                    # accumulate premultiplied so partially covered border
                    # pixels don't pull in black from the clear interior
                    r += sr * sa
                    g += sg * sa
                    b += sb * sa
                    a += sa
            n = SS * SS
            a /= n
            if a <= 0.0:
                row += b"\x00\x00\x00\x00"
            else:
                # un-premultiply back to straight alpha for the file
                row += bytes((min(255, int(r / n / a * 255.0 + 0.5)),
                              min(255, int(g / n / a * 255.0 + 0.5)),
                              min(255, int(b / n / a * 255.0 + 0.5)),
                              min(255, int(a * 255.0 + 0.5))))
        rows.append(bytes(row))

    raw = b"".join(b"\x00" + r for r in rows)

    def chunk(tag, data):
        return (struct.pack(">I", len(data)) + tag + data +
                struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))

    png = (b"\x89PNG\r\n\x1a\n" +
           chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 6, 0, 0, 0)) +
           chunk(b"IDAT", zlib.compress(raw, 9)) +
           chunk(b"IEND", b""))

    name = "scope_frame.png" if shape == "rect" else "scope_frame_%s.png" % shape
    out = os.path.join(os.path.dirname(__file__), "..",
                       "solitude", "gfx", "hud", name)
    out = os.path.abspath(out)
    with open(out, "wb") as f:
        f.write(png)
    print("wrote %s (%d bytes)" % (out, len(png)))


if __name__ == "__main__":
    for shape in SHAPES:
        build(shape)
