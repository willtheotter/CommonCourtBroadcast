"""Width of on-air text in px, from the font file itself (Content/CC/BarlowCondensed-SemiBold.ttf): advance widths
from its hmtx table through its cmap, no kerning (Unreal's text render draws none). On air, text is upper case.

    scripts/textwidth.py 24 "SOME TEXT"          # prints the width in px
"""
import os
import struct
import sys

FONT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Content", "CC", "BarlowCondensed-SemiBold.ttf")
_cache = {}


def _load():
    if _cache:
        return _cache
    data = open(FONT, "rb").read()
    n = struct.unpack(">H", data[4:6])[0]
    tables = {}
    for i in range(n):
        tag, _, off, length = struct.unpack(">4sIII", data[12 + 16 * i:28 + 16 * i])
        tables[tag.decode()] = (off, length)
    upem = struct.unpack(">H", data[tables["head"][0] + 18:tables["head"][0] + 20])[0]
    nhm = struct.unpack(">H", data[tables["hhea"][0] + 34:tables["hhea"][0] + 36])[0]
    ho = tables["hmtx"][0]
    adv = [struct.unpack(">H", data[ho + 4 * i:ho + 4 * i + 2])[0] for i in range(nhm)]
    co = tables["cmap"][0]
    cmap = {}
    for i in range(struct.unpack(">H", data[co + 2:co + 4])[0]):
        pid, eid, off = struct.unpack(">HHI", data[co + 4 + 8 * i:co + 12 + 8 * i])
        st = co + off
        if struct.unpack(">H", data[st:st + 2])[0] != 4 or (pid, eid) not in ((3, 1), (0, 3), (0, 4)):
            continue
        seg = struct.unpack(">H", data[st + 6:st + 8])[0] // 2
        ends = struct.unpack(f">{seg}H", data[st + 14:st + 14 + 2 * seg])
        starts = struct.unpack(f">{seg}H", data[st + 16 + 2 * seg:st + 16 + 4 * seg])
        deltas = struct.unpack(f">{seg}h", data[st + 16 + 4 * seg:st + 16 + 6 * seg])
        ro = st + 16 + 6 * seg
        ranges = struct.unpack(f">{seg}H", data[ro:ro + 2 * seg])
        for k in range(seg):
            for c in range(starts[k], ends[k] + 1):
                if c == 0xFFFF:
                    continue
                if ranges[k] == 0:
                    g = (c + deltas[k]) & 0xFFFF
                else:
                    p = ro + 2 * k + ranges[k] + 2 * (c - starts[k])
                    g = struct.unpack(">H", data[p:p + 2])[0]
                    g = (g + deltas[k]) & 0xFFFF if g else 0
                cmap[c] = g
        break
    _cache.update(upem=upem, adv=adv, cmap=cmap)
    return _cache


def width(text, size, spacing=0.0, upper=True):
    f = _load()
    s = text.upper() if upper else text
    units = sum(f["adv"][min(f["cmap"].get(ord(ch), 0), len(f["adv"]) - 1)] for ch in s)
    return units * size / f["upem"] + spacing * max(0, len(s) - 1)


if __name__ == "__main__":
    print(f"{width(sys.argv[2], float(sys.argv[1])):.0f}")
