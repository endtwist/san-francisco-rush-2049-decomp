# pause, QUIT (7 downs, A, LEFT = YES, A). QUIT shows the GAME OVER menu (0x800000), or first the finish screens (0x2000000: name entry
# when a lap time made the records). The presses below end either path on the GAME OVER menu, mode 1: START (name entry: end; menu: LAP
# TIMES), A (standings: next; LAP TIMES: back), B (LAP TIMES: back; menu: nothing); then UP (wraps to QUIT), A -> the front end.
press 0 0010 4 40
press 0 0004 4 16
press 0 0004 4 16
press 0 0004 4 16
press 0 0004 4 16
press 0 0004 4 16
press 0 0004 4 16
press 0 0004 4 16
press 0 0080 4 60
press 0 0002 4 30
press 0 0080 4 60
waitstate 2800000 600
wait 60
press 0 0010 4 400
press 0 0080 4 300
press 0 0040 4 60
waitstate 800000 1500
wait 60
press 0 0008 4 20
press 0 0080 4 60
waitstate 7C03FFFE 1500
wait 120
