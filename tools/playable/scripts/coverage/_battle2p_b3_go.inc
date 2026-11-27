# 2P BATTLE on BATTLE 3 (venue 8: D-right twice on SELECT TRACK, as features/battle4p.txt), otherwise _battle2p_go.inc (no Controller Pak): MAIN MENU players -> 2, JUST PLAY x2,
# SELECT MODE up-wrap to BATTLE, track BATTLE 3, cars; ends at the first battle frame (state 0x400000) of venue 8
@include ../playthru/_to_mainmenu_nopak.inc
phase frontend
wait 30
press 0 0001 4 30
press 0 0080
waitstate 20 2000
wait 30
press 0 0080 4 30
press 1 0080 4 30
waitstate 40 2000
wait 30
press 0 0008 4 30
press 0 0080
waitstate 80 2000
wait 30
press 0 0001 4 40
press 0 0001 4 40
press 0 0080 4 16
waitstate 100 2000
wait 60
press 0 0080 4 20
press 1 0080 4 20
phase load
waitstate 400000 3000
waitw 8014978C FF000000 08000000 5
