#!/usr/bin/env python3
"""Identify parent uuid 7eb0125c... ; check board uuid and open doc path."""
from kipy.kicad import KiCad
from kipy.proto.common import base_types_pb2

kicad = KiCad()
docs = kicad.get_open_documents(base_types_pb2.DOCTYPE_PCB)
for doc in docs:
    print("board file:", doc.project.path + "/" + doc.board_filename if doc.project else doc.board_filename)
    print(doc)

board = kicad.get_board()
try:
    print("board id:", str(board.id))
except Exception as e:
    print("board id err:", e)
