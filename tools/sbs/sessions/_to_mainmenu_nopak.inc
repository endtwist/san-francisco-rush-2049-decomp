# boot (4 pads, no pak): start-up screen -> NO CONTROLLER PAK DETECTED / CONTINUE WITHOUT SAVING (0x40000000);
# START there -> 0x4, a second START within it -> MAIN MENU (0x10) without the title screen (state 0x8),
# as tools/playable/scripts (fields 300 / 360). The title's
# background attract-demo preload is therefore not in the mode sessions (it is D2, docs/081 sec. 5, and the
# session title_preload.txt keeps that path).
waitstate 40000000 600
wait 30
press 0 0010 4 26
press 0 0010 4 30
waitstate 10 900
wait 30
