#!/usr/bin/env python3
"""Clear selection to restore editor state."""
from kipy.kicad import KiCad
kicad = KiCad()
kicad.get_board().clear_selection()
print("selection cleared")
