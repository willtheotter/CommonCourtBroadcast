#!/usr/bin/env python3
"""ON THIS DAY crawl for a Classic's calendar date, built from data/on_this_day.json only.

    scripts/on_this_day.py 06-19        # UpdateCrawl parameters (JSON) for June 19
    scripts/on_this_day.py --list       # every date and its items

Items are "YEAR|text", oldest first; the credit line crawls after the last item. A date with fewer than 4
verifiable items shows fewer (the data never pads).
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "..", "data", "on_this_day.json")
LABEL = "ON THIS DAY"


def load():
    with open(DATA, encoding="utf-8") as f:
        return json.load(f)


def payload(d, mmdd):
    day = d["dates"][mmdd]
    return {"Label": LABEL, "Items": [f"{i['year']}|{i['text']}" for i in day["items"]], "Credit": d["credit"]}


def main():
    d = load()
    args = sys.argv[1:]
    if args == ["--list"]:
        for mmdd, day in d["dates"].items():
            print(f"{mmdd} ({day['classic']}): {len(day['items'])} item(s)")
            for i in day["items"]:
                print(f"  {i['year']}  {i['text']}")
    elif len(args) == 1 and args[0] in d["dates"]:
        print(json.dumps(payload(d, args[0]), ensure_ascii=False))
    else:
        sys.exit(__doc__ + f"\nDates: {', '.join(d['dates'])}")


if __name__ == "__main__":
    main()
