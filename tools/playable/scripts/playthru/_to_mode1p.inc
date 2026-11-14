# power-on (4 pads, no Controller Pak: the runner's PIF) -> CONTINUE WITHOUT SAVING -> MAIN MENU (0x10) ->
# PLAYERS (A) -> PLAYER 1 JUST PLAY (A) -> SELECT MODE (0x40), cursor on SINGLE RACE
@include _to_mainmenu_nopak.inc
phase frontend
press 0 0080
waitstate 20 2000
wait 30
press 0 0080
waitstate 40 2000
wait 30
