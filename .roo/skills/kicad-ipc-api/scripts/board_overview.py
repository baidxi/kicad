#!/usr/bin/env python3
"""One-shot read-only overview of the board open in the running KiCad editor.

Usage:  python3 scripts/board_overview.py [reference]   e.g. U2

Prints: KiCad/API version, open-board file path, footprints, nets, zones
(with keepout check against the board file), design-rule summary, and — when a
reference is given — full pad details for that footprint.

Read-only: never saves, never modifies the document.
"""
import os
import re
import sys

from kipy.kicad import KiCad
from kipy.proto.common.types import base_types_pb2
from kipy.proto.board import board_types_pb2


def mm(nm):
    try:
        return round(nm / 1e6, 3)
    except TypeError:
        return nm


def vec(v):
    return f"({mm(v.x)}, {mm(v.y)})"


def ename(enum_cls, val):
    try:
        return enum_cls.Name(val)
    except Exception:
        return str(val)


def board_path(kicad):
    try:
        for d in kicad.get_open_documents(base_types_pb2.DOCTYPE_PCB):
            txt = str(d)
            m_proj = re.search(r'path:\s*"([^"]+)"', txt)
            m_file = re.search(r'board_filename:\s*"([^"]+)"', txt)
            if m_proj and m_file:
                # project.path is the project directory (= .kicad_pro path
                # without extension); the board file lives inside it
                cands = [os.path.join(m_proj.group(1), m_file.group(1)),
                         m_proj.group(1) + ".kicad_pcb",
                         m_file.group(1)]
                for c in cands:
                    if os.path.isfile(c):
                        return c
                return cands[0]
            return txt.strip()
    except Exception as e:
        return f"<unavailable: {e}>"
    return "<no open board document>"


def keepout_uuids(path):
    """Find uuids of zones whose keepout section forbids tracks/vias."""
    bad = set()
    if not path or not path.endswith(".kicad_pcb"):
        return bad, False
    try:
        text = open(path, encoding="utf-8").read()
    except OSError as e:
        print(f"  (cannot read board file: {e})")
        return bad, False
    for m in re.finditer(r"\(zone\b.*?\n\t\)", text, re.S):
        block = m.group(0)
        if "tracks not_allowed" in block or "vias not_allowed" in block:
            u = re.search(r'\(uuid "([^"]+)"\)', block)
            if u:
                bad.add(u.group(1))
    return bad, True


def main():
    ref_filter = sys.argv[1] if len(sys.argv) > 1 else None

    kicad = KiCad()
    print(f"KiCad   : {kicad.get_version()}")
    print(f"API     : {kicad.get_api_version()}")
    path = board_path(kicad)
    print(f"Board   : {path}")
    board = kicad.get_board()

    print("\n== Footprints ==")
    for fp in board.get_footprints():
        try:
            ref = fp.reference_field.text.value
        except Exception:
            ref = "?"
        mark = "  <-- TARGET" if ref_filter and ref == ref_filter else ""
        print(f"  {ref:<6} {fp.definition.id} @ {vec(fp.position)} mm{mark}")

    print(f"\n== Nets ({len(board.get_nets())}) ==")
    names = sorted(n.name for n in board.get_nets())
    print("  " + ", ".join(n for n in names if n) or "  (none)")

    print("\n== Zones ==")
    bad, checked = keepout_uuids(path)
    for z in board.get_zones():
        zid = str(z.id)
        uid = re.search(r'"([0-9a-f-]{36})"', zid).group(1) if re.search(r'"([0-9a-f-]{36})"', zid) else "?"
        try:
            net = z.net.name if z.net is not None else "<none>"
        except Exception:
            net = "<n/a>"
        flag = "  [KEEPOUT: tracks/vias not_allowed]" if uid in bad else ""
        print(f"  uuid={uid} layers={list(z.proto.layers)} net={net} prio={z.proto.priority}{flag}")
    if not checked:
        print("  (keepout check skipped — board file not readable from here)")

    print("\n== Design rules (nm values) ==")
    try:
        c = board.get_design_rules().proto.rules.constraints  # single message
        print(f"  clearance={mm(c.min_clearance.value_nm)}mm "
              f"track={mm(c.min_track_width.value_nm)}mm "
              f"via={mm(c.min_via_size.value_nm)}mm "
              f"annular={mm(c.min_via_annular_width.value_nm)}mm "
              f"drill={mm(c.min_through_drill.value_nm)}mm")
    except Exception as e:
        print(f"  <error: {e}>")

    if not ref_filter:
        print("\nTip: pass a reference for pad details, e.g. "
              "python3 scripts/board_overview.py U2")
        return

    print(f"\n== Pads of {ref_filter} ==")
    target = next((f for f in board.get_footprints()
                   if f.reference_field.text.value == ref_filter), None)
    if target is None:
        print(f"  reference {ref_filter!r} not found")
        return
    for p in sorted((p for p in board.get_pads()
                     if p.parent and str(p.parent) == str(target.id)),
                    key=lambda x: x.number):
        ps = p.padstack
        net = p.net.name if p.net is not None else None
        print(f"  pad {p.number!r}: {ename(board_types_pb2.PadType, p.pad_type)} "
              f"@ {vec(p.position)} net={net!r}")
        for cl in ps.copper_layers:
            print(f"      layer={cl.layer} shape={ename(board_types_pb2.PadStackShape, cl.shape)} "
                  f"size={vec(cl.size)}")
        dr = ps.drill
        if dr is not None and dr.diameter is not None and (dr.diameter.x or dr.diameter.y):
            print(f"      drill={vec(dr.diameter)} {dr.start_layer}->{dr.end_layer}")


if __name__ == "__main__":
    main()
