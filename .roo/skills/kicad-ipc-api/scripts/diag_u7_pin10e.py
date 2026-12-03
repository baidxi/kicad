#!/usr/bin/env python3
"""Check generators/groups membership and lock state of the zero-length track."""
from kipy.kicad import KiCad

kicad = KiCad()
board = kicad.get_board()
target = "68822d72-0cd2-4095-8b94-1c1a7a3dd671"

print("=== generators ===")
try:
    gens = board.get_generators()
    for g in gens:
        print("GEN", str(g.id).strip()[:16], "type", g.type if hasattr(g, "type") else "?",
              "items", [str(i).strip()[:10] for i in getattr(g, "items", [])])
except Exception as e:
    print("get_generators err:", e)

print("\n=== groups ===")
try:
    groups = board.get_groups()
    for g in groups:
        print("GROUP", str(g.id).strip()[:16], "name", getattr(g, "name", "?"),
              "items", [str(i).strip()[:10] for i in getattr(g, "items", [])])
except Exception as e:
    print("get_groups err:", e)

print("\n=== target track raw proto ===")
for t in board.get_tracks():
    if target in str(t.id):
        print(t.proto)
