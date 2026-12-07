#!/usr/bin/env python3
"""muzzle.py -- find a view model's nozzle in every animation frame.

Quake's IDPO alias models have no bones, tags or attachment points: a
viewmodel is a pile of rigid frames, each frame a per-vertex position. So
"where is the barrel this frame?" is answerable exactly -- it is one vertex
index, and the frame tables already hold its position -- but nothing in the
model says *which* vertex is the nozzle. This tool lists the candidates and
prints their per-frame positions, so the answer can be picked once and
stored as `muzvert <index>` for that weapon.

Usage:
  python3 tools/muzzle.py list <model.mdl> [--top N] [--axis x|y|z]
  python3 tools/muzzle.py frames <model.mdl> <vertex> [--scale]

`list` ranks vertices by how far they sit along +x (models face +x in Quake
space, so the muzzle is the frontmost vertex) and prints the per-frame
position of each candidate. `frames` dumps one vertex across every frame,
which is what gets pasted into the engine/QC table.

Model space is what the engine calls model->mins/maxs space; multiply by the
model's own scale and add scale_origin to get the .mdl's raw coordinates --
identical to what R_DrawAliasModel transforms. `--scale` prints the
scale_origin-corrected values.
"""

import argparse
import struct
import sys

IDPO_MAGIC = b"IDPO"


class Model:
    def __init__(self, path):
        with open(path, "rb") as f:
            self.data = f.read()
        self.path = path
        self._parse()

    def _parse(self):
        d = self.data
        (ident, version, scale_x, scale_y, scale_z,
         ox, oy, oz, _radius,
         ex, ey, ez,
         numskins, skinwidth, skinheight,
         numverts, numtris, numframes,
         _synctype, _flags, _size) = struct.unpack_from("<4sifffffffffiiiiiiiiii", d, 0)

        if ident != IDPO_MAGIC:
            sys.exit("%s: not an IDPO alias model (magic %r)" % (self.path, ident))
        if version != 6:
            sys.exit("%s: unexpected IDPO version %d" % (self.path, version))

        self.scale = (scale_x, scale_y, scale_z)
        self.scale_origin = (ox, oy, oz)
        self.eyeposition = (ex, ey, ez)
        self.numskins = numskins
        self.skinwidth = skinwidth
        self.skinheight = skinheight
        self.numverts = numverts
        self.numtris = numtris
        self.numframes = numframes

        off = 84  # header

        # Skins: group 0 = one picture, group 1 = animated group. We only need
        # to walk them to reach the stverts that follow.
        for _ in range(numskins):
            (group,) = struct.unpack_from("<i", d, off)
            off += 4
            npics = 1
            if group == 1:
                (npics,) = struct.unpack_from("<i", d, off)
                off += 4
            for _ in range(npics):
                if group == 1:
                    off += 4  # pic time
                off += skinwidth * skinheight

        # stverts: onseam + s + t per vertex.
        self.stverts = []
        for _ in range(numverts):
            onseam, s, t = struct.unpack_from("<iii", d, off)
            off += 12
            self.stverts.append((onseam, s, t))

        # Triangles: facesfront + three vertex indices.
        self.triangles = []
        for _ in range(numtris):
            facesfront, a, b, c = struct.unpack_from("<iiii", d, off)
            off += 16
            self.triangles.append((facesfront, a, b, c))

        # r273i: the alias loader builds its vertex buffer from the
        # triangles, so a vertex no triangle references has no mesh slot and
        # the engine cannot draw at it. Ranking those is a trap -- it is how
        # the needler and the plasma rifle ended up pointing at the muzzle
        # vertices that had no geometry behind them.
        self.used = set()
        for _tri in self.triangles:
            self.used.update(_tri[-3:])

        # Frames: bboxmin[3], bboxmax[3], name[16], then numverts * trivertx_t.
        self.frames = []       # list of (name, [(x, y, z), ...])
        for _ in range(numframes):
            bmin = struct.unpack_from("<4B", d, off)
            bmax = struct.unpack_from("<4B", d, off + 4)
            name = d[off + 8:off + 24].split(b"\0")[0].decode("latin-1")
            off += 24
            verts = []
            for _ in range(numverts):
                x, y, z, _ln = struct.unpack_from("<4B", d, off)
                off += 4
                verts.append((x, y, z))
            self.frames.append((name, verts, bmin, bmax))

    def pos(self, frame_index, vertex, scaled=False):
        x, y, z = self.frames[frame_index][1][vertex]
        if scaled:
            return (x * self.scale[0] + self.scale_origin[0],
                    y * self.scale[1] + self.scale_origin[1],
                    z * self.scale[2] + self.scale_origin[2])
        return (x, y, z)


def fmt_vec(v):
    return "(%6.2f %6.2f %6.2f)" % v


def cmd_list(m, args):
    # A leading '-' ranks from the other end: some viewmodels (the rocket
    # launcher) are modelled facing -x, so their nozzle is the minimum.
    sign = -1.0 if args.axis.startswith("-") else 1.0
    axis = {"x": 0, "y": 1, "z": 2}[args.axis.lstrip("-")]
    # Frontmost in the rest frame: highest +x for a Quake viewmodel.
    pool = range(m.numverts) if args.all else sorted(m.used)
    ranked = sorted(pool, key=lambda v: -sign * m.pos(0, v)[axis])
    print("%s: %d verts, %d tris, %d frames, skin %dx%d, %d referenced" %
          (m.path, m.numverts, m.numtris, m.numframes, m.skinwidth,
           m.skinheight, len(m.used)))
    print("ranked by %s in frame 0 (%r); model space, x = forward\n" %
          (args.axis, m.frames[0][0]))
    print("vert   frame0            min-x over frames   max-x over frames")
    for v in ranked[:args.top]:
        p0 = m.pos(0, v)
        xs = [m.pos(f, v)[axis] for f in range(m.numframes)]
        print("%4d   %s  %s  %s" % (v, fmt_vec(p0), fmt_vec_axis(xs, 0), fmt_vec_axis(xs, 1)))
    print("\nNext: python3 tools/muzzle.py frames %s <vert>" % m.path)


def fmt_vec_axis(vals, which):
    return "%8.2f" % (min(vals) if which == 0 else max(vals))


def cmd_frames(m, args):
    v = args.vertex
    if v < 0 or v >= m.numverts:
        sys.exit("vertex %d out of range (0..%d)" % (v, m.numverts - 1))
    print("%s vertex %d, %d frames\n" % (m.path, v, m.numframes))
    print("frame  name             position")
    for f, (name, _verts, _bmin, _bmax) in enumerate(m.frames):
        print("%5d  %-16s %s" % (f, name, fmt_vec(m.pos(f, v, args.scale))))
    xs = [m.pos(f, v)[0] for f in range(m.numframes)]
    ys = [m.pos(f, v)[1] for f in range(m.numframes)]
    zs = [m.pos(f, v)[2] for f in range(m.numframes)]
    print("\nx %.2f..%.2f  y %.2f..%.2f  z %.2f..%.2f" %
          (min(xs), max(xs), min(ys), max(ys), min(zs), max(zs)))


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)

    p = sub.add_parser("list", help="rank vertices by frontness")
    p.add_argument("model")
    p.add_argument("--top", type=int, default=12)
    p.add_argument("--all", action="store_true",
                   help="include vertices no triangle references")
    p.add_argument("--axis", default="x",
                   choices=("x", "y", "z", "-x", "-y", "-z"))
    p.set_defaults(func=cmd_list)

    p = sub.add_parser("frames", help="dump one vertex across every frame")
    p.add_argument("model")
    p.add_argument("vertex", type=int)
    p.add_argument("--scale", action="store_true",
                   help="apply the model's scale/scale_origin")
    p.set_defaults(func=cmd_frames)

    args = ap.parse_args()
    args.func(Model(args.model), args)


if __name__ == "__main__":
    main()
