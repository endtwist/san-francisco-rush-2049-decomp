# boot -> title (0x8) -> MAIN MENU (0x10), cursor on PLAYERS
waitstate 8 3000
phase frontend
wait 60
press 0 0010
waitstate 10 2000
wait 60
