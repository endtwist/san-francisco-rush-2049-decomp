# 3P / 4P SINGLE RACE precondition poke (docs/079 sec. 3, docs/080 sec. 3.2). Include on the players
# screen (state 0x20), after every pad joined is NOT needed: the overlay is loaded from the MAIN MENU on.
# SELECT MODE asks fe_mode_enabled 0x80399394 = s8 table 0x803B4679[players * 7 + mode] (ovl1 data,
# ported in gamecore/boot/boot_mode.c). Measured in every frontend capture (fresh profile, any unlock):
#   players 1: 1 1 1 1 1 1 0   players 2: 1 1 0 0 1 0 1   players 3 / 4: 0 0 0 0 1 0 1
# i.e. the shipped menu offers 3 and 4 players STUNT and BATTLE only; the cursor lands on STUNT and
# SELECT TRACK on STUNT 1 (venue 14): that is where race4p / misc_race3p / render_3p / render_4p
# went before. No input reaches a 3P / 4P track race, so the SINGLE RACE item (mode 0) of rows 3 and
# 4 is poked to 1 (a precondition: menu data, not an output of any function under test; feed.py
# turns the poke into ignore= on every capture after it). The race itself then runs the game's own
# code with 3 / 4 local players on a track (venue byte s8 0x8014978C checked in the race phase).
pokeb 803B468E 01
pokeb 803B4695 01
