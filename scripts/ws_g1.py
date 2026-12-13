#!/usr/bin/env python3
"""Graphic states for the Classic 2024 World Series Game 1, built from data/classics/ws_2024_g1.json only.

    scripts/ws_g1.py bug --first-pitch                       # UpdateBaseballBug before the first pitch
    scripts/ws_g1.py bug --before "Freddie Freeman"          # ...just before the pitch that decides his plate
                                                             #    appearance (count, outs, runners, score then)
    scripts/ws_g1.py bug --after "Giancarlo Stanton" --inning 6   # ...right after it
    scripts/ws_g1.py bug --final                             # ...final
    scripts/ws_g1.py spray --team LAD                        # UpdateSprayChart: all LAD balls in play
    scripts/ws_g1.py spray --team LAD --batter "Freddie Freeman"  # ...only his
    scripts/ws_g1.py spray --team both --through "Freddie Freeman" --inning 10   # ...up to and including that
                                                             #    plate appearance (it's outlined if in play)
    scripts/ws_g1.py pitches --at "Freddie Freeman" --inning 10   # UpdatePitchSequence: his whole at-bat
    scripts/ws_g1.py pitches --at "Juan Soto" --inning 6 --pitch 3 # ...only the first 3 pitches (no result yet)
    scripts/ws_g1.py events                                  # lists every event, numbered

A player is a full name or a unique part of one; --inning N picks among his plate appearances (the last one
if there are several and no --inning). Team names are the data's codes mapped by data/onair_codes.json
(NYA -> NYY, LAN -> LAD). Stripe colours: data/team_colors.json (scripts/team_colors.py). Every state carries Tag
"REPLAY".

Spray chart spots: Retrosheet gives each ball in play a hit-location zone (Project Scoresheet's diagram: fielder
positions 1-9 and the gaps between them, e.g. 78 = left-centre, with S shallow, D deep, XD extra deep, L near the
line, M toward second base, F foul). ZONES below puts each zone's centre on the chart's generic field as an angle
(degrees from straight-away centre, negative toward the left-field line, +-45 = the foul lines) and a depth
(0 = home plate, 1 = the fence). These are the zones' centres, not measured spots: the chart says so. A home run
(over the fence) is drawn just past the fence. A zone not in the table stops the script; it is never guessed.
A hit (1B, 2B, 3B) recorded in an infield zone but fielded by an outfielder (T7/G5: a ground ball through the
third-base zone, picked up by the left fielder) is drawn in that outfielder's zone instead, so a hit that reached
the outfield isn't drawn in the infield; its zone read-back is then "5>7" (recorded > drawn).

After the third out the bug shows the next half inning (0 outs, nobody on, 0-0): it never shows 3 outs. The
final shows Status "FINAL", or "FINAL/10" for extra innings (the innings played, from the data).
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import team_colors as tc  # noqa: E402
TIMELINE = os.path.join(HERE, "..", "data", "classics", "ws_2024_g1.json")
CODES = os.path.join(HERE, "..", "data", "onair_codes.json")
BALL = set("BIPV")
STRIKE = set("CASMQKTOL")
FOUL = set("FR")


# Zone centres: (angle, depth). Infield and outfield positions, then the gaps.
ZONES = {
    "1": (0, 0.20), "2": (0, 0.03), "3": (36, 0.30), "4": (15, 0.38), "5": (-36, 0.30), "6": (-15, 0.38),
    "7": (-30, 0.75), "8": (0, 0.78), "9": (30, 0.75),
    "13": (20, 0.18), "15": (-20, 0.18), "23": (30, 0.08), "25": (-30, 0.08), "34": (24, 0.37), "56": (-25, 0.37),
    "4M": (6, 0.37), "6M": (-6, 0.37), "78": (-15, 0.78), "89": (15, 0.78),
}
OUTFIELD_DEPTH = {"S": 0.58, "D": 0.88, "XD": 0.97}
INFIELD_STEP = {"S": -0.06, "D": 0.08, "XD": 0.12}
LINE_ANGLE, FOUL_ANGLE, HOME_RUN_DEPTH = 42, 52, 1.06
RESULT = {"S": "1B", "D": "2B", "DGR": "2B", "T": "3B", "HR": "HR", "FC": "FC", "E": "E"}


def zone_spot(zone, result):
    """(angle, depth) for a Retrosheet hit-location zone such as '9D', '7LSF', '4MD'."""
    base = next((k for k in sorted(ZONES, key=len, reverse=True) if zone.startswith(k)), None)
    if base is None:
        sys.exit(f"Hit location {zone!r} isn't in ZONES; refusing to guess a spot")
    angle, depth = ZONES[base]
    rest = zone[len(base):]
    outfield = base[0] in "789"
    tokens = []
    while rest:
        t = next((x for x in ("XD", "D", "S", "L", "F", "M") if rest.startswith(x)), None)
        if t is None:
            sys.exit(f"Hit location {zone!r}: {rest!r} isn't a known modifier; refusing to guess a spot")
        tokens.append(t)
        rest = rest[len(t):]
    for t in tokens:
        if t in OUTFIELD_DEPTH:
            depth = OUTFIELD_DEPTH[t] if outfield else depth + INFIELD_STEP[t]
        elif t == "L":
            angle = LINE_ANGLE if angle > 0 else -LINE_ANGLE
        elif t == "F":
            if angle == 0:
                depth = -0.05  # behind the plate
            else:
                angle = FOUL_ANGLE if angle > 0 else -FOUL_ANGLE
    if result == "HR":
        depth = max(depth, HOME_RUN_DEPTH)
    return angle, round(depth, 3)


def balls_in_play(t, team=None, batter=None, upto=None):
    """[(event index, play)] for balls in play, by the batting team's on-air code and batter, up to event upto."""
    out = []
    for i, p in enumerate(t["plays"]):
        if upto is not None and i > upto:
            break
        if not p["batted"]:
            continue
        side = t["away"] if p["half"] == "top" else t["home"]
        if team and on_air(side) != team:
            continue
        if batter and t["players"][p["batter"]] != batter:
            continue
        out.append((i, p))
    return out


def ball_text(t, i, p):
    """'batter|result|angle|depth|zone|seq' for UpdateSprayChart."""
    result = RESULT.get(p["kind"], "OUT")
    zone = p["batted"]["location"]
    fielder = p["batted"]["fielder"]
    drawn = zone
    if zone and result in ("1B", "2B", "3B") and fielder in (7, 8, 9) and zone[0] not in "789":
        drawn = str(fielder)
        zone = f"{zone}>{fielder}"
    angle, depth = zone_spot(drawn, result) if drawn else ("", "")
    return f"{t['players'][p['batter']]}|{result}|{angle}|{depth}|{zone or ''}|{i + 1}"


POSITION = {1: "P", 2: "C", 3: "1B", 4: "2B", 5: "3B", 6: "SS", 7: "LF", 8: "CF", 9: "RF"}
HIT_WORDS = {"S": "SINGLE", "D": "DOUBLE", "DGR": "GROUND-RULE DOUBLE", "T": "TRIPLE", "HR": "HOME RUN"}
OUT_WORDS = {"G": "GROUNDOUT", "F": "FLYOUT", "L": "LINEOUT", "P": "POPOUT", "BG": "BUNT GROUNDOUT", "BP": "BUNT POPOUT"}


def result_text(p):
    """What the plate appearance ended in, from the event's own fields ('HOME RUN · 4 RUNS SCORE')."""
    kind, b = p["kind"], p["batted"]
    basic = p["event"].split(".")[0]
    mods = basic.split("/")[1:]
    to = f" TO {POSITION[b['fielder']]}" if b and b.get("fielder") in POSITION else ""
    if kind in HIT_WORDS:
        words = HIT_WORDS[kind] + ("" if kind in ("HR", "DGR") else to)
    elif kind == "K":
        last = p["pitches"][-1]["code"] if p["pitches"] else ""
        words = "STRIKEOUT LOOKING" if last == "C" else "STRIKEOUT SWINGING" if last == "S" else "STRIKEOUT"
    elif kind in ("W", "IW", "HP"):
        words = {"W": "WALK", "IW": "INTENTIONAL WALK", "HP": "HIT BY PITCH"}[kind]
    elif kind == "E":
        words = f"REACHES ON ERROR BY {POSITION[int(basic[1])]}"
    elif kind == "FC":
        words = "FIELDER'S CHOICE" + to
    elif kind == "CI":
        words = "CATCHER'S INTERFERENCE"
    else:
        if "GDP" in mods:
            words = "GROUNDS INTO DOUBLE PLAY"
        elif "SF" in mods:
            words = "SAC FLY" + to
        elif "SH" in mods:
            words = "SAC BUNT" + to
        elif "FO" in mods:
            words = "FORCEOUT" + to
        else:
            words = ("FOUL " if "FL" in mods else "") + OUT_WORDS.get(b["trajectory"] if b else "", "OUT") + to
    n = len(p["scored"])
    return words + (f" · {n} RUN SCORES" if n == 1 else f" · {n} RUNS SCORE" if n else "")


def situation_text(t, p):
    """'BOT 10 · 2 OUTS · BASES LOADED · NYY 3, LAD 2', before the event."""
    on = [i + 1 for i, r in enumerate(p["bases_before"]) if r]
    names = {1: "1ST", 2: "2ND", 3: "3RD"}
    bases = ("BASES EMPTY" if not on else "BASES LOADED" if len(on) == 3
             else f"RUNNER ON {names[on[0]]}" if len(on) == 1 else f"RUNNERS ON {names[on[0]]} AND {names[on[1]]}")
    outs = p["outs_before"]
    return (f"{'TOP' if p['half'] == 'top' else 'BOT'} {p['inning']} · {outs} OUT{'' if outs == 1 else 'S'} · {bases} · "
            f"{on_air(t['away'])} {p['away_before']}, {on_air(t['home'])} {p['home_before']}")


def count_of(codes):
    """Balls-strikes after these pitch codes, by the same rules as the pitch card."""
    b = s = 0
    for c in codes:
        if c in BALL:
            b += 1
        elif c in STRIKE:
            s += 1
        elif c in FOUL and s < 2:
            s += 1
    return f"{b}-{s}"


def pa_events(t, i):
    """The events of the plate appearance that event i ends: steals and the like during it, then i."""
    plays = t["plays"]
    j = i
    while j > 0 and not plays[j - 1]["pa_end"] and plays[j - 1]["batter"] == plays[i]["batter"] \
            and (plays[j - 1]["inning"], plays[j - 1]["half"]) == (plays[i]["inning"], plays[i]["half"]):
        j -= 1
    return list(range(j, i + 1))


def pitch_state(t, i, pitches=None):
    """UpdatePitchSequence for event i: its plate appearance's pitches so far (or the first `pitches` of them).
    The situation line is as the plate appearance began (before a steal during it)."""
    p = t["plays"][i]
    codes = [x["code"] for x in p["pitches"]]
    whole = pitches is None or pitches >= len(codes)
    codes = codes if whole else codes[:pitches]
    bat_team = t["away"] if p["half"] == "top" else t["home"]
    pit_team = t["home"] if p["half"] == "top" else t["away"]
    return {
        "Batter": t["players"][p["batter"]], "BatterTeam": on_air(bat_team),
        "Pitcher": t["players"][p["pitcher"]], "PitcherTeam": on_air(pit_team),
        "Situation": situation_text(t, t["plays"][pa_events(t, i)[0]]), "Pitches": codes, "Count": count_of(codes),
        "Result": result_text(p) if whole and p["pa_end"] else "",
        "Credit": t["source"]["credit"],
        # Outs when the plate appearance began (the count tracker's out lights; the result says what happened).
        "Outs": t["plays"][pa_events(t, i)[0]]["outs_before"],
    }


def spray_state(t, team=None, batter=None, upto=None, latest=None):
    balls = balls_in_play(t, team, batter, upto)
    texts = [ball_text(t, i, p) for i, p in balls]
    results = [x.split("|")[1] for x in texts]
    return {
        "Team": team or "", "Batter": batter or "", "Balls": texts,
        "Latest": latest + 1 if latest is not None and any(i == latest for i, _ in balls) else 0,
        "BIP": len(texts), "Singles": results.count("1B"), "Doubles": results.count("2B"),
        "Triples": results.count("3B"), "HomeRuns": results.count("HR"),
        "Credit": t["source"]["credit"],
    }


def load():
    with open(TIMELINE, encoding="utf-8") as f:
        return json.load(f)


def on_air(code):
    with open(CODES, encoding="utf-8") as f:
        return json.load(f)["retrosheet"].get(code, code)


def count_after(pitches):
    """(balls, strikes) after the last pitch listed (each pitch carries the count before it)."""
    if not pitches:
        return 0, 0
    p = pitches[-1]
    b, s = p["balls"], p["strikes"]
    if p["code"] in BALL:
        b += 1
    elif p["code"] in STRIKE or (p["code"] in FOUL and s < 2):
        s += 1
    return min(b, 3), min(s, 2)


def state(t, inning, half, outs, bases, away, home, balls=0, strikes=0, status=""):
    return {
        "AwayName": on_air(t["away"]), "AwayRuns": str(away), "AwayColor": tc.bar(on_air(t["away"])),
        "HomeName": on_air(t["home"]), "HomeRuns": str(home), "HomeColor": tc.bar(on_air(t["home"])),
        "Inning": 0 if status else inning, "Half": "" if status else half, "Status": status,
        "Outs": 0 if status else outs, "Balls": 0 if status else balls, "Strikes": 0 if status else strikes,
        "bOnFirst": bool(bases[0]) and not status, "bOnSecond": bool(bases[1]) and not status,
        "bOnThird": bool(bases[2]) and not status, "Tag": "REPLAY",
    }


def final_status(t):
    n = max(p["inning"] for p in t["plays"])
    return "FINAL" if n == 9 else f"FINAL/{n}"


def bug_before(t, i, pitch=None):
    """Before pitch number `pitch` (1-based) of event i, or before its last pitch."""
    p = t["plays"][i]
    ps = p["pitches"]
    k = len(ps) if pitch is None else pitch
    b, s = (ps[k - 1]["balls"], ps[k - 1]["strikes"]) if ps and k >= 1 else (0, 0)
    return state(t, p["inning"], p["half"], p["outs_before"], p["bases_before"], p["away_before"], p["home_before"], b, s)


def bug_after(t, i):
    """Right after event i: the next half inning after a third out, the final after the last event."""
    plays = t["plays"]
    p = plays[i]
    if i == len(plays) - 1:
        return state(t, 0, "", 0, [None] * 3, p["away_after"], p["home_after"], status=final_status(t))
    if p["outs_after"] == 3:
        n = plays[i + 1]
        return state(t, n["inning"], n["half"], 0, [None] * 3, p["away_after"], p["home_after"])
    b, s = (0, 0) if p["pa_end"] else count_after(p["pitches"])
    return state(t, p["inning"], p["half"], p["outs_after"], p["bases_after"], p["away_after"], p["home_after"], b, s)


def find(t, who, inning=None):
    """Index of the plate appearance (deciding event) of that player, in that inning if given."""
    names = t["players"]
    ids = [pid for pid, n in names.items() if who.lower() in n.lower()]
    if len({names[x] for x in ids}) != 1:
        sys.exit(f"{who!r} matches {sorted({names[x] for x in ids}) or 'nobody'}; give a full name")
    hits = [i for i, p in enumerate(t["plays"]) if p["pa_end"] and p["batter"] in ids
            and (inning is None or p["inning"] == inning)]
    if not hits:
        sys.exit(f"No plate appearance by {names[ids[0]]}" + (f" in inning {inning}" if inning else ""))
    return hits[-1]


def main():
    a = sys.argv[1:]
    t = load()
    if a[:1] == ["events"]:
        for i, p in enumerate(t["plays"]):
            print(f"{i:3d} {p['half'][:3]} {p['inning']:2d}  {p['outs_before']} out  {t['players'][p['batter']]:<22} {p['event']}")
        return
    inning = int(a[a.index("--inning") + 1]) if "--inning" in a else None
    if a[:1] == ["pitches"] and "--at" in a:
        i = find(t, a[a.index("--at") + 1], inning)
        k = int(a[a.index("--pitch") + 1]) if "--pitch" in a else None
        print(json.dumps(pitch_state(t, i, k)))
        return
    if a[:1] == ["spray"]:
        team = a[a.index("--team") + 1] if "--team" in a else "both"
        team = None if team == "both" else team
        batter = a[a.index("--batter") + 1] if "--batter" in a else None
        if batter:
            batter = t["players"][t["plays"][find(t, batter)]["batter"]]
        upto = find(t, a[a.index("--through") + 1], inning) if "--through" in a else None
        print(json.dumps(spray_state(t, team, batter, upto, latest=upto)))
        return
    if len(a) < 2 or a[0] != "bug":
        sys.exit(__doc__)
    if a[1] == "--first-pitch":
        s = bug_before(t, 0, pitch=1)
    elif a[1] == "--final":
        s = bug_after(t, len(t["plays"]) - 1)
    elif a[1] in ("--before", "--after") and len(a) >= 3:
        i = find(t, a[2], inning)
        s = bug_before(t, i) if a[1] == "--before" else bug_after(t, i)
    else:
        sys.exit(__doc__)
    print(json.dumps(s))


if __name__ == "__main__":
    main()
