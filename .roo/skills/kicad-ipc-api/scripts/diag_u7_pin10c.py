#!/usr/bin/env python3
"""Enumerate EVERY board item within 0.4mm of the dot at (46.352651, 71.697179)."""
import math
from kipy.kicad import KiCad
from kipy.proto.board import board_types_pb2

kicad = KiCad()
board = kicad.get_board()
px, py = 46352651, 71697179  # dot center nm

def d2(x, y):
    return math.hypot(x - px, y - py) / 1e6

print("=== ALL pads within 0.4mm (any footprint) ===")
for p in board.get_pads():
    pos = p.position
    dd = d2(pos.x, pos.y)
    if dd < 0.4:
        parent = str(p.parent).strip().splitlines()
        print("PAD", p.number, "pos", pos.x / 1e6, pos.y / 1e6, "d=", round(dd, 4),
              "type", board_types_pb2.PadType.Name(p.pad_type),
              "parent", [l for l in parent if "value" in l])

print("\n=== ALL tracks whose body passes within 0.4mm ===")
def seg_dist(ax, ay, bx, by):
    vx, vy = bx - ax, by - ay
    l2 = vx * vx + vy * vy
    if l2 == 0:
        return math.hypot(ax - px, ay - py)
    t = ((px - ax) * vx + (py - ay) * vy) / l2
    t = max(0.0, min(1.0, t))
    cx_, cy_ = ax + t * vx, ay + t * vy
    return math.hypot(cx_ - px, cy_ - py)

for t in board.get_tracks():
    dd = seg_dist(t.start.x, t.start.y, t.end.x, t.end.y) / 1e6
    if dd < 0.4:
        print("TRACK", str(t.id).strip()[:14],
              "start", t.start.x / 1e6, t.start.y / 1e6,
              "end", t.end.x / 1e6, t.end.y / 1e6,
              "d=", round(dd, 5))

print("\n=== zones (bbox near?) ===")
for z in board.get_zones():
    try:
        layers = list(z.proto.layers)
        net = z.net.name if z.net else None
        print("ZONE", str(z.id).strip()[:14], "layers", layers, "net", net,
              "rule_area", z.proto.rule_area)
    except Exception as e:
        print("ZONE ERR", e)

print("\n=== footprints whose bbox could contain the dot ===")
for fp in board.get_footprints():
    ref = fp.reference_field.text.value
    pos = fp.position
    dd = d2(pos.x, pos.y)
    if dd < 6:
        print("FP", ref, "at", pos.x / 1e6, pos.y / 1e6, "layer", fp.layer)
