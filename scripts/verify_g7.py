#!/usr/bin/env python3
"""Check data/classics/nba_finals_2016_g7.json and the graphic states built from it (scripts/g7.py) against the
ground truth of the Classic 2016 NBA Finals Game 7.

    python3 -I scripts/verify_g7.py

Ground truth (the game as reported): June 19, 2016, Oracle Arena; Cavaliers 93, Warriors 89, Cleveland wins the
series 4-3; James' chase-down block on Iguodala with under 2 minutes left, tied at 89; Irving's three over Curry
with 53 s left for 92-89; the Warriors without a basket over the final 4:39; James' free throw with 10.6 s left
for 93-89 (the source gives 10.6). Also: every number a graphic shows is in its fact's quoted source text.
Prints each check and PASS or FAIL (exit 0 / 1).
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import g7  # noqa: E402

TRUTH = {"date": "2016-06-19", "venue": "Oracle Arena", "final": (93, 89), "series": "4–3",
         "block": ("1:50", 89, 89), "shot": ("0:53", 92, 89), "last_basket": "4:39", "free_throw": ("10.6", 93, 89)}


def checks(t):
    """Yields (description, expected, got)."""
    fx = t["facts"]
    q = fx["quarters"]
    yield "date", TRUTH["date"], t["date"]
    yield "venue", True, TRUTH["venue"] in t["venue"]
    yield "final CLE-GSW", TRUTH["final"], (fx["final"]["away"], fx["final"]["home"])
    yield "quarters add up to the final", TRUTH["final"], (sum(q["away"]), sum(q["home"]))
    yield "halftime is the first two quarters", (fx["half"]["away"], fx["half"]["home"]), (sum(q["away"][:2]), sum(q["home"][:2]))
    yield "series", TRUTH["series"], t["away"]["series"]
    yield "the block", TRUTH["block"], (fx["block"]["clock"], fx["block"]["away"], fx["block"]["home"])
    yield "the shot", TRUTH["shot"], (fx["shot"]["clock"], fx["shot"]["away"], fx["shot"]["home"])
    yield "last Warriors basket", TRUTH["last_basket"], fx["last_basket"]["clock"]
    yield "free throw", TRUTH["free_throw"], (fx["free_throw"]["clock"], fx["free_throw"]["away"], fx["free_throw"]["home"])
    # No Warriors points after the tie at 89 (consistent with no basket in the final 4:39 and the final 89).
    yield "Warriors stay at 89 from 1:56 to the end", {89}, {fx[k]["home"] for k in ("tied_89", "block", "shot", "free_throw", "final")}

    # Every fact quotes its source, and the numbers it carries are in the quote.
    for key, f in fx.items():
        yield f"{key}: source named", True, f.get("source") in t["sources"] and bool(f.get("quote"))
        nums = [str(f[k]) for k in ("away", "home") if isinstance(f.get(k), int)] if key not in ("quarters",) else []
        if key in ("tied_89", "block"):
            nums = ["89"]
        if key == "free_throw":
            nums = ["10.6", "four points"]
        if key == "attendance":
            nums = ["19,596"]
        if key == "james_line":
            nums = [str(f["pts"])]
        for n in nums:
            yield f"{key}: {n} is in the quote", True, n in f["quote"] or n in f.get("also", {}).get("quote", "")
        if "clock" in f and key not in ("tied_89",):
            c = f["clock"]
            said = {"0:53": "53 seconds"}.get(c, c)
            yield f"{key}: {c} is in the quote", True, said in f["quote"]
    for side, i in (("away", 0), ("home", 1)):
        quote = fx["quarters"]["quote"]
        yield f"quarters ({side}) in the quote", True, all(str(v) in quote for v in q[side])

    # The graphics: the bug only ever shows these scores, in this order, and Golden State never scores after 1:56.
    ms = g7.moments(t)
    shown = [(int(b["AwayScore"]), int(b["HomeScore"])) for _, _, b, _, _ in ms if b]
    want = [(sum(q["away"][:1]), sum(q["home"][:1])), (fx["half"]["away"], fx["half"]["home"]),
            (sum(q["away"][:3]), sum(q["home"][:3])), (89, 89), (89, 89), (92, 89), (93, 89), (93, 89)]
    yield "bug scores, in order", want, shown
    yield "bug never goes backwards", True, all(a2 >= a1 and h2 >= h1 for (a1, h1), (a2, h2) in zip(shown, shown[1:]))
    lts = [lt for _, _, _, lt, _ in ms if lt]
    yield "lower thirds", ["NBA FINALS GAME 7", "THE BLOCK", "THE SHOT", "THE STOP", "LEBRON JAMES"], [lt["Headline"] for lt in lts]
    yield "lower thirds fit (headline 32, subtitle 56)", True, all(len(lt["Headline"]) <= 32 and len(lt["Subtitle"]) <= 56 for lt in lts)
    yield "every lower third tagged REPLAY", True, all(lt["Tag"] == "REPLAY" for lt in lts)
    yield "credit on the opener", True, "WIKIPEDIA" in lts[0]["Subtitle"] and "CC BY-SA" in lts[0]["Subtitle"]
    c = g7.card(t)
    yield "card rows", ["1ST|23|22", "2ND|19|27", "3RD|33|27", "4TH|18|13", "FINAL|93|89"], c["Stats"]
    yield "card values fit (7 characters)", True, all(len(v) <= 7 for r in c["Stats"] for v in r.split("|")[1:])


def main():
    t = g7.load()
    fails = 0
    for what, want, got in checks(t):
        good = want == got
        fails += not good
        print(f"  {'ok  ' if good else 'FAIL'} {what}: {got}" + ("" if good else f" (expected {want})"))
    print("PASS" if not fails else f"FAILED: {fails} check(s)")
    sys.exit(1 if fails else 0)


if __name__ == "__main__":
    main()
