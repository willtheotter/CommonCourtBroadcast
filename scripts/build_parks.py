#!/usr/bin/env python3
"""Build data/classics/parks.json: the ballpark name for each Retrosheet park code the Classics use (the event files
give only the code, e.g. LOS03), from Retrosheet's park code file.

    scripts/build_parks.py <parkcode.txt>      # downloaded from https://www.retrosheet.org/parkcode.txt

Checks the file's SHA-256 against the pinned one; keeps only the codes the Classics' files name.
"""
import csv
import hashlib
import io
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
CLASSICS = os.path.join(HERE, "..", "data", "classics")
URL = "https://www.retrosheet.org/parkcode.txt"
SHA256 = "684054aba6f8e5e38331b61905eeef2e5df0ea201a3453538012db4afa64bc9f"
CREDIT = ("The information used here was obtained free of charge from and is copyrighted by Retrosheet. "
          "Interested parties may contact Retrosheet at \"www.retrosheet.org\".")


def main(path):
    raw = open(path, "rb").read()
    sha = hashlib.sha256(raw).hexdigest()
    if sha != SHA256:
        sys.exit(f"{path}: SHA-256 {sha}, expected {SHA256}")
    codes = sorted({json.load(open(os.path.join(CLASSICS, f))).get("site") for f in os.listdir(CLASSICS)
                    if f.endswith(".json") and f != "parks.json"} - {None})
    rows = {r["PARKID"]: r for r in csv.DictReader(io.StringIO(raw.decode("utf-8-sig")))}
    parks = {}
    for code in codes:
        r = rows[code]
        parks[code] = {"name": r["NAME"], "city": r["CITY"], "state": r["STATE"]}
    out = {
        "parks": parks,
        "source": {
            "name": "Retrosheet park codes (parkcode.txt)",
            "files": [{"url": URL, "sha256": SHA256, "bytes": len(raw)}],
            "retrieved": "2026-12-13",
            "terms": "Retrosheet notice (https://www.retrosheet.org/notice.txt): any use is allowed; the notice must appear prominently. No guarantee of accuracy.",
            "credit": CREDIT,
            "changes": "Only the park codes the Classics' event files name; only name, city and state.",
        },
    }
    with open(os.path.join(CLASSICS, "parks.json"), "w") as f:
        json.dump(out, f, indent=1, ensure_ascii=False)
        f.write("\n")
    print(json.dumps(parks))


if __name__ == "__main__":
    main(sys.argv[1])
