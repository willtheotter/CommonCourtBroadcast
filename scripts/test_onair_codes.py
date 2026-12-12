#!/usr/bin/env python3
"""On-air team codes: data/onair_codes.json maps data codes to on-air codes, for display only.

    scripts/test_onair_codes.py      # prints each check, then PASS or FAIL (exit 0 / 1)

No Unreal needed. Checks the map's shape, that the Rams read LAR and the Chiefs KC on air (and the
Dodgers LAD, the Yankees NYY), that no
bug state sends the data code LA, and that the processed timeline itself still says LA (and still
passes the ground truth).
"""
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True  # no __pycache__ in scripts/
sys.path.insert(0, HERE)
import rams_chiefs  # noqa: E402

fails = 0


def check(what, want, got):
    global fails
    ok = want == got
    fails += not ok
    print(f"  {'ok  ' if ok else 'FAIL'} {what}: {got!r}" + ("" if ok else f" (expected {want!r})"))


codes = json.load(open(rams_chiefs.CODES, encoding="utf-8"))
for source, table in codes.items():
    if source == "about":
        continue
    for data_code, air in table.items():
        check(f"{source} {data_code} -> {air}: on-air code is 2-4 capital letters", True, bool(re.fullmatch(r"[A-Z]{2,4}", air)))
    check(f"{source}: no two data codes share an on-air code", len(table), len(set(table.values())))

check("LA on air", "LAR", rams_chiefs.on_air("LA"))
check("Retrosheet LAN on air", "LAD", rams_chiefs.on_air("LAN", "retrosheet"))
check("Retrosheet NYA on air", "NYY", rams_chiefs.on_air("NYA", "retrosheet"))
check("Retrosheet LA is not mapped (that's nflverse's code)", "LA", rams_chiefs.on_air("LA", "retrosheet"))
ws = json.load(open(os.path.join(HERE, "..", "data", "classics", "ws_2024_g1.json"), encoding="utf-8"))
check("World Series timeline codes are still the data's", ("NYA", "LAN"), (ws["away"], ws["home"]))
check("KC on air (not listed: unchanged)", "KC", rams_chiefs.on_air("KC"))

t = rams_chiefs.load()
check("timeline home code is still the data's", "LA", t["home"])
check("timeline away code", "KC", t["away"])
check("timeline TD team codes are still the data's", {"LA", "KC"}, {p["td"]["team"] for p in t["plays"] if "td" in p})

states = [rams_chiefs.bug_state(t, i, after) for i in range(len(t["plays"])) for after in (False, True)]
check("every bug state: home name", {"LAR"}, {s["HomeName"] for s in states})
check("every bug state: away name", {"KC"}, {s["AwayName"] for s in states})

out = subprocess.run([sys.executable, "-I", os.path.join(HERE, "rams_chiefs.py"), "bug", "--final"], capture_output=True, text=True)
check("rams_chiefs.py bug --final sends LAR", "LAR", json.loads(out.stdout)["HomeName"])
v = subprocess.run([sys.executable, "-I", os.path.join(HERE, "verify_rams_chiefs.py")], capture_output=True, text=True)
check("ground truth still passes on the unchanged data", "PASS", v.stdout.strip().splitlines()[-1])
v = subprocess.run([sys.executable, "-I", os.path.join(HERE, "verify_ws_g1.py")], capture_output=True, text=True)
check("World Series ground truth still passes on the unchanged data", "PASS", v.stdout.strip().splitlines()[-1])

print("PASS" if not fails else f"FAIL: {fails} check(s)")
sys.exit(1 if fails else 0)
