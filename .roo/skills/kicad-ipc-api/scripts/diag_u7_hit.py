#!/usr/bin/env python3
"""Run the REAL editor hit_test for the zero-length track at/near the dot."""
from kipy.kicad import KiCad

kicad = KiCad()
board = kicad.get_board()

ztrack = next(t for t in board.get_tracks() if "68822d72" in str(t.id))
V2 = type(ztrack.start)
dot = V2.from_nm(46352651, 71697179) if hasattr(V2, "from_nm") else None
if dot is None:
    # construct from proto
    dot = ztrack.start.clone() if hasattr(ztrack.start, "clone") else ztrack.start
    print("using cloned start as dot position")

print("=== hit_test at dot center (tolerance 0) ===")
print("zero-len track:", board.hit_test(ztrack, dot))

u7 = next(f for f in board.get_footprints() if f.reference_field.text.value == "U7")
print("U7 footprint:", board.hit_test(u7, dot))

print("\n=== hit_test at x-offsets (tolerance 0) ===")
for off in (0, 20000, 50000, 76200, 90000, 120000):
    p = dot.clone() if hasattr(dot, "clone") else dot
    p.proto.x = dot.proto.x + off
    print(f"offset {off/1e6:.3f}mm:", board.hit_test(ztrack, p))
