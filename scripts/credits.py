#!/usr/bin/env python3
"""The data credit each graphic lists in the credit strip during a Classic's segment, from the data files only.
Graphics whose update already carries the credit (left panel, QB duel, pass chart, pitch card, spray chart, leader
tower, photo finish, the ticker's crawl) aren't listed: they bring their own. The background photo's credit comes
from the backdrop. Several credits for one graphic are separate lines.

    scripts/credits.py g7|kobe|rams|brady|ws|ohtani|daytona   # lines: <CCClass>\t<SetCredit JSON>, every class
    scripts/credits.py check                                  # every credit fits the strip; exits 1 if not
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import slates  # noqa: E402
import textwidth  # noqa: E402
import left_panel  # noqa: E402

CLASSES = ["CCScoreBug", "CCTicker", "CCLowerThird", "CCStatCard", "CCShotChart", "CCFootballBug", "CCQBDuel",
           "CCPassChart", "CCBaseballBug", "CCPitchSequence", "CCSprayChart", "CCLeaderTower", "CCPhotoFinish",
           "CCLeftPanel"]
STRIP_ROOM = 1728 - 2 * 22          # the strip's text width at 24 px (CCCreditStrip)


def sources():
    g7, rc, sb, ws, nl, dt = (slates.load(n) for n in ("nba_finals_2016_g7.json", "rams_chiefs_2018.json",
                                                       "super_bowl_51.json", "ws_2024_g1.json", "nlcs_2025_g4.json",
                                                       "daytona500_2016.json"))
    wiki_nlcs = "; ".join(sorted({f["credit"] for f in nl["facts"].values() if isinstance(f, dict) and "credit" in f}))
    return {
        "g7": g7["credit"],
        "kobe": left_panel.KOBE_CREDIT,   # the same words as the left panel's, so the strip lists it once
        "g7last5": "Last 5:00 shots: " + slates.load("nba_finals_2016_g7_last5.json")["source"]["name"],
        "nflverse": rc["source"]["credit"],
        "sb51": sb["facts"]["source"]["credit"],
        "retrosheet": ws["source"]["credit"],
        "nlcs": wiki_nlcs,
        "daytona": dt["source"]["credit"],
    }


def segment(which):
    s = sources()
    by = {
        "g7": {"CCScoreBug": [s["g7"]], "CCStatCard": [s["g7"]], "CCLowerThird": [s["g7"]], "CCShotChart": [s["g7last5"]]},
        "kobe": {"CCScoreBug": [s["kobe"]], "CCShotChart": [s["kobe"]]},
        "rams": {"CCFootballBug": [s["nflverse"]], "CCLowerThird": [s["nflverse"]], "CCStatCard": [s["nflverse"]]},
        "brady": {"CCFootballBug": [s["nflverse"]], "CCStatCard": [s["nflverse"]],
                  "CCLowerThird": [s["nflverse"], s["sb51"]]},
        "ws": {"CCBaseballBug": [s["retrosheet"]], "CCStatCard": [s["retrosheet"]], "CCLowerThird": [s["retrosheet"]]},
        "ohtani": {"CCBaseballBug": [s["retrosheet"]], "CCStatCard": [s["retrosheet"], s["nlcs"]],
                   "CCLowerThird": [s["retrosheet"], s["nlcs"]]},
        "daytona": {"CCLowerThird": [s["daytona"]]},
    }
    if which not in by:
        raise SystemExit(f"unknown segment {which!r}")
    return {c: "\n".join(by[which].get(c, [])) for c in CLASSES}


def main():
    a = sys.argv[1:]
    if a == ["check"]:
        bad = 0
        for name, c in sources().items():
            w = textwidth.width(c, 24)
            ok = 0 < len(c) <= 200 and w <= STRIP_ROOM
            bad += not ok
            print(("ok   " if ok else "FAIL ") + f"{name}: {w:.0f} px, {len(c)} chars: {c}")
        print("PASS" if not bad else f"FAILED: {bad}")
        sys.exit(1 if bad else 0)
    if len(a) == 1:
        for c, credit in segment(a[0]).items():
            print(f"{c}\t{json.dumps({'Credit': credit}, ensure_ascii=False)}")
        return
    raise SystemExit(__doc__)


if __name__ == "__main__":
    main()
