#!/usr/bin/env python3
"""Reads a CheckProgramText answer (the Remote Control JSON) on stdin and prints one line per finding:
OK / FAIL / INFO, then END. Exits 1 if anything failed.

    rc_call "$CHECK" CheckProgramText '{...}' | sed '$d' | python3 -I scripts/frame_report.py

Strings: every judged string must be drawn as letters (OK), in capitals, and every string on air at least 24 px
tall (the house minimum at 1920x1080, credits included); SMALL ones (below that, or too short to judge) fail; CASE
ones (a lower-case letter on air) fail; NARROW ones (one thin letter) aren't judged. Whole frame (the "@" lines):
an off-air graphic with a visible part, a graphic drawing plates with no text on them, two graphics drawing in the same place, an on-air graphic drawn outside title safe, lit pixels outside every on-air
graphic, and the on-air set against ExpectOnAir all fail.

CC_CLIP (environment): "Actor:x0:x1;..." frame columns where that graphic's text is fully visible. A string of
that actor reaching outside them (a ticker letter half under the label block or the end cap) is measured but
not judged. scripts/check_frame.sh sets it for the ticker.
"""
import json
import os
import sys


def main():
    lines = json.load(sys.stdin)["ReturnValue"]
    head = lines[0].split("|")
    if head[0] != "frame":
        print("FAIL " + lines[0])
        print("END")
        return 1
    print(f"INFO frame {head[1]}, saved to {head[2]}")
    failed = False

    def fail(msg):
        nonlocal failed
        failed = True
        print("FAIL " + msg)

    rows = [l.split("|") for l in lines[1:] if not l.startswith("@")]
    frame = [l.split("|") for l in lines[1:] if l.startswith("@")]

    clip = {}
    for part in filter(None, os.environ.get("CC_CLIP", "").split(";")):
        actor, x0, x1 = part.split(":")
        clip[actor] = (float(x0), float(x1))

    def clipped(r):
        if r[0] not in clip:
            return False
        x, _, w, _ = (int(v) for v in r[2].split(","))
        return x < clip[r[0]][0] or x + w > clip[r[0]][1]

    # Too small to read: below the minimum size (24 px, credits included) or too short to judge.
    # A crawl letter half under the ticker's label block is measured, not judged.
    small = [r for r in rows if r[5] == "SMALL" and not clipped(r)]
    for r in small:
        size = f"{float(r[7]):.0f} px, minimum {r[8]} px" if len(r) > 8 and r[7] else "too small to judge"
        fail(f"{r[0]}.{r[1]} at {r[2]}: too small to read ({size})")
    narrow = [r for r in rows if r[5] == "NARROW"]
    partial = [r for r in rows if r[5] not in ("SMALL", "NARROW") and clipped(r)]
    judged = [r for r in rows if r[5] not in ("SMALL", "NARROW") and not clipped(r)]
    for r in judged:
        if r[5] == "CASE":
            fail(f"{r[0]}.{r[1]} at {r[2]}: lower-case letters on air (house style is all caps)")
        elif r[5] != "OK":
            fail(f"{r[0]}.{r[1]} at {r[2]}: {r[5]} (ink {r[3]}, switches {r[4]})")
    good = sum(r[5] == "OK" for r in judged)
    if good == len(judged):
        print(f"OK {good} of {len(judged)} strings drawn as letters ({len(small)} too small to read, "
              f"{len(narrow)} single thin letters, {len(partial)} partly hidden at a crawl edge)")

    on_air = [f for f in frame if f[0] == "@graphic"]
    print("INFO on air: " + (", ".join(f"{f[1]} ({f[2]})" for f in on_air) or "nothing"))
    # Title safe (96 / 54 px at 1920x1080), on what is drawn: a push-in that grows a graphic past it fails.
    w, h = (int(v) for v in head[1].split("x"))
    sx, sy, slack = 96 * w / 1920, 54 * h / 1080, 2
    for f in on_air:
        x, y, gw, gh = (int(v) for v in f[2].split(","))
        if x < sx - slack or y < sy - slack or x + gw > w - sx + slack or y + gh > h - sy + slack:
            fail(f"{f[1]} is drawn outside title safe at {f[2]} (margins 96 / 54 px)")
    for f in frame:
        kind = f[0]
        if kind == "@expect":
            fail(f"{f[2]} {'should be on air but is not' if f[1] == 'missing' else 'is on air but was not expected'}")
        elif kind == "@offair":
            fail(f"off air but rendering: {f[1]}.{f[2]} at {f[3]}")
        elif kind == "@overlap":
            fail(f"{f[1]} and {f[2]} overlap at {f[3]}")
        elif kind == "@strip":
            print(f"INFO credit strip ({f[1]} line{'s' if f[1] != '1' else ''}): {f[2]}")
            if len(f) > 3 and f[3]:
                fail(f"credits don't fit the strip: {f[3]}")
        elif kind == "@credit":
            strip = " // ".join(x[2] for x in frame if x[0] == "@strip")
            if not f[2]:
                if os.environ.get("CC_REQUIRE_CREDITS") == "1":
                    fail(f"{f[1]} is on air with no credit for its data (SetCredit, or the credit in its update)")
            elif strip and any(c.strip().upper() not in strip for c in f[2].split(" ;; ") if c.strip()):
                fail(f"{f[1]}'s credit isn't in the credit strip: {f[2]}")
            elif not strip and any(x[0] == "@graphic" for x in frame):
                fail(f"{f[1]} has a credit but no credit strip is on air: {f[2]}")
        elif kind == "@backdrop":
            # The clip behind the graphics, measured on air: darkened so white text and thin lines stay legible over it.
            mean, top = float(f[2]), float(f[3])
            whole = f", whole frame mean {float(f[5]):.0f}" if len(f) > 5 and f[5] else ""
            print(f"INFO background {f[1]}: behind the graphics' areas mean luma {mean:.0f}, brightest {top:.0f}{whole}; credit {f[4]}")
            if mean > 70 or top > 140:
                fail(f"background {f[1]} is too bright behind the graphics' areas (mean {mean:.0f} > 70 or brightest {top:.0f} > 140)")
            if 0 <= mean < 5 and os.environ.get("CC_FADING") != "1":
                fail(f"background {f[1]} is black on air (mean luma {mean:.0f}): the clip isn't playing")
        elif kind == "@edges":
            # A background fills the 16:9 frame: a left or right edge column of pure black is a bar.
            left, right = float(f[1]), float(f[2])
            if left > 0.9 or right > 0.9:
                fail(f"black bar at the frame's {'left' if left > 0.9 else 'right'} edge while a background is on "
                     f"(pure black: left column {left:.0%}, right {right:.0%})")
        elif kind == "@handoff":
            print(f"INFO {f[1]} is handing parts over to {f[2]} (a Transform), overlapping at {f[3]}: allowed")
        elif kind == "@emptyplate":
            fail(f"{f[1]} draws plates with no text on them at {f[2]} (an empty graphic)")
        elif kind == "@stray":
            near = f" (off-air graphics there: {f[3]})" if f[3] else ""
            fail(f"{f[2]} lit pixels outside every on-air graphic, within {f[1]}{near}")
    if not any(f[0] in ("@expect", "@offair", "@overlap", "@stray", "@emptyplate") for f in frame):
        print(f"OK {len(on_air)} on air as expected; nothing of an off-air graphic renders; no overlaps; no stray ink")
    print("END")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
