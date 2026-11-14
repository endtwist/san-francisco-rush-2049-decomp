# 102 — Tournament Edition network play: what the TE disk shows

Purpose: find out what the arcade **Rush 2049 Tournament Edition** (TE) did online, so the web
build's ONLINE screens (docs/101 sec. 1.1 and 5) can echo it. Facts come only from the owner's
disk images. Nothing was downloaded; nothing extracted was put in the repo.

**Confidence tags used below**
- **[code]**: confirmed by a code cross-reference or disassembly in the TE executable.
- **[str]**: inferred from strings, file names or data layout only.
- **[art]**: seen in the TE's own textures or attract movies (rendered previews, scratch only).

## 0. Summary in one screen

- **The TE had a real network feature, but it was not live online racing.** It was the
  **Midway Tournament Network (MTN)**: a store-and-forward tournament system. [code][str]
- **The link was a dial-up modem, not a T1.** Each night the cabinet rebooted into an embedded
  Linux, dialled an ISP over PPP with a PCI modem (4800–33600 bps menu options), and exchanged
  files with a tournament server over HTTP. Then it rebooted back into the game. Nothing on the
  disk mentions a T1. [str]
- **Tournaments were single-player time trials.** The game-type panel says so ("single player
  only!"). Head-to-head play stayed on the local cabinet link. [code]
- **Players identified themselves with a keypad.** They became a member with a 10-digit phone
  number, a first and last name, a handle and a PIN ("quick-logon code"). After that they typed
  the PIN at track select. [code][art]
- **After a run the cabinet said whether the time qualified** (QUALIFIED! / ALMOST! /
  TRY AGAIN!). Scores were uploaded at the next nightly call. Standings and prizes came back
  "downloaded daily". [code][str]
- **The cabinet's own attract movie spells out the flow:** HOW TO PLAY → Select Tournament
  Mode → PICK YOUR GAME → ENTER PIN # → PLAY! → WIN CASH! → MTN logo. [art]
- **Operators** set the dial-up window, phone numbers and modem options in a TOURNAMENT SETUP
  menu, and read tournament coin audits with a 50/50 Midway/operator split. [str]
- **An external LED marquee sign** showed MTN messages, tournament dates and prize lists. [code][str]
- **docs/091's `0x81151856` byte is "tournament game selected".** When set, all 7 tracks
  are available (sec. 7). [code]

## 1. Sources

| Item | What it is |
|---|---|
| `sf2049-chd/sf2049tea.chd` | TE disk (taken to be rev A). Game `/CODE/vmunix` v0.31, build date string Apr 2 2001; an older `/CODE/vmunix.013001` (Jan 30 2001) is kept beside it. |
| `sf2049-chd/sf2049te.chd` | Second TE disk. Its executable is the one docs/091 disassembled. It holds **real operating data** (Dec 2000 – Feb 2001). |
| `sf2049-chd/sf2049se.chd` | Special Edition, used for the diff. |
| `tools/arcade/fsys.py` | Read the FSYS game partition (MBR type 0x8F). |
| Scratch scripts (not in repo) | A small ext2 reader for the Linux partitions; a MIPS xref indexer (lui + addiu/**daddiu**: the TE tournament/member code builds addresses with `daddiu`, which is why docs/091 found no references into it); `tools/arcade/ncc.py` for textures. |

**Privacy.** The disks hold the operator's network login, the key-server phone number and
login, PPP secrets, a real player's name and phone number (in a score file), and a built-in
table of about 60 staff/test handles with phone-number IDs. **None of these are reproduced
here.**

## 2. What is on the TE disk that the SE disk lacks

### 2.1 FSYS game partition

| Path | Notes |
|---|---|
| `/CODE/vmlinux` | A Linux 2.2.12 kernel built by Atari Games (Jul 2000), with Midway setup code and a RocketModem driver. [str] |
| `/CODE/vmunix` (bigger: 1.65 MB vs SE 1.33 MB), `/CODE/vmunix.013001` | The TE game executable, plus an older build. |
| `/rw/mpn/…` | The **MPN** ("Midway … Network") working area. The SE has only an empty-ish `/rw/mpn/config`. |
| `/rw/mpn/config` | `[SERVER]` (host, port 8100, user, password, key host/port) and `[modem]` (dial window `range_start`/`range_end`, key-server phone, login). Values withheld. |
| `/rw/mpn/pbag/phoneline`, `session` | Phone-line options (outside line, call waiting, tone dial) and `nextDialTime`. |
| `/rw/mpn/dialtime.info`, `mpnlog.level` | Dial schedule; log verbosity. |
| `/rw/mpn/db/audits/{console,title,tour,tour_aborted,tour_non_qualify,exaudits}` | Coin, play and tournament counters. |
| `/rw/mpn/db/tour/`, `tour/rules/`, `tour.data` | Tournament definitions and rules (empty on TE-A). |
| `/rw/mpn/db/scores/score.YYYYMMDD` | **Only on the older TE disk.** Each record holds the player's full name, 10-digit phone number, 3-letter initials, a game id and a packed score vector. |
| `/rw/mpn/db/freeplay.codes`, `pkg/installed`, `pkg/scheduled`, `packages/` | Free-play codes, software package bookkeeping (`rush 0.31`). |
| `/rw/mpn/led/messages/*.led`, `display.info` | **Only on the older TE disk.** Server-pushed LED-sign messages (sec. 6). |
| `/rw/mpn/snapshots/*YYYYMMDD` | Daily copies of the audits, for upload. TE disk: Dec 7 2000 – Feb 8 2001. TE-A: May 2002 – Dec 2003, with **zero** tournament plays and a last scheduled dial of 15 Jul 2002. |
| `/MOVIES/MOVIE32…37` (+ larger `MOVIE31`) | New attract movies: "Compete for Cash Prizes! Right Here!", spinning trophy, Midway logo, **HOWTOPLAY**, others (sec. 8). [art] |
| `/SELECT/textures.rom` (2.0 MB vs 1.34 MB) | Adds `MTNLOGO`, `MTN128`, `MTN128GLO`, `TROPHY`, `TROPHY256`, `TRKTE_SEL_01…12` (MTN-badged track-select panels). [art] |
| `/HISCORE/textures.rom` | Has an `MTN` logo. [art] |

### 2.2 Linux partitions (MBR type 0x83; the SE disk carries the same image)

`p1` is a full Linux root filesystem (Oct 2000). The tournament client lives in `/mpn/bin`:

| File | Role [str] |
|---|---|
| `mpn_chk` (script) | Nightly entry point. Stops the game, shows a text screen, copies `/rw/mpn` from the game disk to Linux, runs `callapi`, copies the results back, reboots into the game. |
| `mpn_title` (script) | That text screen: "We are exchanging data with a tournament server. Please **DO NOT** deposit coins just now." |
| `callapi` | Drives one call (status lines: CALL FAILED, CONNECT, retries). Not stripped: C++ classes `TourTable/TourDef`, `LeaderBoardDef`, `GameScoreDef`, `HandleTable`, `SignageInfo`, `ScheduledPackage`. |
| `mpn_service` | HTTP client for `/mts/TourServlet_v1`, `/mts/DownloadServlet_v1`, `/mts/LogUploadServlet_v1`, `/mts/SignageServlet_v1`. Tournament definitions are XML with a `SCORINGDEF`, weight vectors and tie breakers. Messages are signed. |
| `wngapid` | "Game API Daemon": dial scheduling (random time inside the window, redial), PPP, key-server calls. |
| `mpn_keyserver`, `mpn_regpkg`, `mpn_install` | Tournament key (enables tournaments), software packages. |

## 3. How the network actually worked

1. **Daytime: the game runs alone.** Players race. The game writes scores, audits and leader
   data into `/rw/mpn`. [code: `PostScore`, `Local Leader Board`, `tour_non_qualify` audits]
2. **Nightly call.** At a random time inside the operator's window (minimum one hour; the
   TE-A config is 300–360, read as minutes = 05:00–06:00) the cabinet reboots into Linux. It
   dials the ISP. It posts audits, scores and logs, and downloads tournament definitions,
   leaderboards ("Local", "Regional"), prize lists, LED-sign messages and software packages. [str]
3. **Back to the game** with fresh "Tournament dates and standings". [str]
4. A **key server** (meant to be a toll-free number) issued the tournament key. Without it the
   operator menu shows "Need a tournament key". [str]

**Implication for the web build:** the TE precedent is **asynchronous** competition (daily
tournaments, uploaded times, standings), not a live lobby. The TE has no lobby, chat, ready
flags or room codes.

## 4. Player-facing flow (reconstructed)

The front end is the TE track-select module at `0x800A0000–0x800AE000` (TE-A). Its sub-state
word is `0x80F989B4`. The panel cursor is byte `0x80F98938`.

| # | Step | What the player sees (exact strings) | Conf. |
|---|---|---|---|
| 1 | Attract | Movie: "Compete for Cash Prizes! Right Here!" → MTN logo. HOWTOPLAY movie. LED sign: "Midway Tournament Network presents… RUSH 2049 Tournament Edition", "Race for $ CASH $ PRIZES right NOW!", "Tournament dates and standings downloaded daily.", "Current Tournaments:" / "Future Tournaments:". | [art][code] |
| 2 | Tournament info pages (attract and on demand) | "MTN Tournament", status "STARTING SOON!" / "Almost ready!" / "starts in …" / "running NOW!" / "ENDING SOON!" / "… remaining" / "Final MTN results now available!" / "Final results still pending"; dates "from … @ … thru … @ …"; "* Coming Soon!"; "Please press the VIEW1 button for the next page."; "… - Press * to go back". | [code] |
| 3 | Game type (sub-state 10) | Two entries. **"Original RUSH 2049"**, drawn with "(no tournaments)", "head-to-head" and "(reverse cancels autolink)" (which line shows depends on conditions not fully traced). **" $$$ PrIZeS $$$"** with " N Tournament(s)" and **"single player only!"**. Picking the second sets the tournament flag (sec. 7). Where coin-up falls in this order was not traced. | [code] |
| 4 | Log-in choice (sub-state 9) | " PLAY WITHOUT / LOGGING IN" vs " BECOME A MEMBER / PLAY TOURNAMENTS / WIN CASH & PRIZES"; footer " ALREADY JOINED? / ENTER YOUR PIN / AND PRESS '#' / AT ANY TIME". | [code] |
| 5 | Join (keypad entry, `0x800A83A0`) | "Enter your 10-digit phone # using the keypad, and then press #"; "Enter your Quick-logon code"; "Enter your quick-logon code each time to play!"; "Phone# required to win prizes"; "Unique partial phone numbers or pins also accepted to log in to existing accounts."; "THAT CODE IS TAKEN BUT … ISN'T! TRY AGAIN."; "Enter your first and last name. then press '#'."; " NAME REQUIRED TO WIN PRIZES"; "Player name … Then press # on the keypad." "Invalid Area Code!" checks the area code, apparently against a built-in table of area codes with city names [str]. | [code] |
| 6 | Join confirmation (`0x800AD85C`) | A summary card: "FIRST & LAST NAME", "AREA CODE & PHONE NUMBER (…)…-…", "HANDLE  PIN". Then (`0x800AC21C`) "NOTE: TO PLAY AGAIN AS ‹handle› ENTER YOUR PIN THEN PRESS #". | [code] |
| 7 | Pick a tournament (sub-state 1) | One card per tournament (`0x80063788`): "Track N", "N Lap Race", "(N coin(s) per play)", "PRIZES" list (`$N` per place), and up to 7 entries reachable by typing a keypad code of the form ‹tour›‹n›‹k›#, plus ‹tour›‹n›9# for **Rules**. "411# MTN info" is another keypad code. | [code]; labels [str] |
| 8 | Race | The tournament fixes track, laps and catch-up (`rush2049` section keys `laps`, `catchup`, `prize1…`). | [code] |
| 9 | Results (`0x8006BA5C`) | If the tournament flag is set: banner "‹NAME› QUALIFIED!" / "YOU QUALIFIED!" + "JOIN TEAM RUSH!!". Then feedback (`0x80068120`): "QUALIFIED!" ("You qualified. Now how do you measure up?"), "YOU'RE GOOD", "ALMOST!", "IMPROVEMENT!", "FAST TIMES!", "TRY AGAIN!" ("You didn't qualify."). | [code] |
| 10 | Late phone capture (`0x80068894`) | For a non-member who did well: "USE THE KEYPAD!", "Please enter your 10-digit phone number then press '#'", "You need an area code before you can win a prize!", "TIP: Create an account next time by pressing VIEW2 in track select". | [code] |
| 11 | Standings (`0x800626A8`) | Columns "Place", "Prize", "Times", "Miles", "Arcade" (the player's location); header "N Lap Race", "FINAL …" / "COMPLETED …"; scope "Local" / "Regional"; "Local Leaders". | [code] |

**Qualifying** compared the run against a server-set threshold. The client has
`CTournament::CheckWatermark`, and the cabinet message is "Could not get watermark!". [str]

**Scoring** was defined per tournament by the server (score vector, weights, tie breaker). [str]

**Accounts and handles.** A member is phone number + name + handle + PIN, kept in
`/d0/PLAYERS/players.rwm`. The server also sends a handle table. Whether the PIN was unique
per cabinet or network-wide is not settled. [str]

The member screens and the phone prompt **already exist in the SE build** (shared code).
The TE adds the network client, tournament cards, standings, qualify banner, "HANDLE PIN" card,
LED sign, operator menus and audits. [code: SE xrefs]

## 5. Operator side (selftest menus) [str]

- **TOURNAMENT SETUP**: Dialup System on/off, Modem enable, Dial method (Tone/Pulse), Dial
  start/end time (24 h, at least 1 hour apart), Outside line prefix, modem prefix (e.g. `*70`
  to disable call waiting), Primary/Secondary ISP number (normally delivered by the server),
  key-server number.
- **TOURNAMENT STARTUP** ("Step #1: Enable Tournaments"), **VIEW TOURNAMENT AUDITS**,
  **VIEW DIALUP LOG** (`/var/rw/mpn/mpn.log`), **TOURNAMENT STATISTICS**, **NETWORK TESTS**,
  **UART TESTS** (PCI modem dial/answer), **SIGN TESTS**, clock set in GMT.
- **Audits**: Tournament Coins, Non-Tournament Coins, Aborted Tournaments, Buy-in counts,
  Winner Free, Continues; collections with a coin value, "Split percentage: 50/50",
  "Operator/location share", "Midway share".
- Game options include "Censor High Score Table", "Disable T-Shirt Offer", and a debug
  "Tournament development mode". TE also adds Track 8 difficulty and lap entries (docs/091).

## 6. LED marquee sign [code][str]

The TE drove an external LED sign over a serial port (`/tty1`). The code emits STX plus
command bytes. The markup in the stored messages (`]!Z00]"AA…`) matches a commercial
LED-sign protocol (protocol name inferred).

- **Attract** (`0x8007BFD8`): the MTN lines in step 1, plus "Hey! It's ‹day›! Time to play
  RUSH 2049!".
- **Linking**: "I'M OPEN!", "Get LINKED Right Now!".
- **Race commentary** (`0x8007CB44`): place callouts, lap times, crash quips.
- **Server messages** (older disk, two samples): "Welcome to… MTN, The Midway Tournament
  Network, Tournament Running Now!", then a tournament name and dates, then "Prizes:
  1st Place = $150, 2nd = $75, 3rd = $50, 4th = $25, 5th = $25".

## 7. The `0x800A30xx` module and `0x81151856` (docs/091) — resolved [code]

- In the docs/091 build, `0x800A2FEC` does `flag(0x81151856) = (cursor 0x80F77988 == 1)`.
  In TE-A the same function is `0x800A2F38`: flag `0x811729E6`, cursor `0x80F98938`.
- The cursor is the game-type panel of step 3. Entry 1 is " $$$ PrIZeS $$$ / N Tournaments".
  So the flag means **"tournament game selected"**. The same function clears it on abort.
- `0x8009FD5C` returns 7 tracks while the flag is set. Any of the seven tracks can host a
  tournament.
- The qualify and results code (`0x80068120`, `0x80066588`, …) also reads the flag.
- docs/091's "0x250-byte record list" (`0x801FCCB8`, which supplies a track byte) has the same
  record size as TE-A's tournament table at `0x8021DC68`. These are tournament definitions.
  [str: size match]

## 8. Art that can guide a native-looking ONLINE screen

Previews were rendered to scratch only (`…/scratchpad/art/`, `…/scratchpad/mov/`). Per
docs/101 sec. 2.3, ROM art is reference only and is never hosted.

| Asset | Look |
|---|---|
| `MTN128` / `MTN128GLO` | Wordmark: a slanted red brush "M" fused with black italic "TN", "MIDWAY TOURNAMENT NETWORK" in small caps beneath. The GLO version is a white glow. |
| `MTNLOGO` | The same mark on a chrome oval badge. |
| `TRKTE_SEL_*` | The TE track-select frame: brushed-steel panels, black wells with blue rim light, the chrome MTN badge top-left. |
| `TROPHY256`, MOVIE33 `T_SPIN*` | A gold cup with a checkered base; a 30-frame spin. |
| `MEMBER` (also in SE) | Outlined chrome block letters on dark. Used for the member button. |
| HOWTOPLAY movie (MOVIE36) | Deep-blue swirl background with bold outlined titles: "HOW TO PLAY", "Select Tournament Mode", "PICK YOUR GAME", "ENTER PIN #", "PLAY!", "WIN CASH!" (green on confetti), then the MTN logo. |
| MOVIE32 | Gold liquid and banknotes; italic gold "Compete for Cash Prizes!", "Right Here!". |

## 9. Suggestions for the web build's ONLINE screens

**Framing**
- Present ONLINE as a revival of the **Midway Tournament Network**. Say "tournament
  network", not "T1".
- Do not use the MTN mark or Midway trademarks. An original badge in the same spirit works
  (red slash + black italic letters on a chrome oval).

**Two clearly separate modes, as the TE separated them**
- **TOURNAMENTS** (the TE precedent): daily or weekly time trials on a fixed track, laps and
  catch-up. Upload the time (plus a replay/input log for verification). Show standings.
  "single player only" is authentic.
- **HEAD-TO-HEAD** (new, live, up to 16): the TE kept this to the cabinet link ("head-to-head",
  "Get LINKED Right Now!"). docs/101 sec. 5's lobby is a new feature; label it as such.

**Wording to reuse**

| Web screen | TE wording to echo |
|---|---|
| ONLINE menu | " PLAY TOURNAMENTS", " $$$ PrIZeS $$$" → for web: "TOURNAMENTS"; "N Tournament(s)"; "(no tournaments)"; "Original RUSH 2049" for offline. |
| Sign-in | " PLAY WITHOUT LOGGING IN" / " BECOME A MEMBER" / " ALREADY JOINED? ENTER YOUR PIN". |
| Identity | **Handle + PIN** on the keypad grid, with the game's name-entry charset. Drop the phone number and real name (a prize-era need, and personal data). Keep "THAT CODE IS TAKEN BUT … ISN'T! TRY AGAIN." for name clashes, and the "HANDLE PIN" confirmation card. |
| Tournament card | "MTN Tournament" → "TOURNAMENT"; "Track N", "N Lap Race"; status "STARTING SOON!", "running NOW!", "ENDING SOON!", "… remaining", "Final results now available!", "* Coming Soon!". |
| Results | "QUALIFIED!" / "ALMOST!" / "IMPROVEMENT!" / "FAST TIMES!" / "TRY AGAIN!", against a per-tournament threshold. |
| Standings | Columns Place / Times / Arcade. "Arcade" can become the player's region or club. Scopes "Local" / "Regional" can become "Friends" / "Global". |
| Sync notice | The Linux screen's tone: "Exchanging data with the tournament server…". |
| Attract | "Tournament dates and standings downloaded daily." → "updated live". A HOW TO PLAY loop: Select Tournament Mode → Pick your game → Enter PIN → Play! |

**Input feel:** the TE ran its menus through the keypad (‹n›#), VIEW1 (next page), VIEW2
(create account), `*` (back) and REVERSE (cancel). On N64/web, map them to the existing pad
idioms: C-buttons for pages, B for back. One "411"-style info page is a nice nod.

**No cash prizes, no coins.** Replace "WIN CASH & PRIZES" with trophies or ranks (TROPHY art
is the precedent).

## 10. Limits and open points

- The PIN length and uniqueness rule, and the exact labels of the 7 keypad entries on a
  tournament card, are not settled. They come from downloaded data.
- How many cabinets took part, real prize fulfilment, and when the service ended are not on
  the disk. It only shows TE-A still scheduling a dial in July 2002 and logging zero tournament
  plays through Dec 2003.
- Not traced: the full sub-state machine of `0x800A3E90`; the TourDef XML schema (only
  element names seen).
- Reproduce: the `fsys.py` listing of `sf2049tea.chd`, and the ext2 partition `p1` at sector
  19519792 (`/mpn/bin` is inode 8228). Xref addresses above are TE-A unless they are marked as the
  docs/091 build.
