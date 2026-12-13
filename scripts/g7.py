#!/usr/bin/env python3
"""Graphic states for the Classic 2016 NBA Finals Game 7, built from data/classics/nba_finals_2016_g7.json only.

    scripts/g7.py moments          # lists the replay's moments: bug state, lower third, card
    scripts/g7.py card             # UpdateStatCard: scoring by quarter and the final
    scripts/g7.py bug --moment 5   # UpdateScoreBug at moment 5

Facts only (no play-by-play): the bug shows only scores the source states (quarter ends, the tie at 89 with 1:56
and 1:50 left, 92-89 with 53 s left, 93-89 with 10.6 s left, the final). Its clock shows the last stated time and
doesn't run between them. Every lower third carries Tag "REPLAY"; the first one carries the credit line.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import team_colors as tc  # noqa: E402
TIMELINE = os.path.join(HERE, "..", "data", "classics", "nba_finals_2016_g7.json")
PERIODS = ("1ST", "2ND", "3RD", "4TH")


def load():
    with open(TIMELINE, encoding="utf-8") as f:
        return json.load(f)


def bug(t, away, home, clock, status):
    """UpdateScoreBug parameters (home is Golden State, away Cleveland)."""
    return {"Home": t["home"]["short"], "HomeScore": str(home), "Away": t["away"]["short"], "AwayScore": str(away),
            "Clock": clock, "Status": status}


def lower(headline, subtitle):
    return {"Headline": headline, "Subtitle": subtitle, "Tag": "REPLAY", "AccentColor": tc.bar(tc.FEATURED["g7"])}


def through(t, side, n):
    return sum(t["facts"]["quarters"][side][:n])


def card(t):
    q = t["facts"]["quarters"]
    rows = [f"{PERIODS[i]}|{q['away'][i]}|{q['home'][i]}" for i in range(4)]
    f = t["facts"]["final"]
    rows.append(f"FINAL|{f['away']}|{f['home']}")
    return {"Title": "BY QUARTER", "AwayLabel": t["away"]["label"], "AwaySub": t["away"]["series"], "AwayColor": tc.bar(t["away"]["short"]),
            "HomeLabel": t["home"]["label"], "HomeSub": t["home"]["series"], "HomeColor": tc.bar(t["home"]["short"]), "Stats": rows}


def moments(t):
    """[(game clock seconds left in the 4th or None, name, bug state or None, lower third or None, card)]. The clock
    is only for spacing the 4th-quarter moments; quarter-end states have None."""
    fx = t["facts"]
    a, h = "away", "home"
    date = "JUN 19, 2016"
    out = [
        (None, "opener", None, lower("NBA FINALS GAME 7", f"CLASSIC · {date} · FACTS: WIKIPEDIA, CC BY-SA 4.0"), False),
        (None, "end of the 1st", bug(t, through(t, a, 1), through(t, h, 1), "", "END 1ST"), None, False),
        (None, "halftime", bug(t, fx["half"]["away"], fx["half"]["home"], "", "HALF"), None, False),
        (None, "end of the 3rd", bug(t, through(t, a, 3), through(t, h, 3), "", "END 3RD"), None, False),
        (116.0, "tied at 89, 1:56", bug(t, fx["tied_89"]["away"], fx["tied_89"]["home"], "1:56", "4TH"), None, False),
        (110.0, "THE BLOCK", bug(t, fx["block"]["away"], fx["block"]["home"], "1:50", "4TH"),
         lower("THE BLOCK", "LEBRON JAMES ON ANDRE IGUODALA · 1:50 · TIED 89–89"), False),
        (53.0, "THE SHOT", bug(t, fx["shot"]["away"], fx["shot"]["home"], "0:53", "4TH"),
         lower("THE SHOT", f"KYRIE IRVING THREE OVER STEPHEN CURRY · 0:53 · CLE {fx['shot']['away']}–{fx['shot']['home']}"), False),
        (40.0, "THE STOP", None,
         lower("THE STOP", f"LOVE FORCES A CURRY MISS · NO GSW BASKET IN FINAL {fx['last_basket']['clock']}"), False),
        (10.6, "free throw, 10.6", bug(t, fx["free_throw"]["away"], fx["free_throw"]["home"], "10.6", "4TH"), None, False),
        (0.0, "final", bug(t, fx["final"]["away"], fx["final"]["home"], "", "FINAL"),
         lower("LEBRON JAMES", f"{fx['james_line']['pts']} PTS · {fx['james_line']['reb']} REB · {fx['james_line']['ast']} AST"
               f" · CLE WINS THE SERIES {t['away']['series']}"), True),
    ]
    return out


def main():
    t = load()
    args = sys.argv[1:]
    if args[:1] == ["card"]:
        print(json.dumps(card(t), ensure_ascii=False))
    elif args[:1] == ["bug"] and len(args) == 3 and args[1] == "--moment":
        m = moments(t)[int(args[2])]
        if not m[2]:
            sys.exit(f"moment {args[2]} ({m[1]}) has no bug state")
        print(json.dumps(m[2], ensure_ascii=False))
    elif args[:1] == ["moments"]:
        for i, (clock, name, b, lt, c) in enumerate(moments(t)):
            line = f"{i:2}  {name:<18}"
            if b:
                line += f"  bug {b['Away']} {b['AwayScore']} {b['Home']} {b['HomeScore']} {b['Status']} {b['Clock']}".rstrip()
            if lt:
                line += f"  | {lt['Headline']} / {lt['Subtitle']}"
            if c:
                line += "  | stat card"
            print(line)
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
