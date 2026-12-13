#!/usr/bin/env python3
"""Graphic states for the Classic Rams 54, Chiefs 51, built from data/classics/rams_chiefs_2018.json only.

    scripts/rams_chiefs.py bug --kickoff          # UpdateFootballBug parameters before the opening kickoff
    scripts/rams_chiefs.py bug --at 4:01:56       # ...at the snap of the play at Q4 01:56 (score before it)
    scripts/rams_chiefs.py bug --after 4:01:56    # ...right after that play (score after it, clock after it)
    scripts/rams_chiefs.py bug --goal-to-go       # ...at the first snap that's goal to go
    scripts/rams_chiefs.py bug --final            # ...final
    scripts/rams_chiefs.py pass --qb mahomes --upto 3:07:15   # UpdatePassChart: his attempts up to that play
    scripts/rams_chiefs.py pass --qb goff --final             # ...all of them, totals from the ground truth
    scripts/rams_chiefs.py duel --upto 3:11:01                # UpdateQBDuel: both QBs' lines up to that play
    scripts/rams_chiefs.py duel --final                       # ...final, from the ground truth

Team names are the data's codes mapped to on-air codes by data/onair_codes.json (LA -> LAR; KC stays KC); the
data itself is unchanged. Stripe colours: each team's bar colour from data/team_colors.json (Wikipedia infobox; scripts/team_colors.py). Every state carries Tag "REPLAY": this is a replay of a past game.

Pass chart: an attempt is a pass play that isn't a sack or a two-point try (as verify_rams_chiefs.py counts).
Mid-game totals are the running counts of those attempts; --final sends the ground-truth totals instead, so
the chart's own add-up check is made against numbers from outside the timeline.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import team_colors as tc  # noqa: E402
TIMELINE = os.path.join(HERE, "..", "data", "classics", "rams_chiefs_2018.json")
CODES = os.path.join(HERE, "..", "data", "onair_codes.json")
QUARTER = {1: "1ST", 2: "2ND", 3: "3RD", 4: "4TH", 5: "OT"}
PASSERS = {"mahomes": "Patrick Mahomes", "goff": "Jared Goff"}


def load():
    with open(TIMELINE, encoding="utf-8") as f:
        return json.load(f)


def on_air(code, source="nflverse"):
    """The on-air code for a data team code ('LA' -> 'LAR'); unlisted codes pass through."""
    with open(CODES, encoding="utf-8") as f:
        return json.load(f)[source].get(code, code)


def clock_text(mmss):
    """'01:56' -> '1:56' (as a bug shows it)."""
    m, s = mmss.split(":")
    return f"{int(m)}:{s}"


def scrimmage(p):
    """Down, distance, goal to go and possession at this snap, or none for kicks, tries and breaks."""
    if not p.get("down") or p.get("type") in (None, "kickoff", "extra_point"):
        return 0, 0, False, ""
    goal = p.get("yardline_100") is not None and p["ydstogo"] >= p["yardline_100"]
    return p["down"], p["ydstogo"], goal, p["posteam"]


def bug_state(t, i, after=False):
    plays = t["plays"]
    p = plays[i]
    if after:
        score = (p["away_score"], p["home_score"])
        clock = p["clock_after"]
        nxt = plays[i + 1] if i + 1 < len(plays) else None
        down, dist, goal, pos = scrimmage(nxt) if nxt and nxt["qtr"] == p["qtr"] else (0, 0, False, "")
    else:
        prev = plays[i - 1] if i > 0 else None
        score = (prev["away_score"], prev["home_score"]) if prev else (0, 0)
        clock = p["clock"]
        down, dist, goal, pos = scrimmage(p)
    side = "away" if pos == t["away"] else "home" if pos == t["home"] else ""
    return {
        "AwayName": on_air(t["away"]), "AwayScore": str(score[0]), "AwayColor": tc.bar(on_air(t["away"])),
        "HomeName": on_air(t["home"]), "HomeScore": str(score[1]), "HomeColor": tc.bar(on_air(t["home"])),
        "Quarter": QUARTER[p["qtr"]], "Clock": clock_text(clock), "Status": "",
        "Down": down, "Distance": dist, "bGoalToGo": goal, "Possession": side, "Tag": "REPLAY",
    }


def attempts(t, passer, upto=None):
    """(play index, pass dict) for each official attempt by passer, up to and including play index upto."""
    out = []
    for i, p in enumerate(t["plays"]):
        if upto is not None and i > upto:
            break
        x = p.get("pass")
        if x and x["passer"] == passer and not x["sack"] and not x["two_point"]:
            out.append((i, x))
    return out


def attempt_text(p, x):
    """'air|direction|result|yards|seq' for UpdatePassChart."""
    result = "X" if x["interception"] else "T" if x["complete"] and x["touchdown"] else "C" if x["complete"] else "I"
    has_loc = x["air_yards"] is not None and x["location"]
    air = str(x["air_yards"]) if has_loc else ""
    loc = x["location"] if has_loc else ""
    return f"{air}|{loc}|{result}|{x['yards'] if x['complete'] else 0}|{p['seq']}"


def pass_state(t, qb, upto=None, final=False):
    passer = PASSERS[qb]
    att = attempts(t, passer, upto)
    plays = t["plays"]
    team = next((plays[i]["posteam"] for i, _ in attempts(t, passer)), "")
    s = {
        "Passer": passer, "Team": on_air(team),
        "Attempts": [attempt_text(plays[i], x) for i, x in att],
        "Latest": plays[att[-1][0]]["seq"] if att and not final else 0,
        "CmpAtt": f"{sum(x['complete'] for _, x in att)}-{len(att)}",
        "Yards": sum(x["yards"] for _, x in att if x["complete"]),
        "TD": sum(x["touchdown"] for _, x in att if x["complete"]),
        "INT": sum(x["interception"] for _, x in att),
        "Credit": t["source"]["credit"],
    }
    if final:
        sys.path.insert(0, HERE)
        sys.dont_write_bytecode = True
        import verify_rams_chiefs
        truth = verify_rams_chiefs.TRUTH["qb"][passer]
        s.update(CmpAtt=f"{truth['cmp']}-{truth['att']}", Yards=truth["yds"], TD=truth["td"])
        if truth["int"] is not None:
            s["INT"] = truth["int"]
    return s


def qb_line(t, passer, upto=None):
    """Passing line (as the pass chart counts it) and rushing TDs, up to and including play index upto."""
    att = [x for _, x in attempts(t, passer, upto)]
    rush_td = sum(1 for i, p in enumerate(t["plays"]) if (upto is None or i <= upto)
                  and p.get("rush") and p["rush"]["rusher"] == passer and p["rush"]["touchdown"])
    return {"CmpAtt": f"{sum(x['complete'] for x in att)}-{len(att)}",
            "Yards": sum(x["yards"] for x in att if x["complete"]),
            "TD": sum(x["touchdown"] for x in att if x["complete"]),
            "INT": sum(x["interception"] for x in att), "RushTD": rush_td}


def rush_note(n):
    return f"+{n} RUSH TD" if n else ""


def duel_state(t, upto=None, final=False):
    """Away QB (Mahomes, KC) on the left, home QB (Goff, LAR) on the right."""
    s = {}
    truth = None
    if final:
        sys.path.insert(0, HERE)
        sys.dont_write_bytecode = True
        import verify_rams_chiefs
        truth = verify_rams_chiefs.TRUTH
    for side, qb in (("Away", "mahomes"), ("Home", "goff")):
        passer = PASSERS[qb]
        line = qb_line(t, passer, upto)
        if truth:
            q = truth["qb"][passer]
            line.update(CmpAtt=f"{q['cmp']}-{q['att']}", Yards=q["yds"], TD=q["td"])
            if q["int"] is not None:
                line["INT"] = q["int"]
            if passer == "Jared Goff":
                line["RushTD"] = truth["goff_rush_td"]
        team = next((t["plays"][i]["posteam"] for i, _ in attempts(t, passer)), "")
        s.update({f"{side}Passer": passer, f"{side}Team": on_air(team), f"{side}CmpAtt": line["CmpAtt"],
                  f"{side}Yards": line["Yards"], f"{side}TD": line["TD"], f"{side}INT": line["INT"],
                  f"{side}Note": rush_note(line["RushTD"])})
    s["Credit"] = t["source"]["credit"]
    return s


def find(t, at):
    q, mm, ss = at.split(":")
    for i, p in enumerate(t["plays"]):
        if p["qtr"] == int(q) and p["clock"] == f"{int(mm):02d}:{ss}" and p.get("type") not in (None, "no_play"):
            return i
    sys.exit(f"No play at Q{q} {mm}:{ss}")


def main():
    a = sys.argv[1:]
    if len(a) < 2 or a[0] not in ("bug", "pass", "duel"):
        sys.exit(__doc__)
    t = load()
    plays = t["plays"]
    if a[0] == "duel":
        if a[1] == "--final":
            print(json.dumps(duel_state(t, final=True)))
        elif a[1] == "--upto" and len(a) > 2:
            print(json.dumps(duel_state(t, upto=find(t, a[2]))))
        else:
            sys.exit(__doc__)
        return
    if a[0] == "pass":
        if len(a) < 4 or a[1] != "--qb" or a[2] not in PASSERS or a[3] not in ("--upto", "--final"):
            sys.exit(__doc__)
        if a[3] == "--final":
            print(json.dumps(pass_state(t, a[2], final=True)))
        else:
            print(json.dumps(pass_state(t, a[2], upto=find(t, a[4]))))
        return
    if a[1] == "--kickoff":
        s = bug_state(t, 0)
        s.update(Clock="15:00", Down=0, Distance=0, bGoalToGo=False, Possession="")
    elif a[1] == "--at":
        s = bug_state(t, find(t, a[2]))
    elif a[1] == "--after":
        s = bug_state(t, find(t, a[2]), after=True)
    elif a[1] == "--goal-to-go":
        s = bug_state(t, next(i for i, p in enumerate(plays) if scrimmage(p)[2]))
    elif a[1] == "--final":
        s = bug_state(t, len(plays) - 1, after=True)
        s.update(Quarter="", Clock="", Status="FINAL", Down=0, Distance=0, bGoalToGo=False, Possession="")
    else:
        sys.exit(__doc__)
    print(json.dumps(s))


if __name__ == "__main__":
    main()
