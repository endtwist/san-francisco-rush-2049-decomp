# 112 — batch 15, lane G2 (gameplay evidence, second half): render

Scope at the start: live, not-done functions (`levels.tsv` class V1 / V2 / UNTESTED / VACUOUS / UNPORTED, not in
`dead.tsv`) whose `functions.csv` subsystem is render, objects, ai, track, camera, effects or multiplayer: **85**.
Mid-batch scope change (coordinator, owner wants 4 gameplay lanes): this lane keeps **render** only (23 functions);
objects, ai, track, camera, effects and multiplayer (62) go to lane G4 (sec. 5).

Method: as docs/107 / docs/109. Real dumps and entry captures plus small recorded perturbations applied to BOTH the
ROM reference and the port; the ROM code runs in mipsi and is the truth. Generators (gitignored copies of lane G's
tools, repointed to this worktree): `.build/g2/brgen.py` (wave 1, branch-directed), `.build/g2/brgen_w2.py` (new: the
same for a wave-2 batch's evidence oracle), `.build/g2/killgen.py` / `killgen_w2.py` (mutation-directed). Every kept
line is a ROM run on a real dump with one or two recorded word edits that the port agrees with.

## 1. Result

(filled below)

## 5. Handed to G4

Committed here before the hand-over (commit "WIP 1"), in `gamecore/frontend/test/gen_cases_fe10_ptrec.py` (block
"batch 15 lane G2"), run by the fe10 oracle (`gamecore/frontend/test_fe10.sh`; lane runner `.build/g2/fe10.sh T`):

| function | addr | subsystem | before | fe10 oracle after | mutation (`mutate_fe10.py`, every mutant) | state |
|---|---|---|---|---|---|---|
| MaxPathZeroControls (`maxpath_zero_controls`) | 0x800A2378 | ai | UNPORTED (draft, not registered) | VALIDATED 92/92 (4 invalid), 2/2 outcomes, 99/99 insns | 54/69 = 78.3% -> **69/69 = 100%** | V3-ready draft; still to register in `fe10_ptpak_validated` (playthru_adapters.c) and regenerate evidence |
| mines_object_hit | 0x8010DCFC | ai | UNPORTED (draft, not registered) | VALIDATED 17/17, 5/16 -> **16/16** outcomes, 165/165 insns | **150/164 = 91.5%** | same |

Designs: MaxPathZeroControls on controllers 0..3 (the handle's record byte *(a0)+0x10), the pak-file callee
0x800A1F18 stubbed with designed results (0, 1, 0x7F, 0x80, 0xFF, 0x1234: sign of the s8 return), and replaced by a
10-word recorder routine (poked into its code on both sides) that saves the record's busy / result bytes and the
mode word the caller leaves at sp+4 (kills the "store overwritten later" survivors: the callee does see them).
mines_object_hit on its attract capture (object 0x8014E1D0, a cone, player 3): cone-mines / car-mines cheats,
not-a-cone types, the player record byte 0 / 1 / negative, object kinds 0x153 / 0xED / others, no free explosion
(0x80090284 stubbed to 0). Remaining mines survivors are arguments of the unstubbed stat_lap_split 0x800FEA00 call
and constants of the model_data_load / save_write_data calls.

Harness note: stubbing osRecvMesg / osSendMesg in the fe10 oracle to log their arguments gives false FAILs (the C
side's queue calls do not reach the mipsi stub hook); not used. a1 at maxpath's pak call is a leftover register
(0x8083F6F4 = the osRecvMesg message slot), not an argument: logging it with `/3` gives a false FAIL.

**Suspected port bug (not fixed, track subsystem, for G4):** wave2/vehicle `track_collision_setup` 0x800A21A4
(`gamecore/wave2/vehicle/gen/track_collision_setup.c`) calls 0x800A1F18 as `pp_call_i(..., "ii", node, mode)`, i.e.
node in a0 and mode in a1. The ROM passes the node in **a2** (`or a2, a3, zero` at 0x800A22E4) and the mode in the
caller-frame word **sp+4** (`sw t9, sp, 4` at 0x800A22F0); 0x800A1F18 reads a2 first thing (`bne zero, a2` at
0x800A1F1C, `lw v0, 0(a2)`) and its mode from its sp+0x74. MaxPathZeroControls' draft calls it correctly. No gating
line reaches that call (track_collision_setup 7% outcomes: no context has a modified channel with dirty files), so
the oracle never saw it. Fix: pass a2 (IPA argmap entry `800A1F18=a2` + the sp+4 store, as in maxpath) and add
designed lines (channel +11 = 1, a node list, the callee replaced by a recorder routine).

The other 60 functions of those subsystems were not started here (only the base build / triage).
