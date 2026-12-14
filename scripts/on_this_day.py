#!/usr/bin/env python3
"""ON THIS DAY crawl: that day's sports news for a Classic's date, built from data/on_this_day.json only (the
Sports section of Wikipedia's Current events page for the date, at a fixed revision).

    scripts/on_this_day.py 06-19        # UpdateCrawl parameters (JSON) for the June 19, 2016 Classic; prints
                                        # nothing (exit 0) for a date with no sports items: no crawl that segment
    scripts/on_this_day.py --list       # every date, its label and items

Items are "SPORTS|headline" in the page's order. The credit goes in the credit strip. A date with fewer than 3
sports items shows what exists; nothing is ever filled in from other news.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "..", "data", "on_this_day.json")


def load():
    with open(DATA, encoding="utf-8") as f:
        return json.load(f)


def payload(d, mmdd):
    day = d["dates"][mmdd]
    return {"Label": day["label"], "Items": [f"{i['tag']}|{i['text']}" for i in day["items"]], "Credit": d["credit"]}


def main():
    d = load()
    args = sys.argv[1:]
    if args == ["--list"]:
        for mmdd, day in d["dates"].items():
            print(f"{day['label']}  ({day['classic']}; {day['page']['title']}, oldid {day['page']['oldid']}): {len(day['items'])} item(s)"
                  + (f" — {day['why_fewer']}" if day.get("why_fewer") else ""))
            for i in day["items"]:
                print(f"  {i['tag']:<9} {i['text']}")
    elif len(args) == 1 and args[0] in d["dates"]:
        if d["dates"][args[0]]["items"]:
            print(json.dumps(payload(d, args[0]), ensure_ascii=False))
    else:
        sys.exit(__doc__ + f"\nDates: {', '.join(d['dates'])}")


if __name__ == "__main__":
    main()
