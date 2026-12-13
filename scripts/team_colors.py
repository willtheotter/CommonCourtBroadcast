#!/usr/bin/env python3
"""Team colours for the accents, from each team's Wikipedia article (infobox "colors", CC BY-SA 4.0).

    scripts/team_colors.py fetch                 # reads each article's infobox at its current revision (one request
                                                 #   every 3 s) and writes data/team_colors.json; prints a summary
    scripts/team_colors.py accent LAL            # SetTeamAccent parameters for a team: {"Bar": ..., "Ink": ...}
    scripts/team_colors.py stripes TOR LAL       # SetTeamColors parameters (away, home): {"AwayColor", "HomeColor"}
    scripts/team_colors.py bar LAL               # the team's bar colour alone, for an AwayColor/HomeColor field
    scripts/team_colors.py check                 # every colour against the article list and the contrast floors

data/team_colors.json keeps, per on-air code: the article, its revision id and time, the colours as the infobox
lists them (names and hex), primary (the first listed) and secondary (the second), and the two on-air versions of
the primary:

  bar  the primary where it is at least 3:1 against the panel (#0E121A); otherwise the primary mixed toward white,
       1% at a time, until it is. For bars, stripes, edges, highlights and markers.
  ink  the same at 4.5:1, for the accent where it is text (kickers, notes, results).

A lightened value says so ("bar_from": "lightened", with the mix). Nothing else is computed. Text stays white or
the palette's own; ink is the only team colour used as text. The colours are the ones the article lists at that
revision (the team's current colours), not necessarily what was worn on the day of a Classic.
"""
import json
import os
import re
import sys
import time
import urllib.parse
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "data", "team_colors.json")
API = "https://en.wikipedia.org/w/api.php"
UA = "CommonCourtBroadcast-team-colours/1.0 (one request every 3 s)"
PANEL = "#0E121A"   # FCCPalette::Panel
MIN_BAR, MIN_INK = 3.0, 4.5   # ACCGraphicBase::MinBarContrast / MinInkContrast

# on-air code -> article title (the codes the bugs show; data/onair_codes.json maps data codes to these)
TEAMS = {
    "GSW": "Golden State Warriors", "CLE": "Cleveland Cavaliers",
    "LAL": "Los Angeles Lakers", "TOR": "Toronto Raptors",
    "LAR": "Los Angeles Rams", "KC": "Kansas City Chiefs",
    "NE": "New England Patriots", "ATL": "Atlanta Falcons",
    "NYY": "New York Yankees", "LAD": "Los Angeles Dodgers", "MIL": "Milwaukee Brewers",
}


def luminance(hex_):
    r, g, b = (int(hex_[i:i + 2], 16) / 255 for i in (1, 3, 5))
    lin = [c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4 for c in (r, g, b)]
    return 0.2126 * lin[0] + 0.7152 * lin[1] + 0.0722 * lin[2]


def contrast(a, b):
    la, lb = luminance(a), luminance(b)
    return (max(la, lb) + 0.05) / (min(la, lb) + 0.05)


def mix_white(hex_, t):
    c = [int(hex_[i:i + 2], 16) for i in (1, 3, 5)]
    return "#" + "".join(f"{round(v + (255 - v) * t):02X}" for v in c)


def legible(hex_, floor):
    """(colour, how): the colour if it meets the floor against the panel, else the least white mix that does."""
    if contrast(hex_, PANEL) >= floor:
        return hex_.upper(), "as listed"
    for pct in range(1, 101):
        c = mix_white(hex_, pct / 100)
        if contrast(c, PANEL) >= floor:
            return c, f"lightened: {pct}% white mixed into {hex_.upper()} to reach {floor}:1 against the panel {PANEL}"
    raise ValueError(hex_)


def infobox_colours(wikitext):
    m = re.search(r"\n\s*\|\s*colou?rs\s*=(.*?)(?=\n\s*\|\s*[a-z_0-9 ]+\s*=)", wikitext, re.S)
    if not m:
        return None, []
    field = re.sub(r"<ref[^>]*/>|<ref.*?</ref>|<!--.*?-->", "", m.group(1), flags=re.S)
    hexes = [h.upper() for h in re.findall(r"\{\{\s*colou?r box\s*\|\s*(#[0-9A-Fa-f]{6})", field, re.I)]
    names = field.split("<br")[0]
    names = re.sub(r"\[\[(?:[^|\]]*\|)?([^\]]*)\]\]", r"\1", names)
    return [n.strip() for n in names.split(",") if n.strip()], hexes


def fetch():
    out = {"about": __doc__.split("\n\n")[2].strip().replace("\n", " "),
           "licence": "Wikipedia text and data: CC BY-SA 4.0", "panel": PANEL,
           "floors": {"bar": MIN_BAR, "ink": MIN_INK}, "teams": {}}
    for i, (code, title) in enumerate(TEAMS.items()):
        if i:
            time.sleep(3)
        q = urllib.parse.urlencode({"action": "query", "prop": "revisions", "rvprop": "ids|timestamp|content",
                                    "rvslots": "main", "format": "json", "titles": title})
        for attempt in range(6):
            try:
                with urllib.request.urlopen(urllib.request.Request(f"{API}?{q}", headers={"User-Agent": UA}), timeout=30) as r:
                    d = json.load(r)
                break
            except (ValueError, OSError):
                time.sleep(20)
        else:
            sys.exit(f"couldn't read {title}")
        page = next(iter(d["query"]["pages"].values()))
        rev = page["revisions"][0]
        names, hexes = infobox_colours(rev["slots"]["main"]["*"])
        if not hexes or len(hexes) < 2:
            sys.exit(f"{title}: no colour boxes in the infobox; nothing invented")
        bar, bar_from = legible(hexes[0], MIN_BAR)
        ink, ink_from = legible(hexes[0], MIN_INK)
        out["teams"][code] = {
            "team": page["title"], "article": "https://en.wikipedia.org/wiki/" + page["title"].replace(" ", "_"),
            "revision": rev["revid"], "revision_time": rev["timestamp"],
            "permalink": f"https://en.wikipedia.org/w/index.php?oldid={rev['revid']}",
            "listed": [{"name": n, "hex": h} for n, h in zip(names, hexes)] if len(names) == len(hexes) else
                      {"names": names, "hex": hexes},
            "primary": hexes[0], "secondary": hexes[1],
            "bar": bar, "bar_from": bar_from, "ink": ink, "ink_from": ink_from,
        }
        print(f"{code:4} {hexes[0]} {hexes[1]}  bar {bar} ({contrast(bar, PANEL):.2f}:1)  ink {ink} ({contrast(ink, PANEL):.2f}:1)"
              f"  rev {rev['revid']}")
    with open(OUT, "w", encoding="utf-8") as f:
        json.dump(out, f, indent=1, ensure_ascii=False)
        f.write("\n")


def load():
    with open(OUT, encoding="utf-8") as f:
        return json.load(f)["teams"]


# The team each Classic is about: its cards, charts and left panel take this team's accent.
FEATURED = {"g7": "CLE", "kobe": "LAL", "rams": "LAR", "sb51": "NE", "ws": "LAD", "nlcs": "LAD"}


def bar(code):
    """The team's bar colour, or "" (neutral) for a code with no colours in the file."""
    t = load().get(code)
    return t["bar"] if t else ""


def accent(code):
    t = load()[code]
    return {"Bar": t["bar"], "Ink": t["ink"]}


def check():
    teams, bad = load(), []
    for code, t in teams.items():
        listed = t["listed"] if isinstance(t["listed"], list) else [{"hex": h} for h in t["listed"]["hex"]]
        hexes = [c["hex"] for c in listed]
        if t["primary"] != hexes[0] or t["secondary"] != hexes[1]:
            bad.append(f"{code}: primary/secondary aren't the first two listed")
        for k, floor in (("bar", MIN_BAR), ("ink", MIN_INK)):
            if contrast(t[k], PANEL) < floor:
                bad.append(f"{code}: {k} {t[k]} is {contrast(t[k], PANEL):.2f}:1, under {floor}:1")
            if t[k] != t["primary"] and not t[k + "_from"].startswith("lightened"):
                bad.append(f"{code}: {k} differs from the primary without saying why")
            if t[k] == t["primary"] and t[k + "_from"] != "as listed":
                bad.append(f"{code}: {k} provenance")
        if not str(t["revision"]).isdigit():
            bad.append(f"{code}: no revision")
    for code in TEAMS:
        if code not in teams:
            bad.append(f"{code}: missing")
    for b in bad:
        print("  " + b)
    print("PASS" if not bad else "FAILED")
    return not bad


def main(a):
    if a[:1] == ["fetch"]:
        fetch()
    elif a[:1] == ["accent"] and len(a) == 2:
        print(json.dumps(accent(a[1])))
    elif a[:1] == ["stripes"] and len(a) == 3:
        t = load()
        print(json.dumps({"AwayColor": t[a[1]]["bar"], "HomeColor": t[a[2]]["bar"]}))
    elif a[:1] == ["bar"] and len(a) == 2:
        print(load()[a[1]]["bar"])
    elif a[:1] == ["check"]:
        sys.exit(0 if check() else 1)
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv[1:])
