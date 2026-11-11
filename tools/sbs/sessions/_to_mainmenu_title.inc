# boot (4 pads, no pak): NO CONTROLLER PAK notice (0x40000000) -> A -> title (0x8; its background attract-demo
# preload runs) -> START -> MAIN MENU (0x10). The D2 path (docs/081 sec. 5).
waitstate 40000000 600
wait 120
press 0 0080 4 30
waitstate 8 2000
wait 60
press 0 0010 4 30
waitstate 10 900
wait 60
