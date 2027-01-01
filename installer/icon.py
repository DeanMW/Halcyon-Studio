"""Draw installer/studio.ico from the built-in lily. Run again only if the lily changes."""
import json
import re
import struct
import zlib
from pathlib import Path

here = Path(__file__).resolve().parent
source = (here.parent / "studio/display.blood").read_text(encoding="utf-8")
match = re.search(r"^const LILY: [^=]+=", source, re.M)
lily, _ = json.JSONDecoder().raw_decode(source[match.end():].lstrip())
# The lily as the screen shows it, on a neutral tile.
inks = [(0x2c, 0x2c, 0x2e), (0xed, 0x71, 0x97), (0x49, 0xcd, 0xa3), (0xff, 0xec, 0xcf)]


def png(size):
    cell = max(1, size * 7 // 8 // 11)
    left, top, radius = (size - 9 * cell) // 2, (size - 11 * cell) // 2, size * 0.22
    rows = b""
    for y in range(size):
        rows += b"\0"
        for x in range(size):
            dx = max(radius - x - 0.5, x + 0.5 - (size - radius), 0)
            dy = max(radius - y - 0.5, y + 0.5 - (size - radius), 0)
            alpha = round(255 * min(1, max(0, radius - (dx * dx + dy * dy) ** 0.5 + 0.5)))
            cx, cy = (x - left) // cell, (y - top) // cell
            ink = lily[cy][cx] if 0 <= cx < 9 and 0 <= cy < 11 else 0
            rows += bytes((*inks[ink], alpha))
    chunk = lambda kind, data: struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">2I5B", size, size, 8, 6, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b"")


sizes = [16, 24, 32, 48, 64, 256]
images = [png(size) for size in sizes]
offset, entries = 6 + 16 * len(sizes), b""
for size, image in zip(sizes, images):
    entries += struct.pack("<4B2H2I", size % 256, size % 256, 0, 0, 1, 32, len(image), offset)
    offset += len(image)
(here / "studio.ico").write_bytes(struct.pack("<3H", 0, 1, len(sizes)) + entries + b"".join(images))
