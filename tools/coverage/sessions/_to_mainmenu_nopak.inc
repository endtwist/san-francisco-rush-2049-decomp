# boot without a Controller Pak in controller 1: "NO CONTROLLER PAK DETECTED. RUSH 2049 REQUIRES 1 NOTE AND 9 PAGES /
# CONTINUE WITHOUT SAVING" (state 0x40000000); A -> post-title -> title (0x8); START -> MAIN MENU (0x10)
waitstate 40000000 600
phase nopak_boot
wait 120
shot nopak_notice
press 0 0080 4 30
waitstate 8 2000
phase frontend
wait 60
press 0 0010 4 30
waitstate 10 900
wait 60
