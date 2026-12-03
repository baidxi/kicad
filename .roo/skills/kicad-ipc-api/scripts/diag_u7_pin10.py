#!/usr/bin/env python3
"""Diagnose the unselectable dot near U7 pad 10."""
import math
from kipy.kicad import KiCad
from kipy.proto.board import board_types_pb2
from kipy.proto.common import base_types_pb2

kicad = KiCad()
print("KiCad version:", kicad.get_version())

board = kicad.get_board()

u7 = None
for fp in board.get_footprints():
    ref = fp.reference_field.text.value
    if ref == "U7":
        u7 = fp
        break

if u7 is None:
    print("U7 not found; footprints:", [f.reference_field.text.value for f in board.get_footprints()][:50])
    raise SystemExit(1)

print("U7 id:", str(u7.id))
print("U7 position:", u7.position, "layer:", u7.layer)

pad10 = None
for p in board.get_pads():
    if p.parent and str(p.parent).find(str(u7.id)) >= 0:
        pass

# simpler: match by parent uuid string
u7id = str(u7.id)
pads = []
for p in board.get_pads():
    if u7id in str(p.parent):
        pads.append(p)

for p in sorted(pads, key=lambda x: x.number if isinstance(x.number, str) else ""):
    try:
        netname = p.net.name if p.net else "(none)"
    except Exception:
        netname = "(?)"
    print("pad", p.number, "pos", p.position.x / 1e6, p.position.y / 1e6, "net", netname,
          "type", board_types_pb2.PadType.Name(p.pad_type) if p.pad_type is not None else None)

if not any(p.number == "10" for p in pads):
    print("no pad numbered 10")
    raise SystemExit(1)

pad10 = next(p for p in pads if p.number == "10")
cx, cy = pad10.position.x, pad10.position.y
print("pad10 center mm:", cx / 1e6, cy / 1e6)

def dist(x1, y1, x2, y2):
    return math.hypot(x1 - x2, y1 - y2)

print("\n=== tracks within 3mm of pad10 ===")
for t in board.get_tracks():
    try:
        a, b = t.start, t.end
    except Exception:
        continue
    da = dist(a.x, a.y, cx, cy) / 1e6
    db = dist(b.x, b.y, cx, cy) / 1e6
    if da < 3 or db < 3:
        width = t.width if isinstance(t.width, int) else t.width.value
        print("TRACK id", str(t.id).strip(), "start", a.x / 1e6, a.y / 1e6,
              "end", b.x / 1e6, b.y / 1e6, "width", width / 1e6, "mm",
              "layer", t.layer, "len", round(math.hypot(a.x - b.x, a.y - b.y) / 1e6, 6), "mm",
              "net", t.net.name if t.net else None)

print("\n=== vias within 3mm of pad10 ===")
for v in board.get_vias():
    pos = v.position
    d = dist(pos.x, pos.y, cx, cy) / 1e6
    if d < 3:
        dia = v.diameter if isinstance(v.diameter, int) else (v.diameter.value if v.diameter else None)
        print("VIA id", str(v.id).strip(), "pos", pos.x / 1e6, pos.y / 1e6, "d=", round(d, 4),
              "diameter", dia,
              "type", board_types_pb2.ViaType.Name(v.via_type) if v.via_type is not None else None,
              "net", v.net.name if v.net else None)

print("\n=== zones overlapping pad10 bbox ===")
for z in board.get_zones():
    zid = str(z.id).strip()
    netname = z.net.name if z.net else None
    print("ZONE id", zid, "layers", list(z.proto.layers), "net", netname,
          "priority", z.proto.priority)
