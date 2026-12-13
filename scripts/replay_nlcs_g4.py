#!/usr/bin/env python3
"""Replay the Classic 2025 NLCS Game 4 (Oct 17, 2025, Dodger Stadium: Dodgers 5, Brewers 1; Shohei Ohtani's three
home runs and ten strikeouts) into the baseball bug, the pitch sequence card, the spray chart, the stat card and
the lower third over Remote Control, then check the ground truth against what the graphics show.

    scripts/replay_nlcs_g4.py --dry-run                 # every update built and checked, nothing sent; run first
    scripts/replay_nlcs_g4.py                           # the whole game, pitch by pitch, 20x (about 9 minutes)
    scripts/replay_nlcs_g4.py --jump --speed 5          # from his 10th strikeout (top 6) to the end
    scripts/replay_nlcs_g4.py --highlights --speed 5 --hold 7   # only his home runs, the 10th K, his exit

Pitch by pitch, as in the 2024 World Series Game 1 replay (docs/WS_G1.md): the bug moves after each pitch. The
pitch sequence card is on air for Ohtani's plate appearances, batting or pitching (so all ten strikeouts are
shown pitch by pitch in a full run); after one of his balls in play his spray chart comes in (his balls so far,
the latest outlined) and stays until his next plate appearance. Other plate appearances clear the pitch card.
Lower thirds, 6 s each (a new one waits for the one on air, and the replay waits with it): every run-scoring play, his 10th strikeout, and his line on the mound when he leaves (top
7). At the end: FINAL, his two-way line on the stat card, then SWEEP 4-0 · OHTANI NLCS MVP and FIRST PITCHER
WITH 3 HR, 10 K, both credited to Wikipedia. --hold adds real seconds on his home runs, the 10th strikeout and
his exit. Pace: the data has no times, so a NOMINAL pace (a pitch every 15 s, 30 s between plate appearances, 2
minutes between half innings), never shown on air.

At the end it reads the graphics back and checks the ground truth (scripts/verify_nlcs_g4.py): LAD 5, MIL 1,
FINAL; the stat card (3-3, 3 HR, 3 RBI, 3 R, 1 BB; 6.0 IP, 10 K, 0 R, 2 H, 3 BB); the spray chart (3 balls, 3 HR,
the 7th-inning one outlined); his home-run lower thirds (solo, in the 1st, 4th and 7th where the run covers
them); the 10th strikeout on the pitch card and its lower third; strikeouts shown on the pitch card (10 in a full
run); the exit line; the Wikipedia facts. Prints PASS or FAIL (exit 0 / 1). Data: Retrosheet (its notice on the
pitch card and the spray chart). Talks to 127.0.0.1:30010 only, calling allowlisted functions.
"""
import argparse
import json
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import pacing  # noqa: E402
sys.dont_write_bytecode = True
import camera_cue  # noqa: E402
import left_panel as lp  # noqa: E402
import team_colors as tc  # noqa: E402
import nlcs_g4 as n  # noqa: E402
import replay_ws_g1 as rw  # noqa: E402  (Remote Control helpers: find_actor, call, read, report)
import verify_nlcs_g4 as vn  # noqa: E402
import ws_g1 as w  # noqa: E402

SPEEDS = pacing.SPEEDS
PITCH_SECONDS, BETWEEN_AT_BATS, BETWEEN_HALVES, BETWEEN_HIGHLIGHTS = 15, 30, 120, 10  # nominal
RESULT_HOLD = 3.0
LOWER_THIRD_SECONDS = pacing.LOWER_THIRD_SECONDS
TRUTH = vn.TRUTH
OHTANI = vn.OHTANI


def is_his(p):
    return OHTANI in (p["batter"], p["pitcher"])


def chosen(t, mode):
    """The plate appearances (their deciding events) to play."""
    plays = t["plays"]
    ends = [i for i, p in enumerate(plays) if p["pa_end"]]
    k10 = vn.pitching(t)["strikeouts"][-1]
    if mode == "jump":
        return [i for i in ends if i >= k10]
    if mode == "highlights":   # his three home runs and the 10th strikeout (his walk is on the stat card)
        return [i for i in ends if (plays[i]["batter"] == OHTANI and plays[i]["kind"] == "HR") or i == k10]
    return ends


def moments(t, mode):
    """[(game seconds, hold, {graphic: state}, card, what, key)]. card: pitch, spray, none or keep."""
    plays = t["plays"]
    pit = vn.pitching(t)
    k10, exit_after = pit["strikeouts"][-1], pit["last_index"]
    out, g, prev, exit_done = [], 0, None, False
    for i in chosen(t, mode):
        group = w.pa_events(t, i)
        first = plays[group[0]]
        half = (first["inning"], first["half"])
        if prev is not None:
            g += BETWEEN_HIGHLIGHTS if mode == "highlights" else BETWEEN_HALVES if half != prev else BETWEEN_AT_BATS
        prev = (plays[i]["inning"], plays[i]["half"])
        his = is_his(plays[i])
        who = t["players"][plays[i]["batter"]]
        side = f"{'TOP' if first['half'] == 'top' else 'BOT'} {first['inning']}"
        st = {"bug": w.bug_before(t, group[0], 1)}
        if his:
            st["pitch"] = w.pitch_state(t, i, 0)
        key = ""
        if not exit_done and group[0] > exit_after:
            st["lt"], key, exit_done = n.exit_lower(t), "exit", True
        out.append((g, 0.0, st, "pitch" if his else "none" if out and out[-1][3] == "pitch" else "keep", f"{side}  {who} up", key))
        nps = len(plays[i]["pitches"])
        for k in range(1, nps + 1):
            g += PITCH_SECONDS
            st, key = {}, ""
            if his:
                st["pitch"] = w.pitch_state(t, i, k)
            what = f"{side}  {who}  pitch {k}: {plays[i]['pitches'][k - 1]['code']}"
            if k == nps:
                st["bug"] = w.bug_after(t, i)
                st["panel"] = lp.ohtani_state(t, i)
                what += f"  -> {w.result_text(plays[i])}"
                if plays[i]["scored"]:
                    st["lt"], key = n.run_lower(t, i), ("hr" if plays[i]["batter"] == OHTANI and plays[i]["kind"] == "HR" else "run")
                if i == k10:
                    st["lt"], key = n.k10_lower(t), "k10"
            else:
                st["bug"] = w.bug_before(t, next(e for e in group if len(plays[e]["pitches"]) >= k + 1), k + 1)
            hold = RESULT_HOLD if k == nps and plays[i]["batted"] and plays[i]["batter"] == OHTANI else 0.0
            out.append((g, hold, st, "keep", what, key))
        if plays[i]["batted"] and plays[i]["batter"] == OHTANI:
            out.append((g, 0.0, {"spray": n.spray_state(t, upto=i, latest=i)}, "spray", f"{side}  spray chart: {who}", ""))
    # The end: FINAL (in highlights the last moment isn't the game's last play).
    out.append((g + BETWEEN_HIGHLIGHTS, 0.0, {"bug": w.bug_after(t, len(plays) - 1)}, "none", "FINAL", "final"))
    return out


def check_payloads(ms, t):
    problems = []
    lts = [m[2]["lt"] for m in ms if "lt" in m[2]] + [n.opener_lower(t), n.mvp_lower(t), n.first_lower(t)]
    for lt in lts:
        if len(lt["Headline"]) > 32 or len(lt["Subtitle"]) > 56:
            problems.append(f"lower third too long: {lt['Headline']!r} / {lt['Subtitle']!r}")
    for _, _, st, _, what, _ in ms:
        pc = st.get("pitch")
        if pc and pc["Count"] != w.count_of(pc["Pitches"]):
            problems.append(f"{what}: pitch card count {pc['Count']}")
    card = n.card_state(t)
    for row in card["Stats"]:
        label, a, b = row.split("|")
        if len(label) > 16 or len(a) > 7 or len(b) > 7:
            problems.append(f"stat card row too long: {row}")
    return problems


def truth_checks(got, mode):
    b, p = TRUTH["batting"], TRUTH["pitching"]
    yield "final LAD (bug)", str(TRUTH["final"]["LAN"]), got["home_runs"]
    yield "final MIL (bug)", str(TRUTH["final"]["MIL"]), got["away_runs"]
    yield "bug status", "FINAL", got["inning_line"]
    want = [f"H-AB / IP|{b['h']}-{b['ab']}|{p['ip']}", f"HR / K|{b['hr']}|{p['k']}", f"RBI / H|{b['rbi']}|{p['h']}",
            f"RUNS|{b['r']}|{p['r']}", f"BB|{b['bb']}|{p['bb']}"]
    yield "two-way line (stat card)", want, got["card_rows"]
    yield "spray chart: his balls in play, all home runs", f"3|0|0|0|{b['hr']}|0", got["sp_counts"]
    yield "spray chart: the 7th-inning homer outlined", "Shohei Ohtani|HR|78XD", got["sp_latest"]
    hrs = got["hr_lts"]
    innings = {"full": b["hr_innings"], "highlights": b["hr_innings"], "jump": [7]}[mode]
    yield "home-run lower thirds: solo, in these innings", [f"SOLO HOME RUN · BOT {x}" for x in innings], \
        [" · ".join(s.split(" · ")[:2]) for s in hrs]
    yield "10th strikeout lower third", "STRIKEOUT NO. 10 · STRIKEOUT SWINGING · TOP 6", got.get("k10_lt")
    yield "  ...pitch card on it: pitcher, result", ("Shohei Ohtani|LAD", "STRIKEOUT SWINGING"), got.get("k10_pc")
    if mode == "full":
        yield "strikeouts by Ohtani shown on the pitch card", p["k"], got["pc_ks"]
    yield "exit lower third: his line on the mound", f"{p['ip']} IP, {p['h']} H, {p['r']} R, {p['bb']} BB, {p['k']} K", got.get("exit_lt")
    yield "sweep and NLCS MVP lower third (Wikipedia credit)", ("SWEEP 4–0 · OHTANI NLCS MVP", n.WIKI_CREDIT), got.get("mvp_lt")
    yield "first pitcher with 3 HR and 10 K (Wikipedia credit)", ("FIRST PITCHER WITH 3 HR, 10 K", n.WIKI_CREDIT), got.get("first_lt")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--speed", type=int, default=20, choices=SPEEDS, help="nominal game seconds per real second (default 20)")
    g = ap.add_mutually_exclusive_group()
    g.add_argument("--jump", action="store_true", help="start at his 10th strikeout (top 6)")
    g.add_argument("--highlights", action="store_true", help="only his home runs, the 10th strikeout and his exit")
    ap.add_argument("--hold", type=float, default=0.0, help="extra real seconds on his home runs, the 10th strikeout and his exit")
    ap.add_argument("--camera", action="store_true", help="slow camera push-in on each key moment (CC Camera Rig)")
    ap.add_argument("--dry-run", action="store_true", help="build and check every update without contacting Unreal")
    args = ap.parse_args()
    mode = "jump" if args.jump else "highlights" if args.highlights else "full"

    t = n.load()
    bad = [what for what, want, got in vn.checks(t) if want != got]
    if bad:
        sys.exit(f"The timeline fails its own ground-truth check ({', '.join(bad)}); run scripts/verify_nlcs_g4.py. Not replaying it.")
    ms = moments(t, mode)
    real = ms[-1][0] / args.speed + sum(m[1] for m in ms) + sum(args.hold for m in ms if m[5] in ("hr", "k10", "exit"))
    print(f"{t['game']}, {t['date']}, {t['site']}: {mode}, {len(ms)} updates, {args.speed}x (nominal pace), about "
          f"{real / 60:.1f} min plus lower thirds" + (" (dry run)" if args.dry_run else ""))
    card = n.card_state(t)
    end_lts = [(n.mvp_lower(t), "mvp"), (n.first_lower(t), "first")]

    if args.dry_run:
        got = {"hr_lts": [], "pc_ks": 0}
        bug = sp = None
        for gs, _, st, _, what, key in ms:
            bug = st.get("bug", bug)
            sp = st.get("spray", sp)
            pc = st.get("pitch")
            if pc and pc["Result"].startswith("STRIKEOUT") and pc["Pitcher"] == n.NAME:
                got["pc_ks"] += 1
            if "lt" in st:
                lt = st["lt"]
                print(f"  {what.split('  ')[0]:>6}  {bug['AwayName']} {bug['AwayRuns']} {bug['HomeName']} {bug['HomeRuns']}  {lt['Headline']} / {lt['Subtitle']}")
                if key == "hr":
                    got["hr_lts"].append(lt["Subtitle"])
                if key == "k10":
                    got["k10_lt"] = lt["Subtitle"]
                    got["k10_pc"] = (f"{pc['Pitcher']}|{pc['PitcherTeam']}", pc["Result"])
                if key == "exit":
                    got["exit_lt"] = lt["Subtitle"]
        for lt, key in end_lts:
            print(f"   FINAL  {lt['Headline']} / {lt['Subtitle']}")
            got[f"{key}_lt"] = (lt["Headline"], lt["Subtitle"])
        latest = next(x for x in sp["Balls"] if int(x.split("|")[5]) == sp["Latest"])
        res = [x.split("|")[1] for x in sp["Balls"]]
        got.update(home_runs=bug["HomeRuns"], away_runs=bug["AwayRuns"], inning_line=bug["Status"], card_rows=card["Stats"],
                   sp_counts=f"{sp['BIP']}|{sp['Singles']}|{sp['Doubles']}|{sp['Triples']}|{sp['HomeRuns']}|"
                             f"{len(res) - sum(r in ('1B', '2B', '3B', 'HR') for r in res)}",
                   sp_latest="|".join(latest.split("|")[i] for i in (0, 1, 4)))
        problems = check_payloads(ms, t)
        print(f"Dry run: {len(ms)} updates, {len(problems)} payload problem(s).")
        for p in problems:
            print("  " + p)
        fails = rw.report(truth_checks(got, mode))
        sys.exit(1 if fails or problems else 0)

    call, read = rw.call, rw.read
    bug_o, pc_o, sp_o, lt_o, card_o, panel_o = (rw.find_actor(c) for c in ("CCBaseballBug", "CCPitchSequence", "CCSprayChart", "CCLowerThird", "CCStatCard", "CCLeftPanel"))
    for o in (bug_o, pc_o, sp_o, lt_o, card_o, panel_o):
        call(o, "SetDataDelayed", {"bDelayed": False})
    for o in (pc_o, sp_o, card_o, panel_o):   # the Dodgers' accent
        call(o, "SetTeamAccent", tc.accent(tc.FEATURED["nlcs"]))
    first_i = chosen(t, mode)[0]
    call(sp_o, "UpdateSprayChart", n.spray_state(t, upto=w.pa_events(t, first_i)[0] - 1))
    call(bug_o, "UpdateBaseballBug", ms[0][2]["bug"])
    call(bug_o, "TakeIn", {})
    call(panel_o, "UpdateLeftPanel", lp.ohtani_state(t, w.pa_events(t, first_i)[0] - 1))   # his HR and K by inning
    call(panel_o, "TakeIn", {})
    got = {"hr_lts": [], "pc_ks": 0}
    lt_off_at = None
    card_on = None

    def lower(lt, extra=0.0):
        nonlocal lt_off_at
        call(lt_o, "UpdateLowerThird", lt)
        call(lt_o, "TakeIn", {})
        lt_off_at = time.monotonic() + LOWER_THIRD_SECONDS + extra
        return read(lt_o, "ShownHeadline"), read(lt_o, "ShownSubtitle")

    def wait_until(due):
        nonlocal lt_off_at
        while True:
            now = time.monotonic()
            if lt_off_at and now >= lt_off_at and not camera_cue.peak_pending():
                call(lt_o, "TakeOut", {})
                lt_off_at = None
            if now >= due:
                return
            time.sleep(min(due - now, max(0.05, lt_off_at - now) if lt_off_at else 0.25, 0.25))

    lower(n.opener_lower(t))
    while lt_off_at:   # a held lower third stays on until its peak check ends
        wait_until(lt_off_at)
        time.sleep(0.05)
    t0, g0, held = time.monotonic(), ms[0][0], 0.0
    try:
        dwell = pacing.Dwell()
        for n_ev, (gs, hold, st, want_card, what, key) in enumerate(ms):
            last_ev = n_ev == len(ms) - 1
            wait_until(t0 + (gs - g0) / args.speed + held)
            held += hold
            if "pitch" in st:
                call(pc_o, "UpdatePitchSequence", st["pitch"])
            if "spray" in st:
                call(sp_o, "UpdateSprayChart", st["spray"])
            if "bug" in st:
                call(bug_o, "UpdateBaseballBug", st["bug"])
            if "panel" in st:
                call(panel_o, "UpdateLeftPanel", st["panel"])
            if want_card in ("pitch", "spray") and want_card != card_on and dwell.swap_ok(last_ev):
                call(pc_o if want_card == "pitch" else sp_o, "TakeIn", {})
                card_on = want_card
                dwell.took()
            elif want_card == "none" and card_on and dwell.swap_ok(last_ev):
                call(pc_o if card_on == "pitch" else sp_o, "TakeOut", {})
                card_on = None
            pc = st.get("pitch")
            if pc and pc["Result"].startswith("STRIKEOUT") and pc["Pitcher"] == n.NAME:
                got["pc_ks"] += read(pc_o, "ShownResult").startswith("STRIKEOUT")
            if "lt" in st and lt_off_at:
                # The one on air keeps its full time; the replay waits with it.
                before = time.monotonic()
                while lt_off_at:   # a held lower third stays on until its peak check ends
                    wait_until(lt_off_at)
                    time.sleep(0.05)
                held += time.monotonic() - before
            if "lt" in st:
                extra = args.hold if key in ("hr", "k10", "exit") else 0.0
                h, s = lower(st["lt"], extra)
                if args.camera and key in ("hr", "k10", "exit"):
                    camera_cue.push(lt_o)
                held += extra
                if key == "hr":
                    got["hr_lts"].append(s)
                if key == "k10":
                    got["k10_lt"] = s
                    got["k10_pc"] = (read(pc_o, "ShownPitcher"), read(pc_o, "ShownResult"))
                if key == "exit":
                    got["exit_lt"] = s
                print(f"    lower third: {h} / {s}", flush=True)
            print(f"{gs / 60:6.1f}'  {what}", flush=True)
    except KeyboardInterrupt:
        print("\nStopped; the graphics keep what they show.")
        return

    if lt_off_at:
        while lt_off_at:   # a held lower third stays on until its peak check ends
            wait_until(lt_off_at)
            time.sleep(0.05)
    if card_on:
        call(pc_o if card_on == "pitch" else sp_o, "TakeOut", {})
    got.update(sp_counts=read(sp_o, "ShownCounts"), sp_latest=read(sp_o, "ShownLatestBall"))
    call(card_o, "UpdateStatCard", card)
    call(card_o, "TakeIn", {})
    for lt, key in end_lts:
        got[f"{key}_lt"] = lower(lt)
        print(f"    lower third: {got[key + '_lt'][0]} / {got[key + '_lt'][1]}", flush=True)
        while lt_off_at:   # a held lower third stays on until its peak check ends
            wait_until(lt_off_at)
            time.sleep(0.05)
    got.update(home_runs=read(bug_o, "ShownHomeRuns"), away_runs=read(bug_o, "ShownAwayRuns"),
               inning_line=read(bug_o, "ShownInningLine"), card_rows=json.loads(read(card_o, "ShownStats")))
    print("Ground truth, read back from the graphics:")
    sys.exit(1 if rw.report(truth_checks(got, mode)) else 0)


if __name__ == "__main__":
    main()
