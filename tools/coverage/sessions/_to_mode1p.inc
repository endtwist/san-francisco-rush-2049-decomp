# boot -> title (0x8) -> MAIN MENU (0x10) -> PLAYER 1 JUST PLAY (0x20) -> SELECT MODE (0x40), cursor on SINGLE RACE
waitstate 8 3000
phase frontend
wait 60
press 0 0010
waitstate 10 2000
wait 30
press 0 0080
waitstate 20 2000
wait 30
press 0 0080
waitstate 40 2000
wait 30
