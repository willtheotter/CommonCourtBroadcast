#!/usr/bin/env python3
"""ON THIS DAY crawl: that day's news for a Classic's date, built from data/on_this_day.json only.

    scripts/on_this_day.py 06-19        # UpdateCrawl parameters (JSON) for the June 19, 2016 Classic
    scripts/on_this_day.py --list       # every date, its label and items

Items are "TAG|headline" in the page's order; the tag is the portal page's own section name. The credit line
crawls after the last item. A date with fewer than 4 usable items shows fewer (the data never pads).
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
            print(f"{day['label']}  ({day['classic']}; {day['page']['title']}, oldid {day['page']['oldid']}): {len(day['items'])} item(s)")
            for i in day["items"]:
                print(f"  {i['tag']:<9} {i['text']}")
    elif len(args) == 1 and args[0] in d["dates"]:
        print(json.dumps(payload(d, args[0]), ensure_ascii=False))
    else:
        sys.exit(__doc__ + f"\nDates: {', '.join(d['dates'])}")


if __name__ == "__main__":
    main()
