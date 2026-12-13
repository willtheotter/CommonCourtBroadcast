#!/usr/bin/env python3
"""Graphic states for the Classic 2025 NLCS Game 4 (Dodgers 5, Brewers 1: Shohei Ohtani's three home runs and ten
strikeouts), built from data/classics/nlcs_2025_g4.json only.

    scripts/nlcs_g4.py bug --first-pitch | --final
    scripts/nlcs_g4.py spray [--through N]         # UpdateSprayChart: Ohtani's balls in play (through event N)
    scripts/nlcs_g4.py pitches --k N               # UpdatePitchSequence: his Nth strikeout as a pitcher, 1-10
    scripts/nlcs_g4.py card                        # UpdateStatCard: his two-way line
    scripts/nlcs_g4.py lower --opener | --exit | --k10 | --mvp | --first | --run N
    scripts/nlcs_g4.py events                      # every event, numbered

The bug, pitch card and spray chart work exactly as in the 2024 World Series Game 1 (scripts/ws_g1.py: same
rules, same on-air codes, LAN -> LAD; MIL is not remapped). Credits: Retrosheet's notice on the pitch card and
the spray chart; "DATA: RETROSHEET" on the opener; Wikipedia (CC BY-SA 4.0) on the two lower thirds whose fact
isn't in the game's events (the sweep and NLCS MVP; first pitcher with 3 HR and 10 K).
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import team_colors as tc  # noqa: E402
sys.dont_write_bytecode = True
import verify_nlcs_g4 as vn  # noqa: E402
import ws_g1 as w  # noqa: E402

OHTANI = vn.OHTANI
NAME = "Shohei Ohtani"
WIKI_CREDIT = "SOURCE: WIKIPEDIA (CC BY-SA 4.0)"


def load():
    return vn.load()


def ordinal(n):
    return f"{n}{'TH' if 10 <= n % 100 <= 20 else {1: 'ST', 2: 'ND', 3: 'RD'}.get(n % 10, 'TH')}"


def spray_state(t, upto=None, latest=None):
    return w.spray_state(t, batter=NAME, upto=upto, latest=latest)


def run_lower(t, i):
    """A run-scoring play, from its own fields: the batter; what it was (SOLO HOME RUN for a one-run homer), runs,
    and the score with the batting team first."""
    p = t["plays"][i]
    runs = len(p["scored"])
    what = w.result_text(p).split(" · ")[0]
    if p["kind"] == "HR":
        what = {1: "SOLO HOME RUN", 4: "GRAND SLAM"}.get(runs, f"{runs}-RUN HOME RUN")
    bat, other = ("away", "home") if p["half"] == "top" else ("home", "away")
    score = f"{w.on_air(t[bat])} {p[bat + '_after']}, {w.on_air(t[other])} {p[other + '_after']}"
    side = f"{'TOP' if p['half'] == 'top' else 'BOT'} {p['inning']}"
    sub = f"{what} · {side} · {score}" if p["kind"] == "HR" else f"{what} · {runs} RUN{'S' if runs > 1 else ''} · {score}"
    return {"Headline": t["players"][p["batter"]], "Subtitle": sub, "Tag": "REPLAY", "AccentColor": tc.bar(tc.FEATURED["nlcs"])}


def k10_lower(t):
    pit = vn.pitching(t)
    i = pit["strikeouts"][-1]
    p = t["plays"][i]
    return {"Headline": NAME, "Subtitle": f"STRIKEOUT NO. {len(pit['strikeouts'])} · {w.result_text(p)} · "
            f"{'TOP' if p['half'] == 'top' else 'BOT'} {p['inning']}", "Tag": "REPLAY", "AccentColor": tc.bar(tc.FEATURED["nlcs"])}


def exit_lower(t):
    pit = vn.pitching(t)
    return {"Headline": f"{NAME.upper()} · ON THE MOUND", "Subtitle": f"{pit['ip']} IP, {pit['h']} H, {pit['r']} R, "
            f"{pit['bb']} BB, {pit['k']} K", "Tag": "REPLAY", "AccentColor": tc.bar(tc.FEATURED["nlcs"])}


def opener_lower(t):
    return {"Headline": "2025 NLCS GAME 4 · OCT. 17, 2025", "Subtitle": "MIL AT LAD · DODGER STADIUM · DATA: RETROSHEET",
            "Tag": "REPLAY", "AccentColor": tc.bar(tc.FEATURED["nlcs"])}


def mvp_lower(t):
    f = t["facts"]
    assert "four-game sweep" in f["sweep"]["quote"] and "won the NLCS MVP" in f["mvp"]["quote"]
    return {"Headline": "SWEEP 4–0 · OHTANI NLCS MVP", "Subtitle": WIKI_CREDIT, "Tag": "REPLAY", "AccentColor": tc.bar(tc.FEATURED["nlcs"])}


def first_lower(t):
    assert "first pitcher in history" in t["facts"]["first"]["quote"]
    return {"Headline": "FIRST PITCHER WITH 3 HR, 10 K", "Subtitle": WIKI_CREDIT, "Tag": "REPLAY", "AccentColor": tc.bar(tc.FEATURED["nlcs"])}


def card_state(t):
    b, p = vn.batting(t), vn.pitching(t)
    team = w.on_air(t["home"])
    return {"Title": NAME.upper(), "AwayLabel": "AT THE PLATE", "AwaySub": team, "AwayColor": tc.bar(team),
            "HomeLabel": "ON THE MOUND", "HomeSub": team, "HomeColor": tc.bar(team),
            "Stats": [f"H-AB / IP|{b['h']}-{b['ab']}|{p['ip']}", f"HR / K|{b['hr']}|{p['k']}", f"RBI / H|{b['rbi']}|{p['h']}",
                      f"RUNS|{b['r']}|{p['r']}", f"BB|{b['bb']}|{p['bb']}"]}


def main():
    a = sys.argv[1:]
    if not a:
        sys.exit(__doc__)
    t = load()
    arg = a[2] if len(a) > 2 else None
    k, opt = a[0], (a[1] if len(a) > 1 else "")
    if k == "events":
        for i, p in enumerate(t["plays"]):
            print(f"{i:3d} {p['half'][:3]} {p['inning']}  {t['players'][p['batter']]:<20} {t['players'][p['pitcher']]:<18} {p['event']}")
        return
    s = None
    if k == "bug":
        s = w.bug_before(t, 0, pitch=1) if opt == "--first-pitch" else w.bug_after(t, len(t["plays"]) - 1) if opt == "--final" else None
    elif k == "spray":
        s = spray_state(t, upto=int(arg) if opt == "--through" else None, latest=int(arg) if opt == "--through" else None)
    elif k == "pitches" and opt == "--k":
        s = w.pitch_state(t, vn.pitching(t)["strikeouts"][int(arg) - 1])
    elif k == "card":
        s = card_state(t)
    elif k == "lower":
        s = {"--opener": opener_lower, "--exit": exit_lower, "--k10": k10_lower, "--mvp": mvp_lower,
             "--first": first_lower}.get(opt, lambda t: run_lower(t, int(arg)) if opt == "--run" else None)(t)
    if s is None:
        sys.exit(__doc__)
    print(json.dumps(s, ensure_ascii=False))


if __name__ == "__main__":
    main()
