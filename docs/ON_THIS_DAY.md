# ON THIS DAY: that day's news during each Classic

While a Classic replays, the ticker becomes a crawl labelled **ON THIS DAY · \<date\>** with that day's news, from
Wikipedia's Current events portal page for the game's date. It uses the ticker's crawl mode (`UpdateCrawl`,
[TICKER.md](TICKER.md)): each item is a section tag in amber (POLITICS, WORLD, SCIENCE…) and a one-line headline,
and the credit line crawls after the last item:

> News: Wikipedia, Current events portal, CC BY-SA 4.0

## The items

`data/on_this_day.json`, one entry per Classic date, each from that day's page at a fixed revision:

| Classic | Label | Page (revision) | Items |
|---|---|---|---|
| 2016 NBA Finals Game 7 | ON THIS DAY · JUNE 19, 2016 | Portal:Current events/2016 June 19 (1099526525) | 5 |
| Kobe Bryant's 81 | ON THIS DAY · JAN. 22, 2006 | Portal:Current events/2006 January 22 (1343405469) | 2 (the page has 4) |
| Rams 54, Chiefs 51 | ON THIS DAY · NOV. 19, 2018 | Portal:Current events/2018 November 19 (1256031734) | 4 |
| 2024 World Series Game 1 | ON THIS DAY · OCT. 25, 2024 | Portal:Current events/2024 October 25 (1273130348) | 3 |
| 2016 Daytona 500 | ON THIS DAY · FEB. 21, 2016 | Portal:Current events/2016 February 21 (1131709839) | 5 |

```bash
scripts/on_this_day.py --list
```

Rules, all checked by `scripts/verify_on_this_day.py`:

- **Source text kept.** Each item stores the page's text for it (wiki markup removed, links as their text), its
  section and topic. Where an item is longer than 125 characters the stored text is its first 125 characters
  (`source_excerpt: true`), and the headline uses only what that excerpt says.
- **Headlines** are the page's facts rewritten only to fit 90 characters, in capitals: every number and every word
  of the headline is in the source text or its topic line (a few joining words aside), and no opinion words the
  source doesn't use.
- **Tone.** Skipped: attacks and armed conflict, disasters, deaths, crimes, and the Classic game itself. Each date
  records what was skipped. The two LAW items are lawsuits, from the pages' "Law and crime" sections.
- **Tags** are the page's own section names (Politics and elections → POLITICS, International relations → WORLD,
  Arts and culture → CULTURE, Science and technology → SCIENCE, Business and economy → BUSINESS, Sport(s) →
  SPORTS, Law and crime → LAW); NEWS where the page has no sections (2006).
- **Fewer, never padded.** A date with fewer than 4 usable items shows fewer, and the data says why (Jan 22: the
  page has 4 items, one is the pipeline explosions and one is Kobe's 81; Oct 25: most items are war and attacks).

```bash
python3 -I scripts/verify_on_this_day.py
```

## In the demo

`scripts/demo.sh` checks the data before anything goes on air, then at the start of each Classic sends that date's
crawl (`otd MM-DD`) and takes the ticker in; it stays on through the Classic (DATA DELAYED holds it during Kobe's
section) and goes off with the clear. Each Classic's checkpoint expects the ticker on air.

Send one by hand:

```bash
. scripts/rc_lib.sh; rc_call "$(find_actor CCTicker)" UpdateCrawl "$(python3 -I scripts/on_this_day.py 06-19)"
```

## What you should see

| Classic | Ticker |
|---|---|
| Game 7 | **ON THIS DAY · JUNE 19, 2016** │ POLITICS ROME VOTES IN A RUNOFF ELECTION FOR A NEW MAYOR │ WORLD OVER 50,000 PROTEST IN NAHA… │ CULTURE PAN-ORTHODOX COUNCIL… │ POLITICS THOUSANDS ARE REPORTED TO HAVE MARCHED… │ SPORTS DUSTIN JOHNSON WINS THE 2016 U.S. OPEN… │ the credit, dimmed |
| Kobe | **ON THIS DAY · JAN. 22, 2006** │ NEWS EVO MORALES IS INAUGURATED… │ NEWS BRITISH DIPLOMATS ARE ACCUSED OF SPYING… │ credit |
| Rams–Chiefs | **ON THIS DAY · NOV. 19, 2018** │ SCIENCE NASA SELECTS JEZERO CRATER… │ BUSINESS TURKSTREAM'S 930-KM… │ BUSINESS DAVID'S BRIDAL… │ LAW CNN DROPS ITS LAWSUIT… │ credit |
| World Series | **ON THIS DAY · OCT. 25, 2024** │ POLITICS KIRIBATI VOTES… │ POLITICS ONTARIO PLANS… │ LAW DELTA AIR LINES FILES A LAWSUIT… │ credit |
| Daytona | **ON THIS DAY · FEB. 21, 2016** │ POLITICS COMOROS VOTES… │ POLITICS NIGER VOTES… │ POLITICS EXIT POLLS… │ POLITICS THE DEBATE SERIES… │ WORLD THOUSANDS PROTEST IN TOKYO… │ credit |

The label block fits the date (about 300 px); tags amber, headlines white, the credit dim; letters come and go
cleanly under the label block and the right end cap. No new editor steps: the ticker is the one placed for scores.
