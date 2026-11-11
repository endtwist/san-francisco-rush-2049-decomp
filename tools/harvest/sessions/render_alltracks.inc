# render shard (docs/080 sec 6): boot -> MAIN MENU, unlock every venue with the game's own CHEATS menu
# (input only, as tools/gate/emu/capture_load10.py): main-menu code (code record 21: hold L+R+C-Up+C-Right, Z),
# D-down x5 -> CHEATS, A; D-down x15 -> ALL TRACKS (item 15), its code (record 15), D-Right = ON; B -> main menu,
# D-up x5 -> PLAYERS. The unlock takes effect at the players screen's unl_recompute (0x800F2A28).
@include _to_mainmenu.inc
phase cheat_code
@chord 0 3900 0020
wait 60
press 0 0004 4 20
press 0 0004 4 20
press 0 0004 4 20
press 0 0004 4 20
press 0 0004 4 20
press 0 0080 4 90
phase cheats_screen
wait 40
press 0 0004 4 12
press 0 0004 4 12
press 0 0004 4 12
press 0 0004 4 12
press 0 0004 4 12
press 0 0004 4 12
press 0 0004 4 12
press 0 0004 4 12
press 0 0004 4 12
press 0 0004 4 12
press 0 0004 4 12
press 0 0004 4 12
press 0 0004 4 12
press 0 0004 4 12
press 0 0004 4 12
wait 40
@chord 0 3900 0020
@chord 0 3600 0020
@chord 0 3A00 0020
@chord 0 3500 0020
wait 20
press 0 0001 4 30
wait 20
press 0 0040 4 90
waitstate 10 600
phase frontend2
press 0 0008 4 20
press 0 0008 4 20
press 0 0008 4 20
press 0 0008 4 20
press 0 0008 4 20
wait 20
