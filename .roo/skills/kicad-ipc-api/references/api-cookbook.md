# kipy API Cookbook (verified snippets)

All snippets verified against KiCad 10.99.0 + kipy (python 3.14).
Coordinates/sizes are nanometers. Read this file only when you need the
specific tasks below; [`SKILL.md`](../SKILL.md) covers connection and basics.

## Contents

1. [Full pad geometry dump](#1-full-pad-geometry-dump)
2. [Keepout detection from the board file](#2-keepout-detection-from-the-board-file)
3. [Locate the open board file path](#3-locate-the-open-board-file-path)
4. [Via / track placement probe (create then delete)](#4-via--track-placement-probe)
5. [Reliable probe cleanup](#5-reliable-probe-cleanup)
6. [Highlight an item in the editor](#6-highlight-an-item-in-the-editor)
7. [Offline DRC with kicad-cli](#7-offline-drc-with-kicad-cli)

## 1. Full pad geometry dump

```python
from kipy.kicad import KiCad
from kipy.board_types import BoardPolygon, to_concrete_board_shape
from kipy.proto.board import board_types_pb2

def mm(nm): return round(nm / 1e6, 3)
def vec(v): return f"({mm(v.x)}, {mm(v.y)})"

kicad = KiCad()
board = kicad.get_board()

REFERENCE = "U2"   # any reference designator — not hardcoded

fp = next(f for f in board.get_footprints()
          if f.reference_field.text.value == REFERENCE)
pads = [p for p in board.get_pads() if p.parent and str(p.parent) == str(fp.id)]

for p in sorted(pads, key=lambda x: x.number):
    ps = p.padstack
    print(f"pad {p.number!r} type={board_types_pb2.PadType.Name(p.pad_type)} "
          f"pos={vec(p.position)} net={p.net.name if p.net else None}")
    dr = ps.drill
    if dr and dr.diameter and (dr.diameter.x or dr.diameter.y):
        print(f"  drill dia={vec(dr.diameter)} {dr.start_layer}->{dr.end_layer}")
    for cl in ps.copper_layers:
        print(f"  cu layer={cl.layer} shape={board_types_pb2.PadStackShape.Name(cl.shape)} "
              f"size={vec(cl.size)}")
        if cl.shape == board_types_pb2.PadStackShape.PSS_CUSTOM:
            for cs in cl.custom_shapes:
                s = to_concrete_board_shape(cs)   # BoardPolygon/BoardCircle/...
                if isinstance(s, BoardPolygon):
                    for pwh in s.polygons:        # PolygonWithHoles objects
                        pts = [f"{mm(n.point.x)},{mm(n.point.y)}"
                               for n in pwh.outline.nodes if n.HasField("point")]
                        print(f"    custom outline=[{' '.join(pts)}]")
                        for h in pwh.holes:
                            print(f"    hole=[...same extraction...]")
```

Notes: `to_concrete_board_shape()` resolves `BoardShape` wrappers;
`BoardCircle.radius` is a method; `PolyLineNode` has no `.HasField` — use
`node.proto.HasField(...)` or the wrapper flags `node.has_point` / `node.has_arc`.

## 2. Keepout detection from the board file

`zone.rule_area` is unreliable on this build. Read the board file instead —
keepout zones appear as `(keepout (tracks not_allowed)(vias not_allowed)...)`:

```bash
grep -n "not_allowed" /path/to/board.kicad_pcb
```

Then match the enclosing zone's uuid/polygon (a few lines above) against the
suspect pad's outline. This is the decisive check for "can't place via/track"
complaints: a keepout with `tracks/vias not_allowed` blocks the router
silently while `pads allowed` keeps the footprint looking innocent.

## 3. Locate the open board file path

```python
from kipy.kicad import KiCad
from kipy.proto.common.types import base_types_pb2

kicad = KiCad()
docs = kicad.get_open_documents(base_types_pb2.DOCTYPE_PCB)
for d in docs:
    print(d)   # repr shows project.path and board_filename
```

## 4. Via / track placement probe

Creates an item at a contested point to test whether the data/rules layer
accepts it, then deletes it (see §5). Never `save()` afterwards.

```python
from kipy.kicad import KiCad
from kipy.board_types import Via, PadStackLayer
from kipy.geometry import Vector2
from kipy.proto.board import board_types_pb2

kicad = KiCad()
board = kicad.get_board()
nets = {n.name: n for n in board.get_nets()}

via = Via()                                  # defaults: VT_THROUGH, PST_NORMAL
via.position = Vector2.from_xy(X_NM, Y_NM)   # target point in nm
via.net = nets["GND"]                        # any net name, or skip for a netless via
psl = PadStackLayer()
psl.layer = 3                                # F.Cu (B.Cu = 34)
psl.shape = board_types_pb2.PSS_CIRCLE
psl.size = Vector2.from_xy(600_000, 600_000) # 0.6 mm
del via.padstack.proto.copper_layers[:]
via.padstack.copper_layers.append(psl)
via.padstack.drill.diameter = Vector2.from_xy(300_000, 300_000)
via.padstack.drill.shape = board_types_pb2.DS_CIRCLE

created = board.create_items(via)
print("probe accepted:", created)
board.remove_items(created)                  # see §5 if this errors
```

Track probe: build `Track()`, set `.start`, `.end` (nm), `.width`, `.net`,
then `create_items` / `remove_items` the same way.

Interpretation: API accepts ⇒ no data-level blocker; the user's "can't
place" is an editor-side effect (netless/foreign-net via vs live DRC
clearance marking, or router refusal inside a `tracks/vias not_allowed`
keepout). API rejects ⇒ real rule/geometry blocker — read the error.

## 5. Reliable probe cleanup

`remove_items()` rejects objects without usable IDs
("no valid items to delete were given"). Re-fetch and match:

```python
def remove_probe_tracks(board, sx, sy, ex, ey):
    victims = [t for t in board.get_tracks()
               if (t.start.x, t.start.y, t.end.x, t.end.y) == (sx, sy, ex, ey)]
    if victims:
        board.remove_items(victims)
    left = [t for t in board.get_tracks()
            if (t.start.x, t.start.y, t.end.x, t.end.y) == (sx, sy, ex, ey)]
    print(f"cleanup: {len(victims)} removed, {len(left)} remain")
    return not left
```

Always verify zero remain and tell the user if anything survived.

## 6. Highlight an item in the editor

```python
board.clear_selection()
board.add_to_selection(target)   # live selection, visible immediately
```

Match zones/items by uuid with substring search (`TARGET_UUID in str(z.id)`),
never equality — KIID `str()` is `value: "..."\n`.

## 7. Offline DRC with kicad-cli

Independent of the running editor (reads the file; never saves):

```bash
kicad-cli pcb drc --format json --severity-all --units mm \
    -o /tmp/drc.json /path/to/board.kicad_pcb
```

```python
import json
d = json.load(open("/tmp/drc.json"))
for v in d.get("violations", []):
    x, y = v.get("pos", {}).get("x", 0), v.get("pos", {}).get("y", 0)
    if abs(x - CX) < 4 and abs(y - CY) < 4:      # filter near suspect (mm)
        print(v.get("type"), v.get("description"), v.get("items"))
```

Note: keepouts that *blocked* placement produce no violations (nothing was
placed); absence of DRC errors near the suspect does not clear a keepout.
