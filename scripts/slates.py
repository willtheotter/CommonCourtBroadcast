#!/usr/bin/env python3
"""UpdateSlate parameters for the title card before each Classic and the end card with every data credit, built
only from the data files (data/classics/*.json, data/on_this_day.json, and Kobe's 81 read in place from the web app).

    scripts/slates.py open g7|kobe|rams|sb51|ws|nlcs|daytona    # CLASSIC · <event> · <date> · <venue>, REPLAY tag
    scripts/slates.py credits                                   # DATA CREDITS: every credit line, in full
    ... open <classic> --photos / credits --photos              # with the background clip credits
                                                                # (scripts/backgrounds.py) as lines
    scripts/slates.py check                                     # prints each slate's one-line form; exits 1 on a problem
"""
import datetime
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import backgrounds  # noqa: E402

DATA = os.path.join(HERE, "..", "data")
KOBE = os.path.expanduser(os.environ.get("KOBE81_JSON", "~/WebStorm/common-court/src/features/broadcast/classics/kobe81.json"))


def load(name):
    with open(os.path.join(DATA, "classics", name), encoding="utf-8") as f:
        return json.load(f)


def kobe():
    with open(KOBE, encoding="utf-8") as f:
        return json.load(f)


def day(s):
    """2016-06-19 or 2024/10/25 -> JUNE 19, 2016."""
    d = datetime.date(*(int(x) for x in s.replace("/", "-").split("-")))
    return f"{d.strftime('%B').upper()} {d.day}, {d.year}"


def park(code):
    p = load("parks.json")["parks"][code]
    return f"{p['name']}, {p['city']}"


def slate(title, date, venue):
    return {"Kicker": "CLASSIC", "Title": title.upper(), "Subtitle": f"{day(date)} · {venue.upper()}", "Lines": [], "Tag": "REPLAY"}


def opener(which):
    if which == "g7":
        t = load("nba_finals_2016_g7.json")
        name, game = t["game"].split(", ")                       # "2016 NBA Finals", "Game 7"
        return slate(f"{name} · {game}", t["date"], t["venue"].rsplit(",", 1)[0])   # "Oracle Arena, Oakland"
    if which == "kobe":
        t = kobe()
        return slate(f"{t['title']} · {t['away']['abbr']} AT {t['home']['abbr']}", t["date"], t["venue"])
    if which in ("rams", "sb51"):
        t = load("rams_chiefs_2018.json" if which == "rams" else "super_bowl_51.json")
        title = t["title"].split(":")[0]                         # "Super Bowl LI: Patriots 34, ..." -> "Super Bowl LI"
        return slate(title, t["date"], t["venue"])
    if which in ("ws", "nlcs"):
        t = load("ws_2024_g1.json" if which == "ws" else "nlcs_2025_g4.json")
        # The series from the event file's own name: 2024WS.EVE, 2025NLCS.EVE.
        member = next(f["member"] for f in t["source"]["files"] if "member" in f)
        series = {"WS": "World Series", "NLCS": "NLCS", "ALCS": "ALCS"}[member[4:].split(".")[0]]
        year = t["date"][:4]
        return slate(f"{year} {series} · Game {t['series_game']}", t["date"], park(t["site"]))
    if which == "daytona":
        t = load("daytona500_2016.json")
        return slate(t["race"], t["date"], t["track"].split(" in ")[0])
    raise SystemExit(f"unknown Classic {which!r}")


def credits():
    g7, rc, sb, ws, nl, dt = (load(n) for n in ("nba_finals_2016_g7.json", "rams_chiefs_2018.json", "super_bowl_51.json",
                                                "ws_2024_g1.json", "nlcs_2025_g4.json", "daytona500_2016.json"))
    otd = json.load(open(os.path.join(DATA, "on_this_day.json"), encoding="utf-8"))
    k = kobe()
    assert rc["source"]["credit"] == sb["source"]["credit"]
    assert ws["source"]["credit"] == nl["source"]["credit"] == load("parks.json")["source"]["credit"]
    notice = ws["source"]["credit"]
    first, second = notice.split(". ", 1)                        # the notice in full, on two lines
    wiki_nlcs = sorted({f["credit"] for f in nl["facts"].values() if isinstance(f, dict) and "credit" in f})
    lines = [
        f"2016 NBA Finals Game 7 — {g7['credit']}",
        f"Rams 54, Chiefs 51 and Super Bowl LI — {rc['source']['credit']}",
        f"Kobe's 81 — {k['source']['name']}; Super Bowl LI — {sb['facts']['source']['credit']}",
        "World Series Game 1, NLCS Game 4 and ballparks — Retrosheet:",
        first + ".",
        second,
        "NLCS Game 4 — " + "; ".join(wiki_nlcs),
        f"2016 Daytona 500 — {dt['source']['credit']}",
        f"On This Day — {otd['credit']}",
    ]
    return {"Kicker": "", "Title": "DATA CREDITS", "Subtitle": "", "Lines": lines, "Tag": ""}


def main():
    a = sys.argv[1:]
    photos = "--photos" in a
    a = [x for x in a if x != "--photos"]
    if a[:1] == ["open"] and len(a) == 2:
        s = opener(a[1])
        if photos:
            s["Lines"] = [backgrounds.credit(e) for _, e in backgrounds.entries_for(a[1])]
        print(json.dumps(s, ensure_ascii=False))
    elif a == ["credits"]:
        s = credits()
        if photos:
            s["Lines"] += backgrounds.credit_lines()
        print(json.dumps(s, ensure_ascii=False))
    elif a == ["check"]:
        bad = 0
        for w in ("g7", "kobe", "rams", "sb51", "ws", "nlcs", "daytona"):
            s = opener(w)
            line = " · ".join(x for x in (s["Kicker"], s["Title"], s["Subtitle"]) if x)
            ok = len(s["Title"]) <= 40 and len(s["Subtitle"]) <= 70
            bad += not ok
            print(("ok   " if ok else "FAIL ") + line)
        c = credits()
        c["Lines"] += backgrounds.credit_lines()
        for line in c["Lines"]:
            ok = 0 < len(line) <= 200
            bad += not ok
            print(("ok   " if ok else "FAIL ") + f"credit ({len(line)}): {line}")
        bad += len(c["Lines"]) > 12
        print("PASS" if not bad else f"FAILED: {bad}")
        sys.exit(1 if bad else 0)
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
