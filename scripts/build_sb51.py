#!/usr/bin/env python3
"""Build the processed timeline for the Classic Super Bowl LI: Patriots 34, Falcons 28 in overtime (Sun Feb 5, 2017,
NRG Stadium, Houston).

    scripts/build_sb51.py PLAY_BY_PLAY_2016.csv.gz ROSTER_2016.csv.gz

Inputs are nflverse's release files (github.com/nflverse/nflverse-data, CC BY 4.0), downloaded by hand to
somewhere outside this repo. Raw files are never committed. Output: data/classics/super_bowl_51.json, only
this game's plays and only the fields the graphics use, with source, licence, retrieval date and the SHA-256
of each raw file. Names are full names from nflverse's 2016 roster, matched by player id.

Then run scripts/verify_sb51.py, which checks the ground truth from the processed file alone.
"""
import csv
import datetime
import gzip
import hashlib
import json
import os
import sys

GAME_ID = "2016_21_NE_ATL"
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "data", "classics", "super_bowl_51.json")
PBP_URL = "https://github.com/nflverse/nflverse-data/releases/download/pbp/play_by_play_2016.csv.gz"
ROSTER_URL = "https://github.com/nflverse/nflverse-data/releases/download/rosters/roster_2016.csv.gz"


# Facts that aren't in play-by-play, quoted from Wikipedia at a fixed revision (CC BY-SA 4.0).
FACTS = {
    "source": {
        "title": "Super Bowl LI", "oldid": 1391201419, "timestamp": "2026-12-13T00:06:00Z",
        "url": "https://en.wikipedia.org/w/index.php?title=Super_Bowl_LI&oldid=1391201419",
        "licence": "CC BY-SA 4.0", "credit": "Wikipedia, \"Super Bowl LI\", CC BY-SA 4.0",
    },
    "first_overtime": "The game was also the first Super Bowl to be decided in overtime.",
    "comeback": "Super Bowl LI featured the largest comeback in Super Bowl history, with the Patriots overcoming a 28–3 deficit to emerge victorious.",
    "lead_28_3": "Three plays later, Ryan finished the eight-play, 85-yard drive with a 6-yard touchdown pass to running back Tevin Coleman, giving the Falcons a 28–3 lead with 8:31 left in the quarter.",
    "ryan_line": "Ryan completed 17 of 23 passes for 284 yards and two touchdowns.",
}


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def blank(v):
    return v in ("", "NA", None)


def flag(row, col):
    return row.get(col) == "1"


def num(v, kind=int):
    return None if blank(v) else kind(float(v))


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    pbp_path, roster_path = sys.argv[1:]

    with gzip.open(roster_path, "rt", newline="") as f:
        roster = {r["gsis_id"]: r["full_name"] for r in csv.DictReader(f) if r.get("gsis_id")}

    with gzip.open(pbp_path, "rt", newline="") as f:
        rows = [r for r in csv.DictReader(f) if r["game_id"] == GAME_ID]
    if not rows:
        sys.exit(f"{GAME_ID} not found in {pbp_path}")
    rows.sort(key=lambda r: float(r["order_sequence"]))

    def name(row, prefix):
        pid = row.get(f"{prefix}_player_id")
        if blank(pid):
            return None
        if pid not in roster:
            sys.exit(f"Player id {pid} ({row.get(prefix + '_player_name')}) is not in the roster; refusing to guess a name.")
        return roster[pid]

    plays = []
    for i, r in enumerate(rows):
        # Clock after the play: the next play's snap clock in the same quarter, else the end of the quarter.
        nxt = rows[i + 1] if i + 1 < len(rows) else None
        after = nxt["time"] if nxt and nxt["qtr"] == r["qtr"] else "00:00"
        p = {
            "seq": int(float(r["order_sequence"])),
            "qtr": int(r["qtr"]),
            "clock": r["time"],
            "clock_after": after,
            "away_score": int(r["total_away_score"]),
            "home_score": int(r["total_home_score"]),
            "type": r["play_type"] or None,
            "posteam": r["posteam"] or None,
            "down": num(r["down"]),
            "ydstogo": num(r["ydstogo"]),
            "yardline_100": num(r["yardline_100"]),
        }
        # A spike is an official pass attempt (an incomplete one with no target or location).
        if r["play_type"] in ("pass", "qb_spike") and flag(r, "pass_attempt"):
            p["pass"] = {
                "passer": name(r, "passer"),
                "receiver": name(r, "receiver"),
                "sack": flag(r, "sack"),
                "complete": flag(r, "complete_pass"),
                "interception": flag(r, "interception"),
                "touchdown": flag(r, "pass_touchdown"),
                "air_yards": num(r["air_yards"]),
                "location": None if blank(r["pass_location"]) else r["pass_location"],
                "yards": num(r["passing_yards"]) or 0,
                "spike": r["play_type"] == "qb_spike",
                "two_point": flag(r, "two_point_attempt"),
                "two_point_good": r.get("two_point_conv_result") == "success",
            }
        if flag(r, "rush_attempt") and r["play_type"] == "run":
            p["rush"] = {"rusher": name(r, "rusher"), "yards": num(r["yards_gained"]) or 0, "touchdown": flag(r, "rush_touchdown"),
                         "two_point": flag(r, "two_point_attempt"),
                         "two_point_good": r.get("two_point_conv_result") == "success"}
        if flag(r, "touchdown") and r["play_type"] != "no_play" and not flag(r, "two_point_attempt"):
            kind = ("pass" if flag(r, "pass_touchdown") else "rush" if flag(r, "rush_touchdown")
                    else "interception return" if flag(r, "interception") else "fumble return" if flag(r, "fumble_lost")
                    else "return")
            p["td"] = {"team": r["td_team"], "player": name(r, "td"), "kind": kind, "yards": num(r["yards_gained"])}
            if kind == "pass":
                p["td"]["passer"] = name(r, "passer")
        plays.append(p)

    first = rows[0]
    timeline = {
        "id": "super_bowl_51",
        "title": "Super Bowl LI: Patriots 34, Falcons 28 (OT)",
        "date": first["game_date"],
        "venue": first.get("stadium") or None,
        "game_id": GAME_ID,
        "away": first["away_team"],
        "home": first["home_team"],
        "source": {
            "name": "nflverse-data play-by-play (nflfastR), 2016 season; nflverse 2016 roster for full names",
            "files": [
                {"url": PBP_URL, "sha256": sha256(pbp_path), "bytes": os.path.getsize(pbp_path)},
                {"url": ROSTER_URL, "sha256": sha256(roster_path), "bytes": os.path.getsize(roster_path)},
            ],
            "retrieved": datetime.datetime.fromtimestamp(os.path.getmtime(pbp_path), datetime.timezone.utc).strftime("%Y-%m-%d"),
            "licence": "CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/), as nflverse-data's LICENSE.md",
            "credit": "Play-by-play data: nflverse (nflverse-data / nflfastR), CC BY 4.0",
            "changes": "Only this game's plays and the fields the graphics use; full names from the roster by player id; clock_after derived from the next play's clock; spikes kept as incomplete pass attempts (official stats count them).",
            "note": "nflverse's own terms: NFL data belong to their respective owners and are governed by their terms of use.",
        },
        "facts": FACTS,
        "plays": plays,
    }
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", encoding="utf-8") as f:
        json.dump(timeline, f, indent=1, ensure_ascii=False)
        f.write("\n")
    print(f"{len(plays)} plays -> {os.path.relpath(OUT)} ({os.path.getsize(OUT)} bytes)")


if __name__ == "__main__":
    main()
