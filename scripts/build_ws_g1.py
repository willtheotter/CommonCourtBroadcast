#!/usr/bin/env python3
"""Build the processed timeline for the Classic 2024 World Series Game 1 (Fri Oct 25, 2024, Dodger Stadium).

    scripts/build_ws_g1.py 2024post.zip

Input: Retrosheet's 2024 post-season event files (https://www.retrosheet.org/events/2024post.zip), downloaded
by hand to somewhere outside this repo; raw files are never committed. Only the member 2024WS.EVE is read, in
place, from the zip. Output: data/classics/ws_2024_g1.json, only game LAN202410250 and only the fields the
graphics use, with Retrosheet's notice, the retrieval date and the SHA-256 of the zip and of 2024WS.EVE.

The event file records results, not measurements: per pitch only what happened (ball, called strike, foul...),
no speed, type or location; per batted ball a trajectory and a fielding zone (e.g. F9D: fly ball, deep right),
no coordinates, exit speed or distance. Nothing is added that the file doesn't say.

The game state (outs, runners, score, count) is replayed from the events, and the build refuses to write if
anything doesn't add up: a runner moved from an empty base, two runners on one base, a half inning not ending
on three outs (except the walk-off), a batter out of turn, or a pitch sequence that doesn't reach the count the
file records. Then run scripts/verify_ws_g1.py for the ground truth.
"""
import csv
import hashlib
import json
import os
import re
import sys
import zipfile

GAME_ID = "LAN202410250"
MEMBER = "2024WS.EVE"
ZIP_URL = "https://www.retrosheet.org/events/2024post.zip"
RETRIEVED = "2026-12-12"
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "data", "classics", "ws_2024_g1.json")
NOTICE = ('The information used here was obtained free of charge from and is copyrighted by Retrosheet. '
          'Interested parties may contact Retrosheet at "www.retrosheet.org".')

# Pitch codes (Retrosheet event file spec). Count effect: ball, strike, foul (a strike until two), bunt foul
# (always a strike), or none (ends the plate appearance or isn't counted).
PITCH = {
    "B": ("ball", "ball"), "I": ("intentional ball", "ball"), "P": ("pitchout", "ball"),
    "V": ("automatic ball", "ball"), "H": ("hit by pitch", None),
    "C": ("called strike", "strike"), "A": ("automatic strike", "strike"), "S": ("swinging strike", "strike"),
    "M": ("missed bunt attempt", "strike"), "Q": ("swinging strike on pitchout", "strike"),
    "K": ("strike", "strike"), "T": ("foul tip", "strike"), "O": ("foul tip on bunt", "strike"),
    "F": ("foul", "foul"), "R": ("foul on pitchout", "foul"), "L": ("foul bunt", "strike"),
    "X": ("in play", None), "Y": ("in play on pitchout", None), "U": ("unknown", None),
}
NOT_PITCHES = set(".>+*123N")
HITS = {"S": "single", "D": "double", "T": "triple", "DGR": "ground-rule double", "HR": "home run", "H": "home run"}
RUNNER_ONLY = ("SB", "CS", "POCS", "PO", "WP", "PB", "BK", "DI", "OA", "FLE", "NP")
BASE = {"1": 1, "2": 2, "3": 3, "H": 4, "B": 0}


class Bad(Exception):
    pass


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def pitches_of(seq):
    """[(code, result, effect)] for every pitch in a Retrosheet pitch string."""
    out = []
    for ch in seq:
        if ch in NOT_PITCHES:
            continue
        if ch not in PITCH:
            raise Bad(f"unknown pitch code {ch!r} in {seq!r}")
        out.append((ch, *PITCH[ch]))
    return out


def with_counts(pitches):
    """Each pitch with the count before it."""
    b = s = 0
    out = []
    for n, (code, result, effect) in enumerate(pitches, 1):
        out.append({"n": n, "code": code, "result": result, "balls": b, "strikes": s})
        if effect == "ball":
            b += 1
        elif effect == "strike":
            s += 1
        elif effect == "foul" and s < 2:
            s += 1
    return out


def batted(play, mods):
    """Trajectory, zone and how hard it was hit, from the modifiers (e.g. L8XD+: line drive, extra deep
    centre, hit hard), and the first fielder in the play."""
    traj = loc = hard = None
    for m in mods:
        g = re.fullmatch(r"(?:(BG|BP|BL|BF|G|L|F|P)(\d{1,2}[A-Z]*)?|(\d{1,2}[A-Z]*))([+-]?)", m)
        if g:
            traj, loc = g.group(1), g.group(2) or g.group(3)
            hard = {"+": "hard", "-": "soft"}.get(g.group(4))
            break
    f = re.search(r"\d", play)
    return {"trajectory": traj, "location": loc, "contact": hard, "fielder": int(f.group()) if f else None}


def parse(ev):
    """Split one event into what it does: (kind, batter destination or None, runner moves, outs list, mods)."""
    basic, _, adv = ev.partition(".")
    parts = basic.split("/")
    play, mods = parts[0], parts[1:]
    moves = {}  # source base (0 = batter) -> destination (1-4) or "out"
    batter = None  # None: the batter is still up
    kind = None

    def runner_play(p):
        for one in p.split(";"):
            m = re.fullmatch(r"SB([23H])", one)
            if m:
                moves[BASE[m.group(1)] - 1] = BASE[m.group(1)]
                continue
            m = re.fullmatch(r"(POCS|CS)([23H])\(([^)]*)\)", one)
            if m:
                src = BASE[m.group(2)] - 1
                moves[src] = BASE[m.group(2)] if "E" in m.group(3) else "out"
                continue
            m = re.fullmatch(r"PO([123])\(([^)]*)\)", one)
            if m:
                if "E" not in m.group(2):
                    moves[int(m.group(1))] = "out"
                continue
            if re.fullmatch(r"WP|PB|BK|DI|OA|FLE\d?|NP", one):
                continue
            raise Bad(f"runner event {one!r} not understood in {ev!r}")

    head, plus, extra = play.partition("+")
    if re.fullmatch(r"(SB|CS|POCS|PO|WP|PB|BK|DI|OA|FLE|NP).*", play):
        kind = re.match(r"POCS|SB|CS|PO|WP|PB|BK|DI|OA|FLE|NP", play).group()
        runner_play(play)
    elif re.fullmatch(r"HR\d*|H\d*", play):
        kind, batter = "HR", 4
    elif re.fullmatch(r"DGR\d*", play):
        kind, batter = "DGR", 2
    elif re.fullmatch(r"[SDT]\d*", play):
        kind, batter = play[0], {"S": 1, "D": 2, "T": 3}[play[0]]
    elif re.fullmatch(r"(W|IW|I|HP|K\d*)", head):
        kind = {"I": "IW"}.get(head, re.match(r"IW|W|HP|K", head).group())
        batter = "out" if kind == "K" else 1
        if plus:
            runner_play(extra)
    elif re.fullmatch(r"E\d", play):
        kind, batter = "E", 1
    elif re.fullmatch(r"FC\d?", play):
        kind, batter = "FC", 1
    elif play == "C":
        kind, batter = "CI", 1
    elif re.fullmatch(r"(\d+(\([B123]\))?)+", play):
        kind = "OUT"
        tokens = re.findall(r"(\d+)(?:\(([B123])\))?", play)
        out = [r for _, r in tokens if r]
        batter = "out" if not tokens[-1][1] or "B" in out else 1
        for r in out:
            if r != "B":
                moves[BASE[r]] = "out"
    else:
        raise Bad(f"event {ev!r} not understood")

    explicit = {}
    for one in filter(None, adv.split(";")):
        m = re.fullmatch(r"([B123])([-X])([123H])((?:\([^)]*\))*)", one)
        if not m:
            raise Bad(f"advance {one!r} not understood in {ev!r}")
        src, dest = BASE[m.group(1)], BASE[m.group(3)]
        safe = m.group(2) == "-" or "E" in m.group(4)
        explicit[src] = dest if safe else "out"
    return kind, batter, moves, explicit, mods, play


def build(zpath, game_id=GAME_ID, member=MEMBER, zip_url=ZIP_URL, out_path=OUT, season_name="2024 post-season",
          retrieved=RETRIEVED):
    """Replays one game from a Retrosheet event-file zip and writes its timeline; shared with build_nlcs_g4.py."""
    GAME_ID, MEMBER, ZIP_URL, OUT, RETRIEVED = game_id, member, zip_url, out_path, retrieved  # noqa: N806
    zbytes = open(zpath, "rb").read()
    with zipfile.ZipFile(zpath) as z:
        eve = z.read(MEMBER)
    lines, keep, ids = [], False, []
    for raw in eve.decode("latin-1").splitlines():
        if raw.startswith("id,"):
            ids.append(raw.strip()[3:])
            keep = raw.strip() == f"id,{GAME_ID}"
        elif keep:
            lines.append(raw.strip())
    if not lines:
        sys.exit(f"{GAME_ID} not found in {MEMBER}")
    # The game's number in its series: the member file holds one series; ids end in date (YYYYMMDD) and the
    # game-of-the-day digit, so their order by that is the order played.
    series_game = 1 + sum(1 for i in ids if i[3:] < GAME_ID[3:])

    info, names = {}, {}
    lineup = {0: {}, 1: {}}  # side -> batting order -> player
    pitcher = {}
    nxt = {0: 1, 1: 1}  # next batting-order slot up
    plays = []
    half = None
    outs, bases, score = 0, {1: None, 2: None, 3: None}, [0, 0]
    pa_lines = []  # play lines of the plate appearance in progress
    try:
        for ln in lines:
            f = next(csv.reader([ln]))
            if f[0] == "info":
                info[f[1]] = f[2] if len(f) > 2 else ""
            elif f[0] in ("start", "sub"):
                pid, name, side, order, pos = f[1], f[2], int(f[3]), int(f[4]), int(f[5])
                names[pid] = name
                if order:
                    old = lineup[side].get(order)
                    lineup[side][order] = pid
                    if pos == 12 and old:  # pinch runner takes the base
                        for b in bases:
                            if bases[b] == old:
                                bases[b] = pid
                if pos == 1:
                    pitcher[side] = pid
            elif f[0] == "radj":
                bases[int(f[2])] = f[1]
            elif f[0] == "play":
                inning, side, bat, count, seq, ev = int(f[1]), int(f[2]), f[3], f[4], f[5], ",".join(f[6:])
                if (inning, side) != half:
                    if half is not None and outs != 3:
                        raise Bad(f"inning {half[0]} {'top' if half[1] == 0 else 'bottom'} ended with {outs} outs")
                    half, outs, bases = (inning, side), 0, {1: None, 2: None, 3: None}
                if ev == "NP":
                    continue
                kind, batter_dest, moves, explicit, mods, play = parse(ev)
                if lineup[side].get(nxt[side]) != bat:
                    raise Bad(f"{bat} batting out of turn (slot {nxt[side]} is {lineup[side].get(nxt[side])})")
                pa_end = batter_dest is not None
                ps = pitches_of(seq)
                counted = with_counts(ps)
                if pa_end and ps and count != "??":
                    want = (int(count[0]), int(count[1]))
                    got = (counted[-1]["balls"], counted[-1]["strikes"])
                    if want != got:
                        raise Bad(f"{ev!r} by {bat}: pitches {seq!r} reach {got[0]}-{got[1]}, file says {count}")

                # Forced runners on a walk, hit batter or interference, unless the file moves them itself.
                if kind in ("W", "IW", "HP", "CI"):
                    b = 1
                    while b <= 3 and bases[b] and b not in explicit and b not in moves:
                        moves[b] = b + 1
                        b += 1
                moves.update({k: v for k, v in explicit.items() if k != 0})
                if 0 in explicit:
                    batter_dest = explicit[0]
                for src in moves:
                    if not bases.get(src):
                        raise Bad(f"{ev!r}: no runner on {src}")
                before = dict(bases)
                new, scored, out_n = {1: None, 2: None, 3: None}, [], 0
                for src in (3, 2, 1):
                    r = before[src]
                    if not r:
                        continue
                    dest = moves.get(src, src)
                    if dest == "out":
                        out_n += 1
                    elif dest == 4:
                        scored.append(r)
                    else:
                        if dest < src or new[dest]:
                            raise Bad(f"{ev!r}: runner {r} to {dest} not possible")
                        new[dest] = r
                if batter_dest == "out":
                    out_n += 1
                elif batter_dest == 4:
                    scored.append(bat)
                elif batter_dest:
                    if new[batter_dest]:
                        raise Bad(f"{ev!r}: batter to occupied base {batter_dest}")
                    new[batter_dest] = bat
                if outs + out_n > 3:
                    raise Bad(f"{ev!r}: {outs + out_n} outs")
                score_before = list(score)
                score[side] += len(scored)
                ball = None
                if pa_end and ps and ps[-1][0] in "XY":
                    ball = batted(play, mods)
                plays.append({
                    "inning": inning, "half": "top" if side == 0 else "bottom",
                    "batter": bat, "pitcher": pitcher[1 - side], "count": count, "event": ev, "kind": kind,
                    "hit": HITS.get(kind), "pa_end": pa_end,
                    "pitches": counted, "batted": ball,
                    "outs_before": outs, "outs_after": outs + out_n,
                    "bases_before": [before[1], before[2], before[3]], "bases_after": [new[1], new[2], new[3]],
                    "scored": scored,
                    "away_before": score_before[0], "home_before": score_before[1],
                    "away_after": score[0], "home_after": score[1],
                })
                outs, bases = outs + out_n, new
                if pa_end:
                    nxt[side] = nxt[side] % 9 + 1
        last = plays[-1]
        walk_off = last["half"] == "bottom" and last["home_after"] > last["away_after"]
        if outs != 3 and not walk_off:
            raise Bad(f"game ended with {outs} outs and no walk-off")
    except Bad as e:
        sys.exit(f"Refusing to write: {e}")

    out = {
        "game": GAME_ID, "date": info.get("date"), "site": info.get("site"), "gametype": info.get("gametype"),
        "series_game": series_game,
        "away": info["visteam"], "home": info["hometeam"],
        "players": dict(sorted(names.items())),
        "plays": plays,
        "source": {
            "name": f"Retrosheet event file, {season_name} ({MEMBER}), game " + GAME_ID,
            "files": [{"url": ZIP_URL, "sha256": sha256(zbytes), "bytes": len(zbytes)},
                      {"member": MEMBER, "sha256": sha256(eve), "bytes": len(eve)}],
            "retrieved": RETRIEVED,
            "terms": "Retrosheet notice (https://www.retrosheet.org/notice.txt): any use is allowed; the notice "
                     "must appear prominently. No guarantee of accuracy.",
            "credit": NOTICE,
            "changes": "Only this game; game state (outs, runners, score, count before each pitch) replayed from "
                       "the events; trajectory and zone split out of the event modifiers; series_game counted from "
                       "the game ids in the member file. No values added.",
            "not_in_source": "pitch speed, pitch type, pitch location, strike zone, hit coordinates, exit speed, "
                             "distance",
        },
    }
    with open(OUT, "w", encoding="utf-8") as fh:
        json.dump(out, fh, indent=1, ensure_ascii=False)
        fh.write("\n")
    print(f"Wrote {os.path.relpath(OUT)}: {len(plays)} events, {sum(p['pa_end'] for p in plays)} plate appearances, "
          f"{sum(len(p['pitches']) for p in plays if p['pa_end'])} pitches; final "
          f"{out['away']} {score[0]}, {out['home']} {score[1]}")


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    build(sys.argv[1])


if __name__ == "__main__":
    main()
