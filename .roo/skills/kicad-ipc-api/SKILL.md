---
name: kicad-ipc-api
description: Connect Python scripts to a running KiCad editor instance via the IPC API (kipy / kicad-python) to inspect and modify the open board. Use when the user asks to "连接到当前打开的 KiCad", query footprints/pads/nets/zones/keepouts/design rules programmatically, diagnose live-PCB issues (e.g. why a via or track cannot be placed, why a pad won't route), or create/remove/test items such as vias and tracks through script.
---

# KiCad IPC API (kipy) — Connect & Automate the Running Editor

Proven workflow for attaching to the **currently open** KiCad PCB editor on this
machine (KiCad 10.99 source build, `python3` 3.14 with `kipy` installed at
`~/.local/lib/python3.14/site-packages`). All data below was verified against a
live session.

## When NOT to use

- KiCad is not running — say so; do not silently load board files with `pcbnew`.
- Offline analysis where a stale snapshot is acceptable AND the user does not
  need the result reflected in the editor — `kicad-cli` or reading the
  `.kicad_pcb` file directly is simpler.
- Schematic editing: the same client works (`kicad.get_schematic()`), but the
  recipes here are board-focused.

## Connection

```python
from kipy.kicad import KiCad
kicad = KiCad()          # connects over the IPC socket, no token needed here
print(kicad.get_version())
board = kicad.get_board()   # the board open in pcbnew
```

Every script must be a standalone file run with `python3 <script>.py`.
The API reflects **unsaved editor state** — always prefer it over re-reading
the `.kicad_pcb` file, and use the file only for structures the API hides
(see Gotcha 9).

## Units and enums

- All coordinates/sizes are **nanometers** (`nm / 1e6 = mm`).
- Enum names: `board_types_pb2.PadType.Name(val)`. Prefixes used by this
  build: `PT_*` (pad type: `PT_SMD`, `PT_THROUGH`, `PT_NPTH`), `PSS_*`
  (pad stack shape: `PSS_RECTANGLE`, `PSS_CIRCLE`, `PSS_CUSTOM`),
  `DS_CIRCLE` (drill shape), `VT_THROUGH` (via type).

## High-frequency recipes

```python
def pads_of(board, fp):
    """Pads belonging to a footprint — match by parent KIID."""
    return [p for p in board.get_pads()
            if p.parent and str(p.parent) == str(fp.id)]

# Footprints (instances on the board); `ref` works for any designator
for fp in board.get_footprints():
    ref = fp.reference_field.text.value        # NOT fp.reference
    print(ref, fp.definition.id, fp.position, fp.layer)

p = pads_of(board, fp)[0]
p.number, p.pad_type, p.net.name, p.position
p.padstack.type, p.padstack.layers, p.padstack.drill.diameter
p.padstack.copper_layers    # each: .layer .shape .size .offset .custom_shapes

# Nets and design rules
nets = {n.name: n for n in board.get_nets()}
rules = board.get_design_rules(); print(rules.proto)   # nm values

# Zones (copper fills AND rule areas/keepouts)
for z in board.get_zones():
    print(str(z.id), list(z.proto.layers), z.net.name if z.net else None, z.proto.priority)

# Highlight an item in the editor (selection is live)
board.clear_selection(); board.add_to_selection(target)
```

## Workflow for "why can't I place/route X" diagnostics

1. Run `python3 .roo/skills/kicad-ipc-api/scripts/board_overview.py`
   (**execute it**, do not read it) — prints version, open-board path,
   footprints, nets, zones, design-rule summary.
2. Drill into the suspect footprint with the recipes above (pad type, size,
   net, drill, layers).
3. Cross-check the board file for structures the API hides (keepout flags,
   custom rules): `grep -n "keepout\|not_allowed\|(rule " <board.kicad_pcb>`.
4. Prove/disprove placement with a **create-then-delete probe**:
   `create_items()` a via/track at the contested point, then remove it.
   Success ⇒ data/rules layer is fine and the blocker is interactive (wrong
   net, live DRC marking, router push-shove). Failure ⇒ real hard blocker.
5. Report findings with coordinates in mm; clean up probe items (Safety below).

Full code templates (polygon geometry, via/track probes, open-document path,
offline DRC via kicad-cli, keepout detection): read
[`references/api-cookbook.md`](references/api-cookbook.md) when doing steps 3–4
or any geometry/creation work. For simple read-only queries SKILL.md suffices.

## Gotchas (verified on this build)

1. `fp.reference_field.text.value` is the reference; `fp.reference` does not exist.
2. `Pad.parent` / `z.id` are KIID wrappers; `str()` yields `value: "..."\n` —
   match uuids with `TARGET in str(id)`, never `==`.
3. Protobuf enums: `from kipy.proto.board import board_types_pb2`
   (not `kipy.proto.board_types_pb2`).
4. `BoardPolygon`: geometry lives in `s.polygons` → `PolygonWithHoles`
   (`.outline` / `.holes` → `PolyLine.nodes`); there is no `.outline` on the
   polygon shape itself. `BoardCircle.radius` is a **method** — call it.
5. `zone.rule_area` is unreliable on 10.99; detect keepouts from the board
   file's `(keepout (tracks not_allowed)...)` sections instead.
6. A keepout with `tracks/vias not_allowed` silently blocks the interactive
   router — pads stay "allowed", so the footprint looks innocent.
7. `remove_items()` needs items with valid IDs; if it errors ("no valid items
   to delete"), re-fetch via `board.get_tracks()/get_vias()`, match position,
   delete those (see cookbook).
8. `board.get_design_rules()` returns a wrapper — the payload is in `.proto`.
9. `get_open_documents(base_types_pb2.DOCTYPE_PCB)` gives the board path
   (`doc.project.path + doc.board_filename`); just `print(doc)` if unsure.

## Safety

- **Never call `board.save()` / `save_as()` / `revert()`** without explicit
  user approval — `revert()` discards the user's unsaved work.
- Probe items (`create_items`) must be removed in the same script run; verify
  removal by re-fetching, and report if anything could not be cleaned up.
- Read-only queries are always safe; batch writes require user consent first.
