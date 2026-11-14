# pause, cursor to QUIT (7 downs), A, "ARE YOU SURE? YES NO" (NO preselected): LEFT then A
press 0 0010 4 40
press 0 0004 4 16
press 0 0004 4 16
press 0 0004 4 16
press 0 0004 4 16
press 0 0004 4 16
press 0 0004 4 16
press 0 0004 4 16
shot pause_quit
press 0 0080 4 60
shot quit_confirm
press 0 0002 4 30
press 0 0080 4 60
# QUIT lands on the GAME OVER menu (state 0x800000: [LAP TIMES / RACE AGAIN /] NEW TRACK / NEW CAR / QUIT); QUIT -> front end
waitstate 800000 600
wait 60
shot game_over_menu
# QUIT is the last item: UP wraps to it from the first
press 0 0008 4 20
shot game_over_quit
press 0 0080 4 60
waitstate 7C03FFFE 1500
wait 120
shot after_quit
