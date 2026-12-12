#!/usr/bin/env python3
"""Build the processed results for the Classic 2016 Daytona 500 (Sun Feb 21, 2016, Daytona International Speedway).

    scripts/build_daytona16.py daytona500_2016_r1389080120.wiki

Input: the wikitext of Wikipedia's article "2016 Daytona 500" at revision 1389080120
(https://en.wikipedia.org/w/index.php?title=2016_Daytona_500&oldid=1389080120&action=raw), downloaded by hand to
somewhere outside this repo; the raw file is never committed. Output: data/classics/daytona500_2016.json, only the
fields the graphics use, with the licence, the credit line, the retrieval date and the SHA-256 of the raw file.

Text is licensed CC BY-SA 4.0, so the output is too (see its "source"): credit on air, changes stated.

What the article has, and so what is read: the finishing order (position, car number, driver, team, make, laps
completed, points), the lap leader of every lap (as runs: "24-57 Denny Hamlin"), the laps-led table, the race
statistics (lead changes, cautions and caution laps, time, average speed, margin) and the race report's margin
sentence. What it does not have, and so is never shown: running order by lap, gaps behind second place, why a car
stopped (running / accident), when each caution ended. Nothing is added that the article doesn't say.

The build refuses to write if anything doesn't add up: positions not 1-40 in order, leader runs not covering laps
1 to the race distance exactly once, laps led per driver (summed from the runs) not matching the laps-led table,
lead changes (runs - 1) or the number of different leaders not matching the statistics, a leader not among the
finishers, or the report's margin not the same number as the statistics' margin. Then run
scripts/verify_daytona16.py for the ground truth.
"""
import hashlib
import json
import os
import re
import sys

REVISION = 1389080120
URL = f"https://en.wikipedia.org/w/index.php?title=2016_Daytona_500&oldid={REVISION}&action=raw"
PAGE = "https://en.wikipedia.org/wiki/2016_Daytona_500"
RETRIEVED = "2026-12-12"
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "data", "classics", "daytona500_2016.json")
CREDIT = 'Race data: Wikipedia, "2016 Daytona 500", CC BY-SA 4.0'


def plain(cell):
    """Wikitext cell -> plain text: [[A|B]] -> B, [[A]] -> A, bold/italic quotes and refs removed."""
    s = re.sub(r"<ref[^>]*/>|<ref[^>]*>.*?</ref>", "", cell)
    s = re.sub(r"\[\[(?:[^|\]]*\|)?([^\]]*)\]\]", r"\1", s)
    return re.sub(r"'{2,}", "", s).strip()


def driver_name(cell):
    """(name, tag): the name without its rookie '(R)' or ineligible-for-points '(i)' tag."""
    s = plain(cell)
    m = re.match(r"^(.*?)\s*\((R|i)\)$", s)
    return (m.group(1), m.group(2)) if m else (s, "")


def section(text, heading):
    m = re.search(r"^=+\s*" + re.escape(heading) + r"\s*=+\s*$", text, re.M)
    if not m:
        sys.exit(f"No section {heading!r} in the file.")
    nxt = re.search(r"^=+[^=].*=+\s*$", text[m.end():], re.M)
    return text[m.end(): m.end() + nxt.start() if nxt else len(text)]


def infobox(text, field):
    m = re.search(r"^\|\s*" + field + r"\s*=\s*(.*)$", text, re.M)
    if not m:
        sys.exit(f"No infobox field {field}.")
    return plain(m.group(1))


def results(text):
    rows = []
    for pos, cells in re.findall(r"^!\s*(\d+)\s*\n\|\s*(.+)$", section(text, "Race results"), re.M):
        c = [x.strip() for x in cells.split("||")]
        if len(c) != 6:
            sys.exit(f"Results row {pos} has {len(c)} cells, not 6: {cells!r}")
        name, tag = driver_name(c[1])
        rows.append({"pos": int(pos), "car": plain(c[0]), "driver": name, "tag": tag, "team": plain(c[2]),
                     "make": plain(c[3]), "laps": int(c[4]), "points": int(c[5])})
    return rows


def tables(block, title):
    m = re.search(r"colspan=\"2\"\s*\|\s*" + re.escape(title) + r"\s*\n(.*?)\n\|\}", block, re.S)
    if not m:
        sys.exit(f"No {title!r} table in Race statistics.")
    return [[x.strip() for x in row.split("||")] for row in re.findall(r"^\|\s*(.+\|\|.+)$", m.group(1), re.M)]


def sha256(b):
    return hashlib.sha256(b).hexdigest()


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    raw = open(sys.argv[1], "rb").read()
    text = raw.decode("utf-8")
    problems = []

    distance = int(infobox(text, "Distance_laps"))
    finishers = results(text)
    if [r["pos"] for r in finishers] != list(range(1, len(finishers) + 1)) or len(finishers) != 40:
        problems.append(f"positions are not 1-40 in order ({len(finishers)} rows)")
    names = {r["driver"] for r in finishers}

    stats = section(text, "Race statistics")
    bullets = dict((k.strip(), v.strip()) for k, v in (b.split(":", 1) if ":" in b else (b, "") for b in
                                                        re.findall(r"^\*(.+)$", stats, re.M)))
    m = re.search(r"^\*(\d+) lead changes among (\d+) different drivers", stats, re.M)
    lead_changes, leaders_n = int(m.group(1)), int(m.group(2))
    m = re.search(r"^\*(\d+) cautions for (\d+) laps", stats, re.M)
    cautions, caution_laps = int(m.group(1)), int(m.group(2))
    margin_stats = bullets["Difference between 1st and 2nd"].replace("seconds", "").strip()
    m = re.search(r"prevailed by (\d+\.\d+) seconds, the closest in Daytona 500 history", text)
    if not m:
        sys.exit("No margin sentence in the race report.")
    margin = m.group(1)
    if float(margin) != float(margin_stats):
        problems.append(f"race report margin {margin} vs statistics {margin_stats}")

    runs = []
    for laps, who in tables(stats, "Lap leaders"):
        a, _, b = laps.partition("-")
        name, _ = driver_name(who)
        runs.append({"first": int(a), "last": int(b or a), "driver": name})
    covered = [lap for r in runs for lap in range(r["first"], r["last"] + 1)]
    if covered != list(range(1, distance + 1)):
        problems.append(f"leader runs don't cover laps 1-{distance} exactly once")
    led = {}
    for r in runs:
        led[r["driver"]] = led.get(r["driver"], 0) + r["last"] - r["first"] + 1
    table_led = {driver_name(d)[0]: int(plain(n)) for d, n in tables(stats, "Total laps led")}
    if led != table_led:
        problems.append(f"laps led from the runs {led} vs the laps-led table {table_led}")
    if len(runs) - 1 != lead_changes or len(led) != leaders_n:
        problems.append(f"{len(runs) - 1} lead changes among {len(led)} drivers from the runs vs "
                        f"{lead_changes} among {leaders_n} in the statistics")
    if set(led) - names:
        problems.append(f"leaders not among the finishers: {sorted(set(led) - names)}")
    if problems:
        sys.exit("Not written:\n  " + "\n  ".join(problems))

    for r in finishers:
        r["laps_led"] = led.get(r["driver"], 0)
    pole, _ = driver_name(infobox(text, "Pole_Driver"))
    out = {
        "race": "2016 Daytona 500",
        "date": "2016-02-21",
        "track": infobox(text, "Location"),
        "distance_laps": distance,
        "pole": {"driver": pole, "time": infobox(text, "Pole_Time")},
        "margin_seconds": margin,
        "lead_changes": lead_changes,
        "different_leaders": leaders_n,
        "cautions": cautions,
        "caution_laps": caution_laps,
        "time_of_race": bullets["Time of race"],
        "finishers": finishers,
        "leader_runs": runs,
        "source": {
            "name": f'Wikipedia, "2016 Daytona 500", revision {REVISION} (last edited 1 December 2026)',
            "page": PAGE,
            "files": [{"url": URL, "sha256": sha256(raw), "bytes": len(raw)}],
            "retrieved": RETRIEVED,
            "terms": "Creative Commons Attribution-ShareAlike 4.0 (https://creativecommons.org/licenses/by-sa/4.0/): "
                     "any use with credit, a link to the licence and changes indicated; adaptations under the same "
                     "licence. This processed file is therefore CC BY-SA 4.0.",
            "credit": CREDIT,
            "changes": "Only the fields the graphics use; wiki markup removed; driver tags (R) rookie and (i) "
                       "ineligible for points moved to 'tag'; laps led per driver summed from the lap-leader runs "
                       "(checked against the article's laps-led table). No values added.",
            "not_in_source": "running order by lap, gaps behind second place, reason a car stopped (running / "
                             "accident), when each caution ended",
            "notes": "The race report says Earnhardt Jr. took the lead 'on lap 5'; the lap-leader table credits him "
                     "with laps 4-17. The table is used (its totals match the laps-led table).",
        },
    }
    with open(OUT, "w", encoding="utf-8") as fh:
        json.dump(out, fh, indent=1, ensure_ascii=False)
        fh.write("\n")
    w = finishers[0]
    print(f"Wrote {os.path.relpath(OUT)}: {len(finishers)} finishers, {len(runs)} leader runs; "
          f"{w['driver']} won by {margin} s and led {w['laps_led']} of {distance} laps")


if __name__ == "__main__":
    main()
