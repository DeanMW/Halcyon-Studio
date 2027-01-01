# SPDX-License-Identifier: GPL-3.0-or-later
"""Generate the TFT's small indexed artwork directly from Studio's tables."""
import json
import re
import sys
from pathlib import Path

source = (Path(__file__).resolve().parent.parent / "studio/display.blood").read_text(encoding="utf-8")
with Path(sys.argv[1]).open("w", encoding="ascii") as output:
    for name, rows, cols, limit in (("LILY", 11, 9, 3), ("DIGITS", 8, 5, 7)):
        match = re.search(rf"^const {name}: [^=]+=", source, re.M)
        if not match:
            raise ValueError(f"Missing {name}")
        table, _ = json.JSONDecoder().raw_decode(source[match.end():].lstrip())
        if len(table) != rows or any(len(row) != cols or any(type(v) is not int or not 0 <= v <= limit for v in row) for row in table):
            raise ValueError(f"Invalid {name} geometry or palette index")
        output.write(f"static const uint8_t studio_{name}[{rows}][{cols}] = ")
        output.write(json.dumps(table).replace("[", "{").replace("]", "}") + ";\n")
