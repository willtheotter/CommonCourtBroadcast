#!/usr/bin/env python3
"""Check data/on_this_day.json: every ON THIS DAY item is sports news, sourced, verified and fits the ticker's crawl.

    python3 -I scripts/verify_on_this_day.py

For each of the seven Classic dates (2016 Jun 19, 2006 Jan 22, 2018 Nov 19, 2017 Feb 5, 2024 Oct 25,
2025 Oct 17, 2016 Feb 21): the
source is that day's "Portal:Current events/YYYY Month D" page at a fixed revision (oldid in the URL); 0-6 items,
all from its Sports (or Sport) section, tagged SPORTS (fewer than 3 must say why in "why_fewer"); each item has its
stored source text and at least one verification (this project's Classic data, or a Wikipedia article at a fixed
revision); the headline is 1-90 characters with no "|"; every number in the headline is in the source text and every
other word is in it or its topic line (a few joining words aside); no opinion words the source doesn't use; nothing from the skipped sections (attacks, disasters) and no words about
deaths, attacks or crimes in the headline or its source text; the label is "ON THIS DAY · <date>" within 28
characters; the credit is exact. Prints each check and PASS or FAIL (exit 0 / 1).
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True
import on_this_day as otd  # noqa: E402

CREDIT = "News: Wikipedia, Current events portal, CC BY-SA 4.0"
DATES = {"06-19": ("2016 June 19", "JUNE 19, 2016"), "01-22": ("2006 January 22", "JAN. 22, 2006"),
         "11-19": ("2018 November 19", "NOV. 19, 2018"), "10-25": ("2024 October 25", "OCT. 25, 2024"),
         "02-05": ("2017 February 5", "FEB. 5, 2017"), "10-17": ("2025 October 17", "OCT. 17, 2025"),
         "02-21": ("2016 February 21", "FEB. 21, 2016")}
SPORTS_SECTIONS = {"Sport", "Sports"}
TONE = re.compile(r"\b(kill\w*|dead|deaths?|died|dies|attack\w*|shoot\w*|shot|bomb\w*|murder\w*|arrest\w*|sentenc\w*|"
                  r"stab\w*|terror\w*|victim\w*|injur\w*|wound\w*|crash\w*)\b", re.I)
OPINION = re.compile(r"\b(major|historic|shocking|stunning|controversial|best|worst|great|huge|massive|"
                     r"amazing|disgrace\w*|outrage\w*|landmark|dramatic|surprise|surprising)\b", re.I)
# Words a headline may add that aren't names: these may be capitalised in the source or not.
GLUE = {"A", "AN", "THE", "OF", "IN", "ON", "AT", "FOR", "TO", "AND", "ITS", "IS", "ARE", "BY", "AS", "OVER",
        "AFTER", "AMONG", "BETWEEN", "AGAINST", "FROM", "INCLUDING"}


def checks(d):
    yield "the seven Classic dates", sorted(DATES), sorted(d["dates"])
    yield "credit", CREDIT, d["credit"]
    for mmdd, day in d["dates"].items():
        page_date, label_date = DATES[mmdd]
        pg = day["page"]
        yield f"{mmdd}: page", f"Portal:Current events/{page_date}", pg["title"]
        yield f"{mmdd}: revision in the URL", True, f"oldid={pg['oldid']}" in pg["url"] and pg["title"].replace(" ", "_") in pg["url"]
        yield f"{mmdd}: label", f"ON THIS DAY · {label_date}", day["label"]
        yield f"{mmdd}: label fits (28)", True, len(day["label"]) <= 28
        items = day["items"]
        yield f"{mmdd}: 0-6 items", True, 0 <= len(items) <= 6
        if len(items) < 3:
            yield f"{mmdd}: fewer than 3, and says why", True, bool(day.get("why_fewer"))
        for n, i in enumerate(items, 1):
            tag = f"{mmdd} #{n}"
            src, text = i["source_text"], i["text"]
            yield f"{tag}: source text stored", True, len(src) > 10
            yield f"{tag}: from the Sports section", True, i["section"] in SPORTS_SECTIONS
            yield f"{tag}: tagged SPORTS", "SPORTS", i["tag"]
            v = i.get("verified") or []
            yield f"{tag}: verified", True, bool(v) and all(
                (x.get("data") and os.path.isfile(os.path.join(HERE, "..", x["data"])) and x.get("says"))
                or (x.get("article") and isinstance(x.get("revid"), int) and x.get("says")) for x in v)
            yield f"{tag}: headline fits (90)", True, 1 <= len(text) <= 90 and "|" not in text
            yield f"{tag}: tone (no deaths, attacks, crimes)", [], TONE.findall(text + " " + src)
            # An opinion word passes only where the source itself uses it (a golf "major").
            yield f"{tag}: no opinion words", [], [w for w in OPINION.findall(text) if w.lower() not in src.lower()]
            nums = re.findall(r"\d+(?:[,.]\d+)*", text)
            yield f"{tag}: numbers are in the source {nums}", [], [x for x in nums if x not in src]
            words = [w for w in re.findall(r"[A-Z][A-Z'.\-]+", text) if w not in GLUE]
            low = (src + " " + i["topic"]).upper()
            missing = [w for w in words if w.strip(".'").rstrip("'S") not in low and w.strip(".") not in low]
            yield f"{tag}: headline words are in the source", [], missing
        if items:
            p = otd.payload(d, mmdd)
            yield f"{mmdd}: payload", (day["label"], len(items), CREDIT), (p["Label"], len(p["Items"]), p["Credit"])


def main():
    d = otd.load()
    fails = 0
    for what, want, got in checks(d):
        good = want == got
        fails += not good
        print(f"  {'ok  ' if good else 'FAIL'} {what}: {got}" + ("" if good else f" (expected {want})"))
    print("PASS" if not fails else f"FAILED: {fails} check(s)")
    sys.exit(1 if fails else 0)


if __name__ == "__main__":
    main()
