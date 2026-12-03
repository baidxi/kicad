#!/usr/bin/env python3
"""Inspect U7 footprint graphics + pad sizes; check what's exactly at the dot."""
import math
from kipy.kicad import KiCad

kicad = KiCad()
board = kicad.get_board()
px, py = 46352651, 71697179

u7 = next(f for f in board.get_footprints() if f.reference_field.text.value == "U7")

print("=== U7 pad sizes ===")
for p in board.get_pads():
    if str(u7.id) in str(p.parent) and p.number in ("10", "11", "9", "8"):
        ps = p.padstack
        print("pad", p.number, "pos", p.position.x / 1e6, p.position.y / 1e6)
        for cl in ps.copper_layers:
            print("   layer", cl.layer, "shape", cl.shape,
                  "size", cl.size.x / 1e6 if hasattr(cl.size, 'x') else cl.size,
                  "x", cl.size.y / 1e6 if hasattr(cl.size, 'y') else "")

print("\n=== U7 graphics (footprint items) ===")
try:
    items = u7.definition.graphics if hasattr(u7.definition, "graphics") else []
except Exception:
    items = []
try:
    gfx = board.get_footprint_graphics() if hasattr(board, "get_footprint_graphics") else []
except Exception:
    gfx = []
print("board.get_footprint_graphics count:", len(gfx))
for g in gfx[:200]:
    try:
        parent = str(g.parent)
        if str(u7.id) not in parent:
            continue
        sp = g.shape
        kind = sp.WhichOneof("shape") if hasattr(sp, "WhichOneof") else "?"
        pos = g.position
        dd = math.hypot(pos.x - px, pos.y - py) / 1e6
        print("U7 GFX", str(g.id).strip()[:12], kind, "pos", pos.x / 1e6, pos.y / 1e6,
              "d=", round(dd, 4), "layer", g.layer if hasattr(g, "layer") else "?")
    except Exception as e:
        print("gfx err", e)
