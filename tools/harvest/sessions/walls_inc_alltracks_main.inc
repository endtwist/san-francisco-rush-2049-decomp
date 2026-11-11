# harvest10 walls: power-on -> MAIN MENU -> CHEATS-menu code -> CHEATS screen -> ALL TRACKS (item 15) code, D-Right = ON
# -> B -> main menu, cursor back on PLAYERS (5 ups). Input only (codes as tools/coverage/sessions/cheats.txt).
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
shot cheat_all_tracks
press 0 0040 4 90
waitstate 10 600
phase frontend
press 0 0008 4 20
press 0 0008 4 20
press 0 0008 4 20
press 0 0008 4 20
press 0 0008 4 20
