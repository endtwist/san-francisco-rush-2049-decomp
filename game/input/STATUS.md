# gamecore/input — STATUS

Doc: `docs/049-hud-minimap-input.md`. Test: `./test.sh` (RDRAM replay of
`fixtures/input_run2.hifx`: 553 consecutive VI frames of a real race, m64hi
injecting `fixtures/input_run2_script.txt`; plus `fixtures/input_consts.hifx`).

| function | addr | tier | validation | state |
|---|---|---|---|---|
| stick_normalize | 0x800C9590 | T1 | FSTICK/G_STICK bytes, 547/547 frame pairs + spot checks | validated |
| pad_read (post-I/O part) | 0x800E73D8 | T1 | PadState[4] (remap table, connect, stick bytes), requery counter, 547/547 | validated (osCont* I/O = host; 0x800A43FC STUB) |
| pad_process | 0x800E7134 | T1 | CUR/EDGE/PREV/CALIB/STICKB/FSTICK/LATCH, 547/547 | validated (stick-as-dpad branch not exercised: flag 0 in race) |
| input_init | 0x800E7038 | T1 | compiled; not reached in replay (init flag already set) | UNVALIDATED (0x800C9158/0x800C84C0 STUB) |
| controller_poll | 0x800C95DC | T1 | G_CUR/G_EDGE/G_REPEAT/G_STICK/ANY_*/LAST_INPUT/REPEAT_TS, 547/547 | validated (suppress branch not exercised) |
| process_inputs | 0x800C997C | T1 | PlayerRec[4] +0x04..+0x17, 547/547 | validated |
| car_pedals | 0x800E6460 | T1 | car+0x728/+0x72C, 547/547 | validated for button-mask types (stick/pedal types 0x13/0x15/0x16/0x19 not exercised) |
| car_steer | 0x800E627C | T1 | car+0x720, 547/547 (cubic curve, 1/127 quantise, hysteresis) | validated (type 0x19 deadzone + mirror flags not exercised) |
| car_controls (walker) | 0x800E681C | T1 | car+0x730 gear (545/547; 2 frames written by non-input code, noted), +0x731/+0x732 | validated |
| in_seed_rdram (ROM data) | 0x8011FAD4, 0x80123F94, 0x8002AFB4, 0x80124498.. | data | byte compare vs full RDRAM dump | validated |

Not decompiled (called, stubbed loudly): 0x800A43FC (after 30-read status
query), 0x800C9158 / 0x800C84C0 (input_init first call). Thread plumbing
(input thread 0x800E7808, mutex 0x801497A8, SI queue) is host-side by design.
