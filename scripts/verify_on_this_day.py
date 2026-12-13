#!/usr/bin/env python3
"""Check data/on_this_day.json: every ON THIS DAY item is sourced, dated and fits the ticker's crawl.

    python3 -I scripts/verify_on_this_day.py

For each of the five Classic dates (Jun 19, Jan 22, Nov 19, Oct 25, Feb 21): 1-6 items, oldest first; each item
has a 4-digit year, text of 1-90 characters, at least one source besides the date article, every source with a
title, a revision (oldid), a URL naming both and a quote; some quote states the month and day, and the year is in a
quote or an article title; every number in the text is in a quote or a title. The credit fits (90). The payloads
built for UpdateCrawl match. Prints each check and PASS or FAIL (exit 0 / 1).
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True
import on_this_day as otd  # noqa: E402

MONTHS = {"01": "January", "02": "February", "06": "June", "10": "October", "11": "November"}
CLASSIC_DATES = ["06-19", "01-22", "11-19", "10-25", "02-21"]


def checks(d):
    yield "the five Classic dates", sorted(CLASSIC_DATES), sorted(d["dates"])
    yield "credit fits (90) and names the licence", True, len(d["credit"]) <= 90 and "CC BY-SA 4.0" in d["credit"]
    for mmdd, day in d["dates"].items():
        month, dd = MONTHS[mmdd[:2]], str(int(mmdd[3:]))
        items = day["items"]
        da = day["date_article"]
        yield f"{mmdd}: date article {da['title']} with oldid", True, da["title"] == f"{month} {dd}" and str(da["oldid"]) in da["url"]
        yield f"{mmdd}: 1-6 items", True, 1 <= len(items) <= 6
        yield f"{mmdd}: oldest first", sorted(i["year"] for i in items), [i["year"] for i in items]
        for i in items:
            tag = f"{mmdd} {i['year']}"
            quotes = [s["quote"] for s in i["sources"]]
            titles = [s["title"] for s in i["sources"]]
            hay = " ".join(quotes + titles)
            yield f"{tag}: year and text fit", True, re.fullmatch(r"\d{4}", str(i["year"])) is not None and 1 <= len(i["text"]) <= 90 and "|" not in i["text"]
            yield f"{tag}: sourced beyond the date article", True, any(t != da["title"] for t in titles)
            yield f"{tag}: every source has title, oldid, URL and quote", True, all(
                s["title"] and s["quote"] and str(s["oldid"]) in s["url"] and s["title"].replace(" ", "_") in s["url"] for s in i["sources"])
            event_quotes = [s["quote"] for s in i["sources"] if s["title"] != da["title"]]
            day_said = any(re.search(rf"\b{month} {dd}\b|\b{dd} {month}\b", q) for q in event_quotes)
            yield f"{tag}: an event-article quote states {month} {dd}", True, day_said
            yield f"{tag}: year {i['year']} is in a quote or title", True, str(i["year"]) in hay
            nums = re.findall(r"\d+(?:,\d{3})*", i["text"])
            missing = [n for n in nums if n not in hay]
            yield f"{tag}: numbers in the text are sourced {nums}", [], missing
        p = otd.payload(d, mmdd)
        yield f"{mmdd}: payload", (otd.LABEL, len(items), d["credit"]), (p["Label"], len(p["Items"]), p["Credit"])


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
