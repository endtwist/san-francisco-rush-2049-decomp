# Online play

Rush 2049 never had online racing on the N64 or the Dreamcast. Its one networked edition is the
arcade Tournament Edition (TE), which ran the Midway Tournament Network: daily single-player time-trial
tournaments, with results exchanged over a nightly dial-up call. This file describes how that worked,
what the earlier Rush games and the other editions had, and the facts about the N64 game's simulation
and player counts that matter for any networked version. A short last section describes the online
screens this project added; they are not part of the original game.

## What each edition had

| edition | networking |
|---|---|
| N64 | none. 1 to 4 players on one console, split screen. |
| Dreamcast | no online multiplayer. From the April 2000 build on, the disc carries a Planetweb web browser with modem dial-up, reached through the main menu's WEB SITE entry; its home page was a Rush 2049 site. The only online terms in the game itself are "modem" and the browser's own chat strings. |
| Arcade (original, SE) | local cabinet linking for head-to-head races (the TE executable's linked-cabinet track vote is at 0x8007EDA4). |
| Arcade TE | the Midway Tournament Network: store-and-forward tournaments over a nightly dial-up connection, plus the local link for head-to-head. |

Rush The Rock (1997), the earlier arcade game whose code 2049 builds on, already linked up to 8
cabinets for one race. Its link layer exchanged per-link checksums of the game state together with
timing and countdown corrections, and it had an operator tournament mode with fixed track and car
settings and a remote switch box. All of that was cabinet-to-cabinet on a local network.

## The Midway Tournament Network (arcade TE)

What follows comes from two TE hard-disk images: one with an executable built Apr 2 2001 (taken to be
revision A) and one whose disk holds operating data from Dec 2000 to Feb 2001.

### In short

- The TE network was not live online racing. It was a store-and-forward tournament system.
- The link was a dial-up modem. Each night the cabinet rebooted into an embedded Linux, dialled an ISP
  over PPP with a PCI modem (4,800-33,600 bps options), exchanged files with a tournament server over
  HTTP and rebooted back into the game. Nothing on the disk mentions a T1 line.
- Tournaments were single-player time trials; the game-type panel says "single player only!".
  Head-to-head play stayed on the local cabinet link.
- Players identified themselves on the cabinet's keypad. A member registered a 10-digit phone number,
  a first and last name, a handle and a PIN ("quick-logon code") and then typed the PIN at track select.
- After a run the cabinet said whether the time qualified. Scores went up at the next nightly call;
  standings and prize lists came back "downloaded daily".
- Operators set the dial-up window, the phone numbers and the modem options in a TOURNAMENT SETUP menu,
  and read tournament coin audits with a 50/50 Midway / operator split.
- An external LED marquee sign showed network messages, tournament dates and prize lists.

### The nightly call

1. During the day the game runs on its own. It writes scores, audits and leader-board data into
   `/rw/mpn/` on the game partition.
2. At a random time inside the operator's dial window (at least one hour wide; one disk has 300-360,
   read as minutes, so 05:00-06:00), the script `mpn_chk` stops the game and shows a text screen ("We
   are exchanging data with a tournament server. Please DO NOT deposit coins just now."). It copies
   `/rw/mpn` to the Linux side and runs `callapi`.
3. `callapi` and the daemon `wngapid` dial the ISP, then the HTTP client `mpn_service` posts audits,
   scores and logs and downloads tournament definitions, leader boards ("Local" and "Regional"), prize
   lists, LED-sign messages and software packages. The server endpoints are `/mts/TourServlet_v1`,
   `/mts/DownloadServlet_v1`, `/mts/LogUploadServlet_v1` and `/mts/SignageServlet_v1`. Tournament
   definitions are XML with a scoring definition, weight vectors and tie breakers, and messages are
   signed.
4. The results are copied back and the cabinet reboots into the game with fresh tournament dates and
   standings.

A key server (meant to be a toll-free number) issued the tournament key that enables tournaments;
without it the operator menu shows "Need a tournament key".

The C++ classes in `callapi` (`TourTable`, `TourDef`, `LeaderBoardDef`, `GameScoreDef`, `HandleTable`,
`SignageInfo`, `ScheduledPackage`) outline what the server sent.

### What is on the TE disk

| path | content |
|---|---|
| `/CODE/vmlinux` | Linux 2.2.12 kernel built by Atari Games (Jul 2000), with Midway set-up code and a RocketModem driver |
| `/CODE/vmunix`, `/CODE/vmunix.013001` | the TE game executable and an older build |
| `/rw/mpn/config` | `[SERVER]` (host, port 8100, user, password, key host and port) and `[modem]` (dial window, key-server phone, login) |
| `/rw/mpn/pbag/phoneline`, `session` | phone-line options (outside line, call waiting, tone dial) and the next dial time |
| `/rw/mpn/dialtime.info`, `mpnlog.level` | dial schedule and log level |
| `/rw/mpn/db/audits/` | counters: console, title, tour, tour_aborted, tour_non_qualify, exaudits |
| `/rw/mpn/db/tour/`, `tour/rules/`, `tour.data` | tournament definitions and rules |
| `/rw/mpn/db/scores/score.YYYYMMDD` | one disk only: per record the player's full name, phone number, 3-letter initials, a game id and a packed score vector |
| `/rw/mpn/db/freeplay.codes`, `pkg/`, `packages/` | free-play codes and software package bookkeeping (`rush 0.31`) |
| `/rw/mpn/led/messages/*.led`, `display.info` | one disk only: server-pushed LED-sign messages |
| `/rw/mpn/snapshots/*YYYYMMDD` | daily copies of the audits for upload |
| `/MOVIES/MOVIE31`..`37` | new attract movies |
| `/SELECT/textures.rom`, `/HISCORE/textures.rom` | the MTN logos, trophies and the MTN-badged track-select panels |
| `/d0/PLAYERS/players.rwm` | member accounts |
| Linux partition, `/mpn/bin` | `mpn_chk`, `mpn_title`, `callapi`, `mpn_service`, `wngapid`, `mpn_keyserver`, `mpn_regpkg`, `mpn_install` |

The SE disk has only an almost empty `/rw/mpn/config`. The member screens and the phone-number
prompt already exist in the SE executable (shared code); the TE adds the network client, the
tournament cards, the standings, the qualify banner, the handle and PIN card, the LED sign, the
operator menus and the audits.

The revision-A disk shows the cabinet still scheduling a dial in July 2002 and logging zero tournament
plays from May 2002 to Dec 2003. The disks also hold the operator's network login, server and phone
numbers, PPP secrets, a real player's name and phone number and a table of about 60 staff and test
handles; none of that is reproduced here.

### The player's side

The front end is the TE track-select module at 0x800A0000..0x800AE000 (revision A); its sub-state
word is 0x80F989B4 and the panel cursor is the byte 0x80F98938.

| step | what the player sees |
|---|---|
| attract | a movie "Compete for Cash Prizes! Right Here!" ending on the MTN logo; a HOW TO PLAY movie; the LED sign: "Midway Tournament Network presents... RUSH 2049 Tournament Edition", "Race for $ CASH $ PRIZES right NOW!", "Tournament dates and standings downloaded daily.", "Current Tournaments:" / "Future Tournaments:" |
| tournament info pages | "MTN Tournament" with a status: "STARTING SOON!", "Almost ready!", "starts in ...", "running NOW!", "ENDING SOON!", "... remaining", "Final MTN results now available!", "Final results still pending"; dates "from ... @ ... thru ... @ ..."; "* Coming Soon!"; "Please press the VIEW1 button for the next page." |
| game type (sub-state 10) | two entries: "Original RUSH 2049" (with "(no tournaments)", "head-to-head" or "(reverse cancels autolink)") and " $$$ PrIZeS $$$" with " N Tournament(s)" and "single player only!" |
| log-in choice (sub-state 9) | " PLAY WITHOUT / LOGGING IN" or " BECOME A MEMBER / PLAY TOURNAMENTS / WIN CASH & PRIZES"; footer " ALREADY JOINED? / ENTER YOUR PIN / AND PRESS '#' / AT ANY TIME" |
| joining (0x800A83A0) | "Enter your 10-digit phone # using the keypad, and then press #", "Enter your Quick-logon code", "Phone# required to win prizes", "Unique partial phone numbers or pins also accepted to log in to existing accounts.", "THAT CODE IS TAKEN BUT ... ISN'T! TRY AGAIN.", "Enter your first and last name. then press '#'.", " NAME REQUIRED TO WIN PRIZES"; an area-code check ("Invalid Area Code!") against a built-in table |
| join confirmation (0x800AD85C, 0x800AC21C) | a card with "FIRST & LAST NAME", "AREA CODE & PHONE NUMBER", "HANDLE  PIN", then "NOTE: TO PLAY AGAIN AS <handle> ENTER YOUR PIN THEN PRESS #" |
| pick a tournament (sub-state 1) | one card per tournament (0x80063788): "Track N", "N Lap Race", "(N coin(s) per play)" and a PRIZES list; entries are picked by typing a keypad code <tour><n><k>#, with <tour><n>9# for the rules; "411#" shows the MTN info page |
| race | the tournament fixes the track, the lap count and catch-up (configuration keys `laps`, `catchup`, `prize1`...) |
| results (0x8006BA5C, feedback 0x80068120) | with the tournament flag set: "<NAME> QUALIFIED!" or "YOU QUALIFIED!" and "JOIN TEAM RUSH!!", then "QUALIFIED!" ("You qualified. Now how do you measure up?"), "YOU'RE GOOD", "ALMOST!", "IMPROVEMENT!", "FAST TIMES!" or "TRY AGAIN!" ("You didn't qualify.") |
| late phone capture (0x80068894) | for a non-member who did well: "USE THE KEYPAD!", "Please enter your 10-digit phone number then press '#'", "You need an area code before you can win a prize!", "TIP: Create an account next time by pressing VIEW2 in track select" |
| standings (0x800626A8) | columns Place, Prize, Times, Miles, Arcade (the player's location); "N Lap Race", "FINAL ..." / "COMPLETED ..."; scopes "Local" and "Regional"; "Local Leaders" |

The attract movie spells out the whole flow: HOW TO PLAY, Select Tournament Mode, PICK YOUR GAME,
ENTER PIN #, PLAY!, WIN CASH!, then the MTN logo.

The cabinet's controls in these menus are the keypad (digits, `#`, `*` for back), VIEW1 (next page),
VIEW2 (create an account) and REVERSE (cancel).

Qualifying compared the run against a threshold set by the server (`CTournament::CheckWatermark`; the
cabinet message on failure is "Could not get watermark!"). Scoring was defined per tournament by the
server as a score vector with weights and a tie breaker.

### The tournament flag

In the build disassembled first, 0x800A2FEC sets the byte 0x81151856 to (cursor 0x80F77988 == 1); in
revision A the same function is 0x800A2F38 with the flag 0x811729E6 and the cursor 0x80F98938. The
cursor is the game-type panel, and entry 1 is " $$$ PrIZeS $$$", so the byte means "tournament game
selected". The same function clears it on abort. While it is set, the available-track count
0x8009FD5C returns 7, so any of the seven tracks can host a tournament, and the qualify and results code
(0x80068120, 0x80066588) reads it too. The TE's tournament table at 0x8021DC68 has 0x250-byte records.

### The operator's side

- TOURNAMENT SETUP: dial-up system on / off, modem enable, dial method (tone / pulse), dial start and
  end time (24 h, at least one hour apart), outside-line prefix, modem prefix (for example `*70` to turn
  off call waiting), primary and secondary ISP numbers (normally sent by the server), key-server number.
- TOURNAMENT STARTUP ("Step #1: Enable Tournaments"), VIEW TOURNAMENT AUDITS, VIEW DIALUP LOG
  (`/var/rw/mpn/mpn.log`), TOURNAMENT STATISTICS, NETWORK TESTS, UART TESTS (modem dial and answer), SIGN
  TESTS, and the clock set in GMT.
- Audits: tournament coins, non-tournament coins, aborted tournaments, buy-ins, winner free, continues;
  collections with a coin value, "Split percentage: 50/50", operator / location share and Midway share.
- Game options include "Censor High Score Table", "Disable T-Shirt Offer" and a debug "Tournament
  development mode". The TE also adds difficulty and lap entries for a Track 8 (see
  arcade-and-dreamcast-editions.md).

### The LED sign

The TE drove an external LED marquee over a serial port (`/tty1`), sending STX and command bytes. The
markup in the stored messages (`]!Z00]"AA...`) matches a commercial LED-sign protocol.

- Attract (0x8007BFD8): the MTN lines above and "Hey! It's <day>! Time to play RUSH 2049!".
- Linking: "I'M OPEN!", "Get LINKED Right Now!".
- Race commentary (0x8007CB44): place call-outs, lap times, crash quips.
- Server messages, for example a welcome to the network, the running tournament's name and dates, and a
  prize list ("1st Place = $150, 2nd = $75, 3rd = $50, 4th = $25, 5th = $25").

### How the TE screens look

| asset | look |
|---|---|
| `MTN128`, `MTN128GLO` | the wordmark: a slanted red brush "M" joined to a black italic "TN", with "MIDWAY TOURNAMENT NETWORK" in small capitals beneath; the GLO version is a white glow |
| `MTNLOGO` | the same mark on a chrome oval badge |
| `TRKTE_SEL_01`..`12` | the TE track-select frame: brushed-steel panels, black wells with blue rim light, the chrome MTN badge top left |
| `TROPHY256`, MOVIE33 | a gold cup on a checkered base, and a 30-frame spin of it |
| `MEMBER` (also in the SE) | outlined chrome block letters on a dark background, used for the member button |
| MOVIE36 (HOW TO PLAY) | a deep-blue swirl background with bold outlined titles; "WIN CASH!" in green on confetti |
| MOVIE32 | gold liquid and banknotes, italic gold "Compete for Cash Prizes!" and "Right Here!" |

## Simulation facts that matter for netplay

### Timing and determinism

- The sim thread runs `race_sim_step` 0x800E6AF8 once per 60 Hz field (see boot-and-threads.md). The
  game frame (logic, display-list build) runs every second field.
- The pads are read every field: `pad_read` 0x800E73D8, then `pad_process` 0x800E7134, then
  `car_controls` 0x800E681C. `process_inputs` 0x800C997C runs once per game frame. The natural input
  frame is therefore the 60 Hz field.
- One controller's input is its record at 0x80156CF0 + 0x10 * port: 19 button bits (in the order of the
  mask table 0x8011FAD4) and the stick x and y, about 5 bytes.
- All timing comes from the VI count, not a wall clock. Given the same inputs from the same start state,
  the simulation produces the same result.
- The physics uses single-precision floats in a fixed operation order, the libultra `sinf` / `cosf`, and
  no fused multiply-add. A reimplementation must keep all three to stay bit-identical across machines.

### Player counts and limits

- 1 to 4 players on one console. The mode table at 0x803B4679, indexed `[players * 7 + mode]`, offers
  only STUNT and BATTLE to 3 or 4 players. Race code for 3 and 4 players exists but cannot be reached.
- BATTLE needs at least 2 players and has no computer opponents.
- A race has at most 6 cars: the human players plus drones. Arenas have 4 start positions (the four
  nodes of their route file).

Every per-player table sits at a fixed address with the next table right behind it (for example the four
player structs at 0x8014A118 + 0x4C * r end exactly where the car array starts at 0x8014A250), so none
can grow in place:

| structure | address | size |
|---|---|---|
| player (input and view) structs | 0x8014A118 + 0x4C * r | 4 |
| car array | 0x8014A250, stride 0x808 | 6 used |
| race / battle player records | 0x80152818, stride 0x3B8, count s16 0x801543CA | 6 |
| car slot table | 0x80153E88 + 8 * p | |
| counts | players 0x8014A108, humans 0x80151AD0, local players 0x80153FD2, game mode 0x8014A110 | 1-4 |
| mode table | 0x803B4679 [players * 7 + mode] | 4 rows |
| pad layer | records 0x80156CF0 + 0x10 * port; current buttons u32[4] 0x8013FED0; stick ranges 0x80149AF8; normalised stick 0x80140620; press ticks 0x80149B90 + 0x80 * port | 4 |
| simulation loops | `race_sim_step` per-record loop; AI round-robin table 0x80120E74; AI list 0x80152808, wrap 0x8015274C | 6 |
| finish and rank | `race_finish_place` 0x800D1CE0, `race_rank_update` 0x800D1AB0 (fixed stack arrays that overlap at 7-8 cars) | 6 |
| drone catch-up | `race_drone_catchup` 0x800F93A0 | 6 |
| battle score matrix | 4 x 4 at 0x80149428 via `battle_score_add` 0x800F7E30; hit-marker ring 0x80395E70 | 4 |
| battle projectile pool | 24 records at 0x80399B60 / 0x8039A520 | 24 |
| teams | team table 0x8012E67C, colours 0x80138664 | |
| player slot objects | 0x80111998 + 0x440 * q | 4 |
| HUD by viewport count | tachometer `AnimateTach` 0x800EF62C; viewport layouts | 1-4 |

A drone takes over a car through the car slot table (slot kind +7 = 0) and the car's flag at +0x7CA. See
ai-drivers.md and race-rules.md.

## Addition of this project: ONLINE screens

Not part of the original game. With `RUSH_ONLINE=1` the apps turn the main menu's hidden WEB SITE row
into ONLINE and run a set of online screens (BROWSE ROOMS, CREATE ROOM, JOIN BY CODE, QUICK MATCH, a
16-seat room lobby and a 16-place results screen) in the dead DEBUG state 0x10000000, built from the
OPTIONS screen's pill objects, font and text routines (`game/boot/boot_online.c`). The screens show demo
data; there is no networking in the game yet. The lobby server and the peer protocol it is meant to
use are in the `online/` directory (see its README). With the option off, nothing of it runs.

## Not known

- The PIN length and uniqueness rule, and the labels of the keypad entries on a tournament card (they
  came from the server's data).
- How many cabinets took part, how prizes were paid and when the service ended.
- The full sub-state machine of the TE track-select module (0x800A3E90) and the tournament XML schema
  beyond its element names.
- Where coin-up falls in the TE tournament flow.
- How many cars an original 2049 cabinet link could race at once.
