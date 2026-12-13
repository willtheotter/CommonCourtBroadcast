#!/usr/bin/env python3
"""Build the processed timeline for the Classic 2025 NLCS Game 4 (Fri Oct 17, 2025, Dodger Stadium:
Dodgers 5, Brewers 1; Shohei Ohtani's three home runs and ten strikeouts).

    scripts/build_nlcs_g4.py 2025post.zip

Input: Retrosheet's 2025 post-season event files (https://www.retrosheet.org/events/2025post.zip), downloaded
by hand to somewhere outside this repo; raw files are never committed. Only the member 2025NLCS.EVE is read, in
place, from the zip. Output: data/classics/nlcs_2025_g4.json, only game LAN202510170, built and checked exactly
as the 2024 World Series Game 1 (scripts/build_ws_g1.py: the same parser, game-state replay and refusals).
Then run scripts/verify_nlcs_g4.py for the ground truth.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True
import build_ws_g1  # noqa: E402


OUT = os.path.join(HERE, "..", "data", "classics", "nlcs_2025_g4.json")
WIKI = "https://en.wikipedia.org/w/index.php?title={}&oldid={}"
NLCS = ("2025_National_League_Championship_Series", 1388951658, "2026-12-01T02:12:27Z")
OHTANI = ("Shohei_Ohtani", 1388975095, "2026-12-01T04:37:57Z")
# Facts not in a single game's events, quoted from Wikipedia at fixed revisions (CC BY-SA 4.0); link markup
# removed from the wikitext, words unchanged.
FACTS = {
    "sweep": (NLCS, "The Dodgers won the series in a four-game sweep to become National League (NL) champions and "
                    "advance to the World Series for the second consecutive year."),
    "mvp": (NLCS, "Two-way player Shohei Ohtani won the NLCS MVP for his three-home-run, six-innings-pitched, "
                  "no-runs-allowed, ten-strikeout performance in Game 4 to secure the sweep."),
    "first": (OHTANI, "Ohtani struck out 10 batters in six-plus scoreless innings while also hitting three home runs "
                      "in three at-bats, becoming the first pitcher in history to do so."),
}


def facts():
    out = {}
    for key, ((title, oldid, ts), quote) in FACTS.items():
        out[key] = {"quote": quote, "article": title.replace("_", " "), "oldid": oldid, "timestamp": ts,
                    "url": WIKI.format(title, oldid), "licence": "CC BY-SA 4.0",
                    "credit": f"Wikipedia, \"{title.replace('_', ' ')}\", CC BY-SA 4.0"}
    return out


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    build_ws_g1.build(sys.argv[1], game_id="LAN202510170", member="2025NLCS.EVE",
                      zip_url="https://www.retrosheet.org/events/2025post.zip",
                      out_path=OUT, season_name="2025 post-season", retrieved="2026-12-12")
    with open(OUT, encoding="utf-8") as fh:
        t = json.load(fh)
    t["facts"] = facts()
    with open(OUT, "w", encoding="utf-8") as fh:
        json.dump(t, fh, indent=1, ensure_ascii=False)
        fh.write("\n")


if __name__ == "__main__":
    main()
