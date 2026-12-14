# Decisions (unattended run)

One line each: the decision, then why.

- Motion check reads the editor's level viewport (FViewport::ReadPixels) on consecutive frames, not the scene capture: the capture path already turns temporal AA off, so it can't see the smear the operator sees.
- If no level viewport is piloting ProgramCamera, the motion check sets the first perspective viewport to pilot it: that is the program view, and it changes only editor view state, not the level.
- StartMotionCapture allowlist row added to Config/DefaultRemoteControl.ini (the per-user Saved RemoteControl.ini holds no allowlist entries, so the project file's rows load on restart).
- Anti-aliasing for the program: FXAA (r.AntiAliasingMethod=1), not none: no history so nothing smears, and text edges stay smooth (no AA would make thin letters jagged).
- Motion blur off with r.MotionBlurQuality=0 in project settings rather than on ProgramCamera's post process: it holds for every camera and needs no level edit.
- Crawl letters snapped to whole canvas pixels (1 canvas px = 1 output px at 1080p).
- The editor viewport piloting ProgramCamera is put in game view (no grid): the measured TSR baseline showed the editor grid behind the program.
- Motion check limits: moving text may have edges at most 15% + 0.6 px wider than at rest, and (crawl) at most 1.15x the edges per row (1.2x for cards and lower thirds); under TSR the crawl reached 1.31x, with FXAA 1.03x. Rolling digits skip the edge count (two digits overlap by design mid-roll).
- Camera rig: frame checks wait (up to 15 s) for the camera to be back on the program frame, so a checkpoint never judges a moved frame.
- Shot chart: kept the 22° tilt and aimed the court at the camera (scale and shift about the half-court edge so it projects where the flat edge would); lowering the tilt alone still spilled at 8° and looked flat.
- Spray chart: labels pick the first of eight spots round the marker that covers no marker or label, so the label stays next to its own ball.
- Force-quit (kill -9) an Unreal instance I had started that was stuck on a "Save Content" prompt at quit: the only unsaved changes were my tests' (property writes), the restore list was empty, and discarding them writes nothing. A save made at 20:49 by someone at the editor is left on disk, uncommitted (see NEEDS_WILL.md).
- Tests write properties over Remote Control with GenerateTransaction=false, so the level isn't marked changed and quitting doesn't prompt.
- Crawl: the whole run moves in whole pixels and each letter keeps its exact place within it (rounding each letter separately made small credit text unevenly spaced).

## ON THIS DAY items approved (rules: neutral one-line headlines from the page's own text; no attacks, disasters, deaths, crimes; not the Classic itself)

- ON THIS DAY · JUNE 19, 2016  (2016 NBA Finals Game 7; Portal:Current events/2016 June 19, oldid 1099526525): 5 item(s)
    - POLITICS  ROME VOTES IN A RUNOFF ELECTION FOR A NEW MAYOR
    - WORLD     OVER 50,000 PROTEST IN NAHA, OKINAWA, AGAINST THE U.S. MILITARY PRESENCE
    - CULTURE   PAN-ORTHODOX COUNCIL, THE FIRST OF ITS KIND IN A MILLENNIUM, OPENS ON CRETE
    - POLITICS  THOUSANDS ARE REPORTED TO HAVE MARCHED IN THE VILLAGE OF WUKAN, GUANGDONG, CHINA
    - SPORTS    DUSTIN JOHNSON WINS THE 2016 U.S. OPEN, HIS FIRST MAJOR
- ON THIS DAY · JAN. 22, 2006  (Kobe Bryant's 81; Portal:Current events/2006 January 22, oldid 1343405469): 2 item(s)
    - NEWS      EVO MORALES IS INAUGURATED AS BOLIVIA'S FIRST INDIGENOUS AMERICAN PRESIDENT
    - NEWS      BRITISH DIPLOMATS ARE ACCUSED OF SPYING ON RUSSIA USING A FAKE ROCK
- ON THIS DAY · NOV. 19, 2018  (Rams 54, Chiefs 51; Portal:Current events/2018 November 19, oldid 1256031734): 4 item(s)
    - SCIENCE   NASA SELECTS JEZERO CRATER AS THE LANDING SITE FOR THE MARS 2020 ROVER
    - BUSINESS  TURKSTREAM'S 930-KM OFFSHORE SECTION, BETWEEN RUSSIA AND TURKEY, IS COMPLETED
    - BUSINESS  DAVID'S BRIDAL FILES FOR CHAPTER 11 BANKRUPTCY
    - LAW       CNN DROPS ITS LAWSUIT AFTER THE WHITE HOUSE RESTORES JIM ACOSTA'S PRESS PASS
- ON THIS DAY · FEB. 5, 2017  (Super Bowl LI; Portal:Current events/2017 February 5, oldid 1251963717): 6 item(s)
    - POLITICS  TRAVEL BAN REMAINS SUSPENDED AS THE NINTH CIRCUIT DENIES THE JUSTICE DEPARTMENT'S REQUEST
    - POLITICS  IRAN ALLOWS VISAS FOR THE UNITED STATES WRESTLING TEAM AT THE 2017 WORLD CUP
    - POLITICS  MORE THAN 600,000 PEOPLE PROTEST IN ROMANIA AGAINST THE GRINDEANU GOVERNMENT
    - POLITICS  SERBS TEAR DOWN A WALL IN MITROVICA AFTER EUROPEAN UNION AND UNITED STATES MEDIATION
    - POLITICS  LIECHTENSTEIN GENERAL ELECTION: A COALITION GOVERNMENT UNDER PRIME MINISTER ADRIAN HASLER
    - SPORTS    CAMEROON WINS THE 2017 AFRICA CUP OF NATIONS WITH A 2–1 VICTORY OVER EGYPT
- ON THIS DAY · OCT. 25, 2024  (2024 World Series Game 1; Portal:Current events/2024 October 25, oldid 1273130348): 3 item(s)
    - POLITICS  KIRIBATI VOTES FOR PRESIDENT AMONG THREE CANDIDATES, INCLUDING INCUMBENT TANETI MAAMAU
    - POLITICS  ONTARIO PLANS TO BAN INTERNATIONAL STUDENTS FROM MEDICAL SCHOOLS
    - LAW       DELTA AIR LINES FILES A LAWSUIT AGAINST CROWDSTRIKE AFTER ITS GLOBAL OUTAGES IN JULY
- ON THIS DAY · OCT. 17, 2025  (2025 NLCS Game 4; Portal:Current events/2025 October 17, oldid 1323850341): 2 item(s)
    - LAW       THE PORTUGUESE PARLIAMENT APPROVES A BAN ON FACE VEILS
    - POLITICS  MONGOLIAN PRIME MINISTER GOMBOJAVYN ZANDANSHATAR IS OUSTED BY THE STATE GREAT KHURAL
- ON THIS DAY · FEB. 21, 2016  (2016 Daytona 500; Portal:Current events/2016 February 21, oldid 1131709839): 5 item(s)
    - POLITICS  COMOROS VOTES IN A PRESIDENTIAL ELECTION WITH 25 CANDIDATES
    - POLITICS  NIGER VOTES IN A GENERAL ELECTION
    - POLITICS  EXIT POLLS: BOLIVIAN VOTERS REJECT A CONSTITUTIONAL AMENDMENT ON PRESIDENT MORALES
    - POLITICS  THE DEBATE SERIES PILIPINAS DEBATES 2016 KICKS OFF IN CAGAYAN DE ORO
    - WORLD     THOUSANDS PROTEST IN TOKYO AGAINST THE RELOCATION OF A U.S. MILITARY BASE ON OKINAWA

## Item 4: Super Bowl LI

- Spikes count as pass attempts in build_sb51.py: official stats do (Ryan 17/23 needs his spike); the Rams–Chiefs builder is unchanged.
- QB duel as the "QB line card": it carries a credit line, unlike the stat card, and shows both quarterbacks.
- Card slot: Brady's pass chart while NE has the ball, the QB line card otherwise (same rule as Rams–Chiefs).
- White's line on the stat card as RECEIVING | RUSHING columns (REC / CAR, YARDS, TD); two-point tries left out of both.
- DOWN 28–3 lower third goes up after the extra point at 3RD 8:31, when the bug shows 3–28.
- "First Super Bowl decided in OT" comes from Wikipedia (pinned revision 1391201419) with the CC BY-SA credit on its lower third; everything else is from nflverse.
- Bug status FINAL/OT at the end (fits the 12-character status).
- --jump starts two minutes of game time before Amendola's tying two-point catch, so the jump shows the tie and OT.

## Item 5: 2025 NLCS Game 4 (Ohtani)

- Retrosheet's 2025 post-season files are out (events/2025post.zip, retrieved 2026-12-12), so the play-by-play comes from Retrosheet with its notice; Wikipedia only for the sweep, NLCS MVP and "first pitcher" facts (pinned revisions).
- Innings pitched: 6.0, from the data (18 outs); he faced two batters in the 7th without an out ("six-plus" elsewhere). On air: 6.0 IP.
- build_ws_g1.py's body became build(...) so build_nlcs_g4.py reuses the same parser and refusals; ws_2024_g1.json rebuilt byte-identical.
- Pitch card only for Ohtani's plate appearances (batting or pitching), so the replay is about him; other plate appearances clear it.
- Two-way stat card: AT THE PLATE | ON THE MOUND columns with paired rows (H-AB / IP, HR / K, RBI / H, RUNS, BB): the card has two value columns.
- --highlights mode (his 4 PAs, the 10th K, his exit, the end) for the demo: about 2 minutes at 5x, which the 5x-or-slower rule allows in an ~8-minute demo.
- Lower thirds whose fact comes from Wikipedia carry "SOURCE: WIKIPEDIA (CC BY-SA 4.0)": the article title doesn't fit in 56 characters; the docs and timeline name the article and revision.
- A new lower third waits for the one on air (replay clock waits too), so none is cut short.

## Item 6: CLEAR and the rundown

- No rundown existed (none in this repo; the web app's broadcast feature has none), so scripts/rundown.sh is new: keys 1-7 run each Classic's replay at 5x with 7 s holds, C runs scripts/clear_all.sh, D dry-runs everything; keys can be passed as arguments for scripting and testing.
- clear_all.sh skips (and names) an actor that isn't placed instead of failing, so it still clears a partial level; any refused call fails it.
- Ctrl+C in the rundown stops the running item, not the rundown (a trap handler, so replays still get KeyboardInterrupt).

## Item 7: the videos

- Segments live in scripts/demo_lib.sh; the five demo scripts are one-line run_demo calls, so the full run and the sport videos can't drift apart.
- demo.sh runs about 11 minutes, not 8: seven Classics at 5x with 7 s holds don't fit; every replay already uses its shortest mode (jumps, Ohtani highlights). The 5x-or-slower rule wins over the length.
- Ohtani's walk left out of --highlights (it's on the stat card) to save about 20 s.
- Camera push-ins come from the replays (--camera, scripts/camera_cue.py) so they land exactly on the held moments; the push focuses the graphic carrying the moment (lower third; the pitch card for Freeman's slam; the photo finish card). Kobe's 81 gets the court orbit instead.
- A refused camera cue stops the demo (it means a moment went by without its push); the replays themselves only print it, since the camera is dressing.
- Game 7, Super Bowl LI and the NLCS: the replay's own opener is the section lower third (it carries the data credit); the other four get a section lower third from the demo.
- Final states held 6 s (key moments 7 s), within the 6–8 s rule.

## Item 8: final test and recordings

- Videos not rendered unattended: the in-engine capture (StartMotionCapture) takes at most 30 frames per call and analyses each one, so continuous frames would need a new recorder in C++; screen capture (ffmpeg avfoundation) and writing to ~/Desktop can raise macOS permission prompts. REPORT.md gives the one-line command per video instead (ffmpeg screen capture, H.264, -preset veryfast, into ~/Desktop/broadcast-videos/).
- Final demo.sh: after the editor was quit from outside a run (orderly exit at 21:59) and two reruns ran throttled with another app in front and the machine in active use (idle 0 s), I stopped live runs instead of repeatedly pulling the editor forward over someone using the Mac; the clean end-to-end run is in NEEDS_WILL.md. Every sport video passed live in full, and the full run passed its first six segments.

## Before recording, 1: the empty lower third

- Not reproduced in the ProgramCamera render (frame checks at that hold were clean, and the log shows each lower third taken out and finished); what was seen matches a take-out caught partway (the text goes first, then the plate, then the bar) on a viewport that wasn't redrawing. Fixes: the frame check now fails any graphic that draws plates with no text on them (@emptyplate), on air or mid-transition, and the motion capture sets the viewport it pilots to realtime. The lower third already refuses an empty headline.

## Before recording, 2: push-ins inside title safe

- A whole-frame camera push can't keep everything inside title safe: the bug sits on the top margin and the ticker on the bottom one, so any zoom pushes one of them out (the football bug at Everett's TD). Every graphic but the focus now rides with the camera (moved by the camera's own offset, so it stays exactly put on screen, as a broadcast's screen-locked layer would); only the focus grows. Its growth point and amount are chosen so it stays inside title safe and 8 px clear of every other on-air graphic (bug: grows from the 96,54 corner; lower third: from the left margin), less 0.5% for parts drawn in front of the canvas plane. The orbit does the same (the others turn with the camera).
- GetCanvasRect takes the ride offset off, so slot and overlap checks during a move still use the program rectangles.
- The frame report now fails any on-air graphic drawn outside title safe (2 px slack). Every push's peak frame is checked in the replays (camera_cue.py) and in test_camera.sh (bug, lower third with bug and ticker, orbit).

## Before recording, 3: minimum text size

- Floors: 18 px for body text, labels, legends and DATA DELAYED captions; 15 px for credit and source lines (the frame check tells them apart by the part's name, Credit… / Source…). Measured as drawn through the camera (world size x scale, projected), so a court label on the tilted 3D court counts at its projected size (the shot chart's stack labels went from 20 to 23 to reach 18 px).
- A string too short to judge now fails; one or two thin letters ("1", "1B") are judged on ink alone instead of row crossings, which they can't show.
- Reflow, not cuts: legends spaced wider (pass chart), footers moved up a few px (spray chart, pitch card) so two 15 px credit lines fit; the Retrosheet notice still appears in full on two lines.
- Spray chart ball labels at 18 px sit on a dark chip so they read over the markers they land on.
- The graphic tests mostly don't run the frame check, so a new test, test_textsize.sh, shows each Classic's graphics with real data (and DATA DELAYED) and checks every frame: all pass with 0 strings too small (were up to 23).

## Before recording, 6: transforming charts

- Each second view is computed in the actor from the rows it already shows (no new data, nothing sent twice), and its read-back is checked to add up to the first view (areas = FG, bands = zones, columns = balls plotted).
- Shot chart areas: RIM within 4 ft of the hoop; PAINT the rest of the lane (16 ft wide, to the free-throw line); a 3 is a corner 3 when it's below where the corner lines meet the arc (the 3-point value in the data decides 2 or 3, never the spot). Each area's ring grows with the square root of attempts so a 14-shot area doesn't swamp the court.
- Pass chart: SHORT takes in behind the line and 0-9 (the usual short / intermediate / deep split at 10 and 20 air yards); the line of scrimmage closes up as the two merge.
- Tower → photo finish is one call on the tower: the card comes in with its rows held, the tower's rows fly to the card's row spots (taken from the card's own placed rows, so they land exactly), then the card's rows take over and the tower goes out. Refused unless the card's rows are the tower's first rows in the same order, so the flight can never carry a different finish.
- Text in a transform never shrinks below the minimum: the tower's rows grow (19 to 24 px); markers shrink, but their counts are drawn at full size from the start and count up.
- Where in the videos: Kobe's chart turns to areas after the orbit (DATA DELAYED beat 1 s shorter); Rams' hold swaps the duel for Mahomes' pass chart and folds it into SHORT / MEDIUM / DEEP; the World Series spray chart turns to totals in its hold; at Daytona the tower pages through all 40, then its top four fly into the photo finish card (instead of the card coming in beside the paging tower). Segment lengths stay within a second or two of before.
- The motion check compares each transform with frames at rest; the tower flight's rest frames have the tower and the card both on air, the same rows as mid-flight (with only the tower, the extra card rows counted as doubling).
- The motion check reads the editor's viewport: it needs the editor window full size (it opened at 901x858 after a rebuild, and the capture showed an unlit scene); it was maximized before the run.

## Before recording, 4: title and credit slates

- One full-frame graphic (CC Slate) serves both the openers and the end card. It covers the whole title-safe area, so TakeIn is refused while anything else is on air; each Classic's segment opens with it after CLEAR.
- Every fact comes from the data files (scripts/slates.py, which `check` verifies against them): event, date and venue. The ballpark name for the two Dodger Stadium games comes from Retrosheet's park codes (data/classics/parks.json, built by scripts/build_parks.py), and the game number in the series from Retrosheet's own game ids (build_ws_g1.py now writes series_game: WS 1, NLCS 4). Nothing typed in by hand.
- Wording: "CLASSIC" kicker and a REPLAY tag on each opener; titles as the data names the game (Kobe's 81 as TOR AT LAL; Rams 54, Chiefs 51; Super Bowl LI).
- End card: every credit line in full, 24 px; the Retrosheet notice on two lines, never shortened; a line that wouldn't fit in full is refused rather than cut.
- Each opener holds 2 s, the end card 4.5 s plus a frame check of each.
- The slate was placed in level Main by scripts/place_actors.py (editor Python: spawns the missing class at its canvas spot, yaw -90, saves the level).

## Before recording, 5: four graphics per page

- One reusable left panel (CC Left Panel), not one graphic per Classic: rows of label, value, note and an optional bar cover every story asked for. It shares the left slot with the leader tower (ECCSlot::Tower, now named "left" on screen and in the docs; the enum keeps its name so saved levels load), so Daytona keeps the tower there and the two can never be on air together.
- Placement 96,256, 400x530: the tower's spot. It ends at y 786, so the lower third (from 800) never collides with it and no swap is needed; every lower-third moment was frame-checked with the panel on air.
- What each shows, all counted from the data file (scripts/left_panel.py; `check` ties each final to the data): Game 7 key moments THE BLOCK / THE SHOT / THE STOP / FINAL with the score at each (quoted facts; empty until reached); Kobe's 81 points by quarter (14, 12, 27, 28; each checked against the timeline's end-of-quarter totals) with a bar building to 81; Rams-Chiefs touchdowns, the latest seven (14 in all), scorer from the score change, so the two defensive touchdowns read RETURN; Super Bowl LI from ATL 28-3 through each New England score to 34-28 in OT; World Series Game 1 the line score by inning; Ohtani his strikeouts and home runs by inning (10 K, 3 HR).
- Kobe's segment had no bug: it now has a score bug from the timeline's own team scores and clock at each of his shots (TOR at LAL, 122-104 final), so it has four on air like the rest.
- Credits: each panel carries its data's credit in full. The Retrosheet notice needs four lines at 15 px; the panel allows four and fits fewer rows instead of cutting it.
- The slots test now checks a full page in the rendered frame (bug, card, ticker, left panel, and with a lower third), and the left slot's hand-overs.


## Before recording, 7: what the live runs found

- The push-in peak checks failed on the left panel's rows that hadn't happened yet: their dim "—" drew no ink in the broadcast font. A pending row now shows only its dim label, with no value text (the read-back still says "—").
- In the slower full run, one peak frame caught THE BLOCK's lower third flipping out: the held lower third's 7 s ran out before the background peak check had grabbed its frame. A held lower third now stays on air until its peak check ends (camera_cue.peak_pending), in every replay.
- demo.sh ran 11:53 with the slates, the transforms and the end slate added. (A trim back to 11 minutes was started, then superseded by the slower pacing below, which lifts the time limit.)

## Before recording, 8: slower pacing

- Replays at 3x (2x and 3x added to every replay's --speed choices): 3x keeps the longest segments (Super Bowl LI, Ohtani) watchable while each play stays on screen two-thirds longer than at 5x; at 2x those two segments would each run over six minutes.
- A card stays on air at least 8 s before another replaces it (scripts/pacing.py, used by every replay that swaps cards). A swap asked for sooner is skipped and asked again at the next event; the last swap of a replay waits out the rest of the 8 s instead, so each replay still ends on its final card. Data updates inside a graphic (the score, the next pitch, the next shot) are not swaps: the graphic stays, its numbers update.
- Lower thirds 9 s (were 5-6 s); key moments held 11 s (were 7 s); each segment's final state 10 s (was 6 s); leader tower pages 9 s (were 4 s); Game 7's quarter steps 6 s and its moments at least 4 s apart; Kobe's last 13 shots every 3 s (were 1.8 s), starting 9 s after the chart comes in; DATA DELAYED shown 5 s.
- Each transform: the chart holds its first view 9 s, transforms, then holds the new view 9 s.
- 2 s of empty frame after every CLEAR before the next title card; the end credits stay up about 11 s.
- No time limit: demo.sh runs about 20 minutes.

## Before recording, 9: team colours

- Source: each team's Wikipedia article, the infobox "colors" field (its colour boxes, in the order listed), read through the MediaWiki API at a fixed revision; data/team_colors.json keeps the article, the revision id and time, a permalink and the listed names and hex values (CC BY-SA 4.0). scripts/team_colors.py fetch rebuilds it (one request every 3 s, after Wikipedia rate-limited a faster first pass); check verifies it.
- Primary = the first colour listed, secondary = the second. These are each team's colours as the article lists them now, not necessarily what was worn on the day of a Classic (the Rams' 2018 colours, for one, differ). Noted, not adjusted: adjusting would mean picking colours from another source by hand.
- Contrast: the accent is used two ways. Bars, stripes, edges, highlights and markers need 3:1 against the panel (#0E121A); the accent where it is text (kickers, notes, results) needs 4.5:1. A colour that falls short gets a lighter version, mixed toward white 1% at a time until it passes; the file says so and by how much ("bar_from"/"ink_from"). Only Toronto's and Kansas City's reds pass as bars as listed; the navies (Patriots #002244, Yankees #132448, Brewers #12284B: the known dark-navy case) and the purples need the most. No team colour is used for body text: names, scores and numbers stay white.
- Unreal enforces the same floors: SetTeamAccent (every graphic) and SetTeamColors (the basketball score bug, which gained team stripes) refuse a colour under them and change nothing; test_teamcolors.sh checks the refusals with the listed navies.
- Who gets which colour: bugs carry both teams' stripes (the football bug's possession marker takes the team's stripe colour); each Classic's cards, charts and left panel take its featured team's accent (Game 7 Cleveland, Kobe the Lakers, Rams-Chiefs the Rams, Super Bowl LI New England, both baseball Classics the Dodgers), except a pass chart, which takes its passer's team; a lower third takes the colour of the team whose moment it is (a touchdown's scoring team, the batter's team), else the featured team. The ticker, the slates and racing stay in the neutral palette. CLEAR puts every graphic back to the palette accent.
- Allowlist: SetTeamAccent on all fifteen graphic classes, SetTeamColors on CCScoreBug.

## Before recording, 10: background photos

- Source: Wikimedia Commons only, found through the Commons API (file search, then each file's imageinfo with its extended metadata); data/backgrounds.json keeps the file page, the file revision and time, author, licence and licence URL, the original's size and SHA-1, what was changed, and the SHA-256 of the file committed. Only public domain, CC0, CC BY and CC BY-SA are accepted; scripts/backgrounds.py check refuses anything else and any file whose checksum doesn't match.
- Picks: Oracle Arena (Game 7), the Staples Center (Kobe's 81), the Coliseum (Rams-Chiefs), Dodger Stadium (World Series Game 1 and the NLCS), Daytona International Speedway (the Daytona 500). Super Bowl LI uses the Houston skyline: the free NRG Stadium photos on Commons were taken at Super Bowl events and show the league's branding and a player banner, which the brief rules out.
- People: every photo was checked at full size for people and logos. The Staples Center photo (Carol M. Highsmith, Library of Congress, public domain) had a parking attendant at the left edge and a passer-by at the entrance: the left 150 px and the bottom 281 px are cropped off, so it shows the building and no street level. The venue's own lettering (STAPLES Center) stays: it is the arena's name, not a team or league logo. The other photos have no one identifiable.
- Treatment in Unreal, not in the files: blur (three box passes, radius 7 at 1280 px wide) and darkening to 42 %, at load time, so the committed files are the Commons photos only scaled (and the one crop). All six measure a mean luma of 34-58 and a brightest of 86-105 after treatment; the frame check fails a photo above mean 70 or brightest 140.
- Motion: a slow drift, at most 2 % of the frame on a 40 s cycle (about 3 px a second); the photo stands far behind the graphics, so a push-in or the court orbit moves it a little against them, as a real background would.
- Credit: "Photo: <author>, Wikimedia Commons, <licence>" (public domain reads "public domain"), 15 px on its own dark plate at the bottom right above the ticker, wherever that photo is up; while a full-frame slate covers it, the slate carries the same line, and the end slate lists every photo credit.
- It isn't placed in the level: CC Camera Rig spawns it (transient) on the first SetBackground, so Main.umap is unchanged. The frame check captures the frame twice when a photo is up: legibility and contrast are judged over the photo, stray ink and empty plates without it.
- The demos turn backgrounds on (each title slate puts up its Classic's photo; CLEAR fades to black). BACKGROUND=0 runs them on plain black for overlays and keying, and leaves the photo credits off the slates.
- Found on the way: PlaceBox hid a zero-size plate but not its depth edge, so a plate hidden by size could leave its edge drawn. It now hides the edge too.
- Allowlist: SetBackground and ClearBackground on CCCameraRig.

## Before recording, 11: count tracker on the pitch card

- No pitch dots: Retrosheet has no pitch locations and Statcast's terms don't allow MLB's data. The pitch card gains a count tracker in its right column instead: a strike-zone outline (with a plate under it) that is never filled, ball / strike / out lights (filled white = on, dim = off; three ball lights, two strike, two out, as on a ballpark board), "LAST: <what the latest pitch was>", and "Pitch locations not in the data." at credit size under it. The read-back ZoneMarks is always 0, and the test checks it.
- Not a location chart: the zone holds nothing at all, the lights sit beside it and the note says why. With nothing inside, it reads as a count board; kept.
- The lights show the count after the latest pitch. Ball four and strike three end the at-bat, so the lights stop at three balls and two strikes and the result line says WALK or STRIKEOUT. Outs are the outs when the at-bat began (the same as the situation line), never a third out: the result says what the at-bat did. They come from the data (outs_before of the plate appearance's first event) through a new Outs parameter (0-2; anything else is refused).
- Room: the tracker uses the right column, which only rows 9-16 of a very long at-bat would need. No at-bat in either Classic has more than 8 pitches; if one did, the rows would take the column and the tracker would step aside (tested with a made-up 18-pitch at-bat).
- No new remote function: Outs is a new parameter of UpdatePitchSequence, already allowlisted.

## Next round, 2: one credit strip per segment

- One strip above the ticker lists every credit for what is on screen: data sources and the background's credit, each once, in caps at 24 px in the ticker's font. Cards, the left panel and the ticker's crawl no longer draw credits; the photo's corner credit is gone. Slates keep their credit lines (they cover the strip).
- Size, measured from the font file at 24 px: Retrosheet's notice in full is 1565 px, so it fits the 1684 px line on its own; it always takes the first line, in the brighter text colour ("in full and prominent"). Every other credit is placed whole on a line (never split mid-credit). The worst case is the Ohtani segment: the notice, two Wikipedia articles, the crawl's Wikipedia credit and the photo take three lines. So the strip grows up from the ticker to at most three lines (868 to 960), and the frame was re-laid to keep it clear: the lower third is 120 px tall at 740 to 860 (was 140 at 800), the left panel and the tower are 476 tall ending at 732 (were 530, ending at 786), and the three tall charts moved up 30 px to 56 to 860 (title safe starts at 54). Done in code (a layout offset), so Main.umap is unchanged.
- Each graphic's data credit: the credit its update carries, or SetCredit (new, on fourteen graphic classes; the slate has none). scripts/credits.py gives each segment's credits from the data files only: Game 7 Wikipedia for the bug, stat card and lower thirds; Kobe's ESPN play-by-play for the bug and the shot chart; nflverse for the football bugs, stat cards and lower thirds (plus Wikipedia's Super Bowl LI article for that game's lower thirds, which use its facts); Retrosheet for the baseball bugs, stat cards and lower thirds (plus the two Wikipedia articles in the NLCS, whose facts appear there); Wikipedia's Daytona 500 article for that race's lower thirds. A graphic gets a credit for every source it may show in that segment, so a credit can be listed for a moment when the graphic only shows one of them; nothing on screen goes uncredited.
- Checks: the frame check fails a credit missing from the strip and credits that overflow it; in the demos it also fails any graphic on air without a credit. scripts/credits.py check measures every credit against the strip's width.
- Allowlist: SetCredit on CCScoreBug, CCTicker, CCLowerThird, CCStatCard, CCShotChart, CCFootballBug, CCQBDuel, CCPassChart, CCBaseballBug, CCPitchSequence, CCSprayChart, CCLeaderTower, CCPhotoFinish, CCLeftPanel (101 rows in all).

## Next round, 3-6 (committed on wip-sunday)

- ON THIS DAY: only the Sports section of Wikipedia's Current events page for each date, fixed revisions, each item verified against an article or a data file (data/on_this_day.json). A date with fewer than 3 sports items shows what exists; Jan 22 2006, Oct 17 2025 and Feb 21 2016 have none (no section, or the one item disagrees with the data by a thousandth of a second), so those segments run without a crawl.
- Backgrounds as clips: drone or blimp video from Wikimedia Commons where a usable clip exists (downtown Los Angeles for Kobe's 81 and Rams-Chiefs; the blimp over Daytona), otherwise a slow push and pan across an aerial photo (Oakland, Dodger Stadium, Houston). H.264 MP4 through Media Framework, looped forward and back. The Staples Center photo is gone (its STAPLES sign); the NRG flyover was rejected (sponsor lettering, event branding).
- Game 7, last 5:00: ESPN's game summary (the source and terms of Kobe's 81) has a court spot for every shot. Both teams on one court, Cavaliers wine and Warriors blue (lightened to 3:1 on the panel), made disc / missed X, per-team FG, 3PT and FT under the court. Checked: 7 and 2 points take 86-87 at 5:16 to the 93-89 final.
- House style: every letter at least 24 px at 1920x1080 and in capitals, enforced where text is placed and failed by the frame check. The line score is a table (innings 1-10 and R); Kobe's zone labels sit beside their rings; Game 7's key moments appear as they happen.
- Brightness: Unreal shows a clip about 1.5-2x as bright as the file measures. Clips are 0.47 of the source, with an extra x0.5 behind the left panel, the right card and the bottom band; the frame check judges brightness behind those areas.

## Final round, 1-2: the background is locked to the camera and fills the frame

- The clip was placed once, in front of the program camera, 35 % larger than the frame and drifting. A push-in then magnified it (Game 7's peak frame: mean 73, brightest 175) and the dark zones no longer sat behind the graphics. Now it is placed square to ProgramCamera's current view every frame, exactly the frame's size (16:9 on 16:9, 0.5 % over to hide the edge), with no drift: push-ins and the orbit move the graphics only. The clips already move (video, or a photo's push and pan).
- Cover, not fit: the plane is the frame's own aspect, so no bars. The frame check fails a left or right edge column that is more than 90 % pure black while a background is on.

## Final round, 3: two or three backgrounds per Classic

- Each Classic plays a set of 2-3 clips (scripts/backgrounds.py CLASSIC): its venue from the air first, then its city's skyline or another view of the venue. SetBackground takes the set as "a.mp4;b.mp4" with one credit per line, so the allowlisted signature is unchanged. CC Backdrop crossfades to the next clip every 25 s (2 s, both layers locked to the camera); the credit strip lists whichever clips are on screen, both during a crossfade (measured: at most 3 strip lines, in the NLCS).
- New files, all photos given the same push and pan except the blimp video's second shot: Oakland's skyline (Ligocsicnarf89, CC BY 4.0) and Lake Merritt (Daniel Ramirez, CC BY 2.0); Los Angeles from Griffith Observatory, three photos (Prymden, CC BY-SA 4.0; The Fun Chronicles, CC0; Daniel L. Lu, CC BY-SA 4.0); the Coliseum from the air in 1987 (Thomas Kelsey, Los Angeles Times, CC BY 4.0); Dodger Stadium in Chavez Ravine (Carol M. Highsmith, public domain); Houston over Buffalo Bayou (Tony Webster, CC BY 2.0); the Blimp over DIS video's straight-down pass, seconds 38.5-43.75 (Tom Williams, CC BY 3.0).
- Daytona has two shots of the one video: every photo of the speedway on Commons with a usable licence shows spectators, sponsor boards or the WORLD CENTER OF RACING lettering. Also rejected: the 2017 Coliseum aerial (end-zone lettering), a Griffith terrace photo (visitors at the wall), the Dodger Stadium upper-deck photo (crowd, sponsor boards).
- End slate: authors grouped by licence on three lines of at most 125 characters (the longest line that has passed on air is 123); Kobe's 81 and Super Bowl LI share a line, so the slate stays at 12.

## Final round, 4: Game 7's last-5:00 chart right after THE SHOT

- The both-teams chart now comes on the right card when THE SHOT's hold ends (replay_g7.py --last5), built shot by shot up to Irving's three (ESPN seq 480, 0:53: CAVALIERS 2-8 FG, 2-2 3PT; WARRIORS 1-7, 0-4), and frame-checked there (demo-g7-last5). It stays through THE STOP; the free throw adds the plays up to it (ESPN's clock says 10.0 where the bug, from Wikipedia, says 10.6: cut at whole seconds); FINAL adds the last two Warriors misses, then the chart goes out and the stat card takes the slot. The replay checks the chart's team rows, read back, at THE SHOT and at FINAL; the demo checks them again after the replay.
- The chart has coordinates for every shot, so the summary version ("no court spots in the data") is not needed.

## Final round, 5: the left panel shrinks to its content

- The panel is as tall as its heading, its rows and a 6 px pad (ShownHeight; 476 at most, as before), with its top kept on canvas y 256. Game 7's key moments after FINAL no longer sit over an empty half panel. The frame check uses the drawn size, so stray ink under a short panel still fails.

## Final round, 6: slightly faster

- Replays at 4x (was 3x); key-moment holds 8 s (was 11: the push-in's 4 s in, 2 s held and 2 s back still fit); final-state holds 8 s (10), chart views 7 s (9), the end slate about 9 s (11), cards at least 6.5 s before a swap (8), lower thirds 7 s (9), Game 7's opener 7 s (9), Daytona's tower pages 7 s (9), Kobe's last 13 shots 2.5 s apart (3).
- Every graphic stays on air at least 6 s: the title slate, which a check alone kept up about 3 s, now waits out 6 s.

## After the World Series push-in: every push stays inside title safe

- The World Series push grew the pitch card 7 % around 1824,549, and the frame check found it at 1138,128,700,604: past the right edge of title safe. The zoom and the anchor were solved for the card's canvas rect, but its parts sit in front of the canvas plane and grow a little more than the rect.
- Now, before any push, the rig predicts the peak the way the frame check measures it (every visible part's bounds, projected from the peak camera position). If anything spills past title safe or into a neighbour's gap, it shrinks the room on that side by the spill and solves again: the anchor stays inside the room and the zoom comes down; after eight tries it doesn't zoom. A push with no focus (the whole frame grows) is solved the same way over every on-air graphic. The peak-frame check is unchanged.
- Credit strip: Kobe's bug and chart said "Play-by-play: ESPN game summary (play-by-play)" and the left panel "Play-by-play: ESPN game summary", so the strip listed the same source twice. credits.py now uses the panel's wording; the strip already drops exact repeats. No other segment's strip has a near-repeat (every strip in the live runs' logs was checked).

## 11:11 demo and the text fit audit

- Every segment has a replay speed and a time budget (seg_pace): Game 7 20x / 97 s, Kobe 4x / 78 s, Rams–Chiefs 10x / 57 s, Super Bowl LI 20x / 96 s (the most cut: it ran about 3 min), World Series 10x / 88 s, Ohtani 20x / 112 s, Daytona 10x / 63 s. A segment holds its final state until its budget is up (6 s at least); the end slate (7 s at least) takes up the rest, so demo.sh ends at 11:11 when the segments run to budget. Holds stay 6 s, every graphic stays on air 6 s or more, the title slates and CLEARs stay.
- The budgets come from timed runs: each is what the segment used plus its 6 s final hold, rounded. Ohtani went from 10x to 20x (about 18 s less) after it ran 9.5 s over at 10x.
- CLEAR made about 75 calls, each its own curl and python, and took 8-10 s; nine of them cost about 80 s. clear_calls.py makes the same calls from one process: about 4 s. Unreal is brought to the front before each CLEAR as well as each segment (a CLEAR at 3 fps took 49 s once).
- A busy Mac (another app in front or using the GPU) drops the editor's frame rate, and a segment can run 5-30 s long; that can't be made up, since holds are at their minimum. Timed runs 6 and 7 both lost time that way; run 7 still ended at 11:14.4.
- Text fit: every graphic checks, once per settled on-air state, that each visible text lies inside its own box, and logs any that doesn't (TEXTFIT). check_text_fit.sh drives the whole demo at 20x with short holds and lists them. The first pass found the leader tower's footer (lead changes, page) 18 px below its 476 px plate: the footer sat at y 482. Rows are now 36 px apart and the footer at 458. The ticker's crawl is exempt (it runs past the edges by design).
- The pitch card's note "PITCH LOCATIONS NOT IN THE DATA." ran past its plate at 24 px; now "NO PITCH LOCATIONS IN DATA.". The spray chart's note is "SPOTS ARE PLAY-BY-PLAY ZONE CENTRES, NOT MEASURED." Both in caps, like every other text.
- Daytona's straight-down blimp clip has the brightest frames of any background (66): behind the photo finish card it measured 75 (limit 70). It is darkened x0.35 behind the graphics instead of x0.5 (a clip can set its own "under" in backgrounds.json); the threshold is unchanged.
- Game 7's last-5:00 chart waits for THE SHOT's peak frame check before coming in: a peak frame caught it staging in, its legend drawn at 23 px.
