#!/usr/bin/env python3
"""Replay the Classic Super Bowl LI (Feb 5, 2017, NRG Stadium: Patriots 34, Falcons 28 in overtime) into the
football bug, Brady's pass chart, the QB line card (QB duel), the stat card and lower thirds over Remote Control,
then check every ground-truth number against what the graphics show.

    scripts/replay_sb51.py --dry-run          # every update built and checked, nothing sent; run this first
    scripts/replay_sb51.py                    # the whole game at 20x (about 4 minutes)
    scripts/replay_sb51.py --jump --speed 5 --hold 7    # from 2 minutes before the tying two-point catch, through OT

Each play is sent at its snap: the bug moves to that snap (score after the play before, down & distance,
possession), and the play before's result reaches the QB line card and the pass chart. The card slot holds one
graphic: Brady's pass chart (attempts by zone) while New England has the ball, the QB line card (Brady and Ryan)
otherwise. Lower thirds, each on air at least 6 s (the replay waits for them): the opener, every touchdown (after
its try, so the score includes it), both successful two-point conversions, and DOWN 28–3 after the extra point
that made it 28-3. --hold adds real seconds on DOWN 28–3, the tying two-point catch and the OT touchdown.
After the last play: FINAL/OT, then James White's line on the stat card (receiving and rushing) with the
lower thirds 31 STRAIGHT POINTS, JAMES WHITE · 3 TD and FIRST SUPER BOWL DECIDED IN OT.

At the end it reads the graphics back and checks the ground truth (scripts/verify_sb51.py): final score and
FINAL/OT from the bug, both QB lines from the card, Brady's line from the pass chart, White's line from the stat
card, 28-3 with 8:31 left in the 3rd and the 28-28 tie at 0:57 from the bug when their lower thirds were up, the
final 31 points, and the OT touchdown. Prints PASS or FAIL (exit 0 / 1). Data: nflverse play-by-play, CC BY 4.0
(credit on the pass chart, the card and lower thirds); the overtime fact from Wikipedia, CC BY-SA 4.0 (credit on
its lower third). Talks to 127.0.0.1:30010 only, calling allowlisted functions.
"""
import argparse
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import pacing  # noqa: E402
sys.dont_write_bytecode = True
import rams_chiefs as rc  # noqa: E402
import replay_rams_chiefs as rrc  # noqa: E402  (Remote Control helpers: put, find_actor, call, read)
import camera_cue  # noqa: E402
import left_panel as lp  # noqa: E402
import team_colors as tc  # noqa: E402
import sb51  # noqa: E402
import verify_sb51 as vs  # noqa: E402

SPEEDS = pacing.SPEEDS
LOWER_THIRD_SECONDS = pacing.LOWER_THIRD_SECONDS
TRUTH = vs.TRUTH


def game_time(p):
    m, s = p["clock"].split(":")
    return (p["qtr"] - 1) * 900 + 900 - (int(m) * 60 + int(s))


def is_try(p):
    x = p.get("pass") or p.get("rush") or {}
    return p.get("type") == "extra_point" or bool(x.get("two_point"))


def events(t, start):
    """(play index, game time, bug state, duel or None, pass or None, [(lower third, key moment name or "")], card)."""
    plays = t["plays"]
    deficit = vs.deficit_index(plays)
    tie = vs.tie_index(plays)
    out = []
    for i in range(start, len(plays)):
        p = plays[i]
        prev = plays[i - 1] if i > 0 else None
        duel = pas = None
        lts = []
        if prev and (prev.get("pass") or prev.get("rush")):
            duel = sb51.duel_state(t, upto=i - 1)
            if prev.get("pass") and prev["pass"]["passer"] == sb51.BRADY:
                pas = sb51.pass_state(t, upto=i - 1)
        if prev and i - 1 >= start:
            # A touchdown's lower third comes after its try (unless the try is the next play: then after that).
            j = i - 1
            if "td" in prev and not is_try(p):
                lts.append((sb51.td_lower(t, j), "ot" if prev["qtr"] == 5 else ""))
            if is_try(prev) and j > 0 and "td" in plays[j - 1] and j - 1 >= start:
                lts.append((sb51.td_lower(t, j - 1), ""))
            x = prev.get("pass") or prev.get("rush") or {}
            if x.get("two_point") and x.get("two_point_good"):
                lts.append((sb51.two_lower(t, j), "tie" if j == tie else ""))
            if j == deficit:
                lts.append((sb51.deficit_lower(t), "deficit"))
        team = p.get("posteam")
        card = "pass" if team == t["away"] else "duel"
        out.append((i, game_time(p), sb51.bug_state(t, i), duel, pas, lts, card))
    # The data's last row is the end of the game: White's OT touchdown gets its lower third there.
    return out


def jump_start(t):
    """Two minutes of game time before the tying two-point catch."""
    plays = t["plays"]
    k = vs.tie_index(plays)
    return next(i for i, p in enumerate(plays) if game_time(plays[k]) - game_time(p) <= 120)


def final_sequence(t):
    """After the last play: (bug, duel counted from the timeline, pass chart, [(lower third, key)])."""
    last = len(t["plays"]) - 1
    return (sb51.final_bug(t), sb51.duel_state(t, upto=last), sb51.pass_state(t, upto=last),
            [(sb51.comeback_lower(t), "comeback"), (sb51.white_lower(t), "white"),
             (sb51.overtime_lower(t), "overtime")])


def check_payloads(ev, fin):
    problems = []
    lts = [lt for e in ev for lt, _ in e[5]] + [lt for lt, _ in fin[3]] + [sb51.opener_lower(sb51.load())]
    for i, _, bug, _, pas, _, _ in ev:
        if not (0 <= bug["Down"] <= 4) or (bug["Down"] and not bug["bGoalToGo"] and not 1 <= bug["Distance"] <= 99):
            problems.append(f"play {i}: bug down/distance {bug['Down']} & {bug['Distance']}")
        if pas and len(pas["Attempts"]) != int(pas["CmpAtt"].split("-")[1]):
            problems.append(f"play {i}: pass chart has {len(pas['Attempts'])} attempts for {pas['CmpAtt']}")
    for lt in lts:
        if len(lt["Headline"]) > 32 or len(lt["Subtitle"]) > 56:
            problems.append(f"lower third too long: {lt['Headline']!r} / {lt['Subtitle']!r}")
    return problems


def truth_checks(got):
    q = TRUTH["qb"]
    b, r = q[sb51.BRADY], q[sb51.RYAN]
    yield "final NE (bug)", str(TRUTH["final"]["NE"]), got["away_score"]
    yield "final ATL (bug)", str(TRUTH["final"]["ATL"]), got["home_score"]
    yield "bug status: decided in overtime", "FINAL/OT", got["clock_line"]
    yield "Brady line (QB line card)", f"{b['cmp']}/{b['att']}|{b['yds']}|{b['td']}|{b['int']}", got["away_line"]
    yield "Ryan line (QB line card)", f"{r['cmp']}/{r['att']}|{r['yds']}|{r['td']}|{r['int']}", got["home_line"]
    yield "Brady line (pass chart)", f"{b['cmp']}/{b['att']}|{b['yds']}|{b['td']}|{b['int']}", got["pass_totals"]
    w = TRUTH["white"]
    rows = {s.split("|")[0]: s.split("|")[1:] for s in got["white_rows"]}
    yield "White catches (stat card)", str(w["rec"]), rows.get("REC / CAR", ["?"])[0]
    yield "White receiving yards (stat card)", str(w["rec_yds"]), rows.get("YARDS", ["?"])[0]
    yield "White touchdowns, receiving + rushing (stat card)", w["td"], sum(int(x) for x in rows.get("TD", ["0", "0"]))
    ot = got.get("ot")
    yield "OT touchdown lower third: James White, 2-yd run", True, bool(ot) and ot["headline"] == "James White" and ot["subtitle"].startswith(f"OT {w['ot_td_yards']}-yd TD run")
    tie = got.get("tie")
    yield "tying 2-pt catch lower third (Amendola)", True, bool(tie)
    if tie:
        yield "  ...bug when it's up: 4TH 0:57, 28-28", ("4TH 0:57", "28", "28"), (tie["clock_line"], tie["away_score"], tie["home_score"])
    d = got.get("deficit")
    if got["full"]:
        yield "DOWN 28-3 lower third", True, bool(d)
    if d:
        yield "  ...bug when it's up: 3RD 8:31, NE 3, ATL 28", ("3RD 8:31", "3", "28"), (d["clock_line"], d["away_score"], d["home_score"])
        yield "NE scored the final 31 (bug, from 28-3 to FINAL)", (TRUTH["unanswered"], 0), \
            (int(got["away_score"]) - int(d["away_score"]), int(got["home_score"]) - int(d["home_score"]))
    yield "first Super Bowl decided in OT lower third (Wikipedia credit)", True, got.get("overtime_fact", False)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--speed", type=int, default=20, choices=SPEEDS, help="game seconds per real second (default 20; the demo uses 3)")
    ap.add_argument("--jump", action="store_true", help="start two minutes of game time before the tying two-point catch")
    ap.add_argument("--hold", type=float, default=0.0, help="extra real seconds on DOWN 28-3, the tie and the OT touchdown")
    ap.add_argument("--camera", action="store_true", help="slow camera push-in on each key moment (CC Camera Rig)")
    ap.add_argument("--dry-run", action="store_true", help="build and check every update without contacting Unreal")
    args = ap.parse_args()

    t = sb51.load()
    bad = [what for what, want, got in vs.checks(t) if want != got]
    if bad:
        sys.exit(f"The timeline fails its own ground-truth check ({', '.join(bad)}); run scripts/verify_sb51.py. Not replaying it.")
    start = jump_start(t) if args.jump else 0
    ev = events(t, start)
    fin = final_sequence(t)
    print(f"{t['title']}, {t['date']}, {t['venue']}: {len(ev)} plays from Q{t['plays'][start]['qtr']} "
          f"{t['plays'][start]['clock']}, {args.speed}x" + (" (dry run)" if args.dry_run else ""))

    if args.dry_run:
        got = {"full": start == 0}
        for i, _, bug, _, _, lts, _ in ev:
            for lt, key in lts:
                print(f"  Q{t['plays'][i]['qtr']} {bug['Clock']:>5}  {bug['AwayName']} {bug['AwayScore']:>2} {bug['HomeName']} {bug['HomeScore']:>2}  "
                      f"{lt['Headline']} / {lt['Subtitle']}")
                if key in ("deficit", "tie"):
                    got[key] = {"clock_line": f"{bug['Quarter']} {bug['Clock']}", "away_score": bug["AwayScore"], "home_score": bug["HomeScore"]}
                if key == "ot":
                    got["ot"] = {"headline": lt["Headline"], "subtitle": lt["Subtitle"]}
        fbug, fduel, fpass, flts = fin
        for lt, key in flts:
            print(f"  FINAL/OT  {lt['Headline']} / {lt['Subtitle']}")
            if key == "ot":
                got["ot"] = {"headline": lt["Headline"], "subtitle": lt["Subtitle"]}
            if key == "overtime":
                got["overtime_fact"] = "CC BY-SA" in lt["Subtitle"]
        got.update(away_score=fbug["AwayScore"], home_score=fbug["HomeScore"], clock_line=fbug["Status"],
                   away_line=f"{fduel['AwayCmpAtt'].replace('-', '/')}|{fduel['AwayYards']}|{fduel['AwayTD']}|{fduel['AwayINT']}",
                   home_line=f"{fduel['HomeCmpAtt'].replace('-', '/')}|{fduel['HomeYards']}|{fduel['HomeTD']}|{fduel['HomeINT']}",
                   pass_totals=f"{fpass['CmpAtt'].replace('-', '/')}|{fpass['Yards']}|{fpass['TD']}|{fpass['INT']}",
                   white_rows=sb51.white_card(t)["Stats"])
        problems = check_payloads(ev, fin)
        print(f"Dry run: {len(ev)} plays, {sum(len(e[5]) for e in ev) + len(fin[3]) + 1} lower thirds, {len(problems)} payload problem(s).")
        for p in problems:
            print("  " + p)
        fails = rrc.report(truth_checks(got))
        sys.exit(1 if fails or problems else 0)

    call, read = rrc.call, rrc.read
    bug_o, duel_o, pass_o, lt_o, card_o, panel_o = (rrc.find_actor(c) for c in ("CCFootballBug", "CCQBDuel", "CCPassChart", "CCLowerThird", "CCStatCard", "CCLeftPanel"))
    for o in (bug_o, duel_o, pass_o, lt_o, card_o, panel_o):
        call(o, "SetDataDelayed", {"bDelayed": False})
    for o in (duel_o, pass_o, card_o, panel_o):   # New England's accent
        call(o, "SetTeamAccent", tc.accent(tc.FEATURED["sb51"]))
    first = ev[0][0]
    call(bug_o, "UpdateFootballBug", ev[0][2])
    call(duel_o, "UpdateQBDuel", sb51.duel_state(t, upto=first - 1))
    call(pass_o, "UpdatePassChart", sb51.pass_state(t, upto=first - 1))
    call(bug_o, "TakeIn", {})
    panel = lp.sb51_state(t, first - 1)   # the comeback from 28-3, a row for each New England score
    call(panel_o, "UpdateLeftPanel", panel)
    call(panel_o, "TakeIn", {})
    got = {"full": start == 0}
    queue = []          # lower thirds waiting: (state, key)
    lt_until = 0.0      # the one on air stays until then
    card = None

    def show_lower(lt, key, extra=0.0):
        nonlocal lt_until
        call(lt_o, "UpdateLowerThird", lt)
        call(lt_o, "TakeIn", {})
        if args.camera and key in ("deficit", "tie", "ot"):
            camera_cue.push(lt_o)   # the focus must be on air
        lt_until = time.monotonic() + LOWER_THIRD_SECONDS + extra
        shown = {"headline": read(lt_o, "ShownHeadline"), "subtitle": read(lt_o, "ShownSubtitle")}
        if key in ("deficit", "tie"):
            got[key] = {"clock_line": read(bug_o, "ShownClockLine"), "away_score": read(bug_o, "ShownAwayScore"),
                        "home_score": read(bug_o, "ShownHomeScore")}
        if key == "ot":
            got["ot"] = shown
        if key == "overtime":
            got["overtime_fact"] = "CC BY-SA" in shown["subtitle"]
        print(f"    lower third: {shown['headline']} / {shown['subtitle']}", flush=True)

    def drain():
        """Shows queued lower thirds one after another, each for its time; returns the real seconds spent."""
        spent = 0.0
        while queue or time.monotonic() < lt_until or camera_cue.peak_pending():
            now = time.monotonic()
            if now < lt_until or camera_cue.peak_pending():
                step = min(0.25, max(0.05, lt_until - now))
                time.sleep(step)
                spent += step
                continue
            lt, key = queue.pop(0)
            show_lower(lt, key, args.hold if key in ("deficit", "tie", "ot") else 0.0)
        return spent

    show_lower(sb51.opener_lower(t), "opener")
    t0 = time.monotonic()
    g0 = ev[0][1]
    paused = drain()
    try:
        dwell = pacing.Dwell()
        for n_ev, (i, g, bug, duel, pas, lts, want_card) in enumerate(ev):
            due = t0 + (g - g0) / args.speed + paused
            while time.monotonic() < due:
                time.sleep(min(0.25, due - time.monotonic()))
            if duel:
                call(duel_o, "UpdateQBDuel", duel)
            if pas:
                call(pass_o, "UpdatePassChart", pas)
            call(bug_o, "UpdateFootballBug", bug)
            if lp.sb51_state(t, i) != panel:
                panel = lp.sb51_state(t, i)
                call(panel_o, "UpdateLeftPanel", panel)
            if want_card != card and dwell.swap_ok(last=n_ev == len(ev) - 1):
                call(pass_o if want_card == "pass" else duel_o, "TakeIn", {})
                card = want_card
                dwell.took()
            p = t["plays"][i]
            print(f"Q{p['qtr']} {bug['Clock']:>5}  {bug['AwayName']} {bug['AwayScore']:>2}  {bug['HomeName']} {bug['HomeScore']:>2}  {p.get('type') or '-'}", flush=True)
            if lts:
                queue.extend(lts)
                paused += drain()
            elif time.monotonic() >= lt_until and lt_until and not camera_cue.peak_pending():
                call(lt_o, "TakeOut", {})
                lt_until = 0.0
    except KeyboardInterrupt:
        print("\nStopped; the graphics keep what they show.")
        return

    fbug, fduel, fpass, flts = fin
    call(duel_o, "UpdateQBDuel", fduel)
    call(pass_o, "UpdatePassChart", fpass)
    drain()
    call(bug_o, "UpdateFootballBug", fbug)
    got.update(away_line=read(duel_o, "ShownAwayLine"), home_line=read(duel_o, "ShownHomeLine"), pass_totals=read(pass_o, "ShownTotals"))
    call(card_o, "UpdateStatCard", sb51.white_card(t))
    call(card_o, "TakeIn", {})
    queue.extend(flts)
    drain()
    call(lt_o, "TakeOut", {})
    got.update(away_score=read(bug_o, "ShownAwayScore"), home_score=read(bug_o, "ShownHomeScore"),
               clock_line=read(bug_o, "ShownClockLine"))
    import json as _json
    got["white_rows"] = _json.loads(read(card_o, "ShownStats"))
    print("Ground truth, read back from the graphics:")
    sys.exit(1 if rrc.report(truth_checks(got)) else 0)


if __name__ == "__main__":
    main()
