#!/usr/bin/env python3
"""gen_cases_sim.py — designed perturbations of real states for the sim step
0x800E6AF8 (docs/064 sec. 2). Writes gamecore/race/test/cases_sim_pert.txt.

Every line is a real emulator RDRAM dump (dumps/, ${DUMPS}) plus pokes that
drive one ROM branch outcome the captures never reach. Addresses are the
ROM's own (car 0 = 0x8014A250, record 0 = 0x80152818, player 0 = 0x8014A118).
The pokes only build the input state; the ROM code and the C port both run on
it and must agree byte for byte."""
import os

BASES = [
    "m64-content/track2_race.bin",     # Track 2, in race, mode 0
    "m64ctl/rdram_race.bin",           # Track 1, in race
    "m64-content/car_05_race.bin",     # Track 1 start grid, pre-GO (0x200000)
    "m64-stunt/stunt2_t04.bin",        # stunt, mode 4
    "m64-content/battle7_race.bin",    # battle, mode 6
    "m64-stunt/obstacle1_t04.bin",     # obstacle course
    "m64ctl/fr_600.bin",               # attract (state 0x8)
]

CAR0, REC0, PL0 = 0x8014A250, 0x80152818, 0x8014A118


def p(a, s, v):
    return "%08X:%d:%0*X" % (a, s, 2 * s, v & ((1 << (8 * s)) - 1))


F_TICK = 0x3C888889   # 1/60 (the value at 0x8002AFB8 in every dump)
F_002 = 0x3CA3D70A    # 0.02 (value at 0x80124490)
F_30 = 0x3D088889     # 1/30
F5, F20 = 0x40A00000, 0x41A00000

gate = {
    "state 0 (sim off)": [p(0x801174B4, 4, 0)],
    "state attract 0x8": [p(0x801174B4, 4, 8)],
    "state pre-GO 0x200000": [p(0x801174B4, 4, 0x200000)],
    "state 0x600000": [p(0x801174B4, 4, 0x600000)],
    "run flag 0": [p(0x801525F0, 2, 0)],
}
speed = {
    "all cars 0x7CA=0, rec+0x380=0 (speed for 6 cars)": sum(([p(CAR0 + i * 0x808 + 0x7CA, 2, 0), p(REC0 + i * 0x3B8 + 0x380, 4, 0)] for i in range(6)), []),
    "all cars 0x7CA=1": [p(CAR0 + i * 0x808 + 0x7CA, 2, 1) for i in range(6)],
}
players = {
    "0 local players": [p(0x80153FD2, 2, 0)],
    "2 local players (car 0, car 1)": [p(0x80153FD2, 2, 2), p(PL0 + 0x4C, 1, 1)],
    "3 local players (car 0, 2, 1)": [p(0x80153FD2, 2, 3), p(PL0 + 0x4C, 1, 2), p(PL0 + 0x98, 1, 1)],
}
R = [p(CAR0 + 0x732, 1, 1), p(CAR0 + 0x6C4, 2, 0xFFFF), p(REC0 + 0xEF, 1, 0), p(REC0 + 0x359, 1, 0),
     p(0x8013FECB, 1, 0), p(0x80142760, 1, 0), p(PL0, 1, 0),
     p(0x8014A108, 2, 0)]   # input player count 0: 0x800E681C leaves the poked car+0x732 alone
reset = {
    "reset via pad (player+0x30 buttons all set)": [p(PL0, 1, 0), p(PL0 + 0x30, 4, 0xFFFFFFFF), p(CAR0 + 0x6C4, 2, 0xFFFF),
                                                    p(REC0 + 0xEF, 1, 0), p(REC0 + 0x359, 1, 0), p(0x8013FECB, 1, 0)],
    "reset request": R,
    "reset, speed gate, slow": R + [p(0x80142760, 1, 1), p(CAR0 + 0x7CA, 2, 1), p(CAR0 + 0x3F0, 4, F5)],
    "reset, speed gate, fast": R + [p(0x80142760, 1, 1), p(CAR0 + 0x7CA, 2, 1), p(CAR0 + 0x3F0, 4, F20)],
    "reset, speed gate, slow, rec+0x358": R + [p(0x80142760, 1, 1), p(CAR0 + 0x7CA, 2, 1), p(CAR0 + 0x3F0, 4, F5), p(REC0 + 0x358, 1, 1)],
    "reset blocked by car+0x6C4": R + [p(CAR0 + 0x6C4, 2, 0)],
    "reset blocked by rec+0xEF": R + [p(REC0 + 0xEF, 1, 1)],
    "reset blocked by rec+0x359": R + [p(REC0 + 0x359, 1, 1)],
    "reset blocked by 0x8013FECB": R + [p(0x8013FECB, 1, 1)],
    "reset blocked by state pre-GO": R + [p(0x801174B4, 4, 0x200000)],
    "reset in mode 4": R + [p(0x8014A110, 4, 4)],
    "reset in mode 6, car+0x640=0": R + [p(0x8014A110, 4, 6), p(CAR0 + 0x640, 1, 0)],
    "reset in mode 6, car+0x640=1": R + [p(0x8014A110, 4, 6), p(CAR0 + 0x640, 1, 1)],
}
dispatch = {
    "rec+0x359=2 (0x800CED3C)": [p(PL0, 1, 0), p(REC0 + 0x359, 1, 2)],
    "rec+0x359=-1": [p(PL0, 1, 0), p(REC0 + 0x359, 1, 0xFF)],
}
# mode 2: replay stream for player 0 built at 0x807F0000 (zero in every base)
A, B, C, V = 0x807F0000, 0x807F0010, 0x807F0040, 0x807F0080
STREAM = [p(0x80114738, 1, 0), p(0x80152698, 4, A), p(A, 4, B), p(B + 0x28, 4, C), p(C, 4, V),
          p(V + 5, 1, 1), p(V + 0x50, 4, 0), p(V + 0x54, 4, 0)]
M2 = [p(0x8014A110, 4, 2), p(PL0, 1, 0)]
mode2 = {
    "mode 2, playback off (0x80114738)": M2 + [p(0x80114738, 1, 1)],
    "mode 2, no stream": M2 + [p(0x80114738, 1, 0), p(0x80152698, 4, 0)],
    "mode 2, stream normal speed (n=0)": M2 + STREAM + [p(V + 0x34, 4, F_TICK)],
    "mode 2, stream 0.02 tick 2 (n=-1)": M2 + STREAM + [p(V + 0x34, 4, F_002), p(0x80143FF4, 4, 1)],
    "mode 2, stream 0.02 tick 3 (n=0)": M2 + STREAM + [p(V + 0x34, 4, F_002), p(0x80143FF4, 4, 2)],
    "mode 2, stream 1/30 tick 2 (n=1, stepped twice)": M2 + STREAM + [p(0x80124494, 4, F_30), p(V + 0x34, 4, F_30), p(0x80143FF4, 4, 1)],
    "mode 2, stream 1/30 tick 4 (n=0)": M2 + STREAM + [p(0x80124494, 4, F_30), p(V + 0x34, 4, F_30), p(0x80143FF4, 4, 3)],
    "mode 2, 2 players, stream on player 0 (n=1)": M2 + STREAM + [p(0x80124494, 4, F_30), p(V + 0x34, 4, F_30), p(0x80143FF4, 4, 1),
                                                    p(0x80153FD2, 2, 2), p(PL0 + 0x4C, 1, 1)],
}
sched = {
    "schedule row 0 col -1 -> 0 AI this tick": [p(0x80153E84, 2, 0), p(0x80153F24, 2, 0xFFFF)],
    "schedule negative entry": [p(0x80153E84, 2, 0), p(0x80153F24, 2, 0xFFFF), p(0x80120E74, 2, 0xFFFE)],
    "schedule wrap to row 0x80153F08": [p(0x80153E84, 2, 5), p(0x80153F24, 2, 1)],
    "schedule 3 AI, cursor 4 of 5 (wrap)": [p(0x80153E84, 2, 5), p(0x80153F24, 2, 0), p(0x80153F40, 2, 4)],
    "schedule 2 AI, cursor 0": [p(0x80153E84, 2, 5), p(0x80153F24, 2, 0xFFFF), p(0x80153F40, 2, 0)],
    "schedule 2 AI, cursor 3 of 5 (ends at 0)": [p(0x80153E84, 2, 5), p(0x80153F24, 2, 0xFFFF), p(0x80153F40, 2, 3)],
}
# discriminators for the first mutation survivors (docs/064 sec. 2.3)
discrim = {
    "state bit 0 only (gate mask)": [p(0x801174B4, 4, 1)],
    "reset, state 0x200001 (0x400000 mask)": R + [p(0x801174B4, 4, 0x200001)],
    # rec+0x380 is a POINTER (0x800E56F8 loads it into s3 at 0x800E572C and
    # dereferences it): the earlier discriminator (0x01000000, car update
    # running) was not a ROM-reachable state (REF faulted at 0x800E5ACC, the
    # 5 bad-address INVALID lines, docs/066 sec. 4). Here no car update runs
    # this tick (0 local players, schedule entry 0, AI cursor 1 so
    # players_race_update is skipped too): only the speed loop reads +0x380,
    # and a word read at +0x381 would see 0 and overwrite car+0x3F0.
    "rec0+0x380 = 0x01000000 (word, not byte), no car update this tick": [
        p(REC0 + 0x380, 4, 0x01000000), p(REC0 + 0x384, 4, 0), p(CAR0 + 0x7CA, 2, 0), p(CAR0 + 0x3F0, 4, 0x5A5A5A5A),
        p(0x80153FD2, 2, 0), p(0x80153E84, 2, 0), p(0x80153F24, 2, 0xFFFF), p(0x80153F40, 2, 1)],
    # car+0x6C4 is read as s16 == -1: the byte after it (+0x6C6) is 0 so an
    # s16 read at +0x6C5 (0xFF00) would block the reset the ROM performs.
    "reset, car+0x6C6 = 0 (s16 at +0x6C4, not +0x6C5)": R + [p(CAR0 + 0x6C6, 2, 0)],
    "reset blocked, car+0x6C4 = 0x00FF, +0x6C6 = 0xFF00": R + [p(CAR0 + 0x6C4, 2, 0x00FF), p(CAR0 + 0x6C6, 2, 0xFF00)],
    "reset, speed gate, speed 9.5": R + [p(0x80142760, 1, 1), p(CAR0 + 0x7CA, 2, 1), p(CAR0 + 0x3F0, 4, 0x41180000)],
    "reset, speed gate, speed 10.0": R + [p(0x80142760, 1, 1), p(CAR0 + 0x7CA, 2, 1), p(CAR0 + 0x3F0, 4, 0x41200000)],
    "reset, player 0 drives car 1": [x for x in R if not x.startswith("8014A118")] + [
        p(PL0, 1, 1), p(CAR0 + 0x808 + 0x732, 1, 1), p(CAR0 + 0x808 + 0x6C4, 2, 0xFFFF), p(REC0 + 0x3B8 + 0xEF, 1, 0),
        p(REC0 + 0x3B8 + 0x359, 1, 0), p(REC0 + 0xEF, 1, 1)],
    "rec+0x359=2, car+0x724 poisoned (auto clutch visible)": [p(PL0, 1, 0), p(REC0 + 0x359, 1, 2), p(CAR0 + 0x724, 4, 0x5A5A5A5A)],
    "car+0x724 poisoned, car+0x7D0=500, +0x72C=0": [p(PL0, 1, 0), p(CAR0 + 0x724, 4, 0x5A5A5A5A), p(CAR0 + 0x7D0, 2, 500),
                                                   p(CAR0 + 0x72C, 4, 0), p(REC0 + 0x359, 1, 3)],
}
GROUPS = [gate, speed, players, reset, dispatch, mode2, sched, discrim]


def main():
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "cases_sim_pert.txt")
    n = 0
    with open(out, "w") as f:
        f.write("# generated by gen_cases_sim.py: designed perturbations of real states (sim step 0x800E6AF8)\n")
        for b in BASES:
            for g in GROUPS:
                for name, pk in g.items():
                    f.write("sim_step ${DUMPS}/%s poke=%s # %s\n" % (b, ",".join(pk), name))
                    n += 1
    print("wrote %s (%d lines)" % (out, n))


if __name__ == "__main__":
    main()
