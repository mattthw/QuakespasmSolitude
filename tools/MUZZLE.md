# Muzzle points

Where each viewmodel's barrel ends, so effects can come out of the gun
instead of out of the middle of the screen.

## What exists

- **`tools/muzzle.py`** — reads a Quake `.mdl` (IDPO) and answers "which
  vertex is the muzzle".
- **`muzzle_table[]`** in `quakespasm/Quake/gl_rmain.c` — one row per gun:
  `{ "v_rocket", 866, { 6, 0, 0 } }` = model stem, vertex index, and a small
  offset along the barrel to clear the bore.
- **`R_MuzzleModelPoint()`** — turns that row into a model-space point for
  the current frame. Consumers: the debug cross (r_alias.c) and the
  first-person muzzle flash (gl_rmain.c).

## Adding a gun

1. `python3 tools/muzzle.py list solitude/progs/v_new.mdl --top 10`
   Lists referenced vertices ranked by +x, with the per-frame min/max of
   that axis. A barrel mouth shows up as a cluster of vertices sharing an x
   (the seam duplicates ringing the opening).
2. If the model is flipped, rank the other way: `--axis=-x`
   (the `=` matters — argparse reads a bare `-x` as an option).
3. Check the ring by eye: `python3 tools/muzzle.py frames <mdl> <vert> --scale`
   A muzzle vertex barely moves across frames. If it swings tens of units
   it is an animating part, not the barrel.
4. Add the row, rebuild, launch, and hold the gun with
   `r_muzzle_debug 2`. A magenta 3d cross marks the point, on both the held
   gun and a floating preview copy of it.
5. If it is a few units off, `r_muzzle_off "x y z"` moves it live without a
   rebuild. Bake the numbers into the row once it looks right.

`r_muzzle_vert N` overrides the table for one session, which is the fast way
to audition candidates. With `r_muzzle_debug` on, the console also prints
the five most forward and five most rearward vertices of every model the
first time it is drawn:

```
muzzle progs/v_nail.mdl: front 679(205) 681(205) 682(205) ... | back 1(20) 13(20) ...
```

## Traps

- **A vertex only exists if a triangle uses it.** The loader builds its
  vertex buffer from the triangle list, so an unreferenced vertex has no
  mesh slot and can never be marked. `list` hides those by default.
- **Not every model faces +x.** The rocket launcher's mouth is at its
  maximum x; an earlier pick at minimum x was the butt.
- **The frontmost vertex is often not the muzzle**: it can be a front
  sight, a hand, or a scope. Do not "correct" the mark toward the centroid
  of the tip plane — that plane includes those parts, which is exactly how
  the sniper and pistol ended up off to the left and below.
- **Debug marks must be drawn after the surfaces.** A mark drawn inside a
  barrel and before the model is painted over and looks like it vanished.
- Offsets in the table are in model space, along the barrel. Lateral
  offsets are a last resort; the vertex itself is the truth.

## TODO

- **`detect` mode**: slab the mesh near each end, find rings (6+ vertices in
  a thin x-slice forming a circle), reject candidates whose per-frame motion
  is large, and prefer the end that is an annulus (two radii = a tube
  mouth). Print the ready-made `muzzle_table[]` row. That would have got the
  rocket and the needler right with no screenshots.
