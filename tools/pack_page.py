#!/usr/bin/env python3
"""Compress the web app in OrchidTower/page.h into OrchidTower/page_gz.h.

page.h is the source: edit that one, then run

    python3 tools/pack_page.py            write page_gz.h
    python3 tools/pack_page.py --check    only check that page_gz.h matches page.h (exit code 1 if it doesn't)

The firmware compares the two again when it is compiled. If they don't match, it serves the plain page from
page.h, so an out-of-date page_gz.h can never put an old page on a tower; it only makes the firmware larger.
"""
import gzip
import re
import sys
from pathlib import Path

SKETCH = Path(__file__).resolve().parent.parent / "OrchidTower"
SRC, OUT = SKETCH / "page.h", SKETCH / "page_gz.h"
START, END = 'R"ORCHID(', ')ORCHID"'


def read_page() -> bytes:
    text = SRC.read_text(encoding="utf-8")
    if text.count(START) != 1 or text.count(END) != 1:
        sys.exit(f"{SRC.name}: expected exactly one {START}...{END} block")
    return text.split(START)[1].split(END)[0].encode("utf-8")


def fnv1a(data: bytes) -> int:
    h = 0xCBF29CE484222325
    for b in data:
        h = ((h ^ b) * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    return h


def packed_matches(page: bytes) -> bool:
    """True when page_gz.h unpacks to exactly this page and carries its length and checksum."""
    if not OUT.exists():
        return False
    text = OUT.read_text(encoding="utf-8")
    body = re.search(r"PAGE_GZ\[\] PROGMEM = \{(.*?)\};", text, re.S)
    size = re.search(r"PAGE_GZ_SRC_LEN = (\d+);", text)
    fnv = re.search(r"PAGE_GZ_SRC_FNV = 0x([0-9a-f]+)ULL;", text)
    if not (body and size and fnv):
        return False
    try:
        unpacked = gzip.decompress(bytes(int(x) for x in body[1].replace("\n", "").split(",") if x.strip()))
    except (OSError, EOFError, ValueError):
        return False
    return unpacked == page and int(size[1]) == len(page) and int(fnv[1], 16) == fnv1a(page)


def main() -> None:
    page = read_page()
    if "--check" in sys.argv[1:]:
        if not packed_matches(page):
            sys.exit("OrchidTower/page_gz.h doesn't match OrchidTower/page.h. Run: python3 tools/pack_page.py")
        print("page_gz.h matches page.h")
        return
    data = gzip.compress(page, 9, mtime=0)
    rows = [",".join(map(str, data[i:i + 32])) for i in range(0, len(data), 32)]
    OUT.write_text(
        "// Generated from page.h by tools/pack_page.py. Don't edit: change page.h, then run the script again.\n"
        "#pragma once\n"
        f"constexpr size_t PAGE_GZ_SRC_LEN = {len(page)};\n"
        f"constexpr uint64_t PAGE_GZ_SRC_FNV = 0x{fnv1a(page):016x}ULL;\n"
        "const uint8_t PAGE_GZ[] PROGMEM = {\n" + ",\n".join(rows) + "\n};\n",
        encoding="utf-8", newline="\n")
    if not packed_matches(page):
        sys.exit("page_gz.h was written but doesn't unpack to the same page")
    print(f"page_gz.h written: {len(page)} bytes packed to {len(data)}")


if __name__ == "__main__":
    main()
