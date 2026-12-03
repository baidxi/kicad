#!/usr/bin/env python3
"""Second pass: vias + copper drawings near U7 pad10; try selecting the zero-length track."""
import math
from kipy.kicad import KiCad

kicad = KiCad()
board = kicad.get_board()
cx, cy = 46862502, 71686079  # pad10 nm

def dist(x1, y1, x2, y2):
    return math.hypot(x1 - x2, y1 - y2)

print("=== vias within 3mm ===")
for v in board.get_vias():
    pos = v.position
    d = dist(pos.x, pos.y, cx, cy) / 1e6
    if d < 3:
        print("VIA", str(v.id).strip()[:12], "pos", pos.x / 1e6, pos.y / 1e6, "d=", round(d, 4))

print("\n=== board graphics near pad10 ===")
try:
    items = board.get_drawings()
except Exception:
    items = []
for s in items:
    try:
        sp = s.shape
        kind = sp.WhichOneof("shape") if hasattr(sp, "WhichOneof") else "?"
        print("DRAWING", str(s.id).strip()[:12], kind)
    except Exception as e:
        print("DRAWING", str(s.id).strip()[:12], "ERR", e)

print("\n=== try selecting the zero-length tracks via API ===")
target = "68822d72-0cd2-4095-8b94-1c1a7a3dd671"
hits = [t for t in board.get_tracks() if target in str(t.id)]
for t in hits:
    board.clear_selection()
    board.add_to_selection(t)
    print("added to selection:", str(t.id).strip()[:12],
          "start", t.start.x / 1e6, t.start.y / 1e6,
          "len", round(math.hypot(t.start.x - t.end.x, t.start.y - t.end.y) / 1e6, 6))
