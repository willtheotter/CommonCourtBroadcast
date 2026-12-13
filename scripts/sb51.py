#!/usr/bin/env python3
"""Graphic states for the Classic Super Bowl LI (Patriots 34, Falcons 28, OT), built from
data/classics/super_bowl_51.json only.

    scripts/sb51.py bug --kickoff | --at 4:00:57 | --after 4:00:57 | --final    # UpdateFootballBug
    scripts/sb51.py pass --upto 4:00:57 | --final        # UpdatePassChart: Brady's attempts by zone
    scripts/sb51.py duel --upto 3:08:36 | --final        # UpdateQBDuel: the QB line card, Brady (NE) and Ryan (ATL)
    scripts/sb51.py lower --opener | --deficit | --comeback | --overtime | --white | --td 5:11:08 | --two 4:00:57
    scripts/sb51.py white                                # UpdateStatCard: James White's line, receiving and rushing

Team codes as the data has them (NE, ATL; neither is remapped). Stripe colours: data/team_colors.json (scripts/team_colors.py). Every
state carries Tag "REPLAY". Credits: nflverse (CC BY 4.0) on the pass chart, the duel and the opener and White
lower thirds; Wikipedia (CC BY-SA 4.0) on the overtime lower third, the one fact not in play-by-play.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import team_colors as tc  # noqa: E402
sys.dont_write_bytecode = True
import rams_chiefs as rc  # noqa: E402  (shared football helpers: bug state, attempts, on-air codes)
import verify_sb51 as vs  # noqa: E402

BRADY, RYAN, WHITE = "Tom Brady", "Matt Ryan", "James White"
SHORT_CREDIT = "DATA: NFLVERSE, CC BY 4.0"


def load():
    return vs.load()


def find(t, at):
    """Index of the play at 'Q:MM:SS' (its snap clock)."""
    return rc.find(t, at)


def bug_state(t, i, after=False):
    return rc.bug_state(t, i, after)


def final_bug(t):
    s = rc.bug_state(t, len(t["plays"]) - 1, after=True)
    s.update(Quarter="", Clock="", Status="FINAL/OT", Down=0, Distance=0, bGoalToGo=False, Possession="")
    return s


def line(t, passer, upto=None):
    att = [x for _, x in rc.attempts(t, passer, upto)]
    return {"CmpAtt": f"{sum(x['complete'] for x in att)}-{len(att)}", "Yards": sum(x["yards"] for x in att if x["complete"]),
            "TD": sum(x["touchdown"] for x in att if x["complete"]), "INT": sum(x["interception"] for x in att)}


def pass_state(t, upto=None, final=False):
    """Brady's attempts by zone (air yards and left/middle/right), up to and including play index upto."""
    att = rc.attempts(t, BRADY, upto)
    plays = t["plays"]
    ln = line(t, BRADY, upto)
    s = {"Passer": BRADY, "Team": rc.on_air(t["away"]), "Attempts": [rc.attempt_text(plays[i], x) for i, x in att],
         "Latest": plays[att[-1][0]]["seq"] if att and not final else 0, **ln, "Credit": t["source"]["credit"]}
    if final:
        q = vs.TRUTH["qb"][BRADY]
        s.update(CmpAtt=f"{q['cmp']}-{q['att']}", Yards=q["yds"], TD=q["td"], INT=q["int"])
    return s


def duel_state(t, upto=None, final=False):
    """The QB line card: Brady (NE, away) on the left, Ryan (ATL, home) on the right."""
    s = {}
    for side, qb, team in (("Away", BRADY, t["away"]), ("Home", RYAN, t["home"])):
        ln = line(t, qb, upto)
        if final:
            q = vs.TRUTH["qb"][qb]
            ln = {"CmpAtt": f"{q['cmp']}-{q['att']}", "Yards": q["yds"], "TD": q["td"], "INT": q["int"]}
        s.update({f"{side}Passer": qb, f"{side}Team": rc.on_air(team), f"{side}CmpAtt": ln["CmpAtt"], f"{side}Yards": ln["Yards"],
                  f"{side}TD": ln["TD"], f"{side}INT": ln["INT"], f"{side}Note": ""})
    s["Credit"] = t["source"]["credit"]
    return s


def white_card(t):
    w = vs.white_line(t["plays"], WHITE)
    return {"Title": "JAMES WHITE", "AwayLabel": "RECEIVING", "AwaySub": rc.on_air(t["away"]), "AwayColor": tc.bar(rc.on_air(t["away"])),
            "HomeLabel": "RUSHING", "HomeSub": rc.on_air(t["away"]), "HomeColor": tc.bar(rc.on_air(t["away"])),
            "Stats": [f"REC / CAR|{w['rec']}|{w['rush']}", f"YARDS|{w['rec_yds']}|{w['rush_yds']}", f"TD|{w['rec_td']}|{w['rush_td']}"]}


def score_text(t, p, first):
    """'NE 28, ATL 28' with the given team first."""
    other = t["home"] if first == t["away"] else t["away"]
    sc = {t["away"]: p["away_score"], t["home"]: p["home_score"]}
    return f"{rc.on_air(first)} {sc[first]}, {rc.on_air(other)} {sc[other]}"


def td_lower(t, i):
    """A touchdown: scorer, kind and yards from that play's fields, and the score after it."""
    p = t["plays"][i]
    td = p["td"]
    what = (f"{td['yards']}-yd TD pass from {td['passer']}" if td["kind"] == "pass" else f"{td['yards']}-yd TD run"
            if td["kind"] == "rush" else "Interception return TD" if td["kind"] == "interception return" else "Return TD")
    if p["qtr"] == 5:
        what = "OT " + what
    # The score after the try (the extra point or two-point play that follows, if any).
    after = t["plays"][i + 1] if i + 1 < len(t["plays"]) and t["plays"][i + 1]["qtr"] == p["qtr"] and \
        (t["plays"][i + 1]["type"] == "extra_point" or (t["plays"][i + 1].get("pass") or t["plays"][i + 1].get("rush") or {}).get("two_point")) else p
    return {"Headline": td["player"], "Subtitle": f"{what} · {score_text(t, after, td['team'])}", "Tag": "REPLAY", "AccentColor": tc.bar(rc.on_air(td['team']))}


def two_lower(t, i):
    """A successful two-point conversion."""
    p = t["plays"][i]
    x = p.get("pass") or p.get("rush")
    if p.get("pass"):
        who, what = x["receiver"], f"2-pt catch from {x['passer']}"
    else:
        who, what = x["rusher"], "2-pt run"
    team = p["posteam"]
    tied = p["away_score"] == p["home_score"]
    tail = f"ties it {p['away_score']}–{p['home_score']}" if tied else score_text(t, p, team)
    return {"Headline": who, "Subtitle": f"{what} · {tail} · {rc.clock_text(p['clock_after'])} left", "Tag": "REPLAY", "AccentColor": tc.bar(rc.on_air(team))}


def deficit_lower(t):
    p = t["plays"][vs.deficit_index(t["plays"])]
    q = {1: "1ST", 2: "2ND", 3: "3RD", 4: "4TH"}[p["qtr"]]
    return {"Headline": f"DOWN {p['home_score']}–{p['away_score']}",
            "Subtitle": f"{score_text(t, p, t['home'])} · {rc.clock_text(p['clock_after'])} LEFT IN THE {q}", "Tag": "REPLAY", "AccentColor": tc.bar(tc.FEATURED["sb51"])}


def comeback_lower(t):
    """The final run, counted from the data: NE's points and ATL's after the 28-3 play."""
    plays = t["plays"]
    d = plays[vs.deficit_index(plays)]
    last = plays[-1]
    ne, atl = last["away_score"] - d["away_score"], last["home_score"] - d["home_score"]
    return {"Headline": f"{ne} STRAIGHT POINTS", "Subtitle": f"{rc.on_air(t['away'])} {ne}, {rc.on_air(t['home'])} {atl} FROM DOWN "
            f"{d['home_score']}–{d['away_score']} · {SHORT_CREDIT}", "Tag": "REPLAY", "AccentColor": tc.bar(tc.FEATURED["sb51"])}


def opener_lower(t):
    return {"Headline": "SUPER BOWL LI · FEB. 5, 2017", "Subtitle": f"NRG STADIUM, HOUSTON · {SHORT_CREDIT}",
            "Tag": "REPLAY", "AccentColor": tc.bar(tc.FEATURED["sb51"])}


def overtime_lower(t):
    f = t["facts"]
    assert "first Super Bowl to be decided in overtime" in f["first_overtime"]
    return {"Headline": "FIRST SUPER BOWL DECIDED IN OT", "Subtitle": f["source"]["credit"], "Tag": "REPLAY", "AccentColor": tc.bar(tc.FEATURED["sb51"])}


def white_lower(t):
    w = vs.white_line(t["plays"], WHITE)
    return {"Headline": f"JAMES WHITE · {len(w['tds'])} TD", "Subtitle": f"{w['rec']} CATCHES, {w['rec_yds']} YDS · {SHORT_CREDIT}",
            "Tag": "REPLAY", "AccentColor": tc.bar(tc.FEATURED["sb51"])}


def main():
    a = sys.argv[1:]
    if not a:
        sys.exit(__doc__)
    t = load()
    plays = t["plays"]
    k = a[0]
    opt = a[1] if len(a) > 1 else ""
    arg = a[2] if len(a) > 2 else ""
    if k == "bug":
        s = (dict(bug_state(t, 0), Clock="15:00", Down=0, Distance=0, bGoalToGo=False, Possession="") if opt == "--kickoff"
             else bug_state(t, find(t, arg)) if opt == "--at" else bug_state(t, find(t, arg), after=True) if opt == "--after"
             else final_bug(t) if opt == "--final" else None)
    elif k == "pass":
        s = pass_state(t, final=True) if opt == "--final" else pass_state(t, upto=find(t, arg)) if opt == "--upto" else None
    elif k == "duel":
        s = duel_state(t, final=True) if opt == "--final" else duel_state(t, upto=find(t, arg)) if opt == "--upto" else None
    elif k == "white":
        s = white_card(t)
    elif k == "lower":
        s = {"--opener": lambda: opener_lower(t), "--deficit": lambda: deficit_lower(t), "--comeback": lambda: comeback_lower(t),
             "--overtime": lambda: overtime_lower(t), "--white": lambda: white_lower(t),
             "--td": lambda: td_lower(t, find(t, arg)), "--two": lambda: two_lower(t, next(
                 i for i, p in enumerate(plays) if (p.get("pass") or p.get("rush") or {}).get("two_point")
                 and p["qtr"] == int(arg.split(":")[0]) and p["clock"] == f"{int(arg.split(':')[1]):02d}:{arg.split(':')[2]}"))}.get(opt, lambda: None)()
    else:
        s = None
    if s is None:
        sys.exit(__doc__)
    print(json.dumps(s, ensure_ascii=False))


if __name__ == "__main__":
    main()
