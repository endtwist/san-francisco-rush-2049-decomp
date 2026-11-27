# the player note created on a fresh Controller Pak in controller 1, as tools/playable/scripts/pak/create.txt: MAIN MENU -> PLAYERS,
# D-down to the CONTROLLER PAK row, A, D-down to CREATE PLAYER, A, the name entry (two letters), START, the confirmations. Ends on the
# PLAYERS screen with the new profile.
@include ../../../coverage/sessions/_to_mainmenu.inc
press 0 0080
waitstate 20 2000
wait 60
phase pak_row
press 0 0004 4 30
press 0 0080 4 120
phase create_player
press 0 0004 4 30
press 0 0080 4 150
press 0 0080 4 150
press 0 0080 4 30
press 0 0001 4 20
press 0 0080 4 30
press 0 0001 4 20
press 0 0080 4 30
press 0 0010 4 150
press 0 0080 4 150
press 0 0080 4 150
wait 300
